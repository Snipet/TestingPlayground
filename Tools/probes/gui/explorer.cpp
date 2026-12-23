// PROBE name=gui.explorer timeout=180
//
// gui.explorer: the explorer at the editor's left (editor/Explorer.h), headless over a real Processor, to
// <build>/probe-out/:
//   gui.explorer.png         the default size: a program of two files (the second's errors marked), a library file
//                            added, two projects, the open one's two presets
//   gui.explorer.folded.png  folded away, the program's card wider, the button that opens it in its header
//   gui.explorer.paper.png   in PAPER
//   gui.explorer.small.png   the least size with the chat folded, scrolled to the end
//   gui.explorer.assets.png  ASSETS with three samples, the one the program reads ticked
//   gui.explorer.factory.png FACTORY open, a factory project open (its presets, no + to save one)
// and checks:
//   OPEN      open at first: its card at the left, the program's card after it and the chat's at the right, none
//             overlapping; the sections FILES, PRESETS, PROJECTS, LIBRARY and EXAMPLES; a row a tab, the shown one
//             marked; PRESETS, with no project open, says to save one
//   FILES     a click on a file's row shows its tab; a double click renames it (its tab's name being edited); the
//             header's + makes a new file (its name being edited); a row's cross closes a file with no text; a file
//             the last run's errors name has its mark, and loses it once the program compiles
//   LIBRARY   every library file, each category under its caption; a click adds one as a tab and the program
//             #includes it; its row is then ticked; a second click shows it, adding no tab
//   EXAMPLES  a click over the editor's changes asks first (a menu), then starts afresh from the example: its files
//             the only tabs, the project closed, and it runs
//   PROJECTS  the projects saved, each with its newest version, the one open marked; a click opens one (its files in
//             the editor); with the editor's files edited it asks first (a menu), and opens on the menu's choice only,
//             with no project open too (a program never saved);
//             the header's + opens PROJECTS to save
//   PRESETS   the presets of the project open, the one applied marked; a click applies one (its dial at once, no
//             compile); the header's + opens PROJECTS with a preset's name to save
//   FACTORY   the factory projects (plugin/Factory.h), folded at first (its header there); open, a row each, by its own
//             name; a click opens one (asking first over the editor's changes), its row marked; PRESETS then lists its
//             presets with no + (a factory project's stay as they are), and a preset's click applies it; PROJECTS'
//             + opens PROJECTS with the copy's name in its field (Save as mine), whose Save makes the user's own copy,
//             then open
//   POLL      the projects and the open one's presets are read again every 3 s: with nothing changed, no project's
//             file is read whole (ProjectStore's parses()) and the rows are not made again (Panel::explorerBuilds); a
//             preset this process saves shows at the next poll with no file read (the store kept what it wrote), the
//             rows made again once; one another process writes shows once the store's Reader has read the file on its
//             own thread, once for the listing and the presets both (none read on the message thread), the rows made
//             again once
//   FOLD      a section's header folds it (its rows gone) and opens it again; the chevron folds the explorer away (its
//             rows gone, the program's card wider by the explorer and its gap, the program's card's header holding the
//             button that opens it); the processor keeps it folded, and its state carries that to another processor;
//             the button opens it
//   PANEL     the PANEL view has no explorer and no button for it (the program's card from the left margin), the
//             session still keeping it open; the CODE view shows it again
//   A11Y      the explorer speaks as a list, its rows as buttons and its headers as toggles; a row pressed through
//             accessibility does what its click does; a screen reader moving over every item of the editor (a focus on
//             each) presses none: the files, the tab shown, the sections, the chat, the view and the project as they were
//   ASSETS    none at first, its header's + a chooser of WAV, AIFF and FLAC files, those chosen its rows (a name and
//             its length), a file dropped on the panel one more (its name tidied), the one the program that plays reads
//             ticked, its cross removing one, and a double-click on it one too, not the next that came under it; one on
//             the last sample's cross with FOLDER on leaves FOLDER's own cross, which comes up in its place, alone, and
//             one on that cross turns FOLDER off, its section still open
//   NARROW    at the least size with the chat open there is no room for it: it is away (still open in the session),
//             the program's card keeps kProgramMinW; its button folds the chat and shows it; the chat opened again,
//             away again; at the default size it shows
//   SCROLL    at the least size (the chat folded) the list is taller than its card: the wheel scrolls it
//   CIRCUIT   a netlist's rows (a .cir tab's, the library's) carry the circuit's icon, the program's its own
#include "FactorySet.h"
#include "Probe.h"
#include "Reader.h"

#include "editor/CodeAssist.h"
#include "editor/Explorer.h"
#include "editor/Panel.h"
#include "fminus/LibraryIncludes.h"
#include "plugin/EditorPort.h"
#include "plugin/ProjectStore.h"
#include "plugin/Processor.h"

#include "Examples.h"
#include "Library.h"
#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>
#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/prefs/UiPreferences.h>
#include <funkgui/widgets/TextEditor.h>

#include <juce_core/juce_core.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;
using S = pg::ui::ExplorerItem::Section;

namespace
{
    // A program that #includes lib.fm, which may be broken.
    std::string program()
    {
        if constexpr (pg::product::kIsInstrument)
            return "// Two Files: a program and its helper\n#include \"lib.fm\"\nmodule Voice\n{\n"
                   "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                   "    void start(float note, float v) {}\n"
                   "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n";
        else
            return "// Two Files: a program and its helper\n#include \"lib.fm\"\nmodule Effect\n{\n"
                   "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                   "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n            left[i] *= level[i];\n"
                   "            right[i] *= level[i];\n        }\n    }\n};\n";
    }

    // A mono 32-bit float WAV of `frames` frames at 48 kHz: a decaying tone.
    juce::File writeWav(const juce::File& dir, const char* name, int frames)
    {
        juce::MemoryOutputStream out;
        const auto u32 = [&](uint32_t v) { out.writeInt(static_cast<int>(v)); };
        const auto u16 = [&](uint16_t v) { out.writeShort(static_cast<short>(v)); };
        out.write("RIFF", 4);
        u32(36 + 4 * static_cast<uint32_t>(frames));
        out.write("WAVEfmt ", 8);
        u32(16);
        u16(3);
        u16(1);
        u32(48000);
        u32(48000 * 4);
        u16(4);
        u16(32);
        out.write("data", 4);
        u32(4 * static_cast<uint32_t>(frames));
        for (int i = 0; i < frames; ++i)
            out.writeFloat(static_cast<float>(0.5 * std::exp(-i / 2000.0) * std::sin(0.03 * i)));
        const juce::File f = dir.getChildFile(name);
        f.replaceWithData(out.getData(), out.getDataSize());
        return f;
    }

    const char* kGoodLib = "float twice(float x) { return x * 2.0f; }\n";
    const char* kBadLib = "float twice(float x) { return x * ; }\n";

    void writePng(funkgui::test::Probe& P, funkgui::HeadlessHost& host, const char* name)
    {
        const std::string path = probe::outPath(name);
        host.draw();
        P.eq(std::string(name) + ".written", host.writePng(path.c_str(), 2) ? 1 : 0, 1);
        std::printf("wrote %s\n", path.c_str());
    }

    void settleRun(pg::Processor& p, funkgui::HeadlessHost& host)
    {
        p.settle();
        host.tick(4);
        host.settle();
    }

    void clickAt(funkgui::HeadlessHost& host, const std::optional<funkgui::Point>& p)
    {
        if (p)
            host.click(p->x, p->y);
        host.tick(2);
        host.settle();
    }

    // A click on `where` (a row's or a header's centre) once the list is scrolled to show it (from the top, in steps,
    // when it is not in view), the scroll put back after. The sections above a row differ by machine (CLAUDE DESKTOP
    // shows its two rows while the MCP link listens, which it does where the sandbox's socket path fits the platform's
    // limit), so a row in view on one may be below the card on another.
    void clickInView(funkgui::HeadlessHost& host, pg::ui::ExplorerItem& ex,
                     const std::function<std::optional<funkgui::Point>()>& where)
    {
        const float was = ex.scroll();
        for (float y = 0.0f; !where() && y <= ex.contentHeight(); y += 40.0f)
        {
            ex.scrollTo(y);
            host.settle();
        }
        clickAt(host, where());
        ex.scrollTo(was);
        host.settle();
    }

    // The program's first dial, level, in its own units.
    float level(pg::Processor& p) { return pg::plainOf(p.control(0), p.getParameters()[0]->getValue()); }
    void setLevel(pg::Processor& p, float plain) { p.getParameters()[0]->setValueNotifyingHost(pg::normOf(p.control(0), plain)); }

    int find(const pg::ui::ExplorerItem& ex, S s, const std::string& label)
    {
        for (int i = 0; i < ex.rows(s); ++i)
            if (const auto* r = ex.row(s, i); r != nullptr && r->label == label)
                return i;
        return -1;
    }

    bool overlap(const funkgui::Rect& a, const funkgui::Rect& b)
    {
        return a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom();
    }
}

PROBE(gui, explorer)
{
    probe::useFactorySet();                          // the made-up factory set (a plugin has none until fetched)
    const funkgui::HeadlessGuiScope gui;
    funkgui::UiPreferences::get().setBackend(funkgui::UiPreferences::memoryBackend());   // never the user's file
    funkgui::UiPreferences::get().setTheme(0);
    const juce::File folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile(juce::String(pg::product::kEnvPrefix) + "gui-explorer-" + juce::String(juce::Time::currentTimeMillis()));
    folder.deleteRecursively();
    pg::projectstore::setDirectoryForTests(folder);

    pg::Processor processor;
    pg::EditorPort& port = processor.editorPort();
    pg::Draft d;
    d.files = { { "program.fm", program() }, { "lib.fm", kBadLib } };
    port.setDraft(d);
    port.run(d.files);
    processor.settle();

    pg::ui::Panel panel(processor.ports(), port);
    funkgui::HeadlessHost host(panel, 0, 2.0f);
    host.setZoom({ 100, 125, 150, 200 }, 100);
    host.settle();
    settleRun(processor, host);
    pg::ui::ExplorerItem& ex = panel.explorer();

    // ---- OPEN ----------------------------------------------------------------------------------------------------------
    P.eq("open.at_first", panel.explorerOpen() ? 1 : 0, 1);
    const funkgui::Rect card = panel.explorerCard(), program = panel.programCard(), chat = panel.chatCard();
    P.eq("open.left_of_program", card.right() <= program.x && program.right() <= chat.x ? 1 : 0, 1);
    P.eq("open.no_overlap", !overlap(card, program) && !overlap(program, chat) ? 1 : 0, 1);
    P.eq("open.files_rows", ex.rows(S::files), 2);
    P.eq("open.presets_say", ex.rows(S::presets) == 0 && ex.centreOfAction(S::presets) == std::nullopt ? 1 : 0, 1);
    P.eq("open.sections", ex.centreOfHeader(S::files) && ex.centreOfHeader(S::presets) && ex.centreOfHeader(S::projects)
                              && ex.centreOfHeader(S::library) && ex.rows(S::examples) > 0   // EXAMPLES under the library, out of view
                              ? 1 : 0, 1);
    P.eq("open.shown_marked", ex.row(S::files, panel.activeFile()) != nullptr && ex.row(S::files, panel.activeFile())->active
                                  ? 1 : 0, 1);
    P.eq("open.error_marked", ex.row(S::files, 1) != nullptr && ex.row(S::files, 1)->error && !ex.row(S::files, 0)->error
                                  ? 1 : 0, 1);

    // ---- FILES ---------------------------------------------------------------------------------------------------------
    clickAt(host, ex.centreOfRow(S::files, 1));
    P.eq("files.click_shows", panel.activeFile(), 1);
    P.eq("files.row_follows", ex.row(S::files, 1) != nullptr && ex.row(S::files, 1)->active ? 1 : 0, 1);
    // The library file fixed: the program compiles, and the mark goes.
    panel.editor().selectAll();
    panel.editor().insert(kGoodLib);
    panel.runNow();
    settleRun(processor, host);
    P.eq("files.error_gone", ex.row(S::files, 1) != nullptr && !ex.row(S::files, 1)->error ? 1 : 0, 1);
    if (const auto r = ex.centreOfRow(S::files, 0))
        host.doubleClick(r->x, r->y);
    host.settle();
    P.eq("files.double_click_renames", panel.renamingFile() && panel.activeFile() == 0 ? 1 : 0, 1);
    host.keys("escape");
    host.settle();
    const int before = panel.fileCount();
    clickAt(host, ex.centreOfAction(S::files));
    P.eq("files.plus_adds", panel.fileCount(), before + 1);
    P.eq("files.plus_renames", panel.renamingFile() ? 1 : 0, 1);
    P.eq("files.plus_row", ex.rows(S::files), before + 1);
    host.keys("escape");
    host.settle();
    // The new file is empty: its cross (shown under the pointer) closes it without asking.
    if (const auto r = ex.centreOfRow(S::files, before))
        host.move(r->x, r->y);
    host.settle();
    clickAt(host, ex.centreOfClose(S::files, before));
    P.eq("files.cross_closes", panel.fileCount(), before);
    P.eq("files.no_cross_on_program", ex.centreOfClose(S::files, 0).has_value() ? 0 : 1, 1);

    // ---- LIBRARY -------------------------------------------------------------------------------------------------------
    int libraryRows = 0, headings = 0;
    for (int i = 0; i < ex.rows(S::library); ++i)
        (ex.row(S::library, i)->heading ? headings : libraryRows) += 1;
    P.eq("library.every_file", libraryRows, static_cast<int64_t>(std::size(pg::kLibrary)));
    P.ge("library.captions", headings, 3);
    const std::string libName = pg::kLibrary[0].name;
    const int libRow = find(ex, S::library, libName);
    P.eq("library.unticked", libRow >= 0 && !ex.row(S::library, libRow)->marked ? 1 : 0, 1);
    ex.scrollTo(0.0f);
    host.settle();
    const int filesBefore = panel.fileCount();
    clickAt(host, ex.centreOfRow(S::library, libRow));
    P.eq("library.adds_tab", panel.fileCount(), filesBefore + 1);
    P.eq("library.included", port.draft().files[0].text.find("#include \"" + libName + "\"") != std::string::npos ? 1 : 0, 1);
    P.eq("library.ticked", ex.row(S::library, libRow) != nullptr && ex.row(S::library, libRow)->marked ? 1 : 0, 1);
    clickAt(host, ex.centreOfRow(S::files, 0));
    clickInView(host, ex, [&] { return ex.centreOfRow(S::library, libRow); });   // the added tab moved it down
    P.eq("library.again_shows", panel.fileCount() == filesBefore + 1 && panel.fileName(panel.activeFile()) == libName ? 1 : 0, 1);

    // ---- PROJECTS (two saved) and PRESETS (the open one's, two) ---------------------------------------------------------
    {
        std::string why;
        pg::SavedVersion saved;
        port.setDraft(panel.fileCount() > 0 ? port.draft() : d);
        P.eq("projects.saved", port.saveVersion("Alpha Pad", saved, why) && port.saveVersion("Beta Lead", saved, why) ? 1 : 0, 1);
        setLevel(processor, 0.2f);
        P.eq("presets.saved", port.savePreset("Soft", why) ? 1 : 0, 1);
        setLevel(processor, 0.9f);
        P.eq("presets.saved_two", port.savePreset("Wide", why) ? 1 : 0, 1);
    }
    host.tick(200);                                      // past the explorer's three seconds
    host.settle();
    P.eq("projects.rows", ex.rows(S::projects), 2);
    {
        const int beta = find(ex, S::projects, "Beta Lead");
        const pg::ui::ExplorerItem::Row* r = beta >= 0 ? ex.row(S::projects, beta) : nullptr;
        P.eq("projects.open_marked", r != nullptr && r->active && r->detail == "v1" ? 1 : 0, 1);
    }
    P.eq("presets.rows", ex.rows(S::presets), 2);
    {
        const int wide = find(ex, S::presets, "Wide");
        P.eq("presets.applied_marked", wide >= 0 && ex.row(S::presets, wide)->active ? 1 : 0, 1);
    }
    writePng(P, host, "gui.explorer.png");

    // ---- POLL: the lists read again every 3 s, a project's file read whole only when it changed, the rows made again
    // only when what they show changed ------------------------------------------------------------------------------------
    {
        const int parses0 = pg::projectstore::parses(), builds0 = panel.explorerBuilds();
        host.tick(400);                                  // 6.7 s: two polls
        P.eq("poll.still_reads_no_file", pg::projectstore::parses() - parses0, 0);
        P.eq("poll.still_rows_kept", panel.explorerBuilds() - builds0, 0);
        // This process saves a preset of the project open (the store's write, as another Panel's would): the store
        // keeps what it wrote, so the next poll reads no file and shows it, the rows made again once.
        const std::vector<pg::projectstore::Dial> dials{ { "level", 0.5f } };
        P.eq("poll.saved_here", pg::projectstore::savePreset("Beta Lead", "Third", dials, 1) ? 1 : 0, 1);
        const int parses1 = pg::projectstore::parses();
        host.tick(200);
        P.eq("poll.saved_reads_no_file", pg::projectstore::parses() - parses1, 0);
        P.eq("poll.saved_shown", ex.rows(S::presets) == 3 && find(ex, S::presets, "Third") >= 0 ? 1 : 0, 1);
        P.eq("poll.saved_rows_made_once", panel.explorerBuilds() - builds0, 1);
        // Another process writes the project open (a preset more in its file): the poll lists it as it was and reads
        // no file on the message thread; the store's Reader reads it on its own, once, and the poll that its revision
        // brings shows it, the rows made again once.
        {
            const juce::File f = folder.getChildFile("Beta Lead.fmproject");
            juce::var root = juce::JSON::parse(f.loadFileAsString());
            if (juce::Array<juce::var>* presets = root["presets"].getArray(); presets != nullptr && !presets->isEmpty())
            {
                juce::var copy = presets->getFirst().clone();
                copy.getDynamicObject()->setProperty("name", "Fourth");
                presets->add(copy);
            }
            f.replaceWithText(juce::JSON::toString(root));
        }
        const int parses2 = pg::projectstore::parses(), reader2 = pg::projectstore::readerParses();
        const int builds2 = panel.explorerBuilds();
        host.tick(200);
        for (int k = 0; k < 2000 && find(ex, S::presets, "Fourth") < 0; ++k)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            host.tick(1);
        }
        P.eq("poll.other_shown", ex.rows(S::presets) == 4 && find(ex, S::presets, "Fourth") >= 0 ? 1 : 0, 1);
        P.eq("poll.other_read_by_the_reader_once", pg::projectstore::parses() - parses2 == 1
                                                       && pg::projectstore::readerParses() - reader2 == 1 ? 1 : 0, 1);
        P.eq("poll.other_rows_made_once", panel.explorerBuilds() - builds2, 1);
        P.eq("poll.tidy", pg::projectstore::removePreset("Beta Lead", "Third") && pg::projectstore::removePreset("Beta Lead", "Fourth")
                              ? 1 : 0, 1);
        host.tick(200);
        P.eq("poll.tidy_shown", ex.rows(S::presets), 2);
    }
    {
        // A preset's click: its dial at once.
        clickAt(host, ex.centreOfRow(S::presets, find(ex, S::presets, "Soft")));
        host.settle();
        P.near("presets.applies", static_cast<double>(level(processor)), 0.2, 1e-4);
        P.eq("presets.applied", port.project().preset == "Soft" ? 1 : 0, 1);
        // Edited since: a project's click asks first; the menu's choice opens it.
        pg::ui::ExplorerItem::Row first = *ex.row(S::projects, find(ex, S::projects, "Alpha Pad"));
        panel.editor().setCaret(panel.editor().endPos());
        host.keys("return,/,/,space,e");
        host.settle();
        const int at = find(ex, S::projects, first.label);
        if (!ex.centreOfRow(S::projects, at))
            ex.scrollTo(ex.contentHeight());
        host.settle();
        clickAt(host, ex.centreOfRow(S::projects, at));
        const bool asked = host.pendingMenu() != nullptr;
        P.eq("projects.asks_when_edited", asked ? 1 : 0, 1);
        if (asked)
            host.chooseMenuItem(1);
        settleRun(processor, host);
        P.eq("projects.opened", port.project().name == first.label && port.project().version == 1 ? 1 : 0, 1);
        P.eq("projects.files_back", panel.editor().text().find("// e") == std::string::npos ? 1 : 0, 1);
        host.tick(10);
        host.settle();
        P.eq("presets.follow_the_project", ex.rows(S::presets) == 0 ? 1 : 0, 1);   // Alpha Pad has none
        clickAt(host, ex.centreOfAction(S::presets));
        P.eq("presets.plus_opens", panel.projectBrowser().isOpen() && panel.projectBrowser().presetMode() ? 1 : 0, 1);
        host.keys("escape");
        host.settle();
        clickAt(host, ex.centreOfAction(S::projects));
        P.eq("projects.plus_opens", panel.projectBrowser().isOpen() && !panel.projectBrowser().presetMode() ? 1 : 0, 1);
        host.keys("escape");
        host.settle();
    }

    // ---- FACTORY -------------------------------------------------------------------------------------------------------
    {
        const std::vector<pg::ProjectEntry> factory = port.factoryProjects();
        P.ge("factory.some", static_cast<double>(factory.size()), 1.0);
        ex.scrollTo(0.0f);
        host.settle();
        P.eq("factory.folded_at_first", !ex.sectionOpen(S::factory) && ex.centreOfHeader(S::factory).has_value()
                                            && !ex.centreOfRow(S::factory, 0).has_value() ? 1 : 0, 1);
        clickAt(host, ex.centreOfHeader(S::factory));
        P.eq("factory.opens_section", ex.sectionOpen(S::factory) ? 1 : 0, 1);
        P.eq("factory.rows", ex.rows(S::factory), static_cast<int64_t>(factory.size()));
        bool own = ex.rows(S::factory) == static_cast<int>(factory.size());
        for (int i = 0; own && i < ex.rows(S::factory); ++i)
            own = ex.row(S::factory, i)->label == pg::ownName(factory[static_cast<std::size_t>(i)].name)
               && ex.row(S::factory, i)->key == factory[static_cast<std::size_t>(i)].name;
        P.eq("factory.own_names", own ? 1 : 0, 1);
        const std::string openBefore = port.project().name;
        if (!factory.empty())
        {
            const std::string key = factory.front().name;
            if (!ex.centreOfRow(S::factory, 0))
                ex.scrollTo(ex.contentHeight());
            host.settle();
            clickAt(host, ex.centreOfRow(S::factory, 0));
            if (host.pendingMenu() != nullptr)
                host.chooseMenuItem(1);
            settleRun(processor, host);
            host.tick(10);
            host.settle();
            P.eq("factory.opened", port.project().name == key && port.project().version == 1 ? 1 : 0, 1);
            P.eq("factory.marked", ex.row(S::factory, 0) != nullptr && ex.row(S::factory, 0)->active ? 1 : 0, 1);
            P.eq("factory.presets_listed", ex.rows(S::presets), factory.front().presets);
            P.eq("factory.presets_no_plus", ex.centreOfAction(S::presets).has_value() ? 0 : 1, 1);
            ex.scrollTo(0.0f);
            host.settle();
            writePng(P, host, "gui.explorer.factory.png");
            if (factory.front().presets > 0)
            {
                const std::string name = ex.row(S::presets, 0)->key;
                clickAt(host, ex.centreOfRow(S::presets, 0));
                host.settle();
                P.eq("factory.preset_applies", port.project().preset == name ? 1 : 0, 1);
            }
            clickAt(host, ex.centreOfAction(S::projects));   // PROJECTS, its field the copy's name
            const std::string mine = pg::ownName(key);
            pg::ui::ProjectBrowser& browser = panel.projectBrowser();
            P.eq("factory.plus_names_copy", browser.isOpen() && browser.name() == mine && browser.saveLabel() == "Save as mine" ? 1 : 0, 1);
            const funkgui::Rect save = browser.places(static_cast<float>(pg::ui::kDefaultWidth), static_cast<float>(pg::ui::kDefaultHeight)).save;
            clickAt(host, funkgui::Point{ save.centreX(), save.centreY() });
            P.eq("factory.save_copies", !browser.isOpen() && port.project().name == mine && port.project().version == 1 ? 1 : 0, 1);
            std::string gone;
            P.eq("factory.copy_removed", port.deleteProject(mine, gone) ? 1 : 0, 1);
        }
        std::string why;
        P.eq("factory.project_back", port.openProject(openBefore, 0, why) ? 1 : 0, 1);
        settleRun(processor, host);
        ex.setSectionOpen(S::factory, false);
        host.settle();
    }

    // ---- EXAMPLES ------------------------------------------------------------------------------------------------------
    ex.scrollTo(0.0f);
    host.settle();
    ex.setSectionOpen(S::library, false);                // room for the examples in view
    ex.scrollTo(ex.contentHeight());                     // and at the end (CLAUDE DESKTOP above them when the link listens)
    host.settle();
    const std::string projectBefore = port.project().name;
    panel.editor().setCaret(panel.editor().endPos());     // a change, which the example would take away
    panel.editor().insert("\n// mine");
    host.tick(1);
    clickAt(host, ex.centreOfRow(S::examples, 1));
    P.eq("examples.asks_first", host.pendingMenu() != nullptr && host.chooseMenuItem(1) ? 1 : 0, 1);
    settleRun(processor, host);
    const pg::Sources exampleFiles = pg::withLibraryIncludes(pg::singleFile(pg::kExamples[1].source));
    P.eq("examples.loads", port.draft().files == exampleFiles && panel.fileCount() == static_cast<int>(exampleFiles.size())
                               ? 1 : 0, 1);
    P.eq("examples.closes_project", port.project().name.empty() ? 1 : 0, 1);
    P.eq("examples.runs", port.running() == exampleFiles ? 1 : 0, 1);
    // PROJECTS with no project open and a change nothing holds: a click asks, and opens on the menu's choice only.
    {
        panel.editor().setCaret(panel.editor().endPos());
        panel.editor().insert("\n// never saved");
        host.tick(1);
        const std::string mine = panel.editor().text();
        clickInView(host, ex, [&] { return ex.centreOfRow(S::projects, find(ex, S::projects, projectBefore)); });
        P.eq("projects.asks_with_none_open", host.pendingMenu() != nullptr && port.project().name.empty()
                                                 && panel.editor().text() == mine ? 1 : 0, 1);
        const bool chosen = host.pendingMenu() != nullptr && host.chooseMenuItem(1);
        settleRun(processor, host);
        P.eq("projects.then_opens", chosen && port.project().name == projectBefore ? 1 : 0, 1);
    }
    {
        std::string why;                                 // the project again, for the rows below (lib.fm's among them)
        P.eq("examples.project_back", port.openProject(projectBefore, 0, why) ? 1 : 0, 1);
        settleRun(processor, host);
    }
    ex.scrollTo(0.0f);                                   // the list from its top again

    // ---- FOLD ----------------------------------------------------------------------------------------------------------
    ex.setSectionOpen(S::library, true);
    host.settle();
    clickInView(host, ex, [&] { return ex.centreOfHeader(S::library); });
    P.eq("fold.section_closes", ex.sectionOpen(S::library) || ex.centreOfRow(S::library, 1).has_value() ? 0 : 1, 1);
    clickInView(host, ex, [&] { return ex.centreOfHeader(S::library); });
    P.eq("fold.section_opens", ex.sectionOpen(S::library) ? 1 : 0, 1);
    const float wideBefore = panel.programCard().w, explorerW = panel.explorerCard().w;
    const funkgui::Point chevron = panel.centreOfExplorerToggle();
    host.click(chevron.x, chevron.y);
    host.settle();
    P.eq("fold.folded", panel.explorerOpen() ? 0 : 1, 1);
    P.eq("fold.rows_gone", ex.shown() ? 0 : 1, 1);
    P.near("fold.program_wider", panel.programCard().w - wideBefore, explorerW + 12.0f, 0.5);
    P.eq("fold.card_gone", panel.explorerCard().w == 0.0f ? 1 : 0, 1);
    {
        const funkgui::Point b = panel.centreOfExplorerToggle();
        const funkgui::Rect pc = panel.programCard();
        P.eq("fold.button_in_header", pc.contains(b) && b.y < pc.y + 40.0f && b.x < pc.x + 40.0f ? 1 : 0, 1);
    }
    P.eq("fold.port_keeps", port.explorerOpen() ? 0 : 1, 1);
    writePng(P, host, "gui.explorer.folded.png");
    {
        juce::MemoryBlock state;
        processor.getStateInformation(state);
        pg::Processor other;
        other.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        P.eq("fold.state_carries", other.editorPort().explorerOpen() ? 0 : 1, 1);
    }
    const funkgui::Point rail = panel.centreOfExplorerToggle();
    host.click(rail.x, rail.y);
    host.settle();
    P.eq("fold.button_opens", panel.explorerOpen() && ex.shown() ? 1 : 0, 1);

    // ---- PANEL ---------------------------------------------------------------------------------------------------------
    {
        const funkgui::Point to = panel.centreOfView(true);
        host.click(to.x, to.y);
        host.settle();
        P.eq("panel.view", panel.panelView() ? 1 : 0, 1);
        P.eq("panel.away", !panel.explorerShown() && !ex.shown() ? 1 : 0, 1);
        P.le("panel.card_from_margin", panel.programCard().x, 24.0f);
        int buttons = 0;
        for (const funkgui::A11yItem& it : host.accessibility())
            buttons += it.title == "Fold or open the explorer" ? 1 : 0;
        P.eq("panel.no_button", buttons, 0);
        P.eq("panel.still_open", port.explorerOpen() ? 1 : 0, 1);
        const funkgui::Point back = panel.centreOfView(false);
        host.click(back.x, back.y);
        host.settle();
        P.eq("panel.code_shows", !panel.panelView() && panel.explorerShown() && ex.shown() ? 1 : 0, 1);
    }

    // ---- A11Y ----------------------------------------------------------------------------------------------------------
    {
        const std::vector<funkgui::A11yItem> items = host.accessibility();
        int lists = 0, buttons = 0, toggles = 0;
        uint32_t fileButton = 0;
        for (const funkgui::A11yItem& it : items)
        {
            if (it.title == "Explorer" && it.role == funkgui::a11yrole::list)
                ++lists;
            if (it.title == "FILES" && it.role == funkgui::A11yRole::toggleButton)
                ++toggles;
            if (it.role == funkgui::A11yRole::button && it.title == "lib.fm")
                fileButton = it.id;
            buttons += it.role == funkgui::A11yRole::button && it.help.find("Shows this file") != std::string::npos ? 1 : 0;
        }
        P.eq("a11y.list", lists, 1);
        P.eq("a11y.header_toggle", toggles, 1);
        P.ge("a11y.file_buttons", buttons, 2);
        clickAt(host, ex.centreOfRow(S::files, 0));
        if (fileButton != 0)
            panel.a11yAction(fileButton, funkgui::A11yAction::press, 0.0);
        host.settle();
        P.eq("a11y.press_shows", fileButton != 0 && panel.fileName(panel.activeFile()) == "lib.fm" ? 1 : 0, 1);
        // What a press of each would change: the files and their tabs, the sections, the chat, the view, the project;
        // a card, a menu or a chooser opened.
        const auto now = [&] {
            std::string s = port.project().name + '|' + std::to_string(panel.activeFile()) + '|';
            for (const pg::SourceFile& f : port.draft().files)
                s += f.name + ':' + std::to_string(std::hash<std::string>{}(f.text)) + ' ';
            for (const S k : { S::files, S::presets, S::projects, S::library, S::examples })
                s += ' ' + std::to_string(ex.rows(k));
            s += panel.chatOpen() ? " chat" : "";
            s += panel.explorerOpen() ? " explorer" : "";
            s += panel.panelView() ? " panel" : "";
            s += panel.codePanelShown() ? " dials" : "";
            s += panel.codeAssist().findOpen() ? " find" : "";
            s += panel.renamingFile() ? " renaming" : "";
            s += panel.keyDialogOpen() || panel.settingsCard().isOpen() || panel.projectBrowser().isOpen() ? " card" : "";
            return s + ' ' + std::to_string(host.log.menuRequests) + ' ' + std::to_string(host.log.fileRequests);
        };
        const uint64_t runs = port.statusRevision();
        const std::string was = now();
        const int over = probe::focusEvery(host, panel);
        processor.settle();
        host.settle();
        std::printf("a11y: a focus on each of %d items\n  %s\n  %s\n", over, was.c_str(), now().c_str());
        P.ge("a11y.focused", over, 40);
        P.eq("a11y.focus_presses_nothing", now() == was && port.statusRevision() == runs ? 1 : 0, 1);
    }

    // ---- PAPER ---------------------------------------------------------------------------------------------------------
    {
        funkgui::UiPreferences::get().setTheme(1);
        pg::ui::Panel paper(processor.ports(), port);
        funkgui::HeadlessHost paperHost(paper, 1, 2.0f);
        paperHost.settle();
        writePng(P, paperHost, "gui.explorer.paper.png");
        funkgui::UiPreferences::get().setTheme(0);
    }

    // ---- NARROW --------------------------------------------------------------------------------------------------------
    {
        P.eq("narrow.least_size", host.resize(pg::ui::kMinWidth, pg::ui::kMinHeight) ? 1 : 0, 1);
        host.settle();
        P.eq("narrow.chat_open", panel.chatOpen() ? 1 : 0, 1);
        P.eq("narrow.still_open", panel.explorerOpen() ? 1 : 0, 1);
        P.eq("narrow.away", !panel.explorerShown() && !ex.shown() && panel.explorerCard().w == 0.0f ? 1 : 0, 1);
        P.ge("narrow.program_room", panel.programCard().w, 600.0f);
        const funkgui::Point r = panel.centreOfExplorerToggle();
        host.click(r.x, r.y);
        host.settle();
        P.eq("narrow.button_folds_chat", !panel.chatOpen() && panel.explorerShown() && ex.shown() ? 1 : 0, 1);
        P.ge("narrow.program_room_after", panel.programCard().w, 600.0f);
        panel.setChatOpen(true);
        host.settle();
        P.eq("narrow.chat_back_away", panel.explorerOpen() && !panel.explorerShown() ? 1 : 0, 1);
        const bool back = host.resize(pg::ui::kDefaultWidth, pg::ui::kDefaultHeight);
        host.settle();
        P.eq("narrow.default_shows", back && panel.explorerShown() ? 1 : 0, 1);
    }

    // ---- SCROLL --------------------------------------------------------------------------------------------------------
    {
        P.eq("scroll.least_size", host.resize(pg::ui::kMinWidth, pg::ui::kMinHeight) ? 1 : 0, 1);
        panel.setChatOpen(false);                    // the least width has room for the explorer beside the chat's rail
        host.settle();
        P.eq("scroll.shown", panel.explorerShown() ? 1 : 0, 1);
        P.ge("scroll.taller", ex.contentHeight(), ex.bounds().h + 1.0f);
        const float s0 = ex.scroll();
        host.wheel(ex.bounds().centreX(), ex.bounds().centreY(), -3.0f);
        host.settle();
        P.ge("scroll.wheel", ex.scroll() - s0, 20.0f);
        ex.scrollTo(ex.contentHeight());
        host.settle();
        writePng(P, host, "gui.explorer.small.png");
    }

    // ---- CIRCUIT: a netlist's rows carry the circuit's icon (a .cir file and the library's), a program file's not ------
    {
        const int lib = find(ex, S::library, "diodetone.cir");
        P.eq("circuit.library_icon", lib >= 0 && ex.row(S::library, lib)->icon == pg::ui::chat::Icon::circuit ? 1 : 0, 1);
        P.eq("circuit.added", panel.addLibraryFile("diodetone.cir") ? 1 : 0, 1);
        host.settle();
        const int file = find(ex, S::files, "diodetone.cir");
        P.eq("circuit.file_icon", file >= 0 && ex.row(S::files, file)->icon == pg::ui::chat::Icon::circuit ? 1 : 0, 1);
        P.eq("circuit.program_icon", ex.row(S::files, 0) != nullptr && ex.row(S::files, 0)->icon == pg::ui::chat::Icon::code ? 1 : 0, 1);
    }

    // ---- ASSETS: the program's samples ------------------------------------------------------------------------------
    {
        P.eq("assets.default_size", host.resize(pg::ui::kDefaultWidth, pg::ui::kDefaultHeight) || panel.width() == pg::ui::kDefaultWidth ? 1 : 0, 1);
        panel.setChatOpen(true);
        ex.scrollTo(0.0f);
        host.settle();
        (void)folder.createDirectory();
        const juce::File kick = writeWav(folder, "kick.wav", 9600), snare = writeWav(folder, "snare.wav", 4800),
                         hat = writeWav(folder, "Hat Open.wav", 2400);
        P.eq("assets.none", ex.rows(S::assets) == 0 && ex.centreOfAction(S::assets).has_value() ? 1 : 0, 1);
        clickAt(host, ex.centreOfAction(S::assets));
        const funkgui::FileRequest* asked = host.pendingFiles();
        P.eq("assets.chooser", asked != nullptr && asked->mode == funkgui::FileRequest::Mode::openMany
                                   && asked->pattern.find("*.flac") != std::string::npos ? 1 : 0, 1);
        P.eq("assets.chosen", host.returnFiles({ kick.getFullPathName().toStdString(), snare.getFullPathName().toStdString() }) ? 1 : 0, 1);
        host.tick(2);
        host.settle();
        P.eq("assets.rows", ex.rows(S::assets), 2);
        P.eq("assets.row_words", find(ex, S::assets, "kick.wav") == 0 && ex.row(S::assets, 0)->detail == "0.20 s" ? 1 : 0, 1);
        const funkgui::Rect pc = panel.programCard();
        P.eq("assets.drop", host.dropFiles({ hat.getFullPathName().toStdString() }, pc.centreX(), pc.centreY()) ? 1 : 0, 1);
        host.tick(2);
        host.settle();
        P.eq("assets.dropped", ex.rows(S::assets) == 3 && find(ex, S::assets, "Hat-Open.wav") == 2 ? 1 : 0, 1);
        // A program that reads kick.wav: its row ticked once it plays.
        std::string reads = "#include \"sample.fm\"\n#pragma sample kick \"kick.wav\"\n" + ::program();
        reads.insert(reads.find('{') + 1, "\n    Sample kick;");
        pg::Draft withSample;
        withSample.files = { { "program.fm", reads }, { "lib.fm", kGoodLib } };
        for (const pg::LibraryFile& f : pg::kLibrary)
            if (std::string(f.name) == "sample.fm")
                withSample.files.push_back({ "sample.fm", f.source });
        port.setDraft(withSample);
        port.run(withSample.files);
        settleRun(processor, host);
        P.eq("assets.compiles", processor.compiler().status().ok ? 1 : 0, 1);
        P.eq("assets.ticked", ex.row(S::assets, 0) != nullptr && ex.row(S::assets, 0)->marked
                                  && !ex.row(S::assets, 1)->marked ? 1 : 0, 1);
        writePng(P, host, "gui.explorer.assets.png");
        if (const auto r = ex.centreOfRow(S::assets, 1))
            host.move(r->x, r->y);
        host.settle();
        clickAt(host, ex.centreOfClose(S::assets, 1));
        P.eq("assets.cross_removes", ex.rows(S::assets) == 2 && find(ex, S::assets, "snare.wav") < 0 ? 1 : 0, 1);
        // A double-click, with the frames between its presses that bring what is under the row up.
        const auto twice = [&](const std::optional<funkgui::Point>& p) {
            if (!p)
                return;
            funkgui::PointerEvent e;
            e.x = p->x;
            e.y = p->y;
            panel.pointerMove(e);
            e.clicks = 1;
            panel.pointerDown(e);
            panel.pointerUp(e);
            host.tick(4);
            e.clicks = 2;
            panel.pointerDown(e);
            panel.pointerUp(e);
            panel.doubleClick(e);
            host.tick(4);
        };
        const std::optional<funkgui::Point> cross = ex.centreOfClose(S::assets, 0);
        twice(cross);
        P.eq("assets.double_click_removes_one", cross.has_value() && ex.rows(S::assets) == 1 && port.assets().size() == 1 ? 1 : 0, 1);
        // The last one's, with FOLDER on: its header's cross (Stop syncing) comes up in the row's place.
        std::string why;
        const bool two = port.addAssets({ snare.getFullPathName().toStdString() }, why) == 1 && port.setFolderSync(true, why);
        host.tick(4);
        host.settle();
        const std::optional<funkgui::Point> last = ex.centreOfClose(S::assets, 1);
        twice(last);
        const std::optional<funkgui::Point> stop = ex.centreOfAction(S::folder);
        P.eq("assets.folder_cross_under", two && last && stop && std::fabs(stop->x - last->x) < 11.0f && std::fabs(stop->y - last->y) < 11.0f ? 1 : 0, 1);
        P.eq("assets.double_click_keeps_folder", port.assets().size() == 1 && port.folder().on && ex.sectionOpen(S::folder) ? 1 : 0, 1);
        // FOLDER's own: off, once, and nothing of the header it leaves there.
        twice(stop);
        P.eq("assets.double_click_folder_off", !port.folder().on && ex.sectionOpen(S::folder) ? 1 : 0, 1);
    }

    pg::projectstore::setDirectoryForTests({});
    folder.deleteRecursively();
    return P.finish();
}
