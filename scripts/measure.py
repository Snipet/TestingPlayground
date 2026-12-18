#!/usr/bin/env python3
"""scripts/measure.py: what .github/workflows/measure.yml reports of a Release build, as JSON and as Markdown tables.

  measure.py sizes --build <dir> --platform <p> [--json <file>] [--md <file>]
      Each product's bundles and binaries in bytes (README, "Measuring a build"): the VST3 and the AU (macOS), each
      bundle whole and its binary as built and stripped (a copy: macOS `strip -S -x`, Linux `strip --strip-all`;
      Windows' binaries carry no symbols, their debug information being in the .pdb, so as built), the Standalone
      (macOS's app, Linux's and Windows' folder: whole and its executable), the Claude Desktop extension (.mcpb), the
      MCP server, the GUI sandbox's helper and the headless renderer, and the installer (macOS's app with its payload;
      Windows' exe and its payload folder; Linux has none).

  measure.py bench --dir <dir> [--md <file>]
      The editor bench's JSON files in <dir> (bench-<key>-n<N>-r<run>.json, Tools/editor-bench/main.cpp's output) as
      one table: for each product and count of editors, the median over the runs and the range, of the first editor's
      time to its first frame, the median editor's, the slowest, and the memory after the first and after the last.

  measure.py pair --a <dir> --b <dir> [--a-name <ref>] [--b-name <ref>] [--json <file>] [--md <file>]
      Paired mode: two folders of the bench's JSON (the baseline's, A, and the measured ref's, B) run in turn on one
      runner, run N of each a pair. For each product and count: each side's median and range, and the median and
      range of the pairs' differences, of the first editor's first frame, the later editors' median, the memory, and
      the control (the processor's time, createEditorIfNeeded()'s); pair 1 given apart.

  measure.py sizes-diff --a <json> --b <json> [--a-name] [--b-name] [--shaderc <words>] [--json] [--md]
      Two `sizes --json` reports side by side with the differences, the binaries first: they are what compares.

  measure.py stack <file>... [--lldb] [--frames N] [--md <file>]
      The crashed thread's first frames (25 unless said) of each macOS crash report (.ips), or with --lldb of each
      saved lldb output (`thread backtrace all` after the process stopped on its fault).

  measure.py reports --mark <file> --dest <dir> --stem <name> [--title <words>] [--wait 20] [--frames N] [--md <file>]
      macOS: every crash report in ~/Library/Logs/DiagnosticReports newer than the marker, whichever process it names
      (pluginval's child or itself, auval's auvaltool or AUHostingService), waited for up to 20 s, copied into <dir>
      and its crashed thread's frames given with the process's name; none, said.

  measure.py resize --dir <dir> [--md <file>] [--json <file>]
      The editor bench's resize pass (--resize): every <side>-<key>-n<N>.json in <dir> with its .exit beside it, a row
      a run: the rounds run and failed, the longest wait of a resized editor (one a round judged) for its first new
      frame, the code window (opened, closed), the captures, and the errors named; exit 1 when a run failed (its exit
      not 0, its "resize" not ok, or no JSON): a resized editor with no new frame, the code window not opened or not
      closed. The editors a round did not resize are recorded by the bench, never judged.

  measure.py selftest
      This script's own checks on made-up input (the resize table, spread's text); exit 1 on
      the first that fails.

  measure.py graft --tree <dir> --tools <dir>
      The editor bench and its CMake (the tools') put into the tree measured, the include appended to its
      CMakeLists.txt when it has none; prints no, yes or "its files only".

  measure.py products
      One line a product, tab-separated: its key, name, kind, AU type (aufx for an effect, aumu for an instrument),
      plugin code, manufacturer code and environment prefix, from products/<key>.cmake.

  measure.py objc --build <dir> [--json <file>] [--md <file>]
      macOS: the Objective-C classes each bundle's binary defines (`nm -U -j`, _OBJC_CLASS_$_<name>). A host loads
      both products' plug-in bundles into one process, where a class name is process-wide (CLAUDE.md, "What users
      have must not change"): exit 1 when a name is defined by the VST3s or AUs of more than one product. The
      Standalones' classes are listed too, but two apps are two processes: they never fail.

products/*.cmake are the working folder's when it has them, else this repository's. Nothing here reads anything but
the build folder, the JSON named and those, or writes anything but the files named (and, for graft, the tree).
"""
import argparse
import glob
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import time

# The tree measured: the working folder when it has products/ (measure.yml runs this script from a checkout of its own,
# .measure-tools/, over the ref it measures), else the one this script is in.
ROOT = os.getcwd() if os.path.isdir(os.path.join(os.getcwd(), "products")) else \
    os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def product_rows():
    """[{key, name, kind, code, mfr, prefix}] from products/<key>.cmake, in key order."""
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, "products", "*.cmake"))):
        text = open(path, encoding="utf-8").read()

        def value(var):
            m = re.search(r'^set\(%s\s+"?([^")\s]+)"?\)' % var, text, re.M)
            return m.group(1) if m else None

        out.append({"key": os.path.splitext(os.path.basename(path))[0], "name": value("PRODUCT_NAME"),
                    "kind": value("PRODUCT_KIND"), "code": value("PRODUCT_CODE"), "mfr": value("PRODUCT_MFR_CODE"),
                    "prefix": value("PRODUCT_ENV_PREFIX")})
    return out


def products():
    """[(key, name, kind)]"""
    return [(p["key"], p["name"], p["kind"]) for p in product_rows()]


def list_products(_args):
    for p in product_rows():
        au = "aumu" if p["kind"] == "instrument" else "aufx"
        print("\t".join([p["key"], p["name"], p["kind"], au, p["code"], p["mfr"], p["prefix"]]))
    return 0


def tree_bytes(path):
    """A file's size, or a folder's files' sizes summed (links not followed, counted as themselves)."""
    if os.path.islink(path) or os.path.isfile(path):
        return os.lstat(path).st_size
    total = 0
    for base, dirs, files in os.walk(path):
        for f in files:
            total += os.lstat(os.path.join(base, f)).st_size
        for d in dirs:
            p = os.path.join(base, d)
            if os.path.islink(p):
                total += os.lstat(p).st_size
    return total


def stripped_bytes(binary, platform):
    """The binary's size once stripped, from a copy; None where it cannot be made."""
    if platform == "windows-x64":
        return os.path.getsize(binary)
    tool = shutil.which("strip")
    if tool is None:
        return None
    args = ["-S", "-x"] if platform == "macos-arm64" else ["--strip-all"]
    with tempfile.TemporaryDirectory() as tmp:
        copy = os.path.join(tmp, os.path.basename(binary))
        shutil.copyfile(binary, copy)
        r = subprocess.run([tool, *args, copy], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if r.returncode != 0:
            print("strip %s: %s" % (binary, r.stdout.strip()), file=sys.stderr)
            return None
        return os.path.getsize(copy)


def first(pattern):
    found = sorted(glob.glob(pattern))
    return found[0] if found else None


def item(kind, path, binary, platform):
    if path is None or not os.path.exists(path):
        return {"item": kind, "path": None, "bytes": None, "binary_bytes": None, "stripped_bytes": None}
    row = {"item": kind, "path": path, "bytes": tree_bytes(path), "binary_bytes": None, "stripped_bytes": None}
    if binary is not None and os.path.isfile(binary):
        row["binary"] = binary
        row["binary_bytes"] = os.path.getsize(binary)
        row["stripped_bytes"] = stripped_bytes(binary, platform)
    return row


def exe(name, platform):
    return name + ".exe" if platform == "windows-x64" else name


def sizes(args):
    build, platform = os.path.abspath(args.build), args.platform
    rows = []
    for key, name, _ in products():
        art = os.path.join(build, name + "_artefacts", "*")
        vst3 = first(os.path.join(art, "VST3", name + ".vst3"))
        if platform == "macos-arm64":
            vst3_bin = vst3 and os.path.join(vst3, "Contents", "MacOS", name)
        elif platform == "linux-x64":
            vst3_bin = vst3 and os.path.join(vst3, "Contents", "x86_64-linux", name + ".so")
        else:
            vst3_bin = vst3 and os.path.join(vst3, "Contents", "x86_64-win", name + ".vst3")
        own = [item("VST3", vst3, vst3_bin, platform)]
        if platform == "macos-arm64":
            au = first(os.path.join(art, "AU", name + ".component"))
            own.append(item("AU", au, au and os.path.join(au, "Contents", "MacOS", name), platform))
            app = first(os.path.join(art, "Standalone", name + ".app"))
            own.append(item("Standalone", app, app and os.path.join(app, "Contents", "MacOS", name), platform))
        else:
            folder = first(os.path.join(art, "Standalone"))
            own.append(item("Standalone", folder, folder and os.path.join(folder, exe(name, platform)),
                                     platform))
        mcpb = os.path.join(build, name + ".mcpb")
        own.append(item("Claude Desktop extension (.mcpb)", mcpb, None, platform))
        helpers = (("MCP server", "MCP"), ("GUI sandbox helper", "GuiSandbox"), ("headless renderer", "Render"))
        for what, suffix in helpers:
            path = os.path.join(build, exe(name + suffix, platform))
            own.append(item(what, path, path, platform))
        for r in own:
            r["product"] = name
            r["key"] = key
        rows.extend(own)

    installer = None
    if platform == "macos-arm64":
        app = first(os.path.join(build, "Installer_artefacts", "*", "*Installer.app"))
        installer = item("installer (app, with its payload)", app,
                         app and first(os.path.join(app, "Contents", "MacOS", "*")), platform)
    elif platform == "windows-x64":
        exe_path = first(os.path.join(build, "Installer_artefacts", "*", "*Installer.exe"))
        installer = item("installer (exe)", exe_path, exe_path, platform)
        payload = exe_path and os.path.join(os.path.dirname(exe_path), "payload")
        rows.append(dict(item("installer's payload folder", payload, None, platform), product="", key=""))
    if installer is not None:
        installer.update(product="", key="")
        rows.append(installer)

    report = {"platform": platform, "build": build, "items": rows}
    if platform == "linux-x64":
        report["note"] = "Linux has no installer app (scripts/package-linux.sh makes a .tar.gz)"
    missing = [r["item"] + (" of " + r["product"] if r["product"] else "") for r in rows if r["bytes"] is None]
    report["missing"] = missing

    def mb(v):
        return "" if v is None else "{:,}".format(v)

    md = ["### Sizes (%s, Release)" % platform, "",
          "| Product | Item | Bytes | Binary | Binary, stripped |", "| --- | --- | ---: | ---: | ---: |"]
    for r in rows:
        md.append("| %s | %s | %s | %s | %s |" % (r["product"], r["item"], mb(r["bytes"]) or "missing",
                                                 mb(r["binary_bytes"]), mb(r["stripped_bytes"])))
    if platform == "windows-x64":
        md += ["", "Windows' binaries carry no symbols (their debug information is in the .pdb): stripped is as built."]
    if "note" in report:
        md += ["", report["note"] + "."]
    write(args, report, md)
    return 0


def load_runs(folder):
    """{(key, editors): {run: data}} from a folder of the bench's JSON, each run's exit (<name>.exit, the workflow's)
    taken in: a run that exited with an error is no good run, whatever its JSON says."""
    runs = {}
    for path in sorted(glob.glob(os.path.join(folder, "bench-*.json"))):
        m = re.match(r"bench-(\w+)-n(\d+)-r(\d+)\.json$", os.path.basename(path))
        if not m:
            continue
        try:
            data = json.load(open(path, encoding="utf-8"))
        except (OSError, ValueError) as e:
            data = {"ok": False, "error": "unreadable: %s" % e}
        # the run's exit beside its JSON (the workflow's): one that wrote its numbers and then failed is no good run
        try:
            code = int(open(path[:-len(".json")] + ".exit", encoding="utf-8").read().strip() or "0")
        except (OSError, ValueError):
            code = 0
        if code != 0:
            data = dict(data, ok=False, exit=code, wrote_json=bool(data.get("first_frame_ms")))
        runs.setdefault((m.group(1), int(m.group(2))), {})[int(m.group(3))] = data
    return runs


def spread(values, scale=1.0, fmt="{:.0f}"):
    """The median of the numbers given and, for more than one, their range in brackets; n/a for none."""
    values = [v / scale for v in values if isinstance(v, (int, float)) and v >= 0]
    if not values:
        return "n/a"
    med = statistics.median(values)
    if len(values) == 1:
        return fmt.format(med)
    return (fmt + " ({}-{})").format(med, fmt.format(min(values)), fmt.format(max(values)))


def bench(args):
    # each count's runs in their order (r10 after r9), the data alone
    runs = {k: [v[r] for r in sorted(v)] for k, v in load_runs(args.dir).items()}

    md = ["### Editor bench", "",
          "Time from createEditorIfNeeded() to the first frame shown, in ms; memory in MB (resident; macOS's physical "
          "footprint, Windows' private bytes, beside it). Run 1 is apart: the job's first launch of each product and "
          "count, whose caches (the GPU driver's, the shaders', the system's) may be cold; the later runs are the "
          "median and, in brackets, the range. The bench ran in the order of the rows, so only the first row's run 1 "
          "is certainly cold.", "",
          "| Product | Host | Editors | Runs | ok | First editor, run 1 | First editor, later runs | "
          "Median editor, later runs | Slowest, later runs | After the first (MB) | After the last (MB) |",
          "| --- | --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |"]
    MB = 1024.0 * 1024.0
    for (key, n), datas in sorted(runs.items()):
        good = [d for d in datas if d.get("ok")]
        cold = datas[0] if datas and datas[0].get("ok") else None
        warm = [d for d in datas[1:] if d.get("ok")] or good   # one run: that run alone
        warm_firsts = [d.get("first_frame_ms", {}) for d in warm]
        host = next((d.get("host", "") + (" (" + d["renderer"] + ")" if d.get("renderer") else "") for d in datas
                     if d.get("host")), "")

        def mem(which):
            rss = [d.get("memory", {}).get(which, {}).get("rss_bytes") for d in good]
            rss = [v for v in rss if isinstance(v, (int, float)) and v >= 0]
            other = [d.get("memory", {}).get(which, {}).get("footprint_bytes",
                     d.get("memory", {}).get(which, {}).get("private_bytes")) for d in good]
            other = [v for v in other if isinstance(v, (int, float)) and v >= 0]
            text = spread(rss, MB)
            if other:
                text += " / " + spread(other, MB)
            return text

        md.append("| %s | %s | %d | %d | %d of %d | %s | %s | %s | %s | %s | %s |" % (
            key, host, n, len(datas), len(good), len(datas),
            spread([cold.get("first_frame_ms", {}).get("first")]) if cold else "n/a",
            spread([f.get("first") for f in warm_firsts]), spread([f.get("median") for f in warm_firsts]),
            spread([f.get("max") for f in warm_firsts]), mem("after_first"), mem("after_last")))
    bad = [(k, n) for (k, n), ds in runs.items() if not all(d.get("ok") for d in ds)]
    crashed = ["%s at %d, run %d (exit %d)" % (k, n, i + 1, d["exit"]) for (k, n), ds in sorted(runs.items())
               for i, d in enumerate(ds) if d.get("exit")]
    bad = [b for b in bad if not all(d.get("exit") for d in runs[b] if not d.get("ok"))]
    if bad:
        md += ["", "Runs that did not show every editor: " + ", ".join("%s at %d" % b for b in sorted(bad))
               + " (their JSON says why)."]
    if crashed:
        md += ["", "Runs that exited with an error, left out of the numbers (a run's JSON, when it wrote one, and its "
               "log are in the artifact): " + "; ".join(crashed) + "."]
    write(args, None, md)
    return 0


def run_figures(d):
    """A good run's figures for the paired table: the first editor's first frame, the later editors' median (two or
    more editors), its processor's and its createEditorIfNeeded()'s times (the control: no FunkGui in the first), and
    the memory after the first and after the last (resident, and macOS's footprint or Windows' private bytes)."""
    inst = d.get("instances") or []

    def num(v):
        return v if isinstance(v, (int, float)) and v >= 0 else None

    later = [num(i.get("first_frame_ms")) for i in inst[1:]]
    later = [v for v in later if v is not None]
    mem = d.get("memory", {})

    def other(which):
        m = mem.get(which, {})
        return num(m.get("footprint_bytes", m.get("private_bytes")))

    return {
        "first": num(d.get("first_frame_ms", {}).get("first")),
        "later": statistics.median(later) if later else None,
        "processor": num(inst[0].get("processor_ms")) if inst else None,
        "create": num(inst[0].get("create_editor_ms")) if inst else None,
        "rss_first": num(mem.get("after_first", {}).get("rss_bytes")),
        "rss_last": num(mem.get("after_last", {}).get("rss_bytes")),
        "other_last": other("after_last"),
    }


PAIR_ROWS = (("first", "First editor's first frame (ms)", 1.0, "{:.0f}"),
             ("later", "Later editors' first frame, median (ms)", 1.0, "{:.0f}"),
             ("processor", "Control: processor made and prepared (ms)", 1.0, "{:.0f}"),
             ("create", "Control: createEditorIfNeeded() (ms)", 1.0, "{:.0f}"),
             ("rss_first", "Resident after the first (MB)", 1024.0 * 1024.0, "{:.1f}"),
             ("rss_last", "Resident after the last (MB)", 1024.0 * 1024.0, "{:.1f}"),
             ("other_last", "Footprint / private bytes after the last (MB)", 1024.0 * 1024.0, "{:.1f}"))


def pair(args):
    a_runs, b_runs = load_runs(args.a), load_runs(args.b)
    report = {"a": args.a_name, "b": args.b_name, "rows": []}
    md = ["### Editor bench, paired: %s (A) and %s (B) on this runner" % (args.a_name, args.b_name), "",
          "The bench ran A, B, A, B, ... for each product and count of editors, so each pair shares the runner's state "
          "of that moment. A and B are each side's median over its good runs and, in brackets, the range; B - A is the "
          "median of the pairs' differences and their range, a pair counted only when both its runs are good. Pair 1 "
          "(the first launch of each, whose caches may be cold) is left out of the medians when there are more pairs, "
          "and given apart. The control rows hold no FunkGui code (the processor) or little (createEditorIfNeeded()): "
          "a difference there is the runner's, and bounds what the other rows can say.", ""]
    for key_n in sorted(set(a_runs) | set(b_runs)):
        key, n = key_n
        a, b = a_runs.get(key_n, {}), b_runs.get(key_n, {})
        pairs = sorted(set(a) & set(b))
        good = [r for r in pairs if a[r].get("ok") and b[r].get("ok")]
        warm = [r for r in good if r != 1] if len(good) > 1 else good
        bad_a = [r for r in sorted(a) if not a[r].get("ok")]
        bad_b = [r for r in sorted(b) if not b[r].get("ok")]
        md += ["#### %s, %d editor%s: %d of %d pairs good" % (key, n, "" if n == 1 else "s", len(good), len(pairs)),
               "", "| | A | B | B - A, paired | B - A, pair 1 |", "| --- | ---: | ---: | ---: | ---: |"]
        row_report = {"key": key, "editors": n, "pairs": len(pairs), "good_pairs": len(good), "failed_a": bad_a,
                      "failed_b": bad_b, "figures": {}}
        for field, label, scale, fmt in PAIR_ROWS:
            fa = {r: run_figures(a[r])[field] for r in warm}
            fb = {r: run_figures(b[r])[field] for r in warm}
            if all(v is None for v in list(fa.values()) + list(fb.values())):
                continue
            diffs = [fb[r] - fa[r] for r in warm if fa[r] is not None and fb[r] is not None]
            p1 = ""
            if 1 in good and len(good) > 1:
                x, y = run_figures(a[1])[field], run_figures(b[1])[field]
                p1 = ("{:+" + fmt[2:]).format((y - x) / scale) if x is not None and y is not None else "n/a"
            dtext = "n/a"
            if diffs:
                dfmt = "{:+" + fmt[2:]
                med = statistics.median(diffs) / scale
                dtext = dfmt.format(med) + (" (%s to %s)" % (dfmt.format(min(diffs) / scale),
                                                             dfmt.format(max(diffs) / scale)) if len(diffs) > 1 else "")
            md.append("| %s | %s | %s | %s | %s |" % (label, spread(fa.values(), scale, fmt),
                                                      spread(fb.values(), scale, fmt), dtext, p1))
            row_report["figures"][field] = {"a": [fa[r] for r in warm], "b": [fb[r] for r in warm], "b_minus_a": diffs}
        if bad_a or bad_b:
            md += ["", "Runs that failed (their pairs left out): " + "; ".join(
                ["A run %d%s" % (r, " (exit %d)" % a[r]["exit"] if a[r].get("exit") else "") for r in bad_a]
                + ["B run %d%s" % (r, " (exit %d)" % b[r]["exit"] if b[r].get("exit") else "") for r in bad_b]) + "."]
        md.append("")
        report["rows"].append(row_report)
    write(args, report, md)
    return 0


def sizes_diff(args):
    a, b = (json.load(open(p, encoding="utf-8")) for p in (args.a, args.b))
    key = lambda r: (r.get("key", ""), r["item"])
    items_a = {key(r): r for r in a["items"]}
    order = [key(r) for r in b["items"]] + [k for k in (key(r) for r in a["items"]) if k not in
                                            {key(r) for r in b["items"]}]

    def n(v):
        return "" if v is None else "{:,}".format(v)

    def d(x, y):
        return "" if x is None or y is None else "{:+,}".format(y - x)

    items_b = {key(r): r for r in b["items"]}
    md = ["### Sizes, paired: %s (A) and %s (B), %s" % (args.a_name, args.b_name, b["platform"]), "",
          "The binaries are the figures to compare: a bundle carries what the build put beside its binary (the shader "
          "compiler, the shaders), which the way each side got its shader compiler can change. " + args.shaderc, "",
          "| Product | Item | Binary A | Binary B | B - A | Stripped A | Stripped B | B - A | Bundle A | Bundle B |"
          " B - A |", "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    rows = []
    for k in order:
        ra, rb = items_a.get(k, {}), items_b.get(k, {})
        r = rb or ra
        cells = []
        for f in ("binary_bytes", "stripped_bytes", "bytes"):
            x, y = ra.get(f), rb.get(f)
            cells += [n(x), n(y), d(x, y)]
        md.append("| %s | %s | %s |" % (r.get("product", ""), r["item"], " | ".join(cells)))
        rows.append({"key": k[0], "item": k[1], "a": ra, "b": rb})
    if b["platform"] == "windows-x64":
        md += ["", "Windows' binaries carry no symbols (their debug information is in the .pdb): stripped is as built."]
    write(args, {"a": args.a_name, "b": args.b_name, "platform": b["platform"], "items": rows}, md)
    return 0


def graft(args):
    """The tools (the editor bench and its CMake) put into a tree measured, so that every ref is measured by the same
    bench: Tools/editor-bench/ and cmake/EditorBench.cmake replaced by the tools' own, and the include and the loop
    appended to CMakeLists.txt when it has none. Prints what it did: no, yes, or its files only."""
    tree, tools = os.path.abspath(args.tree), os.path.abspath(args.tools)
    if tree == tools:
        print("no")
        return 0
    bench_dir = os.path.join(tree, "Tools", "editor-bench")
    before = {}
    for path in glob.glob(os.path.join(bench_dir, "*")) + [os.path.join(tree, "cmake", "EditorBench.cmake")]:
        if os.path.isfile(path):
            before[os.path.relpath(path, tree)] = open(path, "rb").read()
    shutil.rmtree(bench_dir, ignore_errors=True)
    shutil.copytree(os.path.join(tools, "Tools", "editor-bench"), bench_dir)
    shutil.copyfile(os.path.join(tools, "cmake", "EditorBench.cmake"), os.path.join(tree, "cmake", "EditorBench.cmake"))
    after = {}
    for path in glob.glob(os.path.join(bench_dir, "*")) + [os.path.join(tree, "cmake", "EditorBench.cmake")]:
        after[os.path.relpath(path, tree)] = open(path, "rb").read()
    lists = os.path.join(tree, "CMakeLists.txt")
    text = open(lists, encoding="utf-8").read()
    if not re.search(r"^include\(EditorBench\)", text, re.M):
        with open(lists, "a", encoding="utf-8", newline="\n") as f:
            f.write("\ninclude(EditorBench)\nforeach(_k IN LISTS _fp_products)\n  fp_add_editor_bench(${_k})\n"
                    "endforeach()\n")
        print("yes")
    elif before != after:
        print("its files only")
    else:
        print("no")
    return 0


def crashed_frames_ips(path, count):
    """(title, [frame lines]) of a macOS crash report (.ips: a JSON header line, then the report's JSON): the thread
    that crashed, its first `count` frames, each as image`symbol + offset."""
    text = open(path, encoding="utf-8", errors="replace").read()
    header, _, body = text.partition("\n")
    try:
        head, report = json.loads(header), json.loads(body)
    except ValueError as e:
        return ("%s: not a crash report this script reads (%s)" % (os.path.basename(path), e), [])
    images = report.get("usedImages", [])
    threads = report.get("threads", [])
    crashed = next((t for t in threads if t.get("triggered")), None)
    if crashed is None and isinstance(report.get("faultingThread"), int) and report["faultingThread"] < len(threads):
        crashed = threads[report["faultingThread"]]
    exc = report.get("exception", {})
    proc = report.get("procName") or head.get("app_name") or head.get("name") or "?"
    parent = report.get("parentProc")
    title = "%s: %s (pid %s%s), %s %s, thread %s%s" % (
        os.path.basename(path), proc, report.get("pid", "?"), (", parent " + parent) if parent else "",
        exc.get("type", "?"), exc.get("signal", ""),
        report.get("faultingThread", "?"),
        (" (" + crashed["queue"] + ")") if crashed and crashed.get("queue") else "")
    lines = []
    for i, f in enumerate((crashed or {}).get("frames", [])[:count]):
        img = images[f["imageIndex"]] if isinstance(f.get("imageIndex"), int) and f["imageIndex"] < len(images) else {}
        name = img.get("name") or os.path.basename(img.get("path", "")) or "?"
        sym = f.get("symbol")
        where = ("%s + %s" % (sym, f.get("symbolLocation", 0))) if sym else "0x%x" % f.get("imageOffset", 0)
        lines.append("%2d  %s  %s" % (i, name, where))
    return (title, lines)


def crashed_frames_lldb(path, count):
    """(title, [frame lines]) of lldb's output after a stop: the last block of the thread marked `*` (the one
    `thread backtrace all` printed, after the shorter one the stop printed), its first frames."""
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    best, block = (None, []), None
    for line in lines:
        if re.match(r"^\* thread #\d+", line.strip()) and not re.match(r"^\s*\*?\s*frame #", line):
            block = (os.path.basename(path) + ": " + line.strip()[2:], [])
            continue
        if block is not None and re.match(r"^\s*\*?\s*frame #\d+", line):
            if len(block[1]) < count:
                block[1].append(line.strip().lstrip("* ").strip())
            best = block
            continue
        block = None
    title, frames = best
    return (title or os.path.basename(path) + ": no stopped thread in this output", frames)


def reports(args):
    """macOS: every crash report (.ips) newer than the marker file, whichever process it names, waited for up to
    `--wait` seconds (ReportCrash writes one a little after the process went), then 2 s more for a second process's
    (a validator's child and its parent); each copied into --dest as <stem>-<process>-<n>.ips and its crashed thread's
    frames printed. None: said."""
    mark = os.path.getmtime(args.mark)
    folder = os.path.expanduser(args.dir)

    def newer():
        try:
            names = os.listdir(folder)
        except OSError:
            return []
        out = []
        for n in sorted(names):
            path = os.path.join(folder, n)
            if n.endswith(".ips") and os.path.isfile(path) and os.path.getmtime(path) > mark:
                out.append(path)
        return out

    found = []
    for _ in range(max(1, int(args.wait))):
        found = newer()
        if found:
            break
        time.sleep(1)
    if found:
        time.sleep(2)  # written whole, and a second process's
        found = newer()
    md = [("**" + args.title + "**") if args.title else ""]
    if not found:
        md[0] += ": no crash report within %d s" % int(args.wait)
        md.append("")
    else:
        md[0] += ": %d crash report%s" % (len(found), "" if len(found) == 1 else "s")
        md.append("")
        os.makedirs(args.dest, exist_ok=True)
        for i, path in enumerate(found, 1):
            proc = re.sub(r"[^A-Za-z0-9_.-]", "_", os.path.basename(path).split("-")[0]) or "process"
            kept = os.path.join(args.dest, "%s-%s-%d.ips" % (args.stem, proc, i))
            shutil.copyfile(path, kept)
            title, frames = crashed_frames_ips(kept, args.frames)
            md += ["#### " + title, "", "```"] + (frames or ["(no frames)"]) + ["```", ""]
    write(args, None, md)
    return 0


def resize_rows(folder):
    """One row a resize run in `folder` (<side>-<key>-n<N>.json and .exit, the workflow's names): its verdict and its
    numbers, and whether every run passed."""
    rows, all_ok = [], True
    names = sorted({os.path.splitext(f)[0] for f in os.listdir(folder) if f.endswith((".json", ".exit"))})
    for stem in names:
        m = re.match(r"^(.+)-([a-z0-9_]+)-n(\d+)$", stem)
        side, key, n = (m.group(1), m.group(2), int(m.group(3))) if m else (stem, "?", 0)
        code = None
        try:
            code = int(open(os.path.join(folder, stem + ".exit"), encoding="utf-8").read().strip())
        except (OSError, ValueError):
            pass
        row = {"side": side, "key": key, "editors": n, "exit": code, "ok": False, "rounds": 0, "failed_rounds": 0,
               "worst_first_new_ms": None, "code_window": None, "captures": 0, "errors": []}
        try:
            data = json.load(open(os.path.join(folder, stem + ".json"), encoding="utf-8"))
        except (OSError, ValueError) as e:
            row["errors"].append("no JSON (%s)" % e.__class__.__name__)
            data = None
        rz = (data or {}).get("resize")
        if data is not None and rz is None:
            row["errors"].append("no resize pass in the JSON (a bench from before it?)")
        if rz is not None:
            runs = rz.get("rounds_run", [])
            row["rounds"] = len(runs)
            waits = []
            for r in runs:
                if r.get("errors"):
                    row["failed_rounds"] += 1
                    row["errors"] += r["errors"]
                # the editors a round resized (a bench from before "judged": every one)
                waits += [f["first_new_ms"] for f in r.get("frames", [])
                          if f.get("judged", True) and f.get("first_new_ms") is not None]
            row["worst_first_new_ms"] = max(waits) if waits else None
            cw = rz.get("code_window")
            if cw is not None:
                row["code_window"] = ("opened, closed" if cw.get("opened") and cw.get("closed")
                                      else "opened" if cw.get("opened") else "not opened")
                if cw.get("error"):
                    row["errors"].append("code window: " + cw["error"])
            row["captures"] = sum(1 for c in rz.get("captures", []) if c.get("path"))
            if rz.get("note"):
                row["errors"].append(rz["note"])
            row["ok"] = bool(rz.get("ok")) and code == 0
        if code not in (0, None) and not row["errors"]:
            row["errors"].append("exit %s" % code)
        if code is None:
            row["errors"].append("no exit status")
        all_ok = all_ok and row["ok"]
        rows.append(row)
    return rows, all_ok and bool(rows)


def resize(args):
    rows, ok = resize_rows(args.dir)
    md = ["### Editor bench, resized", "",
          "After every editor settled: each round resizes the second editor (and one other in turn from round 2) as "
          "a host does, then waits for the editors it resized to show new frames; the others and the code window are "
          "recorded, not judged (an idle editor draws nothing). A run fails when a resized editor shows no new frame "
          "in time, or the code window does not open or close.", "",
          "| Side | Product | Editors | Verdict | Rounds (failed) | Longest wait of a resized editor | Code window | "
          "Captures | Errors |",
          "| --- | --- | ---: | --- | ---: | ---: | --- | ---: | --- |"]
    for r in rows:
        wait = "%.1f ms" % r["worst_first_new_ms"] if r["worst_first_new_ms"] is not None else "-"
        errors = "; ".join(r["errors"][:3]).replace("|", "\\|") + (" ..." if len(r["errors"]) > 3 else "")
        md.append("| %s | %s | %d | %s | %d (%d) | %s | %s | %d | %s |" % (
            r["side"], r["key"], r["editors"], "passed" if r["ok"] else "**failed**", r["rounds"], r["failed_rounds"],
            wait, r["code_window"] or "-", r["captures"], errors))
    if not rows:
        md.append("| (no runs) | | | **failed** | | | | | |")
    write(args, {"runs": rows, "ok": ok}, md)
    return 0 if ok else 1


def selftest(args):
    """The checks of this script that need no build: made-up runs through resize_rows, and spread."""
    del args
    failures = []

    def check(what, cond):
        print(("ok    " if cond else "FAIL  ") + what)
        if not cond:
            failures.append(what)

    with tempfile.TemporaryDirectory() as d:
        def run(stem, exit_code, resize_part):
            with open(os.path.join(d, stem + ".exit"), "w", encoding="utf-8") as f:
                f.write("%d\n" % exit_code)
            if resize_part is not ...:
                body = {"bench": "editor", "ok": exit_code == 0}
                if resize_part is not None:
                    body["resize"] = resize_part
                with open(os.path.join(d, stem + ".json"), "w", encoding="utf-8") as f:
                    json.dump(body, f)

        good = {"rounds": 2, "ok": True, "code_window": {"opened": True, "closed": True},
                "rounds_run": [{"round": 1, "frames": [{"who": "editor 1", "judged": False, "first_new_ms": None},
                                                       {"who": "editor 2", "judged": True, "first_new_ms": 30.0},
                                                       {"who": "code window", "judged": False,
                                                        "first_new_ms": 900.0}]},
                               {"round": 2, "frames": [{"who": "editor 1", "judged": True, "first_new_ms": 8.0}]}],
                "captures": [{"window": "editor-1", "path": "x.png"}, {"window": "editor-2", "path": None}]}
        late = {"rounds": 1, "ok": False,
                "rounds_run": [{"round": 1, "errors": ["editor 2: no new frame within 10000.000 ms"],
                                "frames": [{"who": "editor 2", "first_new_ms": None}]}], "captures": []}
        run("bench-effect-n2", 0, good)
        rows, ok = resize_rows(d)
        check("one good run passes", ok and rows[0]["ok"])
        check("its side, product and count read from the name",
              (rows[0]["side"], rows[0]["key"], rows[0]["editors"]) == ("bench", "effect", 2))
        check("an editor not resized that drew nothing does not fail the run", rows[0]["ok"])
        check("the longest wait is the longest of the resized editors' alone", rows[0]["worst_first_new_ms"] == 30.0)
        check("the code window opened and closed", rows[0]["code_window"] == "opened, closed")
        check("only captures with a path count", rows[0]["captures"] == 1)
        run("bench-base-synth-n8", 1, late)
        rows, ok = resize_rows(d)
        bad = [r for r in rows if r["side"] == "bench-base"][0]
        check("a run with an editor that showed no new frame fails the table", not ok and not bad["ok"])
        check("its round is counted failed, its error named",
              bad["failed_rounds"] == 1 and "no new frame" in bad["errors"][0])
        check("a side whose name holds a dash is read whole", bad["side"] == "bench-base" and bad["key"] == "synth")
        run("bench-effect-n8", 0, None)
        rows, ok = resize_rows(d)
        old = [r for r in rows if r["key"] == "effect" and r["editors"] == 8][0]
        check("a JSON with no resize pass fails, said so", not old["ok"] and "no resize pass" in old["errors"][0])
        run("bench-synth-n2", 139, ...)
        rows, ok = resize_rows(d)
        crashed = [r for r in rows if r["key"] == "synth" and r["side"] == "bench"][0]
        check("a crash with no JSON fails", not crashed["ok"] and crashed["exit"] == 139)
    check("spread gives the median and the range", spread([3.0, 1.0, 2.0]) == "2 (1-3)")
    check("spread leaves out what is no number", spread([None, -1, 4.0]) == "4")
    print("%d check(s) failed" % len(failures) if failures else "every check passed")
    return 1 if failures else 0


def stack(args):
    md = []
    for path in args.files:
        title, frames = (crashed_frames_lldb if args.lldb else crashed_frames_ips)(path, args.frames)
        md += ["#### " + title, "", "```"] + (frames or ["(no frames)"]) + ["```", ""]
    write(args, None, md)
    return 0


def objc(args):
    """A host loads the plug-in bundles (every VST3 and AU, of both products) into one process, where a class name is
    process-wide: a name two products' plug-in bundles both define fails. Each Standalone is a process of its own, so
    its classes are listed and never fail. nm sees the classes compiled in; JUCE makes its own at run time, under
    random names, so none of those is listed."""
    build = os.path.abspath(args.build)
    plugin_classes = {}
    standalone_classes = {}
    rows = []
    for key, name, _ in products():
        art = os.path.join(build, name + "_artefacts", "*")
        binaries = {
            "VST3": first(os.path.join(art, "VST3", name + ".vst3", "Contents", "MacOS", name)),
            "AU": first(os.path.join(art, "AU", name + ".component", "Contents", "MacOS", name)),
            "Standalone": first(os.path.join(art, "Standalone", name + ".app", "Contents", "MacOS", name)),
        }
        plugin_classes[name] = set()
        standalone_classes[name] = set()
        for fmt, binary in binaries.items():
            if binary is None:
                rows.append({"product": name, "format": fmt, "binary": None, "classes": None})
                continue
            r = subprocess.run(["nm", "-U", "-j", binary], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            names = sorted({line.strip()[len("_OBJC_CLASS_$_"):] for line in r.stdout.splitlines()
                            if line.strip().startswith("_OBJC_CLASS_$_")})
            (standalone_classes if fmt == "Standalone" else plugin_classes)[name].update(names)
            rows.append({"product": name, "format": fmt, "binary": binary, "classes": names})

    def across(by_product):
        """Each class name defined by more than one product, with those products."""
        owners = {}
        for product, classes in by_product.items():
            for c in classes:
                owners.setdefault(c, []).append(product)
        return {c: sorted(ps) for c, ps in sorted(owners.items()) if len(ps) > 1}

    shared = across(plugin_classes)
    standalones = across(standalone_classes)
    report = {"bundles": rows, "shared_by_plugins": shared, "shared_by_standalones": standalones}
    md = ["### Objective-C classes (macOS)", "",
          "Classes compiled into each binary (`nm`; JUCE makes its own at run time under random names). A host loads "
          "every product's VST3 and AU into one process, where a class name is process-wide: a name two products' "
          "plug-in bundles share fails. Each Standalone is a process of its own: its classes are listed, never a "
          "failure.", "",
          "| Product | Bundle | Classes | Names |", "| --- | --- | ---: | --- |"]
    for r in rows:
        if r["classes"] is None:
            md.append("| %s | %s | missing | |" % (r["product"], r["format"]))
        else:
            shown = ", ".join(r["classes"][:12]) + (", ..." if len(r["classes"]) > 12 else "")
            md.append("| %s | %s | %d | %s |" % (r["product"], r["format"], len(r["classes"]), shown))
    md.append("")
    if shared:
        md.append("**Shared by the plug-in bundles of more than one product (a host would load both): "
                  + "; ".join("%s (%s)" % (c, ", ".join(ps)) for c, ps in shared.items()) + "**")
    else:
        md.append("No class is defined by the plug-in bundles of more than one product.")
    if standalones:
        md.append("The Standalones share " + ", ".join(standalones)
                  + ": two apps, two processes, so they never meet (information, not a failure).")
    write(args, report, md)
    return 1 if shared else 0


def write(args, report, md):
    if report is not None and getattr(args, "json", None):
        with open(args.json, "w", encoding="utf-8", newline="\n") as f:
            json.dump(report, f, indent=2, ensure_ascii=False)
            f.write("\n")
    text = "\n".join(md) + "\n"
    if getattr(args, "md", None):
        with open(args.md, "a", encoding="utf-8", newline="\n") as f:
            f.write(text + "\n")
    sys.stdout.write(text)


def main():
    # UTF-8 and LF whatever the platform (Windows' console would take its code page and CR LF); the files are opened so
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", newline="\n")
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = p.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("sizes")
    s.add_argument("--build", required=True)
    s.add_argument("--platform", required=True, choices=["macos-arm64", "windows-x64", "linux-x64"])
    s.add_argument("--json")
    s.add_argument("--md")
    b = sub.add_parser("bench")
    b.add_argument("--dir", required=True)
    b.add_argument("--md")
    pr = sub.add_parser("pair")
    pr.add_argument("--a", required=True)
    pr.add_argument("--b", required=True)
    pr.add_argument("--a-name", default="A")
    pr.add_argument("--b-name", default="B")
    pr.add_argument("--json")
    pr.add_argument("--md")
    sd = sub.add_parser("sizes-diff")
    sd.add_argument("--a", required=True)
    sd.add_argument("--b", required=True)
    sd.add_argument("--a-name", default="A")
    sd.add_argument("--b-name", default="B")
    sd.add_argument("--shaderc", default="")
    sd.add_argument("--json")
    sd.add_argument("--md")
    st = sub.add_parser("stack")
    st.add_argument("files", nargs="+")
    st.add_argument("--lldb", action="store_true")
    st.add_argument("--frames", type=int, default=25)
    st.add_argument("--md")
    rp = sub.add_parser("reports")
    rp.add_argument("--mark", required=True)
    rp.add_argument("--dest", required=True)
    rp.add_argument("--stem", required=True)
    rp.add_argument("--title", default="")
    rp.add_argument("--dir", default="~/Library/Logs/DiagnosticReports")
    rp.add_argument("--wait", type=int, default=20)
    rp.add_argument("--frames", type=int, default=25)
    rp.add_argument("--md")
    rz = sub.add_parser("resize")
    rz.add_argument("--dir", required=True)
    rz.add_argument("--json")
    rz.add_argument("--md")
    sub.add_parser("selftest")
    g = sub.add_parser("graft")
    g.add_argument("--tree", required=True)
    g.add_argument("--tools", required=True)
    sub.add_parser("products")
    o = sub.add_parser("objc")
    o.add_argument("--build", required=True)
    o.add_argument("--json")
    o.add_argument("--md")
    args = p.parse_args()
    return {"sizes": sizes, "bench": bench, "objc": objc, "products": list_products, "pair": pair,
            "sizes-diff": sizes_diff, "graft": graft, "stack": stack,
            "reports": reports, "resize": resize, "selftest": selftest}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
