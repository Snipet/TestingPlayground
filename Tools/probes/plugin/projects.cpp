// PROBE name=plugin.projects timeout=180
//
// plugin.projects: the projects (plugin/ProjectStore.h) through the processor's EditorPort, in a folder of the probe's
// own (and never the user's: under CTest the default folder is the probe's sandbox):
//   NAMES    a name tidied: spaces collapsed and trimmed, a slash, a colon, a quote and a leading dot gone, cut to 40;
//            nothing left is ""; a file's name that Windows keeps for a device (aux.fm, COM1.gui, any case) or that ends
//            with '.' refused; a program that has such files (made before they were) tidied under the names beside them
//            (cut to fit, a number after one taken), what names them in quotes too; a netlist's module named by such a
//            file keeps its name (a .title), so the program compiles, its self-test's key the same
//   FOLDER   under CTest the default folder is the sandbox's presets/
//   SAVE     a processor's two files (the second tab shown) and its dials, saved: a new project, version 1, listed
//            with a date; the file is JSON that names this plugin and its kind; project() is it, not edited; its
//            "created" is its first save's, as is the listing's createdMs, and the listing's bytes the file's size. A
//            file from before "created" (versions saved a day apart, the field taken out): listed with its oldest
//            version's save, nothing written; its oldest version removed, the file keeps that time as "created", and
//            a version saved later keeps it too
//   VERSIONS saved again unchanged, no version added; after an edit (noticed) version 2, its note naming the file's
//            lines; after a dial moved (noticed) version 3, its note "1 dial"; the versions the newest first; another
//            processor opens version 1 (its files, its tab, its dials, not edited) and the newest (its dial); saving
//            from version 1 makes it the newest again (version 4)
//   PRESETS  the dials saved as a preset of the project open (from its version), project().preset it; a dial moved
//            (noticed) and the preset applied: the dial back at once, not edited; a processor with no project open
//            applies it: the project's newest version opens and the preset's dials land after the compile; a preset
//            with no project open is refused; a name taken is replaced (case aside)
//   POLL     a project's presets as the explorer asks for them (ProjectStore's presetsOf): as load() has them; asked
//            again, its file is not read (ProjectStore's parses()), the name in another case the same; after a preset
//            is saved, not read at all (the save kept what it wrote in the cache); a preset more written by another
//            (the file rewritten) seen at the next ask, read once; a change list() read is not read again (one cache);
//            a project that is not there: nothing, and why; the listing has a file whose extension is in capitals, not
//            a folder named as a project; that file's presets, asked by its name spelt as on no file, come from the
//            listing's entry, poll after poll; every write of the store (a version saved, unchanged too, a preset
//            saved or removed, a version removed, the info set, a project added) leaves the cache as the file is, and
//            so does a load(); a damaged file is read once, not at every listing
//   CACHED   the explorer's own poll (listCached, presetsCached, the Reader): a file another wrote is not read by
//            the listing but listed as it was and handed to the Reader, which reads it once on its thread (its
//            revision moves) and the next listing has it; a project never read is listed once the Reader has read it;
//            the entries' bytes and createdMs come with the listing, no file read (parses() still), bytes the file's
//            size as it is after the Reader's read
//   BYNAME   a version whose dials are listed in another order, with a name the program lacks: each lands on its own
//            parameter, the unknown is ignored
//   SAME     a version saved as "glass bloom": the same project, named so now (one file)
//   LABEL    an int whose values have names (a panel.gui's buttons) keeps its value's name with its number: a version
//            saved on PITCH (KEYS CAR PITCH) has "label": "PITCH" in its JSON (a float none), and so does a preset;
//            after TRUCK is inserted before PITCH (the run keeps PITCH: 3) and the dial moved to KEYS, the preset
//            applies PITCH (3, never TRUCK), not edited; version 1 opens on PITCH (2) and a version saved since on its
//            own (3); a project from before labels (the field taken out) lands on the number, as it did, and its
//            latest version saved again unchanged adds no version but gains its label
//   SESSION  the session keeps the project, its version and the preset; a session from before projects names a preset,
//            now the project of that name
//   MIGRATE  a preset file from before projects becomes a project of one version (its files, tab and dials, a note of
//            its date), and the old file moves into "Presets before projects"
//   CAP      a project keeps its newest 100 versions, the numbers going on
//   REFUSE   a project of the other kind is refused (the why names it), a damaged file and a missing name too, and the
//            draft is untouched; a file (and the view's) nested 200,000 deep refused as a damaged one, its parse never
//            begun (text/Json.h: 64 deep parses, 65 does not, brackets in a string of either quote no depth); past
//            the bounds on objects' members, the different names of members and the values in all the same, at them not;
//            one past a width and then nested too deep is said to be too deep
//   DAMAGED  a file here with bytes that are no UTF-8 (an overlong NUL, 200 KB after it) opens, its other accents as they
//            were, and takes a save; the view's keeps its stars; a version numbered 2147483647: the next save is there on
//            the next load, the newest; a dial of 1e39 (past a float) reads as 0, before a write and after it; sixty
//            thousand presets are read in little time
//   CATEGORY the listing's entries carry the info's category, tags and description (PROJECTS groups by the first and
//            searches all three); setProjectCategory sets it alone (tidied: spaces collapsed, cut to 24), the rest of the
//            info as it was, and "" clears it; a project that is not there is refused
//   VIEW     PROJECTS' view (projectsView: the stars, the groups folded, the search, the tag, the order) none at first;
//            kept, it reads back the same from another processor, from the folder's hidden file (no project listed
//            for it), tidied (a name starred twice in two cases once, a factory project's name kept as spelt, the search
//            cut to 60); a project deleted loses its star; the file rewritten from outside (as another process would)
//            read again when its size moved, when its time did, and when that moved within a second; each order (name, saved, created, size) with and
//            without reversed round-trips, the file's "sort" its word and "reverse" there only when set; a file of an
//            older build ("saved", "name", no "reverse") reads as it did; a word an older build would read as by name
//            ("size") read by that build's rule (anything but "saved") is by name, and an unknown word here is by name
//   DELETE   a preset deleted (no longer applied); a version deleted, never the only one; a project deleted: gone from
//            the list, project() none; the newest version deleted, its number is not given again (the file's "lastNumber",
//            there only while it is above the newest kept version's, never in an export or a copy)
//   PANEL    a panel dial (Controls.h's isPanelDial: the 34th of 34, past the host's 32) is kept by name as a host
//            dial is: a version saved with it at 7 has it in its JSON's dials; moved through its port (the editor's
//            way) the project notices it; a preset saved at 2; the version opened again plays 7, the preset applied 2
//   DETAIL   a project's versions, presets and info as PROJECTS and EXPORT read them (projectPolled, the store's
//            detailCached): one this process wrote, from the cache with no file read; one another rewrote, as it was
//            and handed to the Reader, then the new info once it has read it; none for no such project; a factory one's
//   VERSION  one version's content as the Compare card asks for it (versionPolled, the store's versionCached and its
//            Reader's second job): not read on the asking thread (its parses none), `read` false until the Reader has
//            read the file, then its files, dials (said as the panel says them) and note, its number; 0 the newest; a
//            number not kept `missing`, a project that is not there too; the table keeps the newest asked
//            (kKeptVersions; one more asks the Reader again for the first); eight Compare cards of two sides each, asking
//            again whenever the Reader's revision moves, all have both, and then no file is read; a file another rewrote is
//            read again; a factory project's at once; the editor's own content (editorContent) its draft, its dials, with
//            no read
//   PREVIEW  a version's panel as the Projects card asks for it (previewPolled): "reading" until the Reader has read
//            the file another rewrote, then answered (drawn, or none, saying why); nothing parsed on the asking thread;
//            a version with a shader's file named by a path outside: that file as it was, and no new one or folder made;
//            one whose preparing throws (fminus/Failure.h's seam) fails in words, and the next is answered; one held in
//            flight (the probes' gate) counts as waiting and not prepared, and lands once let go; a read of
//            the Reader's that throws leaves that file unlisted until it changes, and a save that throws fails in words,
//            the file as it was, the next save taken
//   ASYNC    the editor's save off the message thread (startSave) on a project of about 5 MB: its own cost on the
//            message thread under a tenth of saveVersion's (each the thread's CPU time); held before the store's work
//            (setSaveGate), saving() says it is in flight and nothing is written yet; one more asked for meanwhile
//            waits and saves after it, what the editor had then (two versions in turn), the project open the newest;
//            a new project saved each way from the same state has the same version; another project opened while one
//            is in flight stays open, the version saved all the same; a version added to the large project while a
//            small one is open lands (the poll after the saver is done, alone) with no file read on the message thread
//            and under a twentieth of saveVersion's CPU, the large one then open and the chats' owner its id; the version
//            open opened again mid-save stays open as opened, not edited; a version opened, or an example started
//            afresh, saved or run again before its compile has landed: its own dials, or the defaults; a processor that
//            goes with a save in flight and one more asked for saves both, in turn
//   STATE    a save after a state whose program does not compile here, over another program that plays on: nothing new to
//            save, and with an edit a version with the state's own dials (never those of the program that plays), as a
//            preset's and the editor's content (editorContent); an A/B begun and ended then leaves the dials of the one
//            that plays where they are; saves while another thread loads a state, over and over: each finds nothing new
//            to save, once the state's project is the one open, whatever the load has reached; a project's version whose
//            program does not compile here, opened over one that plays on, over such a state, or kept by an A/B: nothing
//            new to save and nothing edited, with an edit or a preset applied its own dials with it, and those in place
//            once its program is put right and run; a preset saved, or applied, as a state of another project loads: that
//            project has no preset applied and is not edited; a project opened, or an example started, while a load reads
//            its own project (a large one), ahead of that state's compile or after it: it plays, at its own dials, with
//            nothing new to save, and run with an edit at once plays so at those dials; saves and sessions beside a load
//            of a state with a sample and a MIDI mapping: each of one state, its files with its sample and its mapping;
//            Claude Desktop's open beside a load: the project stays open, plays, and the answer says so; an A/B's Keep
//            beside one: refused, the state's project the one open
//   NAMES    a file in the projects' folder whose name is no UTF-8 (Linux; another system's): a project beside it saved,
//            saved again and listed; a project named as Windows names a device ("Aux") saved, saved again, copied and made
//            of an old preset as "Aux_"; (not on Windows, which can hold neither) that preset, and a project there under that very
//            name, a file and a sample of its version's named so too: listed, opened with both under the names beside
//            them (the sample by another, since one has that), its program naming them so, and saved as itself
//   FULL     a save on a full disk (DiskFaults.h: the write cut short), and a preset's: refused in words, the project's
//            file as it was and loading, nothing left beside it; the view's the same, its stars kept
//   WHOLE    a project saved many times while another thread asks for its presets and the listing: never missing
//   LARGE    a project's size cap (setMaxBytesForTests): a save past it refused in words, the file as it was; a file
//            already past it (an older build's) opens, takes no more, and takes a write that makes it smaller; one past
//            twice the cap is no project
//   LOCK     another process's hold of the folder's lock (a FileLock of the probe's): a save waits for it and joins what
//            that one wrote, both versions kept (a try this thread held the lock too long in, on a busy machine, is made
//            again); past the wait a preset and a delete are refused in words, nothing changed; where the lock cannot be
//            had (a folder of its name) a save goes on; the very first save, with no folder yet, takes it too; the view's
//            own lock: another process stars a project as this one stars another, and both stars are there; past the wait
//            refused in words
//   LEFT     what a process that ended in the middle of a write leaves beside a project: gone at the next write of
//            another project's or a delete, while files of other names stay (one an older build left, the view's, which
//            goes with the view's next write, a user's); kept where the folder's lock cannot be had, when another process may be writing it
//   TWINS    two files whose names differ only in case (a disk that tells case apart): a save, a load and a delete of
//            one leave the other's bytes
//   CUT      a project added again whose name has a space where it is cut for its number: the name returned is the
//            listing's
//   UNREAD   the view's file there and not to be read (DiskFaults.h): the view as last read, a change refused in words,
//            its stars there afterwards; a project's, changed by another process and held as this one looks: listed as it
//            was, its presets as they were, a load refused in words, and as it is now once it can be read, with no other
//            change; one never read before listed then; the Reader, asked for a held one, keeps nothing of it (a version
//            asked is not said missing), and its revision moves all the same, so that a card which waits asks again
//   CIRCUITS a program with a netlist whose configuration is the self-test's (AutoClipper.h), saved before its test (no
//            "circuits" in the version), refined (the tests off, Compiler::selfTestNow) and saved again unchanged: no
//            version added, and version 1 now keeps the answer (its "circuits": key and text), as an export's JSON
//            does; opened by a fresh processor with the store emptied, the answer is restored before it compiles (no
//            self-test wanted, no note); a project from before circuits (the field taken out) opens as before, its
//            files, playing the provisional configuration
#include "DiskFaults.h"
#include "FactorySet.h"
#include "Probe.h"

#include "AutoClipper.h"

#include "dsp/Compiler.h"
#include "fminus/Circuits.h"
#include "fminus/Failure.h"
#include "plugin/AssetFiles.h"
#include "plugin/EditorPort.h"
#include "plugin/FileReplace.h"
#include "text/Json.h"
#include "plugin/ProjectExport.h"
#include "plugin/ProjectStore.h"
#include "plugin/Processor.h"

#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <juce_core/juce_core.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;

    // A program of two files: its two dials, level and tone, and a function from gain.fm.
    pg::Sources twoFiles()
    {
        const std::string params = "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                   "    param float tone [[fminus::range(100, 10000)]] [[fminus::default(1000)]];\n";
        const std::string program = kInstrument
            ? "#include \"gain.fm\"\nmodule Voice\n{\n" + params
                  + "    bool held;\n    void start(float n, float v) { held = true; }\n    void stop() { held = false; }\n"
                    "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                    "        for (int i = 0; i < n; ++i) { left[i] += half(level[i]); right[i] += half(level[i]); }\n"
                    "        return held;\n    }\n};\n"
            : "#include \"gain.fm\"\nmodule Effect\n{\n" + params
                  + "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                    "        for (int i = 0; i < n; ++i) { left[i] = half(left[i]) * level[i]; right[i] = half(right[i]) * level[i]; }\n"
                    "    }\n};\n";
        return { { pg::kProgramName, program }, { "gain.fm", "float half(float x) { return 0.5f * x; }\n" } };
    }

    // A dial's value in the program's units.
    float dial(pg::Processor& p, int slot)
    {
        return pg::plainOf(p.control(slot), p.getParameters()[slot]->getValue());
    }

    void setDial(pg::Processor& p, int slot, float plain)
    {
        p.getParameters()[slot]->setValueNotifyingHost(pg::normOf(p.control(slot), plain));
    }

    std::optional<pg::ProjectEntry> listed(pg::EditorPort& port, const std::string& name)
    {
        for (const pg::ProjectEntry& e : port.projects())
            if (e.name == name)
                return e;
        return std::nullopt;
    }

    // The project's file as JSON, changed by `change`, written as `as`.
    template <typename Change>
    void rewrite(const juce::File& dir, const std::string& from, const std::string& as, Change&& change)
    {
        juce::var root = juce::JSON::parse(dir.getChildFile(juce::String(from) + ".fmproject").loadFileAsString());
        change(root);
        dir.getChildFile(juce::String(as) + ".fmproject").replaceWithText(juce::JSON::toString(root));
    }

    // LABEL's program: drive, an int whose values `names` (quoted texts) name through a panel.gui's buttons, and level.
    pg::Sources labelled(const std::string& names, int count)
    {
        const std::string params = "    param int drive [[fminus::range(0, " + std::to_string(count - 1) + ")]];\n"
                                   "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n";
        const std::string program = kInstrument
            ? "module Voice\n{\n" + params + "    bool held;\n    void start(float n, float v) { held = true; }\n"
                  "    void stop() { held = false; }\n    bool process(float* restrict left, float* restrict right, int n) { return held; }\n};\n"
            : "module Effect\n{\n" + params + "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                  "        for (int i = 0; i < n; ++i) { left[i] = left[i] * level[i]; right[i] = right[i] * level[i]; }\n    }\n};\n";
        return { { pg::kProgramName, program }, { "panel.gui", "row {\n    buttons drive " + names + "\n    knob level\n}\n" } };
    }

    // PANEL's program: `count` float dials q1 to q<count>, each 0 to 10 at 1, doing nothing.
    pg::Sources manyDials(int count)
    {
        std::string params;
        for (int k = 1; k <= count; ++k)
            params += "    param float q" + std::to_string(k) + " [[fminus::range(0, 10)]] [[fminus::default(1)]];\n";
        const std::string program = kInstrument
            ? "module Voice\n{\n" + params + "    void start(float n, float v) {}\n"
                  "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n"
            : "module Effect\n{\n" + params + "    void process(float* restrict left, float* restrict right, int n) {}\n};\n";
        return { { pg::kProgramName, program } };
    }

    juce::var dialVar(const char* name, double value)
    {
        auto* d = new juce::DynamicObject();
        d->setProperty("name", name);
        d->setProperty("value", value);
        return juce::var(d);
    }
}

PROBE(plugin, projects)
{
    probe::useFactorySet();                          // the made-up factory set (a plugin has none until fetched)
    const funkgui::HeadlessGuiScope gui;
    namespace ps = pg::projectstore;

    // FOLDER: the sandbox under CTest (the probe is never run outside it).
    const std::string sandbox = std::string(pg::product::kEnvPrefix) + "PREFS_DIR";
    const char* prefs = std::getenv(sandbox.c_str());
    P.eq("folder.sandbox", prefs != nullptr && *prefs != '\0'
                               && ps::directory() == juce::File(juce::String::fromUTF8(prefs)).getChildFile("presets")
                               ? 1 : 0, 1);
    // A folder of the probe's own for the rest.
    const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile(juce::String(pg::product::kEnvPrefix) + "projects-probe-" + juce::String(juce::Time::currentTimeMillis()));
    dir.deleteRecursively();
    ps::setDirectoryForTests(dir);

    // NAMES
    P.eq("names.tidy", ps::tidyName("  Glass   Bloom / 2: \"x\"  ") == "Glass Bloom 2 x" ? 1 : 0, 1);
    P.eq("names.leading_dot", ps::tidyName("..hidden") == "hidden" ? 1 : 0, 1);
    P.eq("names.cut", ps::tidyName(std::string(60, 'a')).size() == ps::kMaxName ? 1 : 0, 1);
    P.eq("names.nothing_left", ps::tidyName(" /:: ").empty() ? 1 : 0, 1);
    {
        int taken = 0, wrong = 0;
        for (const char* n : { "con.sh", "NUL.fm", "aux", "Prn.x.fm", "com1.gui", "LPT9.cir", "aux.wav", "program." })
            taken += pg::validFileName(n) || pg::assets::validName(n) ? 1 : 0;
        for (const char* n : { "console.fm", "com0.fm", "com10.fm", "aux_.fm", "auxiliary.fm", "x.aux.fm", "co.fm" })
            wrong += pg::validFileName(n) ? 0 : 1;
        P.eq("names.devices_refused", taken, 0);
        P.eq("names.others_taken", wrong, 0);
        const pg::Sources tidied = pg::tidyFiles({ { "program.fm", "#include \"aux.fm\"\n#include \"end.\"\n// aux.fm\n" }, { "aux.fm", "#include \"aux_.cir\"\n" },
                                                   { "Con.gui", "shader \"nul.sc\"\n" }, { "nul.sc", "\n" }, { "aux_.cir", "\n" }, { "aux.cir", "\n" }, { "end.", "\n" } });
        const pg::Sources want{ { "program.fm", "#include \"aux_.fm\"\n#include \"end\"\n// aux.fm\n" }, { "aux_.fm", "#include \"aux_.cir\"\n" },
                                { "Con_.gui", "shader \"nul_.sc\"\n" }, { "nul_.sc", "\n" }, { "aux_.cir", "\n" }, { "aux_-2.cir", "\n" }, { "end", "\n" } };
        P.eq("names.devices_tidied", tidied == want ? 1 : 0, 1);
        // A name as long as one may be, cut before its extension; one whose new name, and the next, a file has.
        const pg::Sources fitted = pg::tidyFiles({ { "program.fm", "#include \"aux.abcdefghijklmnopq.fm\"\n#include \"nul.fm\"\n" }, { "aux.abcdefghijklmnopq.fm", "" },
                                                   { "nul.fm", "" }, { "nul_.fm", "" }, { "nul_-2.fm", "" }, { "abcdefghijklmnopqrstuvw.", "" }, { "abcdefghijklmnopqrstuvw", "" } });
        P.eq("names.devices_fit", fitted == pg::Sources{ { "program.fm", "#include \"aux_.abcdefghijklmnop.fm\"\n#include \"nul_-3.fm\"\n" }, { "aux_.abcdefghijklmnop.fm", "" },
                                                         { "nul_-3.fm", "" }, { "nul_.fm", "" }, { "nul_-2.fm", "" }, { "abcdefghijklmnopqrstuv-2", "" }, { "abcdefghijklmnopqrstuvw", "" } }
                                          && std::all_of(fitted.begin(), fitted.end(), [](const pg::SourceFile& f) { return pg::validFileName(f.name); }) ? 1 : 0, 1);
        // A netlist whose module is named by its file: its module keeps that name, so the program compiles as it did and
        // its self-test's answer is still its own; one with a .title is as it was.
        std::string clipper = probe::kAutoClipper;
        const std::string title = ".title Clipper\n";
        const std::size_t line = clipper.find(title);
        const pg::Sources circuit{ { "program.fm", probe::clipperProgram("aux.cir", "Aux", false) }, { "aux.cir", std::string(clipper).erase(line, title.size()) },
                                   { "com1.cir", probe::kPotClipper } };
        const pg::Sources held = pg::tidyFiles(circuit);
        const pg::Patch::Result was = pg::Patch::compile(circuit, 48000.0f), now = pg::Patch::compile(held, 48000.0f);
        std::printf("a netlist named aux.cir: %s%s\n", was.errors.c_str(), now.errors.c_str());
        P.eq("names.device_netlist", was.patch != nullptr && now.patch != nullptr && pg::circuits::keysOf(held) == pg::circuits::keysOf(circuit)
                                         && held[1] == pg::SourceFile{ "aux_.cir", clipper.replace(line, title.size(), ".title Aux\n") }
                                         && held[2] == pg::SourceFile{ "com1_.cir", probe::kPotClipper } && pg::tidyFiles(held) == held ? 1 : 0, 1);
    }

    // SAVE
    const pg::Sources files = twoFiles();
    pg::Processor a;
    pg::EditorPort& pa = a.editorPort();
    pa.setDraft({ files, 1 });
    pa.run(files);
    a.settle();
    P.eq("save.program_runs", pa.status().ok && pa.running() == files ? 1 : 0, 1);
    setDial(a, 0, 0.8f);
    setDial(a, 1, 2500.0f);
    std::string why;
    pg::SavedVersion saved;
    P.eq("save.saved", pa.saveVersion("Glass Bloom", saved, why) && saved.created && saved.number == 1 ? 1 : 0, 1);
    if (!why.empty())
        std::printf("save: %s\n", why.c_str());
    const std::optional<pg::ProjectEntry> entry = listed(pa, "Glass Bloom");
    P.eq("save.listed", entry.has_value() && entry->latest == 1 && entry->versions == 1 && pa.projects().size() == 1 ? 1 : 0, 1);
    const std::string when = entry ? entry->when : std::string();
    std::printf("listed: Glass Bloom, %s\n", when.c_str());
    P.eq("save.dated", when.size() == 16 && when[4] == '-' && when[13] == ':' ? 1 : 0, 1);
    const juce::File file = dir.getChildFile("Glass Bloom.fmproject");
    const juce::var json = juce::JSON::parse(file.loadFileAsString());
    P.eq("save.json", json["format"].toString() == "funk-playground-project" && json["plugin"].toString() == pg::product::kName
                          && json["kind"].toString() == pg::product::kKind && json["versions"].size() == 1 ? 1 : 0, 1);
    {
        const int64_t first = static_cast<int64_t>(static_cast<juce::int64>(json["versions"][0]["saved"]));
        P.eq("save.created", static_cast<int64_t>(static_cast<juce::int64>(json["created"])) == first && first > 0 ? 1 : 0, 1);
        P.eq("save.listed_created", entry && entry->createdMs == first ? 1 : 0, 1);
        P.eq("save.listed_bytes", entry && entry->bytes == static_cast<int64_t>(file.getSize()) && entry->bytes > 0 ? 1 : 0, 1);
    }
    pg::ProjectState st = pa.project();
    P.eq("save.open_now", st.name == "Glass Bloom" && st.version == 1 && st.latest == 1 && !st.edited && !st.dialsEdited ? 1 : 0, 1);

    // VERSIONS
    P.eq("versions.unchanged", pa.saveVersion("Glass Bloom", saved, why) && saved.unchanged && saved.number == 1
                                   && pa.versions("Glass Bloom").size() == 1 ? 1 : 0, 1);
    pg::Draft edited = pa.draft();
    edited.files[0].text += "// an edit\n";
    pa.setDraft(edited);
    P.eq("versions.edit_noticed", pa.project().edited ? 1 : 0, 1);
    P.eq("versions.second", pa.saveVersion("Glass Bloom", saved, why) && !saved.unchanged && saved.number == 2 ? 1 : 0, 1);
    P.eq("versions.saved_not_edited", !pa.project().edited ? 1 : 0, 1);
    setDial(a, 0, 0.3f);
    P.eq("versions.dial_noticed", pa.project().dialsEdited ? 1 : 0, 1);
    P.eq("versions.third", pa.saveVersion("Glass Bloom", saved, why) && saved.number == 3 ? 1 : 0, 1);
    {
        const std::vector<pg::VersionEntry> vs = pa.versions("Glass Bloom");
        for (const pg::VersionEntry& v : vs)
            std::printf("v%d  %s  %s\n", v.number, v.when.c_str(), v.note.c_str());
        P.eq("versions.newest_first", vs.size() == 3 && vs[0].number == 3 && vs[1].number == 2 && vs[2].number == 1 ? 1 : 0, 1);
        P.eq("versions.notes", vs.size() == 3 && vs[2].note == "first save" && vs[1].note == "program.fm +1 -0" && vs[0].note == "1 dial"
                                   ? 1 : 0, 1);
    }
    pg::Processor b;
    pg::EditorPort& pb = b.editorPort();
    const uint64_t before = pb.draftRevision();
    P.eq("versions.open_first", pb.openProject("Glass Bloom", 1, why) ? 1 : 0, 1);
    P.eq("versions.first_draft", pb.draft().files == files && pb.draft().active == 1 && pb.draftRevision() > before ? 1 : 0, 1);
    b.settle();
    P.eq("versions.first_runs", pb.status().ok && pb.running() == files ? 1 : 0, 1);
    std::printf("version 1's dials: level %.4f, tone %.2f\n", static_cast<double>(dial(b, 0)), static_cast<double>(dial(b, 1)));
    P.near("versions.first_level", static_cast<double>(dial(b, 0)), 0.8, 1e-4);
    P.near("versions.first_tone", static_cast<double>(dial(b, 1)), 2500.0, 0.05);
    st = pb.project();
    P.eq("versions.first_open", st.name == "Glass Bloom" && st.version == 1 && st.latest == 3 && !st.edited && !st.dialsEdited ? 1 : 0, 1);
    P.eq("versions.open_newest", pb.openProject("Glass Bloom", 0, why) ? 1 : 0, 1);
    b.settle();
    P.eq("versions.newest", pb.project().version == 3 && pb.draft().files == edited.files ? 1 : 0, 1);
    P.near("versions.newest_level", static_cast<double>(dial(b, 0)), 0.3, 1e-4);
    P.eq("versions.open_again", pb.openProject("Glass Bloom", 1, why) ? 1 : 0, 1);
    b.settle();
    P.eq("versions.older_saved_newest", pb.saveVersion("Glass Bloom", saved, why) && saved.number == 4 && pb.project().version == 4
                                            && pb.versions("Glass Bloom").front().note == "program.fm +0 -1, 1 dial" ? 1 : 0, 1);

    // PRESETS: a is at version 3 (level 0.3, tone 2500).
    P.eq("presets.saved", pa.savePreset("Bright", why) ? 1 : 0, 1);
    {
        const std::vector<pg::PresetEntry> ps = pa.presets("Glass Bloom");
        P.eq("presets.listed", ps.size() == 1 && ps[0].name == "Bright" && ps[0].from == 3 ? 1 : 0, 1);
    }
    P.eq("presets.applied_now", pa.project().preset == "Bright" && !pa.project().dialsEdited ? 1 : 0, 1);
    setDial(a, 0, 0.9f);
    P.eq("presets.dial_noticed", pa.project().dialsEdited ? 1 : 0, 1);
    P.eq("presets.apply", pa.applyPreset("Glass Bloom", "bright", why) ? 1 : 0, 1);
    P.near("presets.dial_back", static_cast<double>(dial(a, 0)), 0.3, 1e-4);
    P.eq("presets.not_edited", !pa.project().dialsEdited && pa.project().preset == "Bright" ? 1 : 0, 1);
    {
        pg::Processor c;
        pg::EditorPort& pc = c.editorPort();
        why.clear();
        P.eq("presets.needs_a_project", !pc.savePreset("Loose", why) && why.find("save the project first") != std::string::npos ? 1 : 0, 1);
        P.eq("presets.apply_opens", pc.applyPreset("Glass Bloom", "Bright", why) ? 1 : 0, 1);
        c.settle();
        st = pc.project();
        std::printf("applied in another: %s v%d, preset %s, level %.4f\n", st.name.c_str(), st.version, st.preset.c_str(),
                    static_cast<double>(dial(c, 0)));
        P.eq("presets.apply_opened", st.name == "Glass Bloom" && st.version == 4 && st.preset == "Bright" && pc.draft().files == files
                                         ? 1 : 0, 1);
        P.near("presets.apply_dial", static_cast<double>(dial(c, 0)), 0.3, 1e-4);
        P.eq("presets.apply_not_edited", !st.edited && !st.dialsEdited ? 1 : 0, 1);
    }
    setDial(a, 1, 4000.0f);
    P.eq("presets.replace", pa.savePreset("BRIGHT", why) && pa.presets("Glass Bloom").size() == 1
                                && pa.presets("Glass Bloom")[0].name == "BRIGHT" ? 1 : 0, 1);
    P.eq("presets.second", pa.savePreset("Dark", why) && pa.presets("Glass Bloom").size() == 2 ? 1 : 0, 1);

    // POLL: the presets as the explorer asks for them every few seconds (ProjectStore's presetsOf), the file read whole
    // only when it changed.
    {
        const auto same = [](const std::optional<std::vector<ps::PresetSummary>>& got, const std::optional<ps::Project>& p) {
            if (!got || !p || got->size() != p->presets.size())
                return false;
            for (std::size_t k = 0; k < got->size(); ++k)
                if ((*got)[k].name != p->presets[k].name || (*got)[k].savedMs != p->presets[k].savedMs
                    || (*got)[k].from != p->presets[k].from)
                    return false;
            return true;
        };
        const auto first = ps::presetsOf("Glass Bloom");
        P.eq("poll.as_load", same(first, ps::load("Glass Bloom")) ? 1 : 0, 1);
        const int p0 = ps::parses();
        for (int k = 0; k < 5; ++k)
            (void)pa.presets("Glass Bloom");
        P.eq("poll.unchanged_reads_nothing", ps::parses() - p0, 0);
        P.eq("poll.case_aside", ps::presetsOf("glass bloom") == first ? 1 : 0, 1);
        // A preset saved (by the store: the processor's preset applied stays): the next ask reads the file once, then
        // not again.
        P.eq("poll.saved", ps::savePreset("Glass Bloom", "Warm", { { "level", 0.3f } }, 3, &why) ? 1 : 0, 1);
        const int p1 = ps::parses();
        const auto warm = ps::presetsOf("Glass Bloom");
        const auto warmAgain = ps::presetsOf("Glass Bloom");
        P.eq("poll.save_kept", ps::parses() - p1, 0);
        P.eq("poll.change_listed", same(warm, ps::load("Glass Bloom")) && warm->size() == first->size() + 1
                                       && warmAgain == warm ? 1 : 0, 1);
        // Written by another (a preset more in its JSON, the file rewritten in place): seen at the next ask.
        const auto addPreset = [](const char* name) {
            return [name](juce::var& root) {
                juce::Array<juce::var>* presets = root["presets"].getArray();
                juce::var copy = presets->getFirst().clone();
                copy.getDynamicObject()->setProperty("name", name);
                presets->add(copy);
            };
        };
        rewrite(dir, "Glass Bloom", "Glass Bloom", addPreset("Zed"));
        const int p2 = ps::parses();
        const auto zed = ps::presetsOf("Glass Bloom");
        P.eq("poll.other_writer", ps::parses() - p2 == 1 && zed && zed->size() == warm->size() + 1 && zed->back().name == "Zed"
                                      ? 1 : 0, 1);
        // One cache with the listing: a change list() read is not read again here.
        rewrite(dir, "Glass Bloom", "Glass Bloom", addPreset("Zz"));
        const int p3 = ps::parses();
        (void)ps::list();
        const auto zz = ps::presetsOf("Glass Bloom");
        P.eq("poll.shared_with_list", ps::parses() - p3 == 1 && zz && zz->back().name == "Zz" ? 1 : 0, 1);
        why.clear();
        P.eq("poll.none", !ps::presetsOf("No Such Project", &why) && why.find("no project") != std::string::npos ? 1 : 0, 1);
        // The listing (readdir, one look a file): a project's file whose extension is in capitals is listed, a folder
        // named as a project is not.
        {
            const juce::File shouty = dir.getChildFile("Shouty.FMPROJECT"), folder = dir.getChildFile("Folder.fmproject");
            dir.getChildFile("Glass Bloom.fmproject").copyFileTo(shouty);
            folder.createDirectory();
            bool listed = false, folderListed = false;
            for (const ps::Entry& e : ps::list())
            {
                listed = listed || e.name == "Shouty";
                folderListed = folderListed || e.name == "Folder";
            }
            P.eq("poll.list_extension_case", listed ? 1 : 0, 1);
            P.eq("poll.list_no_folder", folderListed ? 0 : 1, 1);
            // Its presets asked as the explorer asks, poll after poll: the name spelt as no file is (Shouty.fmproject
            // asked, Shouty.FMPROJECT listed; shouty), the same file, so the listing's entry serves them and the file
            // is not read again.
            const int p4 = ps::parses();
            const auto s1 = ps::presetsOf("Shouty");
            (void)ps::list();
            const auto s2 = ps::presetsOf("Shouty");
            const auto s3 = ps::presetsOf("shouty");
            P.eq("poll.spelling_served", ps::parses() - p4 == 0 && s1 && s1 == zz && s2 == s1 && s3 == s1 ? 1 : 0, 1);
            shouty.deleteFile();
            folder.deleteRecursively();
        }
        // Every write of the store leaves the cache as the file now is, and so does a load(): the listing and the
        // presets after it read no file whole.
        {
            const auto kept = [&](const std::string& row, auto&& write) {
                (void)ps::list();
                P.eq(row + "_written", write() ? 1 : 0, 1);
                const int parsesBefore = ps::parses();
                (void)ps::list();
                (void)ps::presetsOf("Glass Bloom");
                P.eq(row, ps::parses() - parsesBefore, 0);
            };
            const std::optional<ps::Project> gb = ps::load("Glass Bloom");
            pg::Sources keptFiles = gb ? gb->latest().files : pg::Sources{};
            if (!keptFiles.empty())
                keptFiles[0].text += "\n// kept\n";
            const std::vector<ps::Dial> keptDials = gb ? gb->latest().dials : std::vector<ps::Dial>{};
            int added = 0;
            kept("poll.kept_version", [&] {
                const auto r = ps::saveVersion("Glass Bloom", keptFiles, 0, keptDials);
                added = r ? r->number : 0;
                return r.has_value() && !r->unchanged;
            });
            kept("poll.kept_unchanged", [&] { return ps::saveVersion("Glass Bloom", keptFiles, 0, keptDials).has_value(); });
            kept("poll.kept_preset", [&] { return ps::savePreset("Glass Bloom", "Kept", { { "level", 0.4f } }, added); });
            kept("poll.kept_preset_removed", [&] { return ps::removePreset("Glass Bloom", "Kept"); });
            kept("poll.kept_version_removed", [&] { return ps::removeVersion("Glass Bloom", added); });
            const ps::Info info = ps::load("Glass Bloom") ? ps::load("Glass Bloom")->info : ps::Info{};
            kept("poll.kept_info", [&] { return ps::setInfo("Glass Bloom", info); });
            std::string copy;
            kept("poll.kept_added", [&] {
                const std::optional<std::string> n = gb ? ps::add(*gb) : std::nullopt;
                copy = n.value_or("");
                return n.has_value();
            });
            P.eq("poll.kept_added_removed", !copy.empty() && ps::remove(copy) ? 1 : 0, 1);
            rewrite(dir, "Glass Bloom", "Glass Bloom", addPreset("Loaded"));
            kept("poll.kept_load", [&] { return ps::load("Glass Bloom").has_value(); });
            P.eq("poll.kept_load_tidy", ps::removePreset("Glass Bloom", "Loaded") ? 1 : 0, 1);
            // A damaged file: read once, not at every listing (and never listed).
            const juce::File damaged = dir.getChildFile("Damaged.fmproject");
            damaged.replaceWithText("{ not a project");
            const int d0 = ps::parses();
            (void)ps::list();
            (void)ps::list();
            bool shown = false;
            for (const ps::Entry& e : ps::list())
                shown = shown || e.name == "Damaged";
            P.eq("poll.damaged_read_once", ps::parses() - d0, 1);
            P.eq("poll.damaged_not_listed", shown ? 0 : 1, 1);
            damaged.deleteFile();
        }

        // CACHED: the explorer's poll. A file another wrote is listed as it was, read on the Reader's thread once.
        {
            const std::shared_ptr<ps::Reader> reader = ps::reader();
            const auto waitReader = [&] {
                for (int k = 0; k < 2000 && !reader->idle(); ++k)
                    juce::Thread::sleep(5);
                return reader->idle();
            };
            const auto presetsOfEntry = [](const std::vector<ps::Entry>& list, const std::string& name) {
                for (const ps::Entry& e : list)
                    if (e.name == name)
                        return static_cast<int>(e.presets.size());
                return -1;
            };
            (void)ps::list();
            std::vector<std::string> unread;
            const std::vector<ps::Entry> held0 = ps::listCached(unread);
            P.eq("cached.all_held", unread.empty() && presetsOfEntry(held0, "Glass Bloom") >= 0 ? 1 : 0, 1);
            rewrite(dir, "Glass Bloom", "Glass Bloom", addPreset("Other"));
            const int c0 = ps::parses(), r0 = ps::readerParses();
            const uint64_t rev0 = reader->revision();
            unread.clear();
            const std::vector<ps::Entry> stale = ps::listCached(unread);
            std::vector<std::string> unreadPresets;
            const auto stalePresets = ps::presetsCached("Glass Bloom", unreadPresets);
            P.eq("cached.not_read_here", ps::parses() - c0, 0);
            P.eq("cached.listed_as_was", presetsOfEntry(stale, "Glass Bloom") == presetsOfEntry(held0, "Glass Bloom")
                                             && stalePresets && static_cast<int>(stalePresets->size()) == presetsOfEntry(held0, "Glass Bloom")
                                             ? 1 : 0, 1);
            P.eq("cached.handed_on", unread.size() == 1 && unreadPresets == unread ? 1 : 0, 1);
            reader->request(unread);
            reader->request(unreadPresets);              // the same file: read once
            P.eq("cached.reader_done", waitReader() ? 1 : 0, 1);
            P.eq("cached.read_once_there", ps::parses() - c0 == 1 && ps::readerParses() - r0 == 1 ? 1 : 0, 1);
            P.eq("cached.revision", reader->revision() == rev0 + 1 ? 1 : 0, 1);
            unread.clear();
            const std::vector<ps::Entry> fresh = ps::listCached(unread);
            unreadPresets.clear();
            const auto freshPresets = ps::presetsCached("Glass Bloom", unreadPresets);
            P.eq("cached.then_listed", unread.empty() && unreadPresets.empty()
                                           && presetsOfEntry(fresh, "Glass Bloom") == presetsOfEntry(held0, "Glass Bloom") + 1
                                           && freshPresets && freshPresets->size() == static_cast<std::size_t>(presetsOfEntry(fresh, "Glass Bloom"))
                                           ? 1 : 0, 1);
            {
                // The sort's numbers come with the listing (no file read): the size as it is now, when it was made.
                const int sortParses = ps::parses();
                unread.clear();
                const std::vector<ps::Entry> again = ps::listCached(unread);
                const juce::File gb = dir.getChildFile("Glass Bloom.fmproject");
                const juce::var gj = juce::JSON::parse(gb.loadFileAsString());
                const auto it = std::find_if(again.begin(), again.end(), [](const ps::Entry& e) { return e.name == "Glass Bloom"; });
                P.eq("cached.sort_no_parse", ps::parses() - sortParses, 0);
                P.eq("cached.bytes", it != again.end() && it->bytes == static_cast<int64_t>(gb.getSize()) ? 1 : 0, 1);
                P.eq("cached.created", it != again.end() && it->createdMs > 0
                                           && it->createdMs == static_cast<int64_t>(static_cast<juce::int64>(gj["versions"][0]["saved"]))
                                           ? 1 : 0, 1);
                std::vector<pg::ProjectEntry> polled = pa.projectsPolled();
                const auto pe = std::find_if(polled.begin(), polled.end(), [](const pg::ProjectEntry& e) { return e.name == "Glass Bloom"; });
                P.eq("cached.port_carries", pe != polled.end() && it != again.end() && pe->bytes == it->bytes
                                                && pe->createdMs == it->createdMs && ps::parses() - sortParses == 0 ? 1 : 0, 1);
            }
            // A project no one read yet (another wrote it): not listed until the Reader has read it.
            const juce::File newcomer = dir.getChildFile("Newcomer.fmproject");
            dir.getChildFile("Glass Bloom.fmproject").copyFileTo(newcomer);
            unread.clear();
            const std::vector<ps::Entry> newcomer0 = ps::listCached(unread);
            P.eq("cached.new_not_yet", presetsOfEntry(newcomer0, "Newcomer") < 0 && unread.size() == 1 ? 1 : 0, 1);
            reader->request(unread);
            P.eq("cached.new_reader_done", waitReader() ? 1 : 0, 1);
            unread.clear();
            const std::vector<ps::Entry> second = ps::listCached(unread);
            P.eq("cached.new_listed", presetsOfEntry(second, "Newcomer") >= 0 && unread.empty() ? 1 : 0, 1);
            newcomer.deleteFile();
            // A read that throws on the Reader's thread (fminus/Failure.h's seam): the file taken as one it cannot read
            // (not listed, not read again while it stays as it is), the thread alive; changed, it is read and listed.
            const juce::File thrower = dir.getChildFile("Thrower.fmproject");
            dir.getChildFile("Glass Bloom.fmproject").copyFileTo(thrower);
            unread.clear();
            (void)ps::listCached(unread);
            pg::failure::plant("reader", pg::failure::Kind::badAlloc);
            reader->request(unread);
            const bool thrownDone = waitReader();
            const int readerFired = pg::failure::fired();
            pg::failure::unplant();
            unread.clear();
            const std::vector<ps::Entry> afterThrow = ps::listCached(unread);
            P.eq("cached.thrown_unlisted", thrownDone && readerFired == 1 && presetsOfEntry(afterThrow, "Thrower") < 0 && unread.empty()
                                               ? 1 : 0, 1);
            rewrite(dir, "Thrower", "Thrower", addPreset("After"));
            unread.clear();
            (void)ps::listCached(unread);
            reader->request(unread);
            const bool readAgain = waitReader();
            unread.clear();
            const std::vector<ps::Entry> thrownNext = ps::listCached(unread);
            P.eq("cached.thrown_next", readAgain && presetsOfEntry(thrownNext, "Thrower") >= 0 && unread.empty() ? 1 : 0, 1);
            thrower.deleteFile();
            P.eq("cached.tidy", ps::removePreset("Glass Bloom", "Other") ? 1 : 0, 1);
        }
        // Back as it was (the presets above as saved): Zed and Zz go.
        P.eq("poll.tidy", ps::removePreset("Glass Bloom", "Zed") && ps::removePreset("Glass Bloom", "Zz")
                              && ps::removePreset("Glass Bloom", "Warm") ? 1 : 0, 1);
    }

    // BYNAME: version 1's dials listed tone first, and one the program lacks.
    {
        rewrite(dir, "Glass Bloom", "Reordered", [](juce::var& root) {
            root.getDynamicObject()->setProperty("name", "Reordered");
            juce::var v1 = root["versions"][0];
            v1.getDynamicObject()->setProperty("dials", juce::Array<juce::var>{ dialVar("tone", 4000.0), dialVar("nosuch", 7.0),
                                                                                dialVar("level", 0.25) });
            root.getDynamicObject()->setProperty("versions", juce::Array<juce::var>{ v1 });
        });
        pg::Processor c;
        P.eq("byname.opened", c.editorPort().openProject("Reordered", 0, why) ? 1 : 0, 1);
        c.settle();
        P.near("byname.level", static_cast<double>(dial(c, 0)), 0.25, 1e-4);
        P.near("byname.tone", static_cast<double>(dial(c, 1)), 4000.0, 0.05);
        P.eq("byname.removed", c.editorPort().deleteProject("Reordered", why) ? 1 : 0, 1);
    }

    // SAME: one name, case aside. Version 6: 5 was POLL's, deleted since, and a number is given once.
    P.eq("same.saved", pa.saveVersion("glass bloom", saved, why) && saved.number == 6 ? 1 : 0, 1);
    P.eq("same.one_project", listed(pa, "glass bloom").has_value() && !listed(pa, "Glass Bloom").has_value() && pa.projects().size() == 1
                                 ? 1 : 0, 1);
    P.eq("same.open", pa.project().name == "glass bloom" && pa.project().version == 6 ? 1 : 0, 1);

    // SESSION
    {
        juce::MemoryBlock state;
        a.getStateInformation(state);
        pg::Processor d;
        d.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        st = d.editorPort().project();
        std::printf("session: %s v%d, preset %s\n", st.name.c_str(), st.version, st.preset.c_str());
        P.eq("session.keeps_it", st.name == "glass bloom" && st.version == 6 && st.preset == "Dark" && !st.edited ? 1 : 0, 1);
        // One saved with changes no version holds opens with them, edited (a dial's: plugin.presets); not once the
        // version's own files are back.
        {
            pg::Processor f;
            f.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
            f.poll();
            const pg::Draft whole = f.editorPort().draft();
            pg::Draft more = whole;
            more.files[0].text += "// not saved\n";
            f.editorPort().setDraft(more);
            juce::MemoryBlock unsaved;
            f.getStateInformation(unsaved);
            pg::Processor g;
            g.setStateInformation(unsaved.getData(), static_cast<int>(unsaved.getSize()));
            const pg::ProjectState opened = g.editorPort().project();
            P.eq("session.unsaved_edited", opened.name == "glass bloom" && opened.version == 6 && opened.edited && opened.changed
                                               && g.editorPort().draft().files == more.files ? 1 : 0, 1);
            g.editorPort().setDraft(whole);
            P.eq("session.unsaved_undone", !g.editorPort().project().edited && !g.editorPort().project().changed ? 1 : 0, 1);
        }
        // A session from before projects: <PROGRAM preset="...">.
        const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
        juce::XmlElement* program = xml != nullptr ? xml->getChildByName("PROGRAM") : nullptr;
        P.eq("session.old_form", program != nullptr ? 1 : 0, 1);
        if (program != nullptr)
        {
            program->removeAttribute("project");
            program->removeAttribute("projectVersion");
            program->removeAttribute("projectPreset");
            program->setAttribute("preset", "Old Sound");
            juce::MemoryBlock old;
            juce::AudioProcessor::copyXmlToBinary(*xml, old);
            pg::Processor e;
            e.setStateInformation(old.getData(), static_cast<int>(old.getSize()));
            P.eq("session.old_preset_a_project", e.editorPort().project().name == "Old Sound" && e.editorPort().project().version == 0
                                                     ? 1 : 0, 1);
        }
    }

    // MIGRATE: a preset file from before projects.
    {
        auto* root = new juce::DynamicObject();
        root->setProperty("format", "funk-playground-preset");
        root->setProperty("version", 1);
        root->setProperty("plugin", pg::product::kName);
        root->setProperty("kind", pg::product::kKind);
        root->setProperty("name", "Old Sound");
        root->setProperty("active", 1);
        juce::Array<juce::var> fs;
        for (const pg::SourceFile& f : files)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty("name", juce::String(f.name));
            o->setProperty("text", juce::String(f.text));
            fs.add(juce::var(o));
        }
        root->setProperty("files", fs);
        root->setProperty("dials", juce::Array<juce::var>{ dialVar("level", 0.6), dialVar("tone", 3000.0) });
        const juce::File legacy = dir.getChildFile("Old Sound.fmpreset");
        legacy.replaceWithText(juce::JSON::toString(juce::var(root)));
        const std::optional<pg::ProjectEntry> old = listed(pa, "Old Sound");
        P.eq("migrate.listed", old.has_value() && old->latest == 1 && old->versions == 1 ? 1 : 0, 1);
        P.eq("migrate.moved_aside", !legacy.exists() && dir.getChildFile(ps::kMigratedFolder).getChildFile("Old Sound.fmpreset").exists()
                                        ? 1 : 0, 1);
        const std::vector<pg::VersionEntry> vs = pa.versions("Old Sound");
        std::printf("migrated: %s\n", vs.empty() ? "-" : vs[0].note.c_str());
        P.eq("migrate.note", vs.size() == 1 && vs[0].note.rfind("the preset saved ", 0) == 0 ? 1 : 0, 1);
        pg::Processor c;
        P.eq("migrate.opens", c.editorPort().openProject("Old Sound", 0, why) ? 1 : 0, 1);
        c.settle();
        P.eq("migrate.files", c.editorPort().draft().files == files && c.editorPort().draft().active == 1 ? 1 : 0, 1);
        P.near("migrate.level", static_cast<double>(dial(c, 0)), 0.6, 1e-4);
        P.near("migrate.tone", static_cast<double>(dial(c, 1)), 3000.0, 0.05);
    }

    // LABEL
    {
        const pg::Sources three = labelled("\"KEYS\" \"CAR\" \"PITCH\"", 3);
        const pg::Sources four = labelled("\"KEYS\" \"CAR\" \"TRUCK\" \"PITCH\"", 4);
        pg::Processor c;
        pg::EditorPort& pc = c.editorPort();
        pc.setDraft({ three, 0 });
        pc.run(three);
        c.settle();
        setDial(c, 0, 2.0f);                                    // PITCH
        P.eq("label.saved", pc.saveVersion("Gears", saved, why) && pc.savePreset("On pitch", why) ? 1 : 0, 1);
        const juce::var root = juce::JSON::parse(dir.getChildFile("Gears.fmproject").loadFileAsString());
        const juce::var d0 = root["versions"][0]["dials"][0], d1 = root["versions"][0]["dials"][1];
        P.eq("label.in_json", d0["name"].toString() == "drive" && static_cast<int>(d0["value"]) == 2 && d0["label"].toString() == "PITCH"
                                  && !d1.hasProperty("label") && root["presets"][0]["dials"][0]["label"].toString() == "PITCH" ? 1 : 0, 1);
        pc.setDraft({ four, 0 });
        pc.run(four);
        c.settle();
        P.near("label.run_keeps_pitch", static_cast<double>(dial(c, 0)), 3.0, 0.0);
        setDial(c, 0, 0.0f);                                    // KEYS
        P.eq("label.preset_applied", pc.applyPreset("Gears", "On pitch", why) ? 1 : 0, 1);
        std::printf("label: the preset applied after TRUCK came: %s\n", c.getParameters()[0]->getCurrentValueAsText().toRawUTF8());
        P.near("label.preset_pitch", static_cast<double>(dial(c, 0)), 3.0, 0.0);
        P.eq("label.preset_not_edited", c.getParameters()[0]->getCurrentValueAsText() == "PITCH" && !pc.project().dialsEdited ? 1 : 0, 1);
        P.eq("label.second_saved", pc.saveVersion("Gears", saved, why) && saved.number == 2 ? 1 : 0, 1);
        pg::Processor e;
        P.eq("label.first_opens", e.editorPort().openProject("Gears", 1, why) ? 1 : 0, 1);
        e.settle();
        P.near("label.first_on_pitch", static_cast<double>(dial(e, 0)), 2.0, 0.0);
        P.eq("label.second_opens", e.editorPort().openProject("Gears", 2, why) ? 1 : 0, 1);
        e.settle();
        P.near("label.second_on_pitch", static_cast<double>(dial(e, 0)), 3.0, 0.0);
        P.eq("label.second_text", e.getParameters()[0]->getCurrentValueAsText() == "PITCH" ? 1 : 0, 1);
        // A project from before labels: the number, as before (2 is TRUCK now).
        rewrite(dir, "Gears", "Old gears", [](juce::var& old) {
            old.getDynamicObject()->setProperty("name", "Old gears");
            for (const char* list : { "versions", "presets" })
                for (juce::var& item : *old[list].getArray())
                    for (juce::var& d : *item["dials"].getArray())
                        d.getDynamicObject()->removeProperty("label");
        });
        P.eq("label.old_applied", e.editorPort().applyPreset("Old gears", "On pitch", why) ? 1 : 0, 1);
        e.settle();
        P.near("label.old_by_number", static_cast<double>(dial(e, 0)), 2.0, 0.0);
        // Its latest version opened (on 3, PITCH: the number) and saved again unchanged: no version added, the version
        // given its values' names.
        P.eq("label.old_opens", e.editorPort().openProject("Old gears", 2, why) ? 1 : 0, 1);
        e.settle();
        const bool same = e.editorPort().saveVersion("Old gears", saved, why) && saved.unchanged && saved.number == 2;
        const juce::var old = juce::JSON::parse(dir.getChildFile("Old gears.fmproject").loadFileAsString());
        const juce::var v1 = old["versions"][0]["dials"][0], v2 = old["versions"][1]["dials"][0];
        std::printf("label: an old version saved again: unchanged %d, number %d, versions %d\n", saved.unchanged ? 1 : 0, saved.number,
                    old["versions"].size());
        P.eq("label.old_unchanged_no_version", same && old["versions"].size() == 2 ? 1 : 0, 1);
        P.eq("label.old_gains_label", v2["label"].toString() == "PITCH" && static_cast<int>(v2["value"]) == 3 && !v1.hasProperty("label")
                                          ? 1 : 0, 1);
        P.eq("label.removed", pc.deleteProject("Gears", why) && pc.deleteProject("Old gears", why) ? 1 : 0, 1);
    }

    // CAP: the newest 100 versions.
    {
        pg::Processor c;
        pg::EditorPort& pc = c.editorPort();
        bool all = true;
        pg::Draft d{ files, 0 };
        for (int k = 0; k < 101 && all; ++k)
        {
            d.files[1].text = "float half(float x) { return 0.5f * x; }\n// " + std::to_string(k) + "\n";
            pc.setDraft(d);
            all = pc.saveVersion("Capped", saved, why);
        }
        const std::vector<pg::VersionEntry> vs = pc.versions("Capped");
        P.eq("cap.saved", all ? 1 : 0, 1);
        P.eq("cap.kept", static_cast<int64_t>(vs.size()), static_cast<int64_t>(ps::kMaxVersions));
        P.eq("cap.numbers_go_on", !vs.empty() && vs.front().number == 101 && vs.back().number == 2 ? 1 : 0, 1);
    }

    // SAVE (created): a file from before "created", its versions a day apart.
    {
        pg::Processor c;
        pg::EditorPort& pc = c.editorPort();
        pg::Draft d{ files, 0 };
        bool all = true;
        for (int k = 0; k < 3 && all; ++k)
        {
            d.files[1].text = "float half(float x) { return 0.5f * x; }\n// olden " + std::to_string(k) + "\n";
            pc.setDraft(d);
            all = pc.saveVersion("Olden", saved, why);
        }
        const int64_t day = 24LL * 3600 * 1000;
        const int64_t t0 = juce::Time::currentTimeMillis() - 10 * day;
        rewrite(dir, "Olden", "Olden", [&](juce::var& root) {
            root.getDynamicObject()->removeProperty("created");
            if (juce::Array<juce::var>* vs = root["versions"].getArray())
                for (int k = 0; k < vs->size(); ++k)
                    (*vs)[k].getDynamicObject()->setProperty("saved", static_cast<juce::int64>(t0 + k * day));
        });
        const juce::File olden = dir.getChildFile("Olden.fmproject");
        const juce::String oldenText = olden.loadFileAsString();
        const auto createdListed = [&] {
            for (const ps::Entry& e : ps::list())
                if (e.name == "Olden")
                    return e.createdMs;
            return int64_t{ -1 };
        };
        const auto createdInFile = [&] {
            const juce::var j = juce::JSON::parse(olden.loadFileAsString());
            return j.isObject() && j.getDynamicObject()->hasProperty("created") ? static_cast<int64_t>(static_cast<juce::int64>(j["created"]))
                                                                                : int64_t{ -1 };
        };
        P.eq("save.old_saved", all ? 1 : 0, 1);
        P.eq("save.old_worked_out", createdListed() == t0 ? 1 : 0, 1);
        const std::optional<ps::Project> loaded = ps::load("Olden");
        P.eq("save.old_loaded", loaded && loaded->createdMs == t0 ? 1 : 0, 1);
        P.eq("save.old_nothing_written", olden.loadFileAsString() == oldenText && createdInFile() == -1 ? 1 : 0, 1);
        P.eq("save.oldest_removed", pc.deleteVersion("Olden", 1, why) && pc.versions("Olden").size() == 2 ? 1 : 0, 1);
        P.eq("save.created_fixed", createdInFile() == t0 && createdListed() == t0 ? 1 : 0, 1);
        d.files[1].text = "float half(float x) { return 0.5f * x; }\n// olden later\n";
        pc.setDraft(d);
        P.eq("save.created_kept", pc.saveVersion("Olden", saved, why) && createdInFile() == t0 ? 1 : 0, 1);
        P.eq("save.old_tidy", pc.deleteProject("Olden", why) ? 1 : 0, 1);
    }

    // REFUSE
    {
        rewrite(dir, "glass bloom", "Other Kind", [](juce::var& root) {
            root.getDynamicObject()->setProperty("kind", kInstrument ? "effect" : "instrument");
            root.getDynamicObject()->setProperty("plugin", "OtherPlayground");
        });
        dir.getChildFile("Broken.fmproject").replaceWithText("{ not json");
        pg::Processor e;
        const pg::Draft untouched = e.editorPort().draft();
        why.clear();
        P.eq("refuse.other_kind", !e.editorPort().openProject("Other Kind", 0, why) && why.find(kInstrument ? "effect" : "instrument")
                                                                                       != std::string::npos ? 1 : 0, 1);
        std::printf("other kind: %s\n", why.c_str());
        P.eq("refuse.damaged", !e.editorPort().openProject("Broken", 0, why) && why.find("damaged") != std::string::npos ? 1 : 0, 1);
        P.eq("refuse.missing", !e.editorPort().openProject("Nothing Here", 0, why) ? 1 : 0, 1);
        P.eq("refuse.no_version", !e.editorPort().openProject("glass bloom", 77, why) ? 1 : 0, 1);
        P.eq("refuse.draft_untouched", e.editorPort().draft() == untouched ? 1 : 0, 1);
        P.eq("refuse.not_listed", !listed(pa, "Other Kind") && !listed(pa, "Broken") ? 1 : 0, 1);
        // Nested past any stack: the listing and an open refuse it, and so do the files beside the projects.
        const juce::String deep = juce::String::repeatedString("[", 200000);
        const juce::File nested = dir.getChildFile("Nested.fmproject"), view = dir.getChildFile(pg::projectstore::kViewFile);
        nested.replaceWithText("{\"format\": \"funk-playground-project\", \"versions\": " + deep);
        const juce::String viewBefore = view.loadFileAsString();
        view.replaceWithText(deep);
        P.eq("refuse.nested", !listed(pa, "Nested") && !e.editorPort().openProject("Nested", 0, why) && why.find("damaged") != std::string::npos
                                  && pa.projectsView().favourites.empty() ? 1 : 0, 1);
        nested.deleteFile();
        if (viewBefore.isEmpty())
            view.deleteFile();
        else
            view.replaceWithText(viewBefore);
        const auto parses = [](const juce::String& text) { return !pg::json::parse(text).isVoid(); };
        const auto levels = [](int n) { return juce::String::repeatedString("[", n) + juce::String::repeatedString("]", n); };
        P.eq("refuse.depth", parses(levels(pg::json::kMaxDepth)) && !parses(levels(pg::json::kMaxDepth + 1)) ? 1 : 0, 1);
        P.eq("refuse.depth_in_strings", parses("[\"" + levels(100) + "\\\"[\", '" + levels(100) + "\"', 1]")
                                            && pg::json::tooDeep("['\"', " + levels(100)) && pg::json::tooDeep("[\"\\\\\", " + levels(100))
                                            ? 1 : 0, 1);
        // An object of n members, m objects of one member each of its own name, and a list of n numbers.
        const auto object = [](int n) {
            std::string s = "{";
            for (int k = 0; k < n; ++k)
                s += (k > 0 ? ",\"k" : "\"k") + std::to_string(k) + "\":[0,'a,b']";
            return juce::String(s + "}");
        };
        const auto named = [](std::size_t m) {
            std::string s = "[";
            for (std::size_t k = 0; k < m; ++k)
                s += (k > 0 ? ",{\"k" : "{\"k") + std::to_string(k) + "\":\"x\"}";
            return juce::String(s + "]");
        };
        const auto numbers = [](int n) { return juce::String("[") + juce::String::repeatedString("0,", n - 1) + "0]"; };
        const auto bound = [](const juce::String& text) { return pg::json::boundOf(text); };
        // Lists of objects of 1,000 members of the same names, each looked for among those before it.
        const auto rows = [&object](int64_t m) {
            const std::string one = object(1000).toStdString();
            std::string s = "[";
            for (int64_t k = 0; k < m; ++k)
                s += (k > 0 ? "," : "") + one;
            return juce::String(s + "]");
        };
        const int64_t most = pg::json::kMaxLookups / (1000 * 999 / 2);
        P.eq("refuse.wide_members", parses(rows(most)) && !parses(rows(most + 1)) && bound(rows(most + 1)) == pg::json::Bound::tooWide
                                        && bound(object(15000)) == pg::json::Bound::tooWide ? 1 : 0, 1);
        const juce::String wideThenDeep = object(15000).dropLastCharacters(1) + ",\"x\":" + deep;
        P.eq("refuse.wide_then_deep", bound(wideThenDeep) == pg::json::Bound::tooDeep && pg::json::tooDeep(wideThenDeep)
                                          && !parses(wideThenDeep) ? 1 : 0, 1);
        P.eq("refuse.wide_names", parses(named(pg::json::kMaxNames)) && !parses(named(pg::json::kMaxNames + 1)) ? 1 : 0, 1);
        P.eq("refuse.wide_values", bound(numbers(pg::json::kMaxValues)) == pg::json::Bound::within
                                       && bound(numbers(pg::json::kMaxValues + 1)) == pg::json::Bound::tooWide ? 1 : 0, 1);
    }

    // DAMAGED
    {
        const std::string head = std::string("{\"format\": \"funk-playground-project\", \"version\": 1, \"kind\": \"")
                               + (kInstrument ? "instrument" : "effect") + "\", \"versions\": [{\"number\": ";
        const std::string body = ", \"files\": [{\"name\": \"program.fm\", \"text\": \"old\"}]";
        const auto put = [&](const char* name, const std::string& bytes) {
            return dir.getChildFile(name).replaceWithData(bytes.data(), bytes.size());
        };
        const std::string tail = "\xC0\x80" + std::string(200000, 'A');
        // The file's bytes, its note's other accent a character still.
        const bool wrote = put("Stray.fmproject", head + "1, \"note\": \"caf\xC3\xA9 " + tail + "\"" + body + "}]}");
        const std::optional<ps::Project> stray = ps::load("Stray");
        P.eq("damaged.bytes_open", wrote && stray && stray->latest().files[0].text == "old"
                                       && stray->latest().note.rfind("caf\xC3\xA9 \xEF\xBF\xBD\xEF\xBF\xBD" "AAA", 0) == 0
                                       && stray->latest().note.size() == 200000 + 6 + 6 ? 1 : 0, 1);
        const std::optional<ps::Saved> onStray = ps::saveVersion("Stray", { { "program.fm", "new" } }, 0, {});
        const std::optional<ps::Project> strayNow = ps::load("Stray");
        P.eq("damaged.bytes_saved_over", onStray && strayNow && strayNow->versions.size() == 2 && strayNow->latest().files[0].text == "new" ? 1 : 0, 1);

        const juce::File view = dir.getChildFile(ps::kViewFile);
        const juce::String viewBefore = view.loadFileAsString();
        (void)put(ps::kViewFile, "{\"format\": \"funk-playground-projects-view\", \"favourites\": [\"Stray\"], \"search\": \"" + tail + "\"}");
        const std::vector<std::string> stars = ps::view().favourites;
        P.eq("damaged.view_keeps_stars", stars == std::vector<std::string>{ "Stray" } ? 1 : 0, 1);
        if (viewBefore.isEmpty())
            view.deleteFile();
        else
            view.replaceWithText(viewBefore);

        (void)put("Top.fmproject", head + "2147483647" + body + "}]}");
        const std::optional<ps::Saved> top = ps::saveVersion("Top", { { "program.fm", "new" } }, 0, {});
        const std::optional<ps::Project> topNow = ps::load("Top");
        std::printf("damaged: saved over v2147483647 as v%d; the newest is then v%d, \"%s\"\n", top ? top->number : 0,
                    topNow ? topNow->latest().number : 0, topNow ? topNow->latest().files[0].text.c_str() : "");
        P.eq("damaged.number_past_any", top && topNow && topNow->versions.size() == 2 && topNow->latest().number == top->number
                                            && topNow->latest().files[0].text == "new" && topNow->versions[0].files[0].text == "old" ? 1 : 0, 1);

        (void)put("Far.fmproject", head + "1" + body + ", \"dials\": [{\"name\": \"a\", \"value\": 1e39}]}]}");
        const std::optional<ps::Project> far = ps::load("Far");
        const bool written = ps::setCategory("Far", "Bass");
        const std::optional<ps::Project> farNow = ps::load("Far");
        P.eq("damaged.dial_finite", far && written && farNow && far->latest().dials[0].value == 0.0f
                                        && farNow->latest().dials == far->latest().dials ? 1 : 0, 1);

        std::string presets;
        for (int k = 0; k < 60000; ++k)
            presets += (k > 0 ? ",{\"name\":\"n" : "{\"name\":\"n") + std::to_string(k) + "\"}";
        (void)put("Presets.fmproject", head + "1" + body + "}], \"presets\": [" + presets + ",{\"name\":\"N7\"}]}");
        const double t0 = probe::threadMs();
        const std::optional<ps::Project> many = ps::load("Presets");
        const double ms = probe::threadMs() - t0;
        std::printf("damaged: 60,000 presets read in %.0f ms\n", ms);
        P.eq("damaged.many_presets", many && many->presets.size() == 60000 && many->preset("n7") != nullptr ? 1 : 0, 1);
        P.le("damaged.many_presets_ms", ms, 5000.0);     // 33 s when each is looked for among all before it
        for (const char* name : { "Stray", "Top", "Far", "Presets" })
            (void)ps::remove(name);
    }

    // CATEGORY
    {
        pg::ProjectInfo info;
        info.description = "A bright, slow pad.";
        info.author = "Probe";
        info.category = "Pad";
        info.tags = { "warm", "slow" };
        P.eq("category.info_set", pa.setProjectInfo("glass bloom", info, why) ? 1 : 0, 1);
        const std::optional<pg::ProjectEntry> e = listed(pa, "glass bloom");
        P.eq("category.listed_with_info", e && e->category == "Pad" && e->tags == info.tags && e->description == info.description
                                              && e->savedMs > 0 ? 1 : 0, 1);
        P.eq("category.set", pa.setProjectCategory("glass bloom", "  Slow   Pads ", why) ? 1 : 0, 1);
        const pg::ProjectInfo now = pa.projectInfo("glass bloom");
        P.eq("category.tidied_alone", now.category == "Slow Pads" && now.description == info.description && now.author == "Probe"
                                          && now.tags == info.tags ? 1 : 0, 1);
        P.eq("category.cut", pa.setProjectCategory("glass bloom", std::string(40, 'c'), why)
                                 && pa.projectInfo("glass bloom").category.size() == pg::projectstore::kMaxTag ? 1 : 0, 1);
        P.eq("category.cleared", pa.setProjectCategory("glass bloom", "", why) && pa.projectInfo("glass bloom").category.empty()
                                     && listed(pa, "glass bloom")->category.empty() ? 1 : 0, 1);
        P.eq("category.missing_refused", pa.setProjectCategory("No Such Project", "Bass", why) ? 0 : 1, 1);
        (void)pa.setProjectInfo("glass bloom", info, why);
    }

    // VIEW
    {
        P.eq("view.default", pa.projectsView() == pg::ProjectsView{} ? 1 : 0, 1);
        pg::ProjectsView v;
        v.favourites = { "glass bloom", "Glass Bloom", "Old Sound", pg::factoryName("Warm Pad") };
        v.folded = { "category:pad", "factory" };
        v.search = std::string(80, 's');
        v.tag = "warm";
        v.order = pg::ProjectOrder::saved;
        P.eq("view.kept", pa.setProjectsView(v, why) ? 1 : 0, 1);
        pg::Processor other;
        const pg::ProjectsView back = other.editorPort().projectsView();
        std::printf("view: %zu starred, %zu folded, search %zu, tag %s\n", back.favourites.size(), back.folded.size(), back.search.size(),
                    back.tag.c_str());
        P.eq("view.read_back", back.favourites == std::vector<std::string>{ "glass bloom", "Old Sound", pg::factoryName("Warm Pad") }
                                   && back.folded == v.folded && back.tag == "warm" && back.order == pg::ProjectOrder::saved
                                   && !back.reversed ? 1 : 0, 1);
        P.eq("view.search_cut", static_cast<int64_t>(back.search.size()), static_cast<int64_t>(pg::projectstore::kMaxSearch));
        const juce::var viewJson = juce::JSON::parse(dir.getChildFile(pg::projectstore::kViewFile).loadFileAsString());
        P.eq("view.file_json", viewJson["format"].toString() == "funk-playground-projects-view" && viewJson["favourites"].size() == 3
                                   && viewJson["sort"].toString() == "saved"
                                   && !viewJson.getDynamicObject()->hasProperty("reverse") ? 1 : 0, 1);
        P.eq("view.hidden_file", dir.getChildFile(pg::projectstore::kViewFile).existsAsFile()
                                     && juce::String(pg::projectstore::kViewFile).startsWithChar('.') && !listed(pa, ".projects-view") ? 1 : 0, 1);
        pg::Processor scratch;
        pg::EditorPort& sp = scratch.editorPort();
        sp.setDraft({ files, 0 });
        pg::SavedVersion s2;
        P.eq("view.unstarred_saved", sp.saveVersion("Star Gone", s2, why) ? 1 : 0, 1);
        pg::ProjectsView starred = sp.projectsView();
        starred.favourites.push_back("Star Gone");
        P.eq("view.starred", sp.setProjectsView(starred, why) && sp.projectsView().favourites.size() == 4 ? 1 : 0, 1);
        P.eq("view.deleted_unstars", sp.deleteProject("Star Gone", why) && sp.projectsView().favourites.size() == 3 ? 1 : 0, 1);
        {
            // Another process (a Standalone beside the DAW) rewrites the file: read again when its size moved (its time
            // set back as it was), and when its time moved (the same size), never served from what this one cached.
            const juce::File vf = dir.getChildFile(pg::projectstore::kViewFile);
            const auto rewrite = [&](const std::string& filter, juce::Time at) {
                return vf.replaceWithText("{\"format\": \"funk-playground-projects-view\", \"version\": 1, \"favourites\": [\"Old Sound\"], "
                                          "\"folded\": [], \"search\": \"\", \"tag\": \"" + filter + "\", \"sort\": \"name\"}\n",
                                          false, false, "\n")
                    && vf.setLastModificationTime(at);
            };
            const auto reads = [&](const std::string& filter) {
                const pg::ProjectsView now = pa.projectsView();
                return now.favourites == std::vector<std::string>{ "Old Sound" } && now.tag == filter && now.order == pg::ProjectOrder::name
                    && !now.reversed && now.folded.empty();
            };
            (void)pa.projectsView();                     // cached as it is
            const juce::Time was = vf.getLastModificationTime();
            const juce::int64 size = vf.getSize();
            P.eq("view.reread_size", rewrite("dark", was) && vf.getSize() != size && vf.getLastModificationTime() == was && reads("dark") ? 1 : 0, 1);
            const juce::int64 sameSize = vf.getSize();
            P.eq("view.reread_time", rewrite("warm", was + juce::RelativeTime::seconds(2.0)) && vf.getSize() == sameSize && reads("warm") ? 1 : 0, 1);
            // ... and when its time moved within the second (JUCE reads a file's time in whole seconds on POSIX).
            const std::filesystem::path vp = pg::files::pathOf(vf.getFullPathName().toStdString());
            std::error_code ec;
            const auto second = std::chrono::time_point_cast<std::chrono::seconds>(std::filesystem::file_time_type::clock::now() - std::chrono::seconds(10));
            std::filesystem::last_write_time(vp, second, ec);
            const bool cached = reads("warm") && rewrite("cold", was);
            std::filesystem::last_write_time(vp, second + std::chrono::milliseconds(1), ec);
            P.eq("view.reread_within_second", cached && !ec && vf.getSize() == sameSize && reads("cold") ? 1 : 0, 1);
        }
        {
            // The orders: each with and without reversed, kept and read back by another processor, the file's words.
            const juce::File vf = dir.getChildFile(pg::projectstore::kViewFile);
            const std::pair<pg::ProjectOrder, const char*> orders[] = { { pg::ProjectOrder::name, "name" },
                                                                        { pg::ProjectOrder::saved, "saved" },
                                                                        { pg::ProjectOrder::created, "created" },
                                                                        { pg::ProjectOrder::size, "size" } };
            int round = 0, words = 0, bump = 0;
            for (const auto& [order, word] : orders)
                for (const bool reversed : { false, true })
                {
                    pg::ProjectsView o = pa.projectsView();
                    o.order = order;
                    o.reversed = reversed;
                    pg::Processor reader;
                    const bool kept = pa.setProjectsView(o, why);
                    const pg::ProjectsView r = reader.editorPort().projectsView();
                    if (kept && r.order == order && r.reversed == reversed)
                        ++round;
                    const juce::var j = juce::JSON::parse(vf.loadFileAsString());
                    if (j.isObject() && j["sort"].toString() == word && j.getDynamicObject()->hasProperty("reverse") == reversed
                        && (!reversed || static_cast<bool>(j["reverse"])))
                        ++words;
                }
            P.eq("view.orders_round_trip", round, 8);
            P.eq("view.orders_words", words, 8);
            // A file of an older build, and one this build wrote read by an older build's rule.
            const auto written = [&](const std::string& sort, const std::string& extra) {
                return vf.replaceWithText("{\"format\": \"funk-playground-projects-view\", \"version\": 1, \"favourites\": [], "
                                          "\"folded\": [], \"search\": \"\", \"tag\": \"\", \"sort\": \"" + sort + "\"" + extra + "}\n",
                                          false, false, "\n")
                    && vf.setLastModificationTime(juce::Time::getCurrentTime() + juce::RelativeTime::seconds(5.0 + bump++));
            };
            P.eq("view.old_saved", written("saved", "") && pa.projectsView().order == pg::ProjectOrder::saved
                                       && !pa.projectsView().reversed ? 1 : 0, 1);
            P.eq("view.old_name", written("name", "") && pa.projectsView().order == pg::ProjectOrder::name ? 1 : 0, 1);
            P.eq("view.unknown_by_name", written("loudest", ", \"reverse\": true") && pa.projectsView().order == pg::ProjectOrder::name
                                             && pa.projectsView().reversed ? 1 : 0, 1);
            pg::ProjectsView bySize = pa.projectsView();
            bySize.order = pg::ProjectOrder::size;
            bySize.reversed = false;
            (void)pa.setProjectsView(bySize, why);
            // An older build: byDate = sort == "saved".
            const bool oldByDate = juce::JSON::parse(vf.loadFileAsString())["sort"].toString() == "saved";
            P.eq("view.size_old_rule_by_name", pa.projectsView().order == pg::ProjectOrder::size && !oldByDate ? 1 : 0, 1);
            P.eq("view.word_helpers", ps::orderOf("created") == ps::Order::created && ps::orderOf("") == ps::Order::name
                                          && std::string(ps::orderWord(ps::Order::size)) == "size" ? 1 : 0, 1);
        }
        P.eq("view.reset", pa.setProjectsView({}, why) && pa.projectsView() == pg::ProjectsView{} ? 1 : 0, 1);
    }

    // DELETE
    P.eq("delete.preset", pa.deletePreset("glass bloom", "dark", why) && pa.presets("glass bloom").size() == 1 ? 1 : 0, 1);
    P.eq("delete.preset_unapplied", pa.project().name == "glass bloom" && pa.project().preset.empty() ? 1 : 0, 1);
    P.eq("delete.version", pa.deleteVersion("glass bloom", 2, why) && pa.versions("glass bloom").size() == 4 ? 1 : 0, 1);
    P.eq("delete.old_only", pa.deleteVersion("Old Sound", 1, why) ? 0 : 1, 1);
    std::printf("only version: %s\n", why.c_str());
    P.eq("delete.project", pa.deleteProject("glass bloom", why) && !listed(pa, "glass bloom") ? 1 : 0, 1);
    P.eq("delete.none_open", pa.project().name.empty() ? 1 : 0, 1);
    {
        const auto save = [](const std::string& text) {
            const auto r = ps::saveVersion("Counted", { { pg::kProgramName, text } }, 0, {});
            return r ? r->number : -1;
        };
        const auto inFile = [&] {
            const juce::var root = juce::JSON::parse(dir.getChildFile("Counted.fmproject").loadFileAsString());
            return root.hasProperty("lastNumber") ? static_cast<int>(root["lastNumber"]) : 0;
        };
        save("// 1\n");
        save("// 2\n");
        save("// 3\n");
        const int none = inFile();
        const bool removed = ps::removeVersion("Counted", 3) && ps::removeVersion("Counted", 2);
        const int kept = inFile();
        const std::optional<ps::Project> counted = ps::load("Counted");
        bool exported = counted.has_value();
        for (const bool package : { true, false })
        {
            const juce::File to = dir.getChildFile(package ? "counted.fmpack" : "counted.zip");
            pg::projectexport::Result r;
            exported = exported && (package ? pg::projectexport::writePackage(*counted, true, to, r) : pg::projectexport::writeSource(*counted, true, to, r));
            const std::optional<ps::Project> back = pg::projectexport::read(to);
            exported = exported && back && back->lastNumber == 0;
            to.deleteFile();
        }
        const std::optional<std::string> copy = counted ? ps::add(*counted) : std::nullopt;
        const auto copied = copy ? ps::saveVersion(*copy, { { pg::kProgramName, "// copy\n" } }, 0, {}) : std::nullopt;
        const int next = save("// 4\n");
        std::printf("delete: the file's lastNumber %d, then %d after 3 and 2 went, the next save v%d, then %d; a copy's v%d\n", none, kept,
                    next, inFile(), copied ? copied->number : -1);
        P.eq("delete.number_not_reused", removed && none == 0 && kept == 3 && next == 4 && inFile() == 0 ? 1 : 0, 1);
        P.eq("delete.number_not_exported", exported && copied && copied->number == 2 ? 1 : 0, 1);
        ps::remove("Counted");
        if (copy)
            ps::remove(*copy);
    }

    // CIRCUITS
    {
        pg::circuits::Answers& store = pg::circuits::answers();
        store.clearForTests();
        const pg::Sources pedal = { { pg::kProgramName, probe::clipperProgram("clipper.cir", "Clipper", false) },
                                    { "clipper.cir", probe::kAutoClipper } };
        const std::vector<std::string> keys = pg::circuits::keysOf(pedal);
        const std::string key = keys.empty() ? std::string() : keys.front();
        const juce::File pedalFile = dir.getChildFile("Circuit Pedal.fmproject");
        const auto keptOf = [](const juce::File& f) {
            return juce::JSON::parse(f.loadFileAsString())["versions"][0]["circuits"];
        };
        pg::Processor c;
        c.compiler().setSelfTesting(false);
        pg::EditorPort& pc = c.editorPort();
        pc.setDraft({ pedal, 0 });
        pc.run(pedal);
        c.settle();
        const pg::CompileStatus provisional = pc.status();
        P.eq("circuits.saved_provisional", provisional.ok && !provisional.notes.empty() && pc.saveVersion("Circuit Pedal", saved, why)
                                               && saved.created && keptOf(pedalFile).isVoid() ? 1 : 0, 1);
        const bool refined = c.compiler().selfTestNow();
        c.settle();
        const std::string answer = store.find(key).value_or("");
        P.eq("circuits.refined", refined && pc.status().ok && !answer.empty() ? 1 : 0, 1);
        P.eq("circuits.unchanged_keeps_answer", pc.saveVersion("Circuit Pedal", saved, why) && saved.unchanged && saved.number == 1
                                                    && pc.versions("Circuit Pedal").size() == 1 ? 1 : 0, 1);
        const juce::var kept = keptOf(pedalFile);
        std::printf("circuits: version 1 keeps %s\n", juce::JSON::toString(kept, true).toRawUTF8());
        P.eq("circuits.version_field", kept.size() == 1 && kept[0]["key"].toString().toStdString() == key
                                           && kept[0]["text"].toString().toStdString() == answer ? 1 : 0, 1);
        {
            const std::optional<ps::Project> p = ps::load("Circuit Pedal", &why);
            const std::optional<ps::Project> back = p ? ps::fromJson(ps::toJson(*p), "Circuit Pedal", &why) : std::nullopt;
            P.eq("circuits.json_round_trip", back && back->versions.size() == 1 && back->versions[0].circuits.size() == 1
                                                 && back->versions[0].circuits[0].key == key && back->versions[0].circuits[0].text == answer
                                                 ? 1 : 0, 1);
        }
        store.clearForTests();
        pg::Processor d;
        d.compiler().setSelfTesting(false);
        P.eq("circuits.opens", d.editorPort().openProject("Circuit Pedal", 0, why) ? 1 : 0, 1);
        d.settle();
        const pg::CompileStatus opened = d.editorPort().status();
        std::printf("circuits: opened: %s%s\n", opened.errors.c_str(), opened.notes.empty() ? "no messages" : opened.notes.c_str());
        P.eq("circuits.restored_on_open", store.find(key) == answer && opened.ok && opened.notes.empty() && !d.compiler().selfTesting()
                                              && d.editorPort().running() == pedal ? 1 : 0, 1);

        // A project from before circuits: the version without the field.
        rewrite(dir, "Circuit Pedal", "Older Pedal", [](juce::var& root) {
            root.getDynamicObject()->setProperty("name", "Older Pedal");
            root["versions"][0].getDynamicObject()->removeProperty("circuits");
        });
        store.clearForTests();
        pg::Processor e;
        e.compiler().setSelfTesting(false);
        P.eq("circuits.older_opens", e.editorPort().openProject("Older Pedal", 0, why) ? 1 : 0, 1);
        e.settle();
        P.eq("circuits.older_plays_provisional", e.editorPort().draft().files == pedal && e.editorPort().status().ok
                                                     && e.editorPort().status().notes == provisional.notes && store.size() == 0
                                                     && e.compiler().selfTesting() ? 1 : 0, 1);
        store.clearForTests();
    }

    // PANEL
    {
        constexpr int last = 33;                                 // q34: the panel's own (isPanelDial)
        pg::Processor c;
        pg::EditorPort& pc = c.editorPort();
        const pg::Sources many = manyDials(last + 1);
        pc.setDraft({ many, 0 });
        pc.run(many);
        c.settle();
        P.eq("panel.runs", pc.status().ok && c.control(last).used && pg::isPanelDial(last) ? 1 : 0, 1);
        const auto turn = [&](float plain) {
            funkgui::ParamPort& port = *c.ports()[static_cast<std::size_t>(last)];
            port.beginGesture();
            port.setValue01(pg::normOf(c.control(last), plain));
            port.endGesture();
        };
        const auto value = [&] { return pg::plainOf(c.control(last), c.ports()[static_cast<std::size_t>(last)]->value01()); };
        turn(7.0f);
        pg::SavedVersion v;
        P.eq("panel.saved", pc.saveVersion("Panel Dials", v, why) && v.number == 1 ? 1 : 0, 1);
        const juce::var root = juce::JSON::parse(dir.getChildFile("Panel Dials.fmproject").loadFileAsString());
        bool inJson = false;
        if (const juce::Array<juce::var>* ds = root["versions"][0]["dials"].getArray())
            for (const juce::var& d : *ds)
                inJson = inJson || (d["name"].toString() == "q34" && std::fabs(static_cast<double>(d["value"]) - 7.0) < 1e-4);
        P.eq("panel.in_json", inJson ? 1 : 0, 1);
        turn(2.0f);
        P.eq("panel.move_noticed", pc.project().dialsEdited ? 1 : 0, 1);
        P.eq("panel.preset_saved", pc.savePreset("Two", why) ? 1 : 0, 1);
        P.eq("panel.open", pc.openProject("Panel Dials", 1, why) ? 1 : 0, 1);
        c.settle();
        P.near("panel.version_value", static_cast<double>(value()), 7.0, 1e-4);
        P.eq("panel.preset_applied", pc.applyPreset("Panel Dials", "Two", why) ? 1 : 0, 1);
        P.near("panel.preset_value", static_cast<double>(value()), 2.0, 1e-4);
        P.eq("panel.removed", pc.deleteProject("Panel Dials", why) ? 1 : 0, 1);
    }

    // ---- DETAIL: a project's versions, presets and info from the cache (PROJECTS', EXPORT's) ---------------------------
    {
        pg::Processor d;
        pg::EditorPort& pd = d.editorPort();
        const pg::Sources f = twoFiles();
        pd.setDraft({ f, 1 });
        pd.run(f);
        d.settle();
        std::string w;
        pg::SavedVersion v;
        const bool made = pd.saveVersion("Detail", v, w) && pd.setProjectInfo("Detail", { "Kept here.", "Probe", "", {}, {} }, w);
        const int parsed0 = ps::parses();
        const pg::ProjectDetail own = pd.projectPolled("Detail");
        P.eq("detail.written_here_no_read", made && own.exists && own.read && own.versions.size() == 1 && own.info.author == "Probe"
                                                && ps::parses() == parsed0 ? 1 : 0, 1);
        // Another writes it (an author of its own): as it was, the file to the Reader; once read, the new one.
        rewrite(dir, "Detail", "Detail", [](juce::var& root) {
            if (auto* info = root["info"].getDynamicObject())
                info->setProperty("author", "Elsewhere");
        });
        std::vector<std::string> unread;
        const std::optional<ps::Detail> stale = ps::detailCached("Detail", unread);
        P.eq("detail.other_as_it_was", stale && stale->read && stale->info.author == "Probe" && unread.size() == 1
                                           && ps::parses() == parsed0 ? 1 : 0, 1);
        const uint64_t seen = pd.projectsRead();
        (void)pd.projectPolled("Detail");                     // hands it to the Reader
        for (int k = 0; k < 2000 && pd.projectsRead() == seen; ++k)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        P.eq("detail.other_once_read", pd.projectPolled("Detail").info.author == "Elsewhere" ? 1 : 0, 1);
        P.eq("detail.none", !pd.projectPolled("No Such Project").exists ? 1 : 0, 1);
        const std::vector<pg::ProjectEntry> factory = pd.factoryProjects();
        P.eq("detail.factory", factory.empty() || (pd.projectPolled(factory.front().name).read
                                                    && !pd.projectPolled(factory.front().name).versions.empty()) ? 1 : 0, 1);
        P.eq("detail.removed", pd.deleteProject("Detail", w) ? 1 : 0, 1);
    }

    // ---- VERSION: one version's content off the asking thread (versionPolled; the Compare card's) --------------------
    {
        pg::Processor d;
        pg::EditorPort& pd = d.editorPort();
        pg::Sources f = twoFiles();
        pd.setDraft({ f, 1 });
        pd.run(f);
        d.settle();
        std::string w;
        pg::SavedVersion v;
        bool made = pd.saveVersion("Diffs", v, w);
        f[0].text += "// two\n";
        pd.setDraft({ f, 0 });
        made = made && pd.saveVersion("Diffs", v, w) && v.number == 2;
        const std::shared_ptr<ps::Reader> reader = ps::reader();
        const auto waitReader = [&] {
            for (int k = 0; k < 2000 && !reader->idle(); ++k)
                juce::Thread::sleep(5);
            return reader->idle();
        };
        const auto here = [p0 = ps::parses(), r0 = ps::readerParses()] { return (ps::parses() - p0) - (ps::readerParses() - r0); };
        const pg::VersionContent first = pd.versionPolled("Diffs", 1);
        P.eq("version.setup", made ? 1 : 0, 1);
        P.eq("version.not_read_yet", !first.read && !first.missing ? 1 : 0, 1);
        P.eq("version.reader_done", waitReader() ? 1 : 0, 1);
        const pg::VersionContent one = pd.versionPolled("Diffs", 1);
        P.eq("version.read", one.read && !one.missing && one.number == 1 && one.files == twoFiles() && !one.when.empty() ? 1 : 0, 1);
        bool texts = one.dials.size() == 2;
        for (const pg::ContentDial& cd : one.dials)
            texts = texts && !cd.text.empty();
        P.eq("version.dials", texts ? 1 : 0, 1);
        (void)pd.versionPolled("Diffs", 0);
        (void)waitReader();
        const pg::VersionContent newest = pd.versionPolled("Diffs", 0);
        P.eq("version.newest", newest.read && newest.number == 2 && newest.files[0].text.find("// two") != std::string::npos ? 1 : 0, 1);
        (void)pd.versionPolled("Diffs", 99);
        (void)waitReader();
        const pg::VersionContent gone = pd.versionPolled("Diffs", 99);
        P.eq("version.missing", gone.read && gone.missing && gone.files.empty() ? 1 : 0, 1);
        const pg::VersionContent none = pd.versionPolled("No Such Project", 1);
        P.eq("version.no_project", none.read && none.missing ? 1 : 0, 1);
        // The table keeps the newest kKeptVersions asked: 1, 0, 99, then 2, 3, ... (2's files, the others missing): 1 goes.
        for (int n = 2; n < static_cast<int>(ps::kKeptVersions); ++n)
        {
            (void)pd.versionPolled("Diffs", n);
            (void)waitReader();
        }
        P.eq("version.kept", ps::versionsKept() == ps::kKeptVersions ? 1 : 0, 1);
        // 0 first (a hit: the last asked now), then 1, which went; the Reader's read of 1 then drops 99, never 0.
        const bool zeroKept = pd.versionPolled("Diffs", 0).read;
        P.eq("version.oldest_dropped", zeroKept && !pd.versionPolled("Diffs", 1).read ? 1 : 0, 1);
        (void)waitReader();
        // Another rewrites it: asked again, as the file is now.
        rewrite(dir, "Diffs", "Diffs", [](juce::var& root) {
            if (auto* v0 = root["versions"][0].getDynamicObject())
                v0->setProperty("note", "rewritten elsewhere");
        });
        P.eq("version.rewritten_not_yet", !pd.versionPolled("Diffs", 1).read ? 1 : 0, 1);
        (void)waitReader();
        const pg::VersionContent again = pd.versionPolled("Diffs", 1);
        P.eq("version.rewritten_read", again.read && again.note == "rewritten elsewhere" ? 1 : 0, 1);
        P.eq("version.none_here", here(), 0);
        // Eight Compare cards (DiffCard's tick), each a project's two versions: every card asks for both its sides whenever
        // the Reader's revision moves.
        {
            struct Card
            {
                std::string project;
                uint64_t seen = 0;
                bool read[2] = { false, false };
            };
            std::vector<Card> cards;
            bool ready = true;
            for (int k = 0; k < 8; ++k)
            {
                cards.push_back({ "Card " + std::to_string(k), reader->revision() + 1 });
                for (int v1 = 1; v1 <= 2; ++v1)
                    ready = ready && ps::saveVersion(cards.back().project, { { "program.fm", "// " + std::to_string(v1) + "\n" } }, 0, {});
            }
            int rounds = 0;
            for (bool asked = true; asked && rounds < 40; ++rounds)
            {
                asked = false;
                for (Card& c : cards)
                    if (const uint64_t r = reader->revision(); r != c.seen)
                    {
                        c.seen = r;
                        asked = true;
                        for (int side = 0; side < 2; ++side)
                        {
                            std::vector<ps::VersionAsk> asks;
                            const std::optional<ps::VersionRead> v1 = ps::versionCached(c.project, side + 1, asks);
                            if (!asks.empty())
                                reader->requestVersions(asks);
                            c.read[side] = v1 && v1->read;
                        }
                    }
                (void)waitReader();
            }
            const bool all = std::all_of(cards.begin(), cards.end(), [](const Card& c) { return c.read[0] && c.read[1]; });
            std::printf("version: eight Compare cards rest after %d rounds, each side read: %d\n", rounds, all ? 1 : 0);
            P.eq("version.cards_settle", ready && all && rounds < 40 ? 1 : 0, 1);
            for (const Card& c : cards)
                (void)ps::remove(c.project);
        }
        const std::vector<pg::ProjectEntry> factory = pd.factoryProjects();
        const pg::VersionContent fv = factory.empty() ? pg::VersionContent{} : pd.versionPolled(factory.front().name, 0);
        P.eq("version.factory_at_once", factory.empty() || (fv.read && !fv.missing && !fv.files.empty()) ? 1 : 0, 1);
        const int parsed0 = ps::parses();
        const pg::VersionContent ed = pd.editorContent();
        P.eq("version.editor", ed.read && ed.editor && ed.files == pd.draft().files && ed.dials.size() == 2
                                   && ps::parses() == parsed0 ? 1 : 0, 1);
        // PREVIEW: a version's panel (previewPolled, package 04) reads it as versionPolled does: "reading" until the
        // Reader has it, then prepared and drawn; nothing parsed on the asking thread either way.
        {
            const auto there = [p0 = ps::parses(), r0 = ps::readerParses()] { return (ps::parses() - p0) - (ps::readerParses() - r0); };
            rewrite(dir, "Diffs", "Diffs", [](juce::var& root) {
                if (auto* v0 = root["versions"][0].getDynamicObject())
                    v0->setProperty("note", "rewritten for the preview");
            });
            const pg::PreviewState asked = pd.previewPolled("Diffs", 1, 0);
            P.eq("preview.reading", asked.status == pg::PreviewState::Status::reading ? 1 : 0, 1);
            (void)waitReader();
            const pg::PreviewState then = pd.previewPolled("Diffs", 1, 0);
            (void)d.previewsSettle(static_cast<double>(probe::kWorkWait.count()));
            const pg::PreviewState last = pd.previewPolled("Diffs", 1, 0);
            P.eq("preview.answered", then.status != pg::PreviewState::Status::reading
                                         && (last.status == pg::PreviewState::Status::ready || last.status == pg::PreviewState::Status::failed) ? 1 : 0, 1);
            P.eq("preview.none_here", there(), 0);
            // A project made elsewhere, its shader including files named by paths outside: its preview writes neither.
            {
                const juce::File outside = dir.getSiblingFile(dir.getFileName() + "-outside");
                const juce::File mine = outside.getChildFile("mine.sh"), fresh = outside.getChildFile("new").getChildFile("new.sh");
                const std::string was = "echo mine\n";
                const bool ready = outside.createDirectory() && mine.replaceWithData(was.data(), was.size());
                const auto fileVar = [](const std::string& name, const std::string& text) {
                    auto* o = new juce::DynamicObject();
                    o->setProperty("name", juce::String(name));
                    o->setProperty("text", juce::String(text));
                    return juce::var(o);
                };
                bool answered = true;
                for (const juce::File& target : { mine, fresh })
                {
                    const std::string path = target.getFullPathName().replaceCharacter('\\', '/').toStdString();
                    rewrite(dir, "Diffs", "Paths", [&](juce::var& root) {
                        if (juce::Array<juce::var>* fs = root["versions"][0]["files"].getArray())
                        {
                            fs->resize(1);
                            fs->add(fileVar("panel.gui", "column { shader \"a.sc\" }\n"));
                            fs->add(fileVar("a.sc", "#include \"" + path + "\"\nvoid main() { gl_FragColor = vec4(1.0, 0.0, 0.0, 1.0); }\n"));
                            fs->add(fileVar(path, "// not yours\n"));
                        }
                    });
                    pg::PreviewState got = pd.previewPolled("Paths", 1, 0);
                    for (int k = 0; k < 2000 && got.status == pg::PreviewState::Status::reading; ++k)
                    {
                        (void)waitReader();
                        (void)d.previewsSettle(static_cast<double>(probe::kWorkWait.count()));
                        got = pd.previewPolled("Paths", 1, 0);
                    }
                    answered = answered && got.status != pg::PreviewState::Status::reading;
                }
                P.eq("preview.paths_write_nothing", ready && answered && mine.loadFileAsString().toStdString() == was
                                                        && !fresh.getParentDirectory().exists() ? 1 : 0, 1);
                (void)pd.deleteProject("Paths", w);
                outside.deleteRecursively();
            }
            // A preview whose preparing throws (fminus/Failure.h's seam) fails in words, never left waiting; the next is
            // answered. (Planted once those asked for above are done: the thread that prepares them would meet it.)
            (void)d.previewsSettle(static_cast<double>(probe::kWorkWait.count()));
            const auto settled = [&](int number, int theme) {
                pg::PreviewState got = pd.previewPolled("Diffs", number, theme);
                for (int k = 0; k < 2000 && got.status == pg::PreviewState::Status::reading; ++k)
                {
                    (void)waitReader();
                    (void)d.previewsSettle(static_cast<double>(probe::kWorkWait.count()));
                    got = pd.previewPolled("Diffs", number, theme);
                }
                (void)d.previewsSettle(static_cast<double>(probe::kWorkWait.count()));
                return pd.previewPolled("Diffs", number, theme);
            };
            pg::failure::plant("preview", pg::failure::Kind::other);
            const pg::PreviewState thrown = settled(2, 1);
            const int fired = pg::failure::fired();
            pg::failure::unplant();
            const pg::PreviewState next = settled(1, 1);
            std::printf("preview thrown: fired %d, status %d, why: %s; the next: status %d\n", fired, static_cast<int>(thrown.status),
                        thrown.why.c_str(), static_cast<int>(next.status));
            P.eq("preview.thrown_fails", fired == 1 && thrown.status == pg::PreviewState::Status::failed
                                             && thrown.why == "the plugin itself failed while preparing it: an unknown error; this is "
                                                              "not a fault in your program" ? 1 : 0, 1);
            P.eq("preview.thrown_next", next.status == last.status ? 1 : 0, 1);
            // A job in flight (taken by the preview thread, not prepared yet: held there by the probes' gate) counts
            // as waiting and as not prepared, so previewsSettle waits for it; let go, it is prepared and drawn.
            d.setPreviewGate(true);
            pg::PreviewState held = pd.previewPolled("Diffs", 2, 0);
            for (int k = 0; k < 2000 && held.status == pg::PreviewState::Status::reading; ++k)
            {
                (void)waitReader();
                d.poll();
                held = pd.previewPolled("Diffs", 2, 0);
            }
            const auto gateUntil = std::chrono::steady_clock::now() + probe::kWorkWait;
            while (!d.previewGateHeld() && std::chrono::steady_clock::now() < gateUntil)
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            const bool inFlight = d.previewGateHeld();
            const bool waitingHeld = d.previewsWaiting();
            const std::size_t queuedHeld = d.previewsQueued(), toDrawHeld = d.previewsToDraw();
            const bool settledHeld = d.previewsSettle(0.2);
            std::printf("preview in flight: held %d, waiting %d, queued %zu, to draw %zu, settled %d\n", inFlight ? 1 : 0,
                        waitingHeld ? 1 : 0, queuedHeld, toDrawHeld, settledHeld ? 1 : 0);
            P.eq("preview.in_flight_counted", inFlight && waitingHeld && queuedHeld == 1 && toDrawHeld == 0 && !settledHeld ? 1 : 0, 1);
            d.setPreviewGate(false);
            const bool settledAfter = d.previewsSettle(static_cast<double>(probe::kWorkWait.count()));
            const pg::PreviewState landed = pd.previewPolled("Diffs", 2, 0);
            P.eq("preview.in_flight_lands", settledAfter && !d.previewsWaiting() && d.previewsQueued() == 0
                                                && (landed.status == pg::PreviewState::Status::ready
                                                    || landed.status == pg::PreviewState::Status::failed) ? 1 : 0, 1);
        }
        P.eq("version.removed", pd.deleteProject("Diffs", w) ? 1 : 0, 1);
    }

    // ---- ASYNC: the editor's save off the message thread (startSave) ---------------------------------------------------
    {
        // A large project: 40 versions of a program with a comment of 120 KB each (about 5 MB), written at once.
        const pg::Sources small = twoFiles();
        ps::Project big;
        big.name = "Large";
        for (int k = 1; k <= 40; ++k)
        {
            ps::Version v;
            v.number = k;
            v.savedMs = juce::Time::currentTimeMillis() - (40 - k) * 1000;
            v.note = k == 1 ? "first save" : "an edit";
            v.files = small;
            v.files[0].text += "// " + std::string(120000, static_cast<char>('a' + k % 26)) + "\n";
            big.versions.push_back(std::move(v));
        }
        std::string w;
        const std::optional<std::string> added = ps::add(std::move(big), &w);
        const juce::int64 bytes = dir.getChildFile("Large.fmproject").getSize();
        pg::Processor s;
        pg::EditorPort& port = s.editorPort();
        P.eq("async.setup", added == std::optional<std::string>("Large") && bytes > 4000000 && port.openProject("Large", 0, w) ? 1 : 0, 1);
        s.settle();
        const auto edit = [&](const std::string& line) {
            pg::Draft dr = port.draft();
            dr.files[0].text += line;
            port.setDraft(dr);
        };
        const auto versionsOnDisk = [&] {
            const std::optional<ps::Project> p = ps::load("Large");
            return p ? static_cast<int>(p->versions.size()) : -1;
        };
        // Its cost on the message thread against a save made there (saveVersion), each this thread's CPU time: the save
        // in flight takes what it keeps and nothing more.
        edit("// one\n");
        pg::SavedVersion v;
        double t0 = probe::threadMs();
        const bool sync = port.saveVersion("Large", v, w);
        const double syncMs = probe::threadMs() - t0;
        edit("// two\n");
        s.setSaveGate(true);                                  // held before the store's work, so that it shows
        const uint64_t done0 = port.saving().done;
        t0 = probe::threadMs();
        const bool started = port.startSave("Large", w);
        const double startMs = probe::threadMs() - t0;
        std::printf("async: a project of %.1f MB, saveVersion %.1f ms of the message thread's CPU, startSave %.2f ms\n",
                    static_cast<double>(bytes) / 1e6, syncMs, startMs);
        P.eq("async.sync_saved", sync && v.number == 41 ? 1 : 0, 1);
        P.le("async.message_thread_share", startMs, 0.1 * syncMs);
        const pg::SaveState inFlight = port.saving();
        P.eq("async.in_flight", started && inFlight.busy && inFlight.name == "Large" && inFlight.done == done0 ? 1 : 0, 1);
        s.poll();
        P.eq("async.nothing_written_yet", versionsOnDisk() == 41 && port.project().version == 41 && port.project().edited ? 1 : 0, 1);
        // One more asked for while it is in flight: it saves after it, what the editor has then.
        edit("// three\n");
        P.eq("async.second_waits", port.startSave("Large", w) && port.saving().busy && port.saving().done == done0 ? 1 : 0, 1);
        s.setSaveGate(false);
        s.settle();                                           // the first lands; the second starts
        s.settle();                                           // and lands
        const pg::SaveState after = port.saving();
        const std::optional<ps::Project> large = ps::load("Large");
        const bool both = large && large->versions.size() == 43 && large->latest().number == 43
                       && large->latest().files[0].text.find("// three") != std::string::npos
                       && large->versions[large->versions.size() - 2].files[0].text.find("// two") != std::string::npos
                       && large->versions[large->versions.size() - 2].files[0].text.find("// three") == std::string::npos;
        P.eq("async.both_saved_in_turn", both && after.done == done0 + 2 && !after.busy && after.ok && after.saved.number == 43 ? 1 : 0, 1);
        P.eq("async.open_now", port.project().name == "Large" && port.project().version == 43 && !port.project().edited ? 1 : 0, 1);
        // The same file as saveVersion's: a new project saved each way from the same state.
        pg::SavedVersion twin;
        const bool twinA = port.saveVersion("Twin A", twin, w);
        P.eq("async.twin_b_started", twinA && port.startSave("Twin B", w) ? 1 : 0, 1);
        s.settle();
        const std::optional<ps::Project> ta = ps::load("Twin A"), tb = ps::load("Twin B");
        const bool same = ta && tb && ta->versions.size() == 1 && tb->versions.size() == 1 && ta->latest().files == tb->latest().files
                       && ta->latest().active == tb->latest().active && ta->latest().note == tb->latest().note
                       && ta->latest().dials.size() == tb->latest().dials.size() && ta->presets.size() == tb->presets.size()
                       && ta->latest().midi == tb->latest().midi && ta->latest().samples.size() == tb->latest().samples.size();
        bool dialsSame = same;
        for (std::size_t k = 0; dialsSame && k < ta->latest().dials.size(); ++k)
            dialsSame = ta->latest().dials[k].name == tb->latest().dials[k].name && ta->latest().dials[k].value == tb->latest().dials[k].value;
        P.eq("async.same_file", same && dialsSame && port.saving().saved.created ? 1 : 0, 1);
        // Another project opened while one is in flight: the version is saved, and the other stays open.
        edit("// four\n");
        s.setSaveGate(true);
        const bool four = port.startSave("Twin B", w);
        const bool opened = port.openProject("Twin A", 0, w);
        s.setSaveGate(false);
        s.settle();
        const std::optional<ps::Project> tb2 = ps::load("Twin B");
        P.eq("async.other_opened_stays", four && opened && tb2 && tb2->versions.size() == 2 && port.project().name == "Twin A"
                                             && port.saving().ok ? 1 : 0, 1);
        // A version added to another project (Large, about 5 MB) while a small one is open (PROJECTS' Add version): its
        // landing (the poll after the saver is done, alone) reads no file on the message thread and costs it under a
        // twentieth of saveVersion's CPU; Large is then the project open, the chats' owner its file's id.
        edit("// five\n");
        s.setSaveGate(true);
        const bool five = port.startSave("Large", w);
        s.setSaveGate(false);
        for (int k = 0; k < 5000 && !s.saveWritten(); ++k)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        const int parsed0 = ps::parses(), reader0 = ps::readerParses();
        t0 = probe::threadMs();
        s.poll();
        const double landMs = probe::threadMs() - t0;
        const int landParses = (ps::parses() - parsed0) - (ps::readerParses() - reader0);
        std::printf("async: Add version to the large project, its landing %.2f ms of the message thread's CPU, %d file(s) read there\n",
                    landMs, landParses);
        const std::optional<ps::Project> large5 = ps::load("Large");
        P.eq("async.add_version_saved", five && !port.saving().busy && port.saving().ok && large5 && large5->latest().number == 44
                                            && port.project().name == "Large" && port.project().version == 44
                                            && s.chatAgent().chatOwner() == large5->id ? 1 : 0, 1);
        P.eq("async.add_version_landing_reads_none", landParses, 0);
        P.le("async.add_version_landing_share", landMs, 0.05 * syncMs);
        // The version open opened again while a save is in flight (its edits thrown away): it stays open as opened, its
        // files not edited, the version saved all the same.
        const bool twinOpen = port.openProject("Twin A", 1, w);
        s.settle();
        edit("// six\n");
        s.setSaveGate(true);
        const bool six = port.startSave("Twin A", w);
        const bool reopened = port.openProject("Twin A", 1, w);
        s.setSaveGate(false);
        s.settle();
        const std::optional<ps::Project> ta2 = ps::load("Twin A");
        std::printf("async: Twin A v1 opened again mid-save: open v%d, %s\n", port.project().version,
                    port.project().edited ? "edited" : "not edited");
        P.eq("async.same_version_reopened_stays", twinOpen && six && reopened && ta2 && ta2->versions.size() == 2
                                                      && ta2->latest().files[0].text.find("// six") != std::string::npos
                                                      && port.project().name == "Twin A" && port.project().version == 1
                                                      && !port.project().edited
                                                      && port.draft().files[0].text.find("// six") == std::string::npos ? 1 : 0, 1);
        // A version opened and saved, and a preset saved of it, before its compile has landed: its own dials, never those
        // of the program that played before it; and a fresh start saved so: its defaults.
        {
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            const auto dialed = [](const std::string& params) {
                return pg::singleFile(pg::product::kIsInstrument
                    ? "module Voice\n{\n" + params + "    void start(float note, float velocity) {}\n"
                      "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n"
                    : "module Effect\n{\n" + params + "    void process(float* restrict left, float* restrict right, int n) {}\n};\n");
            };
            const std::string mix = "    param float mixed [[fminus::range(0, 10)]] [[fminus::default(3)]];\n",
                              tone = "    param float toned [[fminus::range(0, 10)]] [[fminus::default(4)]];\n";
            const pg::Sources one = dialed(mix), two = dialed(mix + tone);
            bool ok = ps::saveVersion("Turned", one, 0, { { "mixed", 8.0f } }, {}, {}, nullptr, &w).has_value()
                   && ps::saveVersion("Turned", two, 0, { { "mixed", 1.0f }, { "toned", 2.0f } }, {}, {}, nullptr, &w).has_value()
                   && qp.openProject("Turned", 2, w);
            q.settle();
            const auto at = [](const std::vector<ps::Dial>& dials, const std::string& name) {
                for (const ps::Dial& d : dials)
                    if (d.name == name)
                        return static_cast<double>(d.value);
                return -1.0;
            };
            ok = ok && qp.openProject("Turned", 1, w) && qp.savePreset("Early", w) && qp.startSave("Turned", w);
            q.settle();
            q.settle();
            const std::optional<ps::Project> turned = ps::load("Turned");
            const ps::Preset* early = turned ? turned->preset("Early") : nullptr;
            P.eq("async.opened_then_saved", ok && turned && turned->latest().number == 3 && turned->latest().files == one ? 1 : 0, 1);
            P.near("async.opened_then_saved_dial", turned ? at(turned->latest().dials, "mixed") : -1.0, 8.0, 1e-3);
            P.near("async.opened_then_preset_dial", early != nullptr ? at(early->dials, "mixed") : -1.0, 8.0, 1e-3);
            P.eq("async.opened_then_saved_only_its", turned && at(turned->latest().dials, "toned") == -1.0 && !qp.project().dialsEdited ? 1 : 0, 1);
            qp.startAfresh(two, "a probe's program");
            const bool fresh = qp.startSave("Fresh", w);
            q.settle();
            q.settle();
            const std::optional<ps::Project> made = ps::load("Fresh");
            P.near("async.fresh_saved_first", fresh && made ? at(made->latest().dials, "mixed") : -1.0, 3.0, 1e-3);
            P.near("async.fresh_saved_second", fresh && made ? at(made->latest().dials, "toned") : -1.0, 4.0, 1e-3);
            // A version opened, and an example started afresh, then RUN with a change before poll() saw either's compile:
            // the program that plays takes the version's own dials, and the defaults, never those of the one before.
            const auto runEdited = [&](const char* as) {
                pg::Draft more = qp.draft();
                more.files[0].text += "// run at once\n";
                qp.setDraft(more);
                qp.run(more.files);
                q.settle();
                q.poll();
                const bool kept = qp.running() == more.files && qp.startSave(as, w);
                q.settle();
                return kept ? ps::load(as) : std::optional<ps::Project>();
            };
            const bool wide = qp.openProject("Turned", 2, w);
            q.settle();
            q.poll();
            const bool back = wide && qp.openProject("Turned", 1, w);
            const std::optional<ps::Project> ranOpened = runEdited("Turned");
            P.near("async.opened_then_run_dial", back && ranOpened ? at(ranOpened->latest().dials, "mixed") : -1.0, 8.0, 1e-3);
            qp.startAfresh(two, "a probe's program");
            const std::optional<ps::Project> ranFresh = runEdited("Fresh");
            P.near("async.fresh_then_run_first", ranFresh ? at(ranFresh->latest().dials, "mixed") : -1.0, 3.0, 1e-3);
            P.near("async.fresh_then_run_second", ranFresh ? at(ranFresh->latest().dials, "toned") : -1.0, 4.0, 1e-3);
            for (const char* n : { "Turned", "Fresh" })
                (void)qp.deleteProject(n, w);
        }
        // A processor that goes while a save is in flight and one more was asked for: both saved, in turn.
        {
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            const auto qedit = [&](const std::string& line) {
                pg::Draft dr = qp.draft();
                dr.files[0].text += line;
                qp.setDraft(dr);
            };
            const bool qopen = qp.openProject("Twin B", 0, w);
            q.settle();
            qedit("// seven\n");
            q.setSaveGate(true);
            const bool first = qp.startSave("Twin B", w);
            qedit("// eight\n");
            const bool second = qp.startSave("Twin B", w) && qp.saving().busy;
            P.eq("async.close_setup", qopen && first && second ? 1 : 0, 1);
        }
        const std::optional<ps::Project> tb3 = ps::load("Twin B");
        const bool closed = tb3 && tb3->versions.size() == 4
                         && tb3->latest().files[0].text.find("// eight") != std::string::npos
                         && tb3->versions[2].files[0].text.find("// seven") != std::string::npos
                         && tb3->versions[2].files[0].text.find("// eight") == std::string::npos;
        P.eq("async.close_saves_both", closed ? 1 : 0, 1);
        // A save that throws on the saver's thread (fminus/Failure.h's seam): it fails in words, the project's file as it
        // was (nothing half-written), and the next save is taken as any.
        {
            const juce::File twinAFile = dir.getChildFile("Twin A.fmproject");
            juce::MemoryBlock fileBefore;
            (void)twinAFile.loadFileAsData(fileBefore);
            edit("// thrown\n");
            pg::failure::plant("save", pg::failure::Kind::runtime);
            const bool thrownStarted = port.startSave("Twin A", w);
            s.settle();
            const int saveFired = pg::failure::fired();
            pg::failure::unplant();
            const pg::SaveState failed = port.saving();
            juce::MemoryBlock fileAfter;
            (void)twinAFile.loadFileAsData(fileAfter);
            std::printf("async: a save that throws: %s\n", failed.why.c_str());
            P.eq("async.thrown_in_words", thrownStarted && saveFired == 1 && !failed.busy && !failed.ok
                                              && failed.why == "the plugin itself failed while saving the project: a planted failure; this is "
                                                               "not a fault in your program" ? 1 : 0, 1);
            P.eq("async.thrown_file_kept", fileAfter == fileBefore ? 1 : 0, 1);
            const bool nextStarted = port.startSave("Twin A", w);
            s.settle();
            const std::optional<ps::Project> ta3 = ps::load("Twin A");
            P.eq("async.thrown_next", nextStarted && port.saving().ok && ta3 && ta3->versions.size() == 3
                                          && ta3->latest().files[0].text.find("// thrown") != std::string::npos ? 1 : 0, 1);
        }
        for (const char* n : { "Large", "Twin A", "Twin B" })
            (void)port.deleteProject(n, w);
    }

    // ---- STATE: a save after, and beside, a state that loads ------------------------------------------------------------
    {
        // Two programs with a dial of one name between them, `body` a line of its method.
        const auto dialed = [](const std::string& params, const std::string& body) {
            return pg::singleFile(kInstrument
                ? "module Voice\n{\n" + params + "    void start(float note, float velocity) {}\n"
                  "    bool process(float* restrict left, float* restrict right, int n) { " + body + " return false; }\n};\n"
                : "module Effect\n{\n" + params + "    void process(float* restrict left, float* restrict right, int n) { " + body + " }\n};\n");
        };
        const std::string alpha = "    param float alpha [[fminus::range(0, 10)]] [[fminus::default(5)]];\n",
                          both = "    param float both [[fminus::range(0, 10)]] [[fminus::default(5)]];\n",
                          beta = "    param float beta [[fminus::range(0, 10)]] [[fminus::default(5)]];\n";
        const pg::Sources states = dialed(alpha + both, "left[0] += 0;"), plays = dialed(beta + both, "left[0] += 0;");
        const auto words = [](const std::vector<ps::Dial>& dials) {
            std::string out;
            for (const ps::Dial& d : dials)
                out += (out.empty() ? "" : ", ") + d.name + " " + std::to_string(static_cast<int>(std::lround(d.value * 100.0f)));
            return out;
        };
        std::string w;
        pg::SavedVersion v;
        juce::MemoryBlock state;
        {
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            qp.setDraft({ states, 0 });
            qp.run(states);
            q.settle();
            setDial(q, 0, 9.0f);
            setDial(q, 1, 8.0f);
            P.eq("state.setup", qp.saveVersion("Stated", v, w) && v.number == 1 ? 1 : 0, 1);
            q.getStateInformation(state);
        }
        const auto over = [&](pg::Processor& q, float first) {      // another program plays, its dials at 1 and 2
            q.editorPort().setDraft({ plays, 0 });
            q.editorPort().run(plays);
            q.settle();
            setDial(q, 0, first);
            setDial(q, 1, 2.0f);
            q.poll();
        };
        {
            // The same session where its program does not compile (another build's language).
            const auto broken = [](const juce::MemoryBlock& m) {
                const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(m.getData(), static_cast<int>(m.getSize()));
                const std::unique_ptr<juce::XmlElement> other = juce::parseXML(xml->toString().replace("left[0] +=", "nowhere[0] +="));
                juce::MemoryBlock out;
                juce::AudioProcessor::copyXmlToBinary(*other, out);
                return out;
            };
            const juce::MemoryBlock bad = broken(state);
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            over(q, 1.0f);
            q.setStateInformation(bad.getData(), static_cast<int>(bad.getSize()));
            q.settle();
            P.eq("state.not_compiled", !qp.status().ok && qp.project().name == "Stated" && qp.running() == plays ? 1 : 0, 1);
            const pg::VersionContent now = qp.editorContent();
            std::string shown;
            for (const auto& d : now.dials)
                shown += d.name + " ";
            const bool kept = qp.saveVersion("Stated", v, w);
            std::optional<ps::Project> p = ps::load("Stated");
            P.eq("state.dials_its_own", kept && p && p->latest().number == 2 && words(p->latest().dials) == "alpha 900, both 800" ? 1 : 0, 1);
            std::printf("state: saved after a state that did not compile: %s; the editor's content: %s\n",
                        p ? words(p->latest().dials).c_str() : "?", shown.c_str());
            P.eq("state.content_its_own", shown == "alpha both " ? 1 : 0, 1);
            P.eq("state.again_unchanged", qp.saveVersion("Stated", v, w) && v.unchanged ? 1 : 0, 1);
            const bool preset = qp.savePreset("Loaded", w);
            p = ps::load("Stated");
            const ps::Preset* pr = p ? p->preset("Loaded") : nullptr;
            P.eq("state.preset_its_own", preset && pr != nullptr && words(pr->dials) == "alpha 900, both 800" ? 1 : 0, 1);
            setDial(q, 0, 1.0f);
            setDial(q, 1, 3.0f);
            q.poll();
            const bool ab = qp.startAb("Stated", 0, 1, w);
            q.settle();
            qp.endAb();
            q.settle();
            q.poll();
            P.near("state.ab_leaves_its_dial", ab && qp.running() == plays ? static_cast<double>(dial(q, 0)) : -1.0, 1.0, 1e-3);
            P.near("state.ab_leaves_the_shared", ab ? static_cast<double>(dial(q, 1)) : -1.0, 3.0, 1e-3);
            // Its program edited and saved, not run: still its dials.
            pg::Draft d = qp.draft();
            d.files[0].text += "// edited\n";
            qp.setDraft(d);
            const bool more = qp.saveVersion("Stated", v, w);
            p = ps::load("Stated");
            P.eq("state.edited_its_own", more && p && p->latest().number == 3 && words(p->latest().dials) == "alpha 900, both 800" ? 1 : 0, 1);
            P.eq("state.gone", qp.deleteProject("Stated", w) ? 1 : 0, 1);
        }
        {
            P.eq("state.made_again", ps::saveVersion("Stated", states, 0, { { "alpha", 9.0f }, { "both", 8.0f } }, {}, {}, nullptr, &w) ? 1 : 0, 1);
            int during = 0, saves = 0;
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            for (int k = 0; k < 8; ++k)
            {
                over(q, 1.0f + 0.1f * static_cast<float>(k));
                qp.startAfresh(plays, "a probe's program");          // (no project open, and a fresh start's dials due)
                if (k % 2 != 0)
                    q.settle();
                std::atomic<bool> done{ false };
                std::thread host([&] {
                    q.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
                    done.store(true);
                });
                while (qp.project().name != "Stated" && !done.load())
                    std::this_thread::yield();
                bool more = true;
                while (more)
                {
                    more = !done.load();                             // once more when it is done
                    during += more ? 1 : 0;
                    saves += qp.saveVersion("Stated", v, w) ? 1 : 0;
                }
                host.join();
                q.settle();
            }
            const std::optional<ps::Project> p = ps::load("Stated");
            std::printf("state: %d saves, %d of them begun while a state loaded: %d version(s), the newest %s\n", saves, during,
                        p ? static_cast<int>(p->versions.size()) : -1, p ? words(p->latest().dials).c_str() : "?");
            P.ge("state.saved_while_loading", during, 1);
            P.eq("state.while_loading_unchanged", p ? static_cast<int>(p->versions.size()) : -1, 1);
            P.eq("state.done", qp.deleteProject("Stated", w) ? 1 : 0, 1);
        }
        const auto broken = [](const juce::MemoryBlock& m) {         // that session where its program does not compile
            const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(m.getData(), static_cast<int>(m.getSize()));
            const std::unique_ptr<juce::XmlElement> other = juce::parseXML(xml->toString().replace("left[0] +=", "nowhere[0] +="));
            juce::MemoryBlock out;
            juce::AudioProcessor::copyXmlToBinary(*other, out);
            return out;
        };
        const auto newest = [&](const char* name) {
            const std::optional<ps::Project> p = ps::load(name);
            return p ? std::to_string(p->latest().number) + ": " + words(p->latest().dials) : std::string("none");
        };
        {
            // A version whose program does not compile here, opened over one that plays on: its dials are its own still.
            const std::string gamma = "    param float gamma [[fminus::range(0, 10)]] [[fminus::default(5)]];\n";
            const pg::Sources wip = dialed(gamma + both, "nowhere[0] += 0;");
            P.eq("state.wip_made", ps::saveVersion("Wip", wip, 0, { { "gamma", 1.0f }, { "both", 3.0f } }, {}, {}, nullptr, &w)
                                       && ps::savePreset("Wip", "Soft", { { "gamma", 2.0f } }, 1, &w) ? 1 : 0, 1);
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            over(q, 6.0f);
            const bool open = qp.openProject("Wip", 0, w);
            q.settle();
            P.eq("state.version_not_compiled", open && !qp.status().ok && qp.running() == plays && !qp.project().dialsEdited ? 1 : 0, 1);
            P.eq("state.version_unchanged", qp.saveVersion("Wip", v, w) && v.unchanged && !qp.project().dialsEdited ? 1 : 0, 1);
            std::printf("state: a version that does not compile opened and saved: %s\n", newest("Wip").c_str());
            setDial(q, 1, 4.0f);                                     // a dial of the program that plays
            q.poll();
            pg::Draft d = qp.draft();
            d.files[0].text += "// edited\n";
            qp.setDraft(d);
            P.eq("state.version_edited_its_own", qp.saveVersion("Wip", v, w) && newest("Wip") == "2: gamma 100, both 300" ? 1 : 0, 1);
            const bool applied = qp.applyPreset("Wip", "Soft", w) && !qp.project().dialsEdited && !qp.presetCycle().edited;
            P.eq("state.version_with_a_preset", applied && qp.saveVersion("Wip", v, w) && newest("Wip") == "3: gamma 200, both 300" ? 1 : 0, 1);
            const bool ab = qp.startAb("Wip", 0, 1, w);
            q.settle();
            qp.endAb();
            q.settle();
            P.eq("state.version_after_an_ab", ab && qp.saveVersion("Wip", v, w) && v.unchanged ? 1 : 0, 1);
            // Put right and run: the dials in place are its own then.
            d.files = dialed(gamma + both, "left[0] += 0;");
            qp.setDraft(d);
            qp.run(d.files);
            q.settle();
            setDial(q, 0, 7.0f);
            setDial(q, 1, 8.0f);
            P.eq("state.version_put_right", qp.status().ok && qp.saveVersion("Wip", v, w) && newest("Wip") == "4: gamma 700, both 800" ? 1 : 0, 1);
            // Over a state whose program does not compile either: not that state's.
            const juce::MemoryBlock bad = broken(state);
            over(q, 6.0f);
            q.setStateInformation(bad.getData(), static_cast<int>(bad.getSize()));
            q.settle();
            const bool overBad = !qp.status().ok && qp.openProject("Wip", 1, w);
            q.settle();
            P.eq("state.version_over_a_state", overBad && qp.saveVersion("Wip", v, w) && newest("Wip") == "5: gamma 100, both 300" ? 1 : 0, 1);
            // One an A/B keeps, begun over the program that plays: its own, not those both sides were heard at.
            over(q, 6.0f);
            qp.startAfresh(plays, "a probe's program");
            q.settle();
            const bool kept = qp.startAb("Wip", 0, 1, w) && qp.keepAb(1, w);
            q.settle();
            P.eq("state.version_kept", kept && !qp.status().ok && qp.project().version == 1 && qp.saveVersion("Wip", v, w)
                                           && newest("Wip") == "5: gamma 100, both 300" ? 1 : 0, 1);
            P.eq("state.wip_gone", qp.deleteProject("Wip", w) ? 1 : 0, 1);
        }
        {
            // A host's thread loads a state of another project as a preset is written, and as one's dials go in.
            P.eq("state.small_made", ps::saveVersion("Small", plays, 0, { { "beta", 1.0f }, { "both", 2.0f } }, {}, {}, nullptr, &w)
                                         && ps::savePreset("Small", "Soft", { { "beta", 3.0f }, { "both", 4.0f } }, 1, &w)
                                         && ps::saveVersion("Stated", states, 0, { { "alpha", 9.0f }, { "both", 8.0f } }, {}, {}, nullptr, &w) ? 1 : 0, 1);
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            const auto stands = [&] {                                // the state's project, no preset applied, its dials as saved
                const pg::ProjectState s = qp.project();
                return s.name == "Stated" && s.preset.empty() && !s.dialsEdited;
            };
            bool tried = false;
            for (int k = 0; k < 8 && !tried; ++k)
            {
                (void)qp.openProject("Small", 0, w);
                q.settle();
                (void)qp.deletePreset("Small", "Bright", w);
                auto lock = std::make_unique<pg::files::FileLock>(pg::files::pathOf(ps::directory().getChildFile(ps::kLockFile).getFullPathName().toStdString()), 0);
                std::thread host([&] {
                    std::this_thread::sleep_for(std::chrono::milliseconds(40));
                    q.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
                    lock.reset();
                });
                tried = qp.savePreset("Bright", w);                  // waits for the lock (a try it did not wait in, or
                host.join();                                         // waited too long, is made again)
                q.settle();
                const std::optional<ps::Project> small = ps::load("Small");
                tried = tried && small && small->preset("Bright") != nullptr;
            }
            P.eq("state.preset_saved_as_it_loads", tried ? 1 : 0, 1);
            P.eq("state.preset_not_the_states", stands() ? 1 : 0, 1);

            struct Loads final : juce::AudioProcessorListener
            {
                std::function<void()> once;
                void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override
                {
                    if (const std::function<void()> f = std::exchange(once, {}))
                        f();
                }
                void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}
            } loads;
            (void)qp.openProject("Small", 0, w);
            q.settle();
            std::thread host;
            loads.once = [&] {                                       // (until its files are in: the rest may wait for this one)
                host = std::thread([&] { q.setStateInformation(state.getData(), static_cast<int>(state.getSize())); });
                for (int k = 0; k < 20000 && qp.project().name != "Stated"; ++k)
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            };
            q.addListener(&loads);
            const bool applied = qp.applyPreset("Small", "Soft", w);
            q.removeListener(&loads);
            const bool under = host.joinable();
            if (under)
                host.join();
            q.settle();
            P.eq("state.preset_applied_as_it_loads", applied && under && stands() ? 1 : 0, 1);
            P.eq("state.preset_projects_gone", qp.deleteProject("Stated", w) ? 1 : 0, 1);
        }
        {
            // A project opened while a load reads its own (a large file), the state's files the editor's already: the one
            // opened plays, at its own dials, whichever compiled last.
            pg::Sources large = states;
            for (int k = 0; k < 14; ++k)
            {
                std::string t = "// " + std::to_string(k) + "\n";
                while (t.size() < 240000)
                    t += "// a line of a long file that no include reaches, number " + std::to_string(t.size()) + "\n";
                large.push_back({ "f" + std::to_string(k) + ".fm", t });
            }
            P.eq("state.large_made", ps::saveVersion("Large", large, 0, { { "alpha", 9.0f }, { "both", 8.0f } }, {}, {}, nullptr, &w) ? 1 : 0, 1);
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            juce::MemoryBlock ofLarge;
            (void)qp.openProject("Large", 0, w);
            q.settle();
            q.getStateInformation(ofLarge);
            pg::Sources more = plays;
            more[0].text += "// run since\n";
            int ahead = 0, rounds = 0, plain = 0, right = 0;
            for (; rounds < 18 && (rounds < 6 || ahead < 3); ++rounds)
            {
                (void)qp.openProject("Small", 0, w);
                q.settle();
                std::atomic<bool> done{ false };
                std::thread host([&] {
                    q.setStateInformation(ofLarge.getData(), static_cast<int>(ofLarge.getSize()));
                    done.store(true);
                });
                while (qp.project().name != "Large" && !done.load())
                    std::this_thread::yield();
                const int what = rounds % 3;                         // the project; an example; the project, run with an edit
                if (what == 1)
                    qp.startAfresh(plays, "a probe's program");
                else
                    (void)qp.openProject("Small", 0, w);
                host.join();
                q.compiler().wait();
                ahead += qp.status().sources != plays ? 1 : 0;       // asked for ahead of the state's own compile
                if (what == 2)
                {
                    qp.setDraft({ more, 0 });
                    qp.run(more);
                }
                q.settle();
                plain += qp.running() == (what == 2 ? more : plays) && qp.draft().files == qp.running() ? 1 : 0;
                const float first = dial(q, 0), second = dial(q, 1);
                const auto at = [](float x, float want) { return std::fabs(x - want) < 1e-3f; };
                right += what == 1 ? qp.project().name.empty() && at(first, 5.0f) && at(second, 5.0f)
                                   : qp.project().name == "Small" && at(first, 1.0f) && at(second, 2.0f) && !qp.project().dialsEdited
                                         && (what == 2 || (qp.saveVersion("Small", v, w) && v.unchanged)) ? 1 : 0;
            }
            std::printf("state: a project opened, or an example started, as a load read its own: %d rounds, %d of them asked for "
                        "before the state's compile; Small's newest %s\n", rounds, ahead, newest("Small").c_str());
            P.ge("state.opened_before_its_compile", ahead, 1);
            P.eq("state.opened_beside_plays", plain, rounds);
            P.eq("state.opened_beside_at_its_dials", right, rounds);
            const auto during = [&](const std::function<void()>& then) {   // `then` once the state's files are the editor's
                std::atomic<bool> done{ false };
                std::thread host([&] {
                    q.setStateInformation(ofLarge.getData(), static_cast<int>(ofLarge.getSize()));
                    done.store(true);
                });
                while (qp.project().name != "Large" && !done.load())
                    std::this_thread::yield();
                then();
                host.join();
            };
            // Claude's open so: the project stays open, and the answer says it plays, or (the load's change of chat ending
            // the call first) that it stays.
            int opened = 0;
            for (int k = 0; k < 3; ++k)
            {
                (void)qp.openProject("Small", 0, w);
                q.settle();
                pg::ChatAgent::McpResult r;
                std::atomic<bool> back{ false };
                auto* args = new juce::DynamicObject();
                args->setProperty("action", "open");
                args->setProperty("name", "Small");
                args->setProperty("discard", true);
                const juce::var input(args);
                std::thread claude([&] {
                    r = q.chatAgent().mcpCall("projects", input);
                    back.store(true);
                });
                while (!q.claudeJobWaiting() && !back.load())
                    std::this_thread::yield();
                during([&] { q.poll(); });
                while (!back.load())
                {
                    q.poll();
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                claude.join();
                q.settle();
                juce::String said;                                   // (what changed since the last call comes first)
                for (int j = 0; j < r.content.size(); ++j)
                    said += r.content[j]["text"].toString();
                if (k == 0 || r.isError)
                    std::printf("state: Claude's open as a load read its own project: %s\n", said.toRawUTF8());
                opened += !r.isError && (said.contains("It compiled and plays") || said.contains("the project stays open"))
                              && qp.project().name == "Small" && qp.running() == plays
                              && std::fabs(dial(q, 0) - 1.0f) < 1e-3f ? 1 : 0;
            }
            P.eq("state.opened_beside_by_claude", opened, 3);
            // An A/B's Keep so: refused, the state's project the one open, its program playing.
            (void)qp.openProject("Small", 0, w);
            q.settle();
            const bool ab = qp.startAb("Small", 0, 1, w);
            q.settle();
            bool keeps = true;
            during([&] { keeps = qp.keepAb(1, w); });
            q.settle();
            P.eq("state.keep_beside_refused", ab && !keeps && !qp.ab().on && qp.project().name == "Large" && qp.running() == large ? 1 : 0, 1);
            P.eq("state.large_gone", qp.deleteProject("Large", w) && qp.deleteProject("Small", w) ? 1 : 0, 1);
        }
        {
            // Saves, and sessions saved, beside a load of a state with a sample and a MIDI mapping: each of the files, the
            // samples and the mappings of one or the other.
            P.eq("state.plain_made", ps::saveVersion("Plain", plays, 0, { { "beta", 1.0f }, { "both", 2.0f } }, {}, {}, nullptr, &w) ? 1 : 0, 1);
            std::string sound = "RIFF";
            const auto put = [&sound](uint32_t value, int bytes) {
                for (int k = 0; k < bytes; ++k)
                    sound += static_cast<char>((value >> (8 * k)) & 0xffu);
            };
            constexpr uint32_t kBytes = 2'000'000;                   // (its decoding a while, between the state's parts)
            put(36 + kBytes, 4);
            sound += "WAVEfmt ";
            put(16, 4), put(1, 2), put(1, 2), put(48000, 4), put(96000, 4), put(2, 2), put(16, 2);
            sound += "data";
            put(kBytes, 4);
            for (uint32_t k = 0; k < kBytes / 2; ++k)
                put(k * 7u, 2);
            const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
            juce::XmlElement* map = xml->createNewChildElement("MIDI")->createNewChildElement("MAP");
            map->setAttribute("dial", "alpha");
            map->setAttribute("channel", 1);
            map->setAttribute("cc", 74);
            juce::XmlElement* sample = xml->createNewChildElement("ASSETS")->createNewChildElement("ASSET");
            sample->setAttribute("name", "hit.wav");
            sample->setAttribute("data", juce::String(pg::assetfiles::toBase64(sound)));
            juce::MemoryBlock with;
            juce::AudioProcessor::copyXmlToBinary(*xml, with);
            pg::Processor q;
            pg::EditorPort& qp = q.editorPort();
            int saves = 0, sessions = 0, mixedSessions = 0;
            for (int k = 0; k < 10; ++k)
            {
                (void)qp.openProject("Plain", 1, w);
                q.settle();
                (void)qp.forgetAllMidi();
                std::atomic<bool> done{ false };
                std::thread host([&] {
                    q.setStateInformation(with.getData(), static_cast<int>(with.getSize()));
                    done.store(true);
                });
                while (!done.load() && qp.project().name == "Plain")
                    if (k % 2 == 0)
                        saves += qp.saveVersion("Plain", v, w) ? 1 : 0;
                    else
                    {
                        juce::MemoryBlock m;
                        q.getStateInformation(m);
                        const std::unique_ptr<juce::XmlElement> x = juce::AudioProcessor::getXmlFromBinary(m.getData(), static_cast<int>(m.getSize()));
                        const juce::XmlElement* program = x != nullptr ? x->getChildByName("PROGRAM") : nullptr;
                        const bool plainOne = program != nullptr && program->getStringAttribute("project") == "Plain";
                        ++sessions;
                        mixedSessions += program == nullptr || plainOne != (x->getChildByName("MIDI") == nullptr)
                                      || plainOne != (x->getChildByName("ASSETS") == nullptr) ? 1 : 0;
                    }
                host.join();
                q.settle();
            }
            int mixed = 0;
            const std::optional<ps::Project> p = ps::load("Plain");
            for (std::size_t k = 0; p && k < p->versions.size(); ++k)
            {
                const ps::Version& x = p->versions[k];
                const bool plainOne = x.files == plays;
                mixed += plainOne != x.midi.empty() || plainOne != x.samples.empty() ? 1 : 0;
            }
            std::printf("state: beside loads of a state with a sample and a mapping, %d saves (%d version(s), %d of two states) and "
                        "%d sessions (%d of two)\n", saves, p ? static_cast<int>(p->versions.size()) : -1, mixed, sessions, mixedSessions);
            P.ge("state.saved_beside_parts", std::min(saves, sessions), 1);
            P.eq("state.saves_whole", p ? mixed : -1, 0);
            P.eq("state.sessions_whole", mixedSessions, 0);
            P.eq("state.plain_gone", qp.deleteProject("Plain", w) ? 1 : 0, 1);
        }
    }

    // ---- NAMES, FULL, WHOLE, LARGE, LOCK, TWINS, CUT, UNREAD: what a write of the store leaves, whatever happens to it ------------
    {
        const auto pathOf = [](const juce::File& f) { return pg::files::pathOf(f.getFullPathName().toStdString()); };
        const auto bytesOf = [&](const juce::File& f) { return pg::files::readWhole(pathOf(f)).value_or(std::string()); };
        const auto beside = [&] { return dir.findChildFiles(juce::File::findFiles, false, "*.saving").size(); };
        const auto programAt = [](int k) {
            pg::Sources s = twoFiles();
            s[0].text += "// " + std::string(3000, static_cast<char>('a' + k % 26)) + std::to_string(k) + "\n";
            return s;
        };
        const auto save = [&](const std::string& name, int k, std::string* w = nullptr) {
            const std::optional<ps::Saved> s = ps::saveVersion(name, programAt(k), 0, {}, {}, {}, nullptr, w);
            return s ? s->number : 0;
        };
        const auto numberOf = [](const std::string& name) {
            const std::optional<ps::Project> p = ps::load(name);
            return p ? p->latest().number : 0;
        };
        const juce::File kept = dir.getChildFile("Kept.fmproject");
        std::string w;
        for (int k = 1; k <= 5; ++k)
            (void)save("Kept", k, &w);
        const std::string five = bytesOf(kept);
        P.eq("whole.setup", ps::load("Kept") && five.size() > 15000 && five.find('\r') == std::string::npos ? 1 : 0, 1);

        // NAMES
#if defined(__linux__)
        {
            const std::filesystem::path stray = std::filesystem::path(dir.getFullPathName().toStdString())
                                              / ("Id\xE9" "e \xE0 tester" + std::string(150, 'y') + ".fmproject");
            std::ofstream(stray) << "{}";
            const int number = save("Kept Beside", 1, &w), again = save("Kept Beside", 2, &w);
            int listed = 0;
            for (const ps::Entry& e : ps::list())
                listed += e.name == "Kept Beside" ? 1 : 0;
            P.eq("names.saved_beside_no_utf8", number == 1 && again == 2 && listed == 1 && std::filesystem::exists(stray) ? 1 : 0, 1);
            (void)ps::remove("Kept Beside");
            std::filesystem::remove(stray);
        }
#else
        probe::skip(P, "names.saved_beside_no_utf8", "a file's name is Unicode on this system");
#endif
        {
            const juce::File itself = dir.getChildFile("Aux.fmproject"), other = dir.getChildFile("Aux_.fmproject");
            const int number = save("Aux", 1, &w), again = save("Aux", 2, &w);
            // Looked for in the listing: Windows says that a device is there, asked for by its path.
            const auto listed = [](const std::string& name) {
                const std::vector<ps::Entry> all = ps::list();
                return std::count_if(all.begin(), all.end(), [&](const ps::Entry& e) { return e.name == name; });
            };
            P.eq("names.device_saved", number == 1 && again == 2 && numberOf("Aux_") == 2 && listed("Aux") == 0 && ps::projectName("aux") == "aux_"
                                               && ps::projectName("Con.2") == "Con_.2" && ps::projectName("Glass") == "Glass" ? 1 : 0, 1);
            std::optional<ps::Project> copy = ps::load("Aux_");
            if (copy)
                copy->name = "nul";
            const std::optional<std::string> added = copy ? ps::add(std::move(*copy), &w) : std::nullopt;
            P.eq("names.device_copied", added == std::optional<std::string>("nul_") && ps::remove("nul_") ? 1 : 0, 1);
#if !defined(_WIN32)
            (void)dir.getChildFile("Prn.fmpreset").replaceWithText("{ \"format\": \"funk-playground-preset\", \"kind\": \"" + juce::String(kInstrument ? "instrument" : "effect")
                                                                   + "\", \"files\": [{ \"name\": \"program.fm\", \"text\": \"// old\" }] }");
            P.eq("names.device_migrated", listed("Prn_") == 1 && numberOf("Prn_") == 1 && listed("Prn") == 0 && ps::remove("Prn_") ? 1 : 0, 1);
            const std::string sound = "RIFF, or what a file holds", hash = pg::assets::hashOf(sound);
            const auto replaced = [](std::string s, const std::string& from, const std::string& to) {
                for (std::size_t at = 0; (at = s.find(from, at)) != std::string::npos; at += to.size())
                    s.replace(at, from.size(), to);
                return s;
            };
            ps::Version v;
            v.files = { { "program.fm", "#include \"plain.fm\"\n#pragma sample s \"plain.wav\"\n#pragma sample t \"aux_.wav\"\n" }, { "plain.fm", "// lib\n" } };
            v.samples = { { "plain.wav", hash }, { "aux_.wav", hash } };
            (void)ps::addVersion("Aux_", v, { { hash, sound } }, 0, "", {}, nullptr, &w);
            const bool put = itself.replaceWithText(juce::String(replaced(bytesOf(other), "plain.", "aux.")));
            (void)ps::remove("Aux_");
            const auto there = listed("Aux");
            const std::optional<ps::Project> opened = ps::load("Aux");
            const ps::Version now = opened ? opened->latest() : ps::Version{};
            P.eq("names.device_opens", put && there == 1
                                           && now.files == pg::Sources{ { "program.fm", "#include \"aux_.fm\"\n#pragma sample s \"aux_-2.wav\"\n#pragma sample t \"aux_.wav\"\n" },
                                                                        { "aux_.fm", "// lib\n" } }
                                           && now.samples == std::vector<ps::SampleRef>{ { "aux_-2.wav", hash }, { "aux_.wav", hash } } && opened->sample(hash) != nullptr ? 1 : 0, 1);
            P.eq("names.device_itself", save("Aux", 4, &w) == 4 && numberOf("Aux") == 4 && !other.existsAsFile() && ps::remove("Aux") ? 1 : 0, 1);
#else
            (void)ps::remove("Aux_");
            for (const char* row : { "names.device_migrated", "names.device_opens", "names.device_itself" })
                probe::skip(P, row, "no disk here holds a file of a device's name");
#endif
        }

        // FULL
        if (const std::string no = probe::noFullDisk(); no.empty())
        {
            std::string presetWhy, viewWhy;
            int number = -1;
            bool preset = true, view = true;
            ps::View v;
            v.favourites = { "Kept", "Another Project" };
            const bool viewSet = ps::setView(v);
            ps::View more = v;
            more.folded = { "category:pad", "factory" };
            {
                const probe::FullDisk full(10000);           // more than nothing: the write is cut short
                number = save("Kept", 6, &w);
                preset = ps::savePreset("Kept", "Bright", {}, 5, &presetWhy);
            }
            {
                const probe::FullDisk full(40);
                view = ps::setView(more, &viewWhy);
            }
            std::printf("full: %s | %s | %s\n", w.c_str(), presetWhy.c_str(), viewWhy.c_str());
            P.eq("full.save_refused", number == 0 && w.find("cannot write") != std::string::npos ? 1 : 0, 1);
            P.eq("full.preset_refused", !preset && presetWhy.find("cannot write") != std::string::npos ? 1 : 0, 1);
            P.eq("full.project_kept", bytesOf(kept) == five && ps::load("Kept") && ps::load("Kept")->versions.size() == 5 ? 1 : 0, 1);
            P.eq("full.view_kept", viewSet && !view && !viewWhy.empty() && ps::view() == v
                                       && juce::JSON::parse(juce::String(bytesOf(dir.getChildFile(ps::kViewFile))))["favourites"].size() == 2 ? 1 : 0, 1);
            P.eq("full.nothing_beside", beside(), 0);
            P.eq("full.saves_after", save("Kept", 6, &w), 6);
        }
        else
            for (const char* row : { "full.save_refused", "full.preset_refused", "full.project_kept", "full.view_kept",
                                     "full.nothing_beside", "full.saves_after" })
                probe::skip(P, row, no);
        if (numberOf("Kept") == 0)
            (void)pg::files::write(pathOf(kept), five);      // (a row above failed: the rows below judge their own)

        // WHOLE
        {
            std::atomic<bool> stop{ false };
            std::atomic<int> looks{ 0 }, none{ 0 }, unlisted{ 0 };
            std::thread poller([&] {
                while (!stop.load())
                {
                    std::vector<std::string> unread;
                    none += ps::presetsCached("Kept", unread) ? 0 : 1;
                    const std::vector<ps::Entry> all = ps::listCached(unread);
                    unlisted += std::any_of(all.begin(), all.end(), [](const ps::Entry& e) { return e.name == "Kept"; }) ? 0 : 1;
                    ++looks;
                }
            });
            int saves = 0;
            for (int k = 0; k < 100; ++k)
                saves += ps::savePreset("Kept", "Moving", { { "level", static_cast<float>(k) } }, 1) ? 1 : 0;
            stop.store(true);
            poller.join();
            std::printf("whole: %d saves, %d looks: %d found no such project, %d listings lacked it\n", saves, looks.load(), none.load(),
                        unlisted.load());
            P.eq("whole.never_missing", saves == 100 && looks.load() > 0 && none.load() == 0 && unlisted.load() == 0 ? 1 : 0, 1);
        }

        // LARGE
        {
            const juce::int64 size = kept.getSize();
            const std::string was = bytesOf(kept);
            const int latest = numberOf("Kept");
            ps::setMaxBytesForTests(size + 1000);
            const int past = save("Kept", 7, &w);
            std::printf("large: %s\n", w.c_str());
            P.eq("large.save_refused", past == 0 && w.find("at most") != std::string::npos && w.find("delete older versions") != std::string::npos
                                           && bytesOf(kept) == was ? 1 : 0, 1);
            ps::setMaxBytesForTests(size - 5000);            // as a file an older build left past the cap
            const bool opens = ps::load("Kept").has_value();
            const bool preset = ps::savePreset("Kept", "One More", {}, 1, &w);
            const bool smaller = ps::removeVersion("Kept", latest, &w);
            P.eq("large.past_it_opens", opens && !preset && smaller && ps::load("Kept") && ps::load("Kept")->version(latest) == nullptr ? 1 : 0, 1);
            ps::setMaxBytesForTests(kept.getSize() / 2 - 1);
            const bool none = !ps::load("Kept", &w).has_value();
            P.eq("large.past_twice_no_project", none && w.find("too large") != std::string::npos ? 1 : 0, 1);
            ps::setMaxBytesForTests(0);
            P.eq("large.loads_again", ps::load("Kept") && save("Kept", 7, &w) > 0 ? 1 : 0, 1);
        }

        // LOCK
        {
            const juce::File lockFile = dir.getChildFile(ps::kLockFile);
            bool both = false;
            for (int go = 0; go < 8 && !both; ++go)
            {
                std::optional<ps::Project> p = ps::load("Kept");
                const int latest = p ? p->latest().number : 0;
                if (p)
                {
                    ps::Version v = p->latest();
                    v.number = latest + 1;
                    v.note = "another process's";
                    p->versions.push_back(std::move(v));
                }
                const std::string theirJson = p ? ps::toJson(*p) : std::string();
                int mine = 0;
                std::string mineWhy;
                auto theirs = std::make_unique<pg::files::FileLock>(pathOf(lockFile), 0);
                const auto t0 = std::chrono::steady_clock::now();
                std::thread saver([&] { mine = save("Kept", 8 + go, &mineWhy); });
                std::this_thread::sleep_for(std::chrono::milliseconds(60));
                const bool wrote = p && theirs->held() && pg::files::write(pathOf(kept), theirJson);
                theirs.reset();
                const auto held = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
                saver.join();
                const std::optional<ps::Project> now = ps::load("Kept");
                both = wrote && mine == latest + 2 && now && now->version(latest + 1) != nullptr
                    && now->version(latest + 1)->note == "another process's" && now->latest().number == latest + 2;
                // Refused, rightly, only when this thread was put aside while it held the lock: that try says nothing.
                const bool stalled = wrote && mine == 0 && held >= pg::files::kWaitMs / 2
                                  && mineWhy.find("another copy of the plugin") != std::string::npos;
                std::printf("lock: held %lld ms, the save v%d of %d%s\n", static_cast<long long>(held), mine, latest,
                            stalled ? " (stalled: again)" : "");
                if (!stalled)
                    break;
            }
            P.eq("lock.both_kept", both ? 1 : 0, 1);
            const std::string was = bytesOf(kept);
            std::string presetWhy, removeWhy;
            bool preset = true, removed = true;
            {
                const pg::files::FileLock theirs(pathOf(lockFile), 0);
                preset = ps::savePreset("Kept", "Late", {}, 1, &presetWhy);
                removed = ps::remove("Kept", &removeWhy);
            }
            std::printf("lock: %s\n", presetWhy.c_str());
            P.eq("lock.held_refused", !preset && !removed && presetWhy.find("another copy of the plugin") != std::string::npos
                                          && removeWhy == presetWhy && bytesOf(kept) == was ? 1 : 0, 1);
            lockFile.deleteFile();
            const bool made = lockFile.createDirectory();
            P.eq("lock.none_goes_on", made && ps::savePreset("Kept", "No Lock", {}, 1, &w) ? 1 : 0, 1);
            lockFile.deleteRecursively();
            // Into a folder that is not there yet: held by the save, as the file it makes says.
            const juce::File fresh = dir.getSiblingFile(dir.getFileName() + "-first");
            ps::setDirectoryForTests(fresh);
            const bool none = !fresh.exists();
            const bool first = ps::saveVersion("First", { { "program.fm", "x" } }, 0, {}).has_value();
            P.eq("lock.first_save_takes_it", none && first && fresh.getChildFile(ps::kLockFile).existsAsFile() ? 1 : 0, 1);
            ps::setDirectoryForTests(dir);
            fresh.deleteRecursively();

            // The view, whose lock is its own: another process stars a project as this one stars another: both stars are there.
            const juce::File vf = dir.getChildFile(ps::kViewFile);
            const std::filesystem::path viewLock = pathOf(dir.getChildFile(ps::kViewLockFile));
            bool stars = false;
            for (int go = 0; go < 8 && !stars; ++go)
            {
                ps::View v;
                v.favourites = { "Kept" };
                v.search = "round " + std::to_string(go);
                bool mine = ps::setView(v);
                auto theirs = std::make_unique<pg::files::FileLock>(viewLock, 0);
                const std::string theirText = juce::String(bytesOf(vf)).replace("\"Kept\"", "\"Kept\", \"Theirs\"").toStdString();
                const auto t0 = std::chrono::steady_clock::now();
                std::thread starrer([&] {
                    ps::View x = ps::view();
                    x.favourites.push_back("Mine");
                    mine = ps::setView(x) && mine;
                });
                std::this_thread::sleep_for(std::chrono::milliseconds(60));
                const bool wrote = theirs->held() && pg::files::write(pathOf(vf), theirText);
                theirs.reset();
                const auto held = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
                starrer.join();
                const ps::View now = ps::view();
                stars = wrote && mine && now.favourites == std::vector<std::string>{ "Kept", "Theirs", "Mine" } && now.search == v.search;
                std::printf("lock: the view held %lld ms, %zu stars\n", static_cast<long long>(held), now.favourites.size());
                if (mine || held < pg::files::kWaitMs / 2)
                    break;
            }
            P.eq("lock.view_both_stars", stars ? 1 : 0, 1);
            {
                const pg::files::FileLock theirs(viewLock, 0);
                std::string viewWhy;
                const bool set = ps::setView({}, &viewWhy);
                P.eq("lock.view_held_refused", !set && viewWhy.find("another copy of the plugin") != std::string::npos && ps::view().favourites.size() == 3 ? 1 : 0, 1);
            }
        }

        // LEFT
        {
            const auto put = [&](const char* name) {
                const juce::File f = dir.getChildFile(name);
                (void)f.replaceWithText("half a project");
                return f;
            };
            const char* const left[] = { ".Kept.fmproject.0123456789abcdef.saving", ".Gone.fmproject.00ff00ff00ff00ff.saving" };
            const juce::File others[] = { put(".Kept.saving"), put(".projects-view.json.0123456789abcdef.saving"),
                                          put(".Kept.fmproject.notes.saving"), put("Kept.fmproject.0123456789abcdef.saving") };
            const auto there = [&] { return dir.getChildFile(left[0]).exists() || dir.getChildFile(left[1]).exists(); };
            for (const char* name : left)
                (void)put(name);
            const bool goneAtSave = save("Another", 1) == 1 && !there();
            for (const char* name : left)
                (void)put(name);
            const bool goneAtDelete = ps::remove("Another") && !there();
            P.eq("left.removed", goneAtSave && goneAtDelete ? 1 : 0, 1);
            P.eq("left.others_stay", std::all_of(std::begin(others), std::end(others), [](const juce::File& f) { return f.exists(); }) ? 1 : 0, 1);
            // The view's own goes with the view's next write.
            ps::View v = ps::view();
            v.search = "left";
            P.eq("left.view_removed", ps::setView(v) && !others[1].exists() && others[0].exists() && others[2].exists() && others[3].exists() ? 1 : 0, 1);
            const juce::File lockFile = dir.getChildFile(ps::kLockFile);
            for (const char* name : left)
                (void)put(name);
            const bool noLock = lockFile.deleteFile() && lockFile.createDirectory();
            const bool alone = save("Another", 1) == 1;
            P.eq("left.kept_without_the_lock", noLock && alone && dir.getChildFile(left[0]).exists() && dir.getChildFile(left[1]).exists() ? 1 : 0, 1);
            lockFile.deleteRecursively();
            (void)ps::remove("Another");
            for (const juce::File& f : others)
                f.deleteFile();
        }

        // TWINS
        dir.getChildFile("case-probe").create();
        if (!dir.getChildFile("CASE-PROBE").exists())
        {
            (void)save("Bass", 1);
            (void)save("Bass", 2);
            (void)save("Low", 3);
            const juce::File upper = dir.getChildFile("Bass.fmproject"), lower = dir.getChildFile("bass.fmproject");
            const bool both = dir.getChildFile("Low.fmproject").moveFileTo(lower) && upper.existsAsFile();
            const std::string bass = bytesOf(upper);
            const std::optional<ps::Project> low = ps::load("bass");
            const int number = save("bass", 4);
            const std::optional<ps::Project> after = ps::load("bass");
            P.eq("twins.save_leaves_the_other", both && low && low->latest().files == programAt(3) && number == 2 && after
                                                    && after->versions.front().files == programAt(3) && bytesOf(upper) == bass ? 1 : 0, 1);
            P.eq("twins.delete_leaves_the_other", ps::remove("bass") && !lower.exists() && bytesOf(upper) == bass ? 1 : 0, 1);
            (void)ps::remove("Bass");
        }
        else
        {
            probe::skip(P, "twins.save_leaves_the_other", "this disk ignores case: two such files are one");
            probe::skip(P, "twins.delete_leaves_the_other", "this disk ignores case: two such files are one");
        }
        dir.getChildFile("case-probe").deleteFile();

        // CUT
        {
            ps::Project p;
            ps::Version one;
            one.number = 1;
            one.savedMs = juce::Time::currentTimeMillis();
            one.files = programAt(1);
            p.versions = { one };
            p.name = "Glass Bloom Over The Northern Harbour XY";   // 40 characters, a space where " 2" makes it cut
            const std::optional<std::string> first = ps::add(p), second = ps::add(p);
            std::vector<std::string> names;
            for (const ps::Entry& e : ps::list())
                names.push_back(e.name);
            std::printf("cut: \"%s\"\n", second.value_or("").c_str());
            P.eq("cut.name_is_listed", first && second && *first == p.name && *second != *first
                                           && std::find(names.begin(), names.end(), *second) != names.end() ? 1 : 0, 1);
            for (const std::optional<std::string>& n : { first, second })
                if (n)
                    (void)ps::remove(*n);
        }

        // UNREAD
        if (const std::string no = probe::noUnreadable(); no.empty())
        {
            const juce::File vf = dir.getChildFile(ps::kViewFile);
            ps::View v;
            v.favourites = { "Kept", "Another Project" };
            bool set = ps::setView(v);
            // Another process adds a star, and a scanner holds the file as this one looks.
            juce::String text = vf.loadFileAsString().replace("\"Another Project\"", "\"Another Project\", \"Third\"");
            set = set && vf.replaceWithText(text, false, false, "\n");
            std::string viewWhy;
            bool changed = true, same = false;
            {
                const probe::Unreadable held(pathOf(vf));
                same = ps::view() == v;
                ps::View folded = v;
                folded.folded = { "factory" };
                changed = ps::setView(folded, &viewWhy);
            }
            std::printf("unread: %s\n", viewWhy.c_str());
            P.eq("unread.view_kept", set && same && !changed && viewWhy.find("cannot read") != std::string::npos
                                         && ps::view().favourites.size() == 3 ? 1 : 0, 1);

            // Another process saves a version and a preset, and copies a project in, and a scanner holds both files.
            const auto entryOf = [](const std::vector<ps::Entry>& all, const std::string& name) {
                const auto it = std::find_if(all.begin(), all.end(), [&](const ps::Entry& e) { return e.name == name; });
                return it != all.end() ? std::optional<ps::Entry>(*it) : std::nullopt;
            };
            const auto was = entryOf(ps::list(), "Kept");
            std::optional<ps::Project> p = ps::load("Kept");
            const std::size_t presets = p ? p->presets.size() : 0;
            const juce::File newcomer = dir.getChildFile("Held Back.fmproject");
            if (p)
            {
                ps::Version next = p->latest();
                next.number += 1;
                p->versions.push_back(std::move(next));
                p->presets.push_back({ "Theirs", 1, 1, {} });
                (void)pg::files::write(pathOf(kept), ps::toJson(*p));
                (void)pg::files::write(pathOf(newcomer), ps::toJson(*p));
            }
            const int next = p ? p->latest().number : -1;
            const std::shared_ptr<ps::Reader> reader = ps::reader();
            const auto until = [](const auto& done) {
                const auto t0 = std::chrono::steady_clock::now();
                while (!done() && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(20))
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                return done();
            };
            std::string loadWhy;
            bool asWas = false, newUnlisted = false, notKept = false, asksAgain = false;
            {
                const probe::Unreadable held(pathOf(kept)), heldToo(pathOf(newcomer));
                const std::vector<ps::Entry> all = ps::list();
                std::vector<std::string> unread;
                const std::vector<ps::Entry> polled = ps::listCached(unread);
                const auto inList = entryOf(all, "Kept"), inPoll = entryOf(polled, "Kept");
                const auto pr = ps::presetsCached("Kept", unread);
                asWas = was && inList && inPoll && inList->latest == was->latest && inPoll->latest == was->latest && pr && pr->size() == presets
                     && !ps::load("Kept", &loadWhy);
                newUnlisted = !entryOf(all, "Held Back");
                const uint64_t revision = reader->revision();
                std::vector<ps::VersionAsk> asks;
                const auto first = ps::versionCached("Kept", next, asks);
                reader->request(unread);
                reader->requestVersions(asks);
                const bool idle = until([&] { return reader->idle(); });
                std::vector<ps::VersionAsk> asksAfter;
                const auto second = ps::versionCached("Kept", next, asksAfter);
                notKept = idle && unread.size() >= 2 && first && !first->read && second && !second->read && asksAfter.size() == 1;
                asksAgain = until([&] { return reader->revision() != revision; });
            }
            const std::vector<ps::Entry> all = ps::list();
            const auto now = entryOf(all, "Kept");
            const auto pr = ps::presetsOf("Kept");
            std::printf("unread: %s\n", loadWhy.c_str());
            P.eq("unread.project_as_it_was", asWas && loadWhy.find("cannot read") != std::string::npos ? 1 : 0, 1);
            P.eq("unread.project_listed_after", newUnlisted && now && now->latest == next && pr && pr->size() == presets + 1
                                                    && entryOf(all, "Held Back") ? 1 : 0, 1);
            P.eq("unread.reader_keeps_nothing", notKept ? 1 : 0, 1);
            P.eq("unread.reader_asks_again", asksAgain ? 1 : 0, 1);
            (void)ps::remove("Held Back");
        }
        else
            for (const char* row : { "unread.view_kept", "unread.project_as_it_was", "unread.project_listed_after",
                                     "unread.reader_keeps_nothing", "unread.reader_asks_again" })
                probe::skip(P, row, no);
        (void)ps::remove("Kept");
    }

    ps::setDirectoryForTests({});
    dir.deleteRecursively();
    return P.finish();
}
