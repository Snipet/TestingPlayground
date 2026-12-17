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

  measure.py products
      One line a product, tab-separated: its key, name, kind, AU type (aufx for an effect, aumu for an instrument),
      plugin code, manufacturer code and environment prefix, from products/<key>.cmake.

  measure.py objc --build <dir> [--json <file>] [--md <file>]
      macOS: the Objective-C classes each bundle's binary defines (`nm -U -j`, _OBJC_CLASS_$_<name>), and those two
      products share. A host loads both into one process, where a class name is process-wide (CLAUDE.md, "What users
      have must not change"): exit 1 when a name is defined by more than one product.

products/*.cmake are the working folder's when it has them, else this repository's. Nothing here reads anything but
the build folder and those, or writes anything but the files named.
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


def bench(args):
    runs = {}
    for path in sorted(glob.glob(os.path.join(args.dir, "bench-*.json"))):
        m = re.match(r"bench-(\w+)-n(\d+)-r(\d+)\.json$", os.path.basename(path))
        if not m:
            continue
        try:
            data = json.load(open(path, encoding="utf-8"))
        except (OSError, ValueError) as e:
            data = {"ok": False, "error": "unreadable: %s" % e}
        runs.setdefault((m.group(1), int(m.group(2))), []).append(data)

    def spread(values, scale=1.0, fmt="{:.0f}"):
        values = [v / scale for v in values if isinstance(v, (int, float)) and v >= 0]
        if not values:
            return "n/a"
        med = statistics.median(values)
        if len(values) == 1:
            return fmt.format(med)
        return (fmt + " ({}–{})").format(med, fmt.format(min(values)), fmt.format(max(values)))

    md = ["### Editor bench", "",
          "Median over the runs, the range in brackets. Time from createEditorIfNeeded() to the first frame shown; "
          "memory in MB (resident; macOS's physical footprint, Windows' private bytes, beside it).", "",
          "| Product | Host | Editors | Runs | ok | First editor (ms) | Median editor (ms) | Slowest (ms) | "
          "After the first (MB) | After the last (MB) |",
          "| --- | --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: |"]
    MB = 1024.0 * 1024.0
    for (key, n), datas in sorted(runs.items()):
        good = [d for d in datas if d.get("ok")]
        host = next((d.get("host", "") + (" (" + d["renderer"] + ")" if d.get("renderer") else "") for d in datas
                     if d.get("host")), "")
        firsts = [d.get("first_frame_ms", {}) for d in good]

        def mem(which):
            rss = [d.get("memory", {}).get(which, {}).get("rss_bytes") for d in good]
            other = [d.get("memory", {}).get(which, {}).get("footprint_bytes",
                     d.get("memory", {}).get(which, {}).get("private_bytes")) for d in good]
            text = spread(rss, MB)
            if any(isinstance(v, (int, float)) and v >= 0 for v in other):
                text += " / " + spread(other, MB)
            return text

        md.append("| %s | %s | %d | %d | %d of %d | %s | %s | %s | %s | %s |" % (
            key, host, n, len(datas), len(good), len(datas),
            spread([f.get("first") for f in firsts]), spread([f.get("median") for f in firsts]),
            spread([f.get("max") for f in firsts]), mem("after_first"), mem("after_last")))
    bad = [(k, n) for (k, n), ds in runs.items() if not all(d.get("ok") for d in ds)]
    if bad:
        md += ["", "Runs that did not show every editor: " + ", ".join("%s at %d" % b for b in sorted(bad))
               + " (their JSON says why)."]
    write(args, None, md)
    return 0


def objc(args):
    build = os.path.abspath(args.build)
    by_product = {}
    rows = []
    for key, name, _ in products():
        art = os.path.join(build, name + "_artefacts", "*")
        binaries = {
            "VST3": first(os.path.join(art, "VST3", name + ".vst3", "Contents", "MacOS", name)),
            "AU": first(os.path.join(art, "AU", name + ".component", "Contents", "MacOS", name)),
            "Standalone": first(os.path.join(art, "Standalone", name + ".app", "Contents", "MacOS", name)),
        }
        classes_all = set()
        for fmt, binary in binaries.items():
            if binary is None:
                rows.append({"product": name, "format": fmt, "binary": None, "classes": None})
                continue
            r = subprocess.run(["nm", "-U", "-j", binary], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            names = sorted({line.strip()[len("_OBJC_CLASS_$_"):] for line in r.stdout.splitlines()
                            if line.strip().startswith("_OBJC_CLASS_$_")})
            classes_all.update(names)
            rows.append({"product": name, "format": fmt, "binary": binary, "classes": names})
        by_product[name] = classes_all
    names = sorted(by_product)
    shared = sorted(set.intersection(*by_product.values())) if len(by_product) > 1 else []
    report = {"bundles": rows, "shared": shared}
    md = ["### Objective-C classes (macOS)", "", "| Product | Bundle | Classes | Names |", "| --- | --- | ---: | --- |"]
    for r in rows:
        if r["classes"] is None:
            md.append("| %s | %s | missing | |" % (r["product"], r["format"]))
        else:
            shown = ", ".join(r["classes"][:12]) + (", ..." if len(r["classes"]) > 12 else "")
            md.append("| %s | %s | %d | %s |" % (r["product"], r["format"], len(r["classes"]), shown))
    md += ["", ("**Shared by %s: %s**" % (" and ".join(names), ", ".join(shared))) if shared
           else "No class is defined by more than one product."]
    write(args, report, md)
    return 1 if shared else 0


def write(args, report, md):
    if report is not None and getattr(args, "json", None):
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump(report, f, indent=2)
            f.write("\n")
    text = "\n".join(md) + "\n"
    if getattr(args, "md", None):
        with open(args.md, "a", encoding="utf-8") as f:
            f.write(text + "\n")
    sys.stdout.write(text)


def main():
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
    sub.add_parser("products")
    o = sub.add_parser("objc")
    o.add_argument("--build", required=True)
    o.add_argument("--json")
    o.add_argument("--md")
    args = p.parse_args()
    return {"sizes": sizes, "bench": bench, "objc": objc, "products": list_products}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
