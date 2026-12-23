// PROBE name=gui.dump timeout=240
//
// gui.dump: the editor's Panel, headless (funkgui::HeadlessHost: no window, no GPU), over a real Processor. It writes
// settled frames, rasterised on the CPU by FunkGui's SoftRaster at 2x, to <build>/probe-out/:
//   gui.dump.png         GRAPHITE (theme 0): the default program, its dials
//   gui.dump.paper.png   PAPER (theme 1)
//   gui.dump.error.png   a run with a syntax error: the status, the problem's line, the mark in the gutter
//   gui.dump.edited.png  after the EXAMPLES menu: another example, running, its dials
//   gui.dump.files.png   two files, the second shown, after a run whose error is in it: its tab's mark, the problem
//   gui.dump.dials.png   a program of sixteen dials, in two rows of eight; .dials.small.png at the least size;
//                        .dials.most.png the host's most (32), .dials.most.small.png at the least size; .dials.panel.png
//                        the most (64); at the least size .dials.panel.least.png folded into the bar under the code,
//                        .dials.panel.shown.png the bar's SHOW, .dials.panel.view.png the PANEL view
//   gui.dump.panel.png   the same dials in the sections its #pragma panel lines ask for; .panel.paper.png in PAPER,
//                        .panel.small.png at the least size
//   gui.dump.example.png the program Claude's instructions build from the library (ChatAgent::promptExample)
//   gui.dump.reset.png   EXAMPLES' Init over that program and its interface: Init alone, its dials, no interface
//   gui.dump.displays.png a program with every display and every dial style, audio flowing; .displays.paper.png
//   gui.dump.random.png  a program RANDOM made, running
//   gui.dump.projects.png PROJECTS: three projects, another than the open one chosen, its older version chosen;
//                        .projects.factory.png a factory project chosen in the FACTORY group
//   gui.dump.export.png  EXPORT: a project's info typed and chosen, the line that its chats never go with it;
//                        .export.factory.png a factory project's, read-only; .export.refused.png a file there already
//                        refused
//   gui.dump.frozen.png  the frozen copy playing: the snowflake left of the load in the top bar; .frozen.paper.png
//   gui.dump.recording.png the capture tool recording for Claude: REC, its seconds and two marks in the status bar,
//                        Mark beside them; .recording.paper.png
//   gui.dump.stopped.png a program that stopped as it played: the status, its message at process's line;
//                        .stopped.bounds.png one that wrote outside its array: the status, its message at the access
//   gui.dump.1x.png      the default program at 1x (a screen that is not Retina): the top bar's mark hinted for it
// and checks:
//   FRAME     the frame settles, every glyph is in the font, the editor shows the processor's draft (the first
//             example), and the dials are the program's parameters: one for each, the rest not shown
//   TOPBAR    the Settings gear left of the theme, at the default width and the least, no two of the top bar's
//             controls over each other; the gear opens the card (gui.dump.topbar.least.png)
//   MARK      the top bar's mark (editor/LogoMark.h, the product's kind's) at 2x and at 1x, and the 2x drawing at the
//             scales a zoom makes (1.25, 1.5, 2.5, 3): drawn under kLogoTag, an AREA column a pair of the wave's
//             points and one primitive for the caret. Hinted for 1x and 2x: the caret's stem with its edges on whole
//             device px (the 1x one's ends too), the crest's top and the trough's bottom on whole device px; the
//             effect's floor at least 3 px long, flat (points along it at the trough's depth), the instrument's trough
//             one point. And in the pixels (SoftRaster, a sample a pixel, as the GPU): beside each of those edges
//             at most 0.2 of the accent outside, at least 0.8 inside, nothing a pixel further; the bottom row solid
//             (0.8) for at least 3 px along the effect's floor, at most 2 px at the instrument's trough
//   TYPE      typed keys go to the editor, which has the caret when the panel opens; the processor's draft follows
//             the text; the status says the text is edited
//   RUN       Cmd-Return runs the text: the processor plays it, the status says it runs
//   MORE      five messages: the last of the list's four rows says one more
//   ERROR     a program with a syntax error on its line 3: the status counts one error, the problems list shows it
//             with its line, the editor marks that line (a line mark in its mark column, a squiggle), and the program
//             that played plays on; a click on the problem puts the caret on that line
//   EXAMPLES  the EXAMPLES button opens a menu of every example; choosing the second over the editor's changes (an
//             edited program, a second tab, every dial moved) asks first, and on the menu's choice starts afresh from
//             it, as a new instance from Init: its file the only tab, its text with no undo step and the caret at the
//             top, it runs, every dial at its default (an unused one at the parameter's own), nothing left to lose.
//             The panel shows the new program running, with its dials, as soon as the compile finishes, before the
//             processor's timer has taken it. Chosen again with nothing changed, it asks nothing
//   DIAL      a drag up on the first dial raises its parameter by a quarter for 60 px; a double-click returns it to
//             the program's default
//   FILES     the + adds a second tab, file2.fm, shown, its name edited in place: typed keys and Return rename it
//             (filters.fm), a name taken already is refused (the edit goes on) and Escape cancels; text typed goes to
//             that file; the program includes it and runs: both files play. An error in the included file: the
//             problem names it and its line, its tab has a mark and the gutter a mark only while it is shown; a click
//             on the problem shows that file with the caret on the line. A click on the first tab shows the program
//             again. The processor's draft has both files and the tab shown. The x of a file with text asks first (a
//             menu; dismissed, the file stays), and closing it shows the tab before; an empty file closes at once
//   ROWS      a program of sixteen dials shows them all, in order, in rows: two of eight at the default size and at
//             the least, one of sixteen on a wide panel, each row's dials evenly spaced, none overlapping another,
//             all of them in the left column (left of the chat's card) and under the problems list; the editor
//             gives up the second row's height. The host's most, 32: full size in three or four rows at the default
//             size, all small at the least, the same checks. The most, 64 (the host's 32 and the panel's own 32:
//             Controls.h): each shown, in order, the same checks at the default size. At the least size (eight small
//             rows would cover the editor, the tabs and the actions) folded into the bar under the code, the editor
//             keeping 120 px at least and the bar inside the card; SHOW shows the last rows, each under the editor
//             (80 px at least) and the problems list and over the bar, the first dial hidden and the bar saying how
//             many are shown; HIDE folds them again; the PANEL view has all 64 in eight rows, the same checks, each
//             under the actions and inside the card. Back to a program of fewer dials, one row again, and the
//             editor's height back
//   PANEL     the sixteen dials in five sections (#pragma panel): two rows of frames, as the row line asks, their
//             titles in order; each dial inside its section's frame, in its order; no frame over another, all in the
//             left column under the problems list; the rows of frames even (the shorter widened toward the longer);
//             the labels asked for (the dials' accessibility titles) and the small dials compact; at the least size
//             every dial is still inside its frame. A panel line that names no dial is a note in the problems list,
//             with its line, and the panel stands without it
//   LIBRARY   the LIBRARY button opens a menu of every library file under its category's heading; choosing one adds
//             it as a tab, shown, with the library's text, and the program #includes it after its description (an
//             edit Cmd-Z takes back in one step), and the program still runs; the processor's draft has it; chosen
//             again, it is ticked and shown, not added twice; with no room for another tab, the files the program
//             lacks are greyed
//   EXAMPLE   that program, its library files added through LIBRARY's path and its panel.gui in a tab of its own: it
//             runs with no note, its interface's every dial in a titled section. EXAMPLES' Init over it (asking first)
//             takes every tab but Init's away, the interface with them: Init's dials, no project open
//   DISPLAYS  a program with every display (meter, vu, led, number, scope; of the audio and of its fields) and every
//             dial style (vintage, fader, switch, buttons with options), coloured, and audio through the processor:
//             each item inside its section's frame; the meters show what the Engine measured (the output's peak in
//             dBFS within 0.3 dB, a field's value across its range), the light a field's brightness, the number a
//             field's value, the scope a trace of the output's amplitude; a click on a button chooses its value and
//             a click on the switch flips it (one host gesture each); a fader's drag raises its dial; the host shows
//             an option's name for the buttons' value. Another program run: until the audio thread takes it, its
//             light reads 0 (never the last program's first field), then its own value
//   RANDOM    a fresh start as EXAMPLES makes one: over the editor's changes it asks first, and on the menu's choice
//             a seed's program (fminus/Random.h) and its library files (the library's) are the only tabs, the program
//             shown and run with no note, no undo step back, nothing left to lose; the RANDOM button makes another,
//             asking nothing, which runs with no note; over sixteen tabs of other files, its own are all that is left
//   PROJECTS  (a folder of the probe's own) the PROJECTS pill opens the card, the program's title in its field; a name
//             typed and Return save the program and its dials as a new project: the card closes, the status says so,
//             the pill names it with its version; an edit makes it EDITED; Cmd-S saves version 2 (off the message
//             thread: held before the store's work, the status says SAVING MY PATCH..., the pill still EDITED:
//             gui.dump.saving.png), and again nothing new; two more projects; a preset saved in the one open (the card opened for a preset: its field "Preset
//             1"); opened again, the projects listed by name, the open one chosen with its versions and presets; another
//             project and its older version chosen, Open first asks (the files have changes no version holds), then
//             opens it: the text back, EDITED gone; Save under another project's name asks (Add version), then adds a
//             version to it; Delete asks, then deletes a project, and a version; a save of the editor's landing while
//             Delete asks leaves the question when it changes nothing the card shows, and withdraws it (saying the
//             save did) when it adds a version; Escape closes. FACTORY: the factory
//             projects' group on top, by name, the user's after it under UNCATEGORISED; a click on its header folds
//             it, choosing nothing, another opens it; one chosen (not the one open), its one version, the field left
//             at the project open's (Save version) with a line saying to open it first, Delete refused (it says so);
//             Up from the first stays, Down from the last skips UNCATEGORISED's header; Save then saves the program
//             open, no project of the factory one's name made. EXPORT (from Export...)
//             takes a description, an author, tags, a category and genres, asks where (a save chooser), writes the
//             package off the message thread (EditorPort::startExport: the card says so until it lands) and keeps the
//             info; the same path again refused in the refusal's words (an export never replaces a file), the file as
//             it was; the name suggested free where the chooser starts (one there: "My Patch 2.fmpack"), a chooser
//             cancelled writing nothing; a press on the card's edge keeps it, a double-click outside closes it and
//             reaches nothing under it; Import... (an open chooser) adds it as a project of its own, chosen; a factory
//             project's EXPORT is read-only (a click or a key changes none of its info), writes its package, and Done
//             closes it; a screen reader's toggle on Every version, each category and each genre ticks it, and again
//             unticks it
//   KEYS      Escape leaves the editor, after which Tab moves the focus ring (and no key reaches the text)
//   FROZEN    blocks played with no dial moving until the frozen copy plays (one wait; the freezer's delay a quarter
//             second): the top bar shows the snowflake (drawn, left of the load, clear of the CODE / PANEL switch, its
//             accessibility title saying what it means) and its load's text no longer says FROZEN
//   RECORD    the capture tool's recorder armed (as its arm arms it): before any block, REC waiting and Mark shown but
//             not taking a click; once blocks play, REC with the seconds recorded; Mark (a click) and Cmd-Shift-M mark
//             the moment (the status confirms "MARKED M2"), REC counts them, and the take keeps both, numbered in order,
//             each within a block of the samples played when it was made; Mark's accessibility title says what it
//             does; stopped (the take kept), the notice goes and Cmd-Shift-M is no key of the panel's
//   STOPPED   a program whose process never ends once it plays (its loop budget: Patch.h), run: once blocks play it
//             stops, the status says so and that the program before plays again, which the processor plays (its
//             files), and the problems list has the message at process's line; one that writes outside its array (its
//             bounds checks) the same, the status naming that, the message at the access's line and column; one with
//             none before it, then a RUN that does not compile: the status says nothing plays; one that stops after a
//             RUN that does not compile: that RUN's error stays listed, the status saying both
//   ALERTS    a program that writes NaN and 100: the output guard's words in the load's place, drawn clear of the CODE /
//             PANEL switch with the snowflake's room beside them, the whole words with the load for the footer, which
//             says them after a press on them only while they show (the snowflake's line alike, in FROZEN)
//   DRAW      unchanged frames (Panel.h), each frame as EditorHost runs one (a tick; a recording only when needsDraw();
//             a submit only when it differs from the last one: canvas/FrameCompare.h), at a calm editor's 12 Hz: idle,
//             nothing for most of a second, and over ten seconds at most one recording a second, none submitted; a
//             frame for each source of change, and quiet again after it: the pointer (a dial's hover eases in and out),
//             a host's automation of a dial, a key typed, a compile that finishes, a menu's answer (the host's
//             callback), each measured once the editor's own check while typing has landed (a change of its own); in
//             DISPLAYS a frame while the audio plays, and once it stops the displays settle and ask for none; in
//             PROJECTS the frame the status's notice runs out in
#include "FactorySet.h"
#include "Probe.h"
#include "Reader.h"

#include "editor/CodeAssist.h"
#include "editor/DisplayItem.h"
#include "editor/LogoMark.h"
#include "editor/Panel.h"
#include "editor/Theme.h"
#include "plugin/ProjectStore.h"
#include "fminus/LibraryIncludes.h"
#include "fminus/Random.h"
#include "plugin/ChatAgent.h"
#include "plugin/EditorPort.h"
#include "plugin/Processor.h"

#include "Examples.h"
#include "Library.h"
#include "Product.h"

#include <funkgui/canvas/FrameCompare.h>
#include <funkgui/canvas/Prim.h>
#include <funkgui/canvas/PrimList.h>
#include <funkgui/canvas/SoftRaster.h>
#include <funkgui/panel/HeadlessGuiScope.h>
#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/prefs/UiPreferences.h>
#include <funkgui/text/FontService.h>
#include <funkgui/widgets/TextEditor.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;

namespace
{
    int countTag(const funkgui::PrimList& frame, funkgui::Tag tag)
    {
        int n = 0;
        for (const funkgui::Prim& p : frame.prims)
            n += p.tag == tag ? 1 : 0;
        return n;
    }

    bool writePng(funkgui::test::Probe& P, funkgui::HeadlessHost& host, const char* name, const std::string& key)
    {
        const std::string path = probe::outPath(name);
        host.draw();                                            // writePng rasterises the last frame drawn
        const bool ok = host.writePng(path.c_str(), 2);
        P.eq(key + ".png_written", ok ? 1 : 0, 1);
        std::printf("wrote %s\n", path.c_str());
        return ok;
    }

    // A program of this plugin's kind with kMaxControls parameters, whose names are of a synthesizer's lengths.
    // A program of this plugin's kind with the first `count` of these parameters and no panel line.
    std::string dialsProgram(int count)
    {
        static_assert(pg::kMaxControls == 64, "the names below");
        const char* const names[] = { "shape",   "detune",   "sub",     "noise",  "cutoff", "resonance", "envamount", "keytrack",
                                      "lforate", "lfodepth", "attack",  "decay",  "sustain", "release",  "glide",     "level",
                                      "shape2",  "detune2",  "sub2",    "noise2", "cutoff2", "drive",    "fenvattack", "fenvdecay",
                                      "lfo2rate", "lfo2depth", "pan",   "spread", "chorus", "delaytime", "feedback",  "mix",
                                      // the panel's own (Controls.h's isPanelDial)
                                      "shape3",  "detune3",  "sub3",    "noise3", "cutoff3", "drive3",   "fenv3",     "keytrack3",
                                      "lfo3rate", "lfo3depth", "attack3", "decay3", "sustain3", "release3", "glide3",   "level3",
                                      "eqlow",   "eqmid",    "eqhigh",  "width",  "reverb", "size",      "damping",   "predelay",
                                      "crush",   "rate",     "bits",    "tilt",   "tune",   "octave",    "bend",      "trim" };
        std::string params;
        for (int k = 0; k < count && k < pg::kMaxControls; ++k)
            params += std::string("    param float ") + names[k] + " [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n";
        if constexpr (pg::product::kIsInstrument)
            return "module Voice\n{\n" + params + "    float note;\n    void start(float n, float v) { note = n; }\n"
                   "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n";
        else
            return "module Effect\n{\n" + params + "    void process(float* restrict left, float* restrict right, int n) {}\n};\n";
    }

    std::string sixteenDials() { return dialsProgram(16); }

    // sixteenDials() laid out in five sections, two rows, with labels and small dials; `extra` goes after the lines.
    std::string panelProgram(const std::string& extra = "")
    {
        return "#pragma panel section \"OSCILLATORS\" shape detune sub noise\n"
               "#pragma panel section \"FILTER\" cutoff resonance envamount keytrack\n"
               "#pragma panel section \"LFO\" lforate lfodepth\n"
               "#pragma panel row\n"
               "#pragma panel section \"ENVELOPE\" attack decay sustain release\n"
               "#pragma panel section \"OUTPUT\" glide level\n"
               "#pragma panel label envamount \"ENV AMT\"\n"
               "#pragma panel label lforate \"RATE\"\n"
               "#pragma panel label lfodepth \"DEPTH\"\n"
               "#pragma panel small sub noise keytrack glide\n"
               + extra + sixteenDials();
    }

    // The checks of a sectioned layout: `titles` in order and `rows` rows; each dial of `members` (slots by section)
    // inside its frame and in order; no two frames overlapping; all in the left column, under the problems list.
    void checkSections(funkgui::test::Probe& P, const std::string& key, const pg::ui::Panel& panel,
                       const std::vector<std::string>& titles, const std::vector<std::vector<int>>& members, int rows)
    {
        const pg::ui::DialsLayout& L = panel.dialsLayout();
        P.eq(key + ".sections", static_cast<int64_t>(L.sections.size()), static_cast<int64_t>(titles.size()));
        P.eq(key + ".rows", panel.dialRows(), rows);
        bool named = L.sections.size() == titles.size(), inside = true, ordered = true, apart = true, column = true;
        for (std::size_t k = 0; k < L.sections.size() && k < titles.size(); ++k)
        {
            named = named && L.sections[k].title == titles[k];
            const funkgui::Rect& f = L.sections[k].r;
            column = column && f.x >= 0.0f && f.right() <= panel.chatCard().x && f.bottom() <= panel.chatCard().bottom()
                  && f.y >= panel.centreOfProblem(3).y + 7.5f;
            for (std::size_t j = 0; j < k; ++j)
            {
                const funkgui::Rect& g = L.sections[j].r;
                apart = apart && (f.right() <= g.x || g.right() <= f.x || f.bottom() <= g.y || g.bottom() <= f.y);
            }
            if (k >= members.size())
                continue;
            float lastX = -1.0f, lastY = -1.0f;
            for (const int c : members[k])
            {
                const pg::ui::ItemPlace& d = L.dials[static_cast<std::size_t>(c)];
                const float w = d.small ? pg::ui::kSmallDialW : pg::ui::kDialW, h = d.small ? pg::ui::kSmallDialH : pg::ui::kDialH;
                inside = inside && d.x >= f.x && d.x + w <= f.right() && d.top >= f.y && d.top + h <= f.bottom();
                ordered = ordered && (d.top > lastY + 20.0f || (std::fabs(d.top - lastY) <= 20.0f && d.x > lastX));
                lastX = d.x;
                lastY = d.top;
            }
        }
        P.eq(key + ".titles_in_order", named ? 1 : 0, 1);
        P.eq(key + ".dials_inside_frames", inside ? 1 : 0, 1);
        P.eq(key + ".dials_in_order", ordered ? 1 : 0, 1);
        P.eq(key + ".frames_apart", apart ? 1 : 0, 1);
        P.eq(key + ".in_left_column", column ? 1 : 0, 1);
    }

    // The accessibility title of the dial at slot c.
    std::string dialTitle(const pg::ui::Panel& panel, int c)
    {
        std::vector<funkgui::A11yItem> items;
        panel.accessibility(items);
        const auto at = panel.centreOfDial(c);
        if (!at)
            return {};
        for (const funkgui::A11yItem& it : items)
            if (it.bounds.contains(*at))
                return it.title;
        return {};
    }

    // The dials shown, their centres in slot order.
    std::vector<funkgui::Point> shownDials(const pg::ui::Panel& panel)
    {
        std::vector<funkgui::Point> out;
        for (int c = 0; c < pg::kMaxControls; ++c)
            if (const auto at = panel.centreOfDial(c))
                out.push_back(*at);
        return out;
    }

    // The checks of a layout of `dials` (in slot order) in `rows` rows: the rows' count and their lengths, the order
    // (row by row, left to right), even spacing in each row, no two dials' cells (60 x 80) overlapping, every cell in
    // the left column and under the problems list.
    void checkRows(funkgui::test::Probe& P, const std::string& key, const pg::ui::Panel& panel,
                   const std::vector<funkgui::Point>& dials, int rows, bool small = false)
    {
        // funkgui::DialGeom's cells: primary, or compact
        const float kCellW = small ? 54.0f : 60.0f, kCellH = small ? 52.0f : 80.0f, kCentreY = small ? 20.0f : 34.0f;
        std::set<float> ys;
        for (const funkgui::Point& d : dials)
            ys.insert(d.y);
        P.eq(key + ".rows", static_cast<int64_t>(ys.size()), rows);
        P.eq(key + ".panel_rows", panel.dialRows(), rows);
        const std::size_t perRow = (dials.size() + static_cast<std::size_t>(rows) - 1) / static_cast<std::size_t>(rows);
        bool ordered = true, even = true, apart = true, inside = true;
        for (std::size_t k = 0; k < dials.size(); ++k)
        {
            const std::size_t row = k / perRow, col = k % perRow;
            if (col > 0)
            {
                ordered = ordered && dials[k].y == dials[k - 1].y && dials[k].x > dials[k - 1].x;
                if (col > 1)
                    even = even && std::fabs((dials[k].x - dials[k - 1].x) - (dials[k - 1].x - dials[k - 2].x)) < 0.01f;
            }
            else if (row > 0)
                ordered = ordered && dials[k].y > dials[k - 1].y;
            for (std::size_t j = 0; j < k; ++j)
                apart = apart && (std::fabs(dials[k].x - dials[j].x) >= kCellW || std::fabs(dials[k].y - dials[j].y) >= kCellH);
            const float left = dials[k].x - 0.5f * kCellW, top = dials[k].y - kCentreY;
            inside = inside && left >= 0.0f && left + kCellW <= panel.chatCard().x && top + kCellH <= panel.chatCard().bottom()
                  && top >= panel.centreOfProblem(3).y + 7.5f;          // the list's fourth row, its last
        }
        P.eq(key + ".in_order", ordered ? 1 : 0, 1);
        P.eq(key + ".evenly_spaced", even ? 1 : 0, 1);
        P.eq(key + ".none_overlap", apart ? 1 : 0, 1);
        P.eq(key + ".in_left_column", inside ? 1 : 0, 1);
    }

    // Types `text` (no commas) as the keys it takes.
    void typeText(funkgui::HeadlessHost& host, const std::string& text)
    {
        std::string spec;
        for (const char ch : text)
            spec += (spec.empty() ? "" : ",") + (ch == ' ' ? std::string("space") : std::string(1, ch));
        host.keys(spec.c_str());
    }

    // Whether every dial has a control in the interface (a .gui file's), each inside a titled section or page.
    bool everyDialTitled(const pg::PanelSpec& spec, const pg::Controls& controls, int& placed)
    {
        placed = 0;
        bool titled = !spec.gui.empty();
        for (const pg::GuiNode& n : spec.gui.nodes)
        {
            if (n.slot < 0)
                continue;
            placed += n.slot2 >= 0 ? 2 : 1;
            bool inTitled = false;
            for (int p = n.parent; p >= 0; p = spec.gui.nodes[static_cast<std::size_t>(p)].parent)
            {
                const pg::GuiNode& up = spec.gui.nodes[static_cast<std::size_t>(p)];
                if ((up.kind == pg::GuiKind::section || up.kind == pg::GuiKind::page) && !up.text.empty())
                    inTitled = true;
            }
            titled = titled && inTitled;
        }
        int used = 0;
        for (const pg::Control& c : controls)
            used += c.used ? 1 : 0;
        return titled && placed == used;
    }

    // Lets a run finish: the compiler, the processor's poll, the panel's next frames.
    void settleRun(pg::Processor& p, funkgui::HeadlessHost& host)
    {
        p.settle();
        host.tick(2);
        host.settle();
    }
}

PROBE(gui, dump)
{
    probe::useFactorySet();                          // the made-up factory set (a plugin has none until fetched)
    const funkgui::HeadlessGuiScope gui;
    funkgui::UiPreferences::get().setBackend(funkgui::UiPreferences::memoryBackend());   // never the user's file
    pg::Processor processor;
    pg::EditorPort& port = processor.editorPort();
    int params = 0;
    for (const pg::Control& c : port.controls())
        params += c.used ? 1 : 0;

    // FRAME, in both themes.
    for (const int theme : { 0, 1 })
    {
        const std::string tag = theme == 0 ? "graphite" : "paper";
        funkgui::UiPreferences::get().setTheme(theme);
        pg::ui::Panel panel(processor.ports(), port);
        funkgui::HeadlessHost host(panel, theme, 2.0f);
        host.setZoom({ 100, 125, 150, 200 }, 100);
        P.le(tag + ".settle_frames", host.settle(), 599.0);
        const funkgui::PrimList& frame = host.draw();
        P.eq(tag + ".missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
        const pg::Draft draft = port.draft();
        P.eq(tag + ".editor_shows_draft",
             panel.editor().text() == draft.files[static_cast<std::size_t>(draft.active)].text ? 1 : 0, 1);
        P.eq(tag + ".tabs_are_files", panel.fileCount(), static_cast<int64_t>(draft.files.size()));
        int dials = 0;
        for (int c = 0; c < pg::kMaxControls; ++c)
            dials += panel.centreOfDial(c).has_value() ? 1 : 0;
        P.eq(tag + ".dials_are_params", dials, params);
        writePng(P, host, theme == 0 ? "gui.dump.png" : "gui.dump.paper.png", tag);
    }

    // TOPBAR: the Settings gear left of the theme, at the default width and the least; no two of the top bar's
    // controls over each other (the mark, the project's pill, the window button, the Code / Panel switch, the gear,
    // the theme).
    for (const int w : { pg::ui::kDefaultWidth, pg::ui::kMinWidth })
    {
        const std::string tag = w == pg::ui::kMinWidth ? "topbar.least" : "topbar.default";
        pg::ui::Panel panel(processor.ports(), port);
        funkgui::HeadlessHost host(panel, 0, 2.0f);
        host.resize(w, pg::ui::kMinHeight);
        host.settle();
        std::vector<funkgui::A11yItem> items;
        panel.accessibility(items);
        std::vector<funkgui::A11yItem> bar;
        funkgui::Rect gear{}, theme{};
        for (const funkgui::A11yItem& it : items)
            if (it.visible && it.bounds.w > 0.0f && it.bounds.w < 500.0f && it.bounds.bottom() <= 60.0f)
            {
                bar.push_back(it);
                if (it.title == "Settings")
                    gear = it.bounds;
                if (it.title.rfind("Theme", 0) == 0)
                    theme = it.bounds;
            }
        bool apart = true;
        for (std::size_t i = 0; i < bar.size(); ++i)
            for (std::size_t j = 0; j < i; ++j)
            {
                const funkgui::Rect& a = bar[i].bounds;
                const funkgui::Rect& b = bar[j].bounds;
                if (a.x < b.right() && b.x < a.right() && a.y < b.bottom() && b.y < a.bottom())
                {
                    apart = false;
                    std::printf("%s: '%s' over '%s'\n", tag.c_str(), bar[i].title.c_str(), bar[j].title.c_str());
                }
            }
        std::printf("%s: %zu controls in the top bar, the gear at %.0f, the theme at %.0f\n", tag.c_str(), bar.size(),
                    static_cast<double>(gear.x), static_cast<double>(theme.x));
        P.eq(tag + ".gear_shown", gear.w > 0.0f ? 1 : 0, 1);
        P.eq(tag + ".gear_left_of_theme", gear.w > 0.0f && gear.right() <= theme.x ? 1 : 0, 1);
        P.eq(tag + ".apart", apart ? 1 : 0, 1);
        const funkgui::Point c = panel.centreOfSettings();
        host.click(c.x, c.y);
        host.settle();
        P.eq(tag + ".gear_opens_settings", panel.settingsCard().isOpen() ? 1 : 0, 1);
        if (w == pg::ui::kMinWidth)
        {
            host.keys("escape");
            host.settle();
            writePng(P, host, "gui.dump.topbar.least.png", tag);
        }
    }

    // MARK, at 2x and at 1x (its numbers, and its pixels: SoftRaster at one sample a pixel, as the GPU draws them),
    // and at the scales a zoom makes (the 2x drawing).
    for (const float dpi : { 2.0f, 1.0f, 1.25f, 1.5f, 2.5f, 3.0f })
    {
        char name[24];
        std::snprintf(name, sizeof name, "mark.%gx", static_cast<double>(dpi));
        const std::string tag = name;
        const bool hinted = dpi == 1.0f || dpi == 2.0f;
        funkgui::UiPreferences::get().setTheme(0);
        pg::ui::Panel panel(processor.ports(), port);
        funkgui::HeadlessHost host(panel, 0, dpi);
        host.settle();
        const funkgui::PrimList& frame = host.draw();
        namespace logo = pg::ui::logo;
        const bool inst = pg::product::kIsInstrument;
        const logo::Mark& m = logo::mark(inst, dpi);
        const logo::Mark& want = dpi == 1.0f ? (inst ? logo::kInstrument1x : logo::kEffect1x)
                                             : (inst ? logo::kInstrument2x : logo::kEffect2x);
        P.eq(tag + ".drawing", &m == &want ? 1 : 0, 1);                 // the 1x drawing at exactly 1, else the 2x
        P.eq(tag + ".prims", countTag(frame, pg::ui::kLogoTag), m.wave.n);   // a column a pair of points, the caret
        if (!hinted)
            continue;
        const logo::Strip& w = m.wave;
        const logo::Stem& st = m.caret;
        const auto whole = [dpi](float x) { return std::fabs(x * dpi - std::round(x * dpi)) < 1e-3f ? 1 : 0; };
        P.eq(tag + ".stem_left_whole", whole(st.x0), 1);
        P.eq(tag + ".stem_right_whole", whole(st.x1), 1);
        if (!st.round)
            P.eq(tag + ".stem_ends_whole", whole(st.y0) * whole(st.y1), 1);
        const int crest = static_cast<int>(std::min_element(w.tops, w.tops + w.n) - w.tops);
        const int trough = static_cast<int>(std::max_element(w.bottoms, w.bottoms + w.n) - w.bottoms);
        P.eq(tag + ".crest_top_whole", whole(w.tops[crest]), 1);
        P.eq(tag + ".trough_bottom_whole", whole(w.bottoms[trough]), 1);
        float floorL = 1e9f, floorR = -1e9f;
        int deepest = 0;
        for (int k = 0; k < w.n; ++k)
            if (w.bottoms[k] > w.bottoms[trough] - 1e-4f)
            {
                floorL = std::min(floorL, w.xs[k]);
                floorR = std::max(floorR, w.xs[k]);
                ++deepest;
            }
        if constexpr (pg::product::kIsInstrument)
            P.eq(tag + ".trough_points", deepest, 1);
        else
            P.ge(tag + ".floor_px", floorR - floorL, 3.0);

        // The pixels: each hinted edge shows FunkGui's crispest (about 0.16 outside, 0.84 inside), nothing past it.
        const funkgui::Image img = funkgui::rasterise(frame, funkgui::FontService::get().atlas(), 1);
        const funkgui::Point o = panel.markTile();
        const funkgui::Col acc = pg::ui::productTheme(funkgui::Theme::graphite()).accent;
        const auto at = [&](int x, int y, int ch) {
            if (x < 0 || y < 0 || x >= img.w || y >= img.h)
                return 0.0;
            const auto i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(img.w) + static_cast<std::size_t>(x)) * 4u;
            return static_cast<double>(img.rgba[i + static_cast<std::size_t>(ch)]);
        };
        // The device px holding the tile's point at x (or y) px from its corner at o.
        const auto dev = [&](float tileX, float o0) { return static_cast<int>(std::floor((o0 + tileX) * dpi + 1e-3f)); };
        const int gx = dev(13.0f, o.x), gy = dev(3.0f, o.y);           // the tile's own colour, clear of the mark
        const double ar[3] = { acc.r - at(gx, gy, 0), acc.g - at(gx, gy, 1), acc.b - at(gx, gy, 2) };
        const auto cover = [&](int x, int y) {
            double num = 0.0, den = 0.0;
            for (int ch = 0; ch < 3; ++ch)
            {
                num += (at(x, y, ch) - at(gx, gy, ch)) * ar[ch];
                den += ar[ch] * ar[ch];
            }
            return num / den;
        };
        const int sl = dev(st.x0, o.x), sr = dev(st.x1, o.x), sy = dev(0.5f * (st.y0 + st.y1), o.y);
        P.le(tag + ".stem_outside", std::max(cover(sl - 1, sy), cover(sr, sy)), 0.2);
        P.ge(tag + ".stem_inside", std::min(cover(sl, sy), cover(sr - 1, sy)), 0.8);
        P.le(tag + ".stem_clear", std::max(cover(sl - 2, sy), cover(sr + 1, sy)), 0.02);
        const int cx = dev(w.xs[crest] + 0.25f / dpi, o.x), ct = dev(w.tops[crest], o.y);
        P.le(tag + ".crest_outside", cover(cx, ct - 1), 0.2);
        P.ge(tag + ".crest_inside", cover(cx, ct), 0.8);
        P.le(tag + ".crest_clear", cover(cx, ct - 2), 0.02);
        const int tx = dev(w.xs[trough] + 0.25f / dpi, o.x), tb = dev(w.bottoms[trough], o.y);
        P.ge(tag + ".trough_inside", cover(tx, tb - 1), 0.8);
        P.le(tag + ".trough_outside", cover(tx, tb), 0.2);
        P.le(tag + ".trough_clear", cover(tx, tb + 1), 0.02);
        // The bottom row's solid run: the effect's floor at least 3 px, the instrument's round trough at most 2.
        int run = 0;
        for (int x = tx; cover(x, tb - 1) >= 0.8; --x)
            ++run;
        for (int x = tx + 1; cover(x, tb - 1) >= 0.8; ++x)
            ++run;
        if constexpr (pg::product::kIsInstrument)
            P.le(tag + ".trough_run_px", static_cast<double>(run) / static_cast<double>(dpi), 2.0);
        else
            P.ge(tag + ".floor_run_px", static_cast<double>(run) / static_cast<double>(dpi), 3.0);
        if (dpi == 1.0f)
            writePng(P, host, "gui.dump.1x.png", tag);
    }

    // DRAW: unchanged frames (Panel.h). A frame as EditorHost runs one: a tick, a recording only when needsDraw(), a
    // submit only when the recording differs from the last one submitted (canvas/FrameCompare.h).
    {
        funkgui::UiPreferences::get().setTheme(0);
        pg::ui::Panel panel(processor.ports(), port);
        funkgui::HeadlessHost host(panel, 0, 2.0f);
        host.setZoom({ 100, 125, 150, 200 }, 100);
        host.settle();
        constexpr float kCalm = 1.0f / 12.0f;        // a calm editor's cadence
        // The editor's first check while typing lands (its status line changes then): a change, not idleness.
        for (const auto by = std::chrono::steady_clock::now() + probe::kWorkWait;
             (panel.codeAssist().checking() || port.compiling()) && std::chrono::steady_clock::now() < by;)
        {
            host.tick(1, kCalm);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        host.settle();
        funkgui::PrimList shown = host.draw();
        int recorded = 0, submitted = 0;
        const auto frame = [&](float dt) {
            host.tick(1, dt);
            if (!panel.needsDraw())
                return false;
            ++recorded;
            const funkgui::PrimList& list = host.draw();
            if (!funkgui::sameDrawing(list, shown))
            {
                ++submitted;
                shown = list;
            }
            return true;
        };
        // How many of n calm frames ask to draw.
        const auto asked = [&](int n) {
            int k = 0;
            for (int i = 0; i < n; ++i)
                k += frame(kCalm) ? 1 : 0;
            return k;
        };
        // The panel quiet again: the editor's check while typing and any compile landed (each a change of its own),
        // settled, drawn, and a calm frame asks for nothing.
        const auto quiet = [&] {
            host.settle();
            for (const auto by = std::chrono::steady_clock::now() + probe::kWorkWait;
                 (panel.codeAssist().checking() || port.compiling()) && std::chrono::steady_clock::now() < by;)
            {
                host.tick(1, kCalm);
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            host.settle();
            host.draw();
            host.tick(1, kCalm);
            return !panel.needsDraw();
        };
        // Idle: nothing for most of a second; over ten seconds the safety net's recordings (one a second at most),
        // the same picture each time, so none submitted.
        P.eq("draw.idle_asks", asked(11), 0);
        recorded = submitted = 0;
        (void)asked(120);
        P.le("draw.idle_10s_recorded", recorded, 10.0);
        P.eq("draw.idle_10s_submitted", submitted, 0);
        std::printf("idle 10 s: %d recorded, %d submitted\n", recorded, submitted);
        // The pointer: a move over a dial draws (its hover eases in), then the panel is quiet again.
        int dialSlot = -1;
        for (int c = 0; c < pg::kMaxControls && dialSlot < 0; ++c)
            if (panel.centreOfDial(c))
                dialSlot = c;
        P.eq("draw.has_dial", dialSlot >= 0 ? 1 : 0, 1);
        const funkgui::Point dial = dialSlot >= 0 ? *panel.centreOfDial(dialSlot) : funkgui::Point{ 400.0f, 600.0f };
        host.move(dial.x, dial.y);
        P.eq("draw.pointer", frame(kCalm) ? 1 : 0, 1);
        P.eq("draw.pointer_quiet", quiet() ? 1 : 0, 1);
        host.move(10.0f, static_cast<float>(pg::ui::kDefaultHeight) - 4.0f);   // away, over the footer
        P.eq("draw.pointer_away_quiet", quiet() ? 1 : 0, 1);
        // A host's automation of the dial: no input, no motion of the Panel's own, its value drawn.
        if (dialSlot >= 0)
        {
            juce::AudioProcessorParameter& param = *processor.getParameters()[dialSlot];
            const float to = param.getValue() < 0.5f ? 0.8f : 0.2f;
            param.setValueNotifyingHost(to);
            P.eq("draw.automation", frame(kCalm) ? 1 : 0, 1);
            P.eq("draw.automation_quiet", quiet() ? 1 : 0, 1);
        }
        // A key typed into the editor.
        {
            funkgui::TextEditor& editor = panel.editor();
            const funkgui::Rect a = editor.textArea();
            host.click(a.x + 40.0f, a.y + 4.0f);
            P.eq("draw.click_quiet", quiet() ? 1 : 0, 1);
            const std::string before = editor.text();
            host.keys("space");
            P.eq("draw.key", frame(kCalm) ? 1 : 0, 1);
            host.keys("backspace");
            P.eq("draw.key_back", frame(kCalm) && editor.text() == before ? 1 : 0, 1);
            P.eq("draw.key_quiet", quiet() ? 1 : 0, 1);
        }
        // A compile that finishes with no input: its status drawn.
        {
            host.keys("cmd+return");
            host.tick(1, kCalm);
            host.draw();
            processor.settle();
            int waited = 0;
            while (panel.statusText().rfind("RUNNING", 0) != 0 && waited < 600)
            {
                host.tick(1, kCalm);
                if (panel.statusText().rfind("RUNNING", 0) != 0)
                    host.draw();                     // the status not there yet: what was drawn is up to date
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                ++waited;
            }
            P.eq("draw.compiled", panel.statusText().rfind("RUNNING", 0) == 0 && panel.needsDraw() ? 1 : 0, 1);
            P.eq("draw.compiled_quiet", quiet() ? 1 : 0, 1);
        }
        // A menu's answer, which comes with no input to the Panel (the host's callback).
        {
            const funkgui::Point examples = panel.centreOfExamples();
            host.click(examples.x, examples.y);
            P.eq("draw.menu_open_quiet", quiet() ? 1 : 0, 1);
            P.eq("draw.menu_dismissed", host.cancelMenu() && frame(kCalm) ? 1 : 0, 1);
            P.eq("draw.menu_quiet", quiet() ? 1 : 0, 1);
        }
        // Ten more idle seconds: still nothing submitted.
        recorded = submitted = 0;
        (void)asked(120);
        P.eq("draw.idle_again_submitted", submitted, 0);
    }

    funkgui::UiPreferences::get().setTheme(0);
    pg::ui::Panel panel(processor.ports(), port);
    funkgui::HeadlessHost host(panel, 0, 2.0f);
    host.setZoom({ 100, 125, 150, 200 }, 100);
    panel.setExplorerOpen(false);                    // the rows and sections below measure the program's card as wide as
                                                     // the explorer folded leaves it; gui.explorer covers it open
    host.settle();
    funkgui::TextEditor& editor = panel.editor();

    // TYPE: a comment at the end, typed.
    P.eq("type.editor_has_caret", editor.focused() ? 1 : 0, 1);
    editor.setCaret(editor.endPos());
    host.keys("return,/,/,space,h,i");
    host.settle();
    const std::string typed = editor.text();
    P.eq("type.text_ends", typed.size() >= 6 && typed.substr(typed.size() - 6) == "\n// hi" ? 1 : 0, 1);
    P.eq("type.draft_follows", port.draft().files[0].text == typed ? 1 : 0, 1);
    P.eq("type.status_edited", panel.statusText().rfind("EDITED", 0) == 0 ? 1 : 0, 1);
    std::printf("status: %s\n", panel.statusText().c_str());

    // RUN
    host.keys("cmd+return");
    settleRun(processor, host);
    P.eq("run.plays_text", port.running() == pg::singleFile(typed) ? 1 : 0, 1);
    P.eq("run.status_running", panel.statusText().rfind("RUNNING", 0) == 0 ? 1 : 0, 1);
    std::printf("status: %s\n", panel.statusText().c_str());

    // MORE: five messages in the four rows: the last row says how many more there are than it shows.
    {
        std::string five = std::string("// five errors\nmodule ") + (pg::product::kIsInstrument ? "Voice" : "Effect") + "\n{\n    void init(float rate)\n    {\n";
        for (int k = 1; k <= 5; ++k)
            five += "        a" + std::to_string(k) + " = 1;\n";
        five += pg::product::kIsInstrument
                    ? "    }\n    void start(float note, float v) {}\n    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n"
                    : "    }\n    void process(float* restrict left, float* restrict right, int n) {}\n};\n";
        editor.selectAll();
        editor.insert(five);
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("more.five", static_cast<int64_t>(panel.problems().size()), 5);
        P.eq("more.last_row", panel.problemsMore() == "   (and 1 more)" ? 1 : 0, 1);
    }

    // ERROR: line 3 has a syntax error.
    editor.selectAll();
    editor.insert("// a broken program\n\nmodule {\n");
    host.keys("cmd+return");
    settleRun(processor, host);
    std::printf("status: %s\n", panel.statusText().c_str());
    for (const pg::ui::Problem& p : panel.problems())
        std::printf("problem %d:%d %s %s\n", p.line, p.column, p.error ? "error" : "note", p.text.c_str());
    P.eq("error.status", panel.statusText().rfind("1 ERROR", 0) == 0 ? 1 : 0, 1);
    P.eq("error.listed", panel.problems().empty() ? 0 : 1, 1);
    P.eq("error.line", panel.problems().empty() ? 0 : panel.problems()[0].line, 3);
    P.eq("error.previous_plays", port.running() == pg::singleFile(typed) ? 1 : 0, 1);
    P.eq("error.file", panel.problems().empty() ? 0 : (panel.problems()[0].file == "program.fm" ? 1 : 0), 1);
    {
        const funkgui::PrimList& frame = host.draw();
        P.ge("error.gutter_mark", static_cast<double>(editor.lineMarks().size()), 1.0);
        P.ge("error.marks_drawn", countTag(frame, funkgui::tags::editMark), 1.0);
        P.ge("error.problem_drawn", countTag(frame, pg::ui::kProblemTag), 1.0);
        P.eq("error.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
        writePng(P, host, "gui.dump.error.png", "error");
    }
    editor.setCaret({ 0, 0 });
    const funkgui::Point problem = panel.centreOfProblem(0);
    host.click(problem.x, problem.y);
    host.settle();
    P.eq("error.click_jumps", editor.caret().line, 2);

    // EXAMPLES: over the editor's changes, which it takes away: the program edited (the error above), a second tab,
    // every dial moved.
    {
        const funkgui::Point plus = panel.centreOfNewTab();
        host.click(plus.x, plus.y);
        host.keys("escape");
        host.settle();
        for (funkgui::ParamPort* p : processor.ports())
        {
            p->beginGesture();
            p->setValue01(0.123f);
            p->endGesture();
        }
        host.settle();
        P.eq("examples.two_tabs_before", panel.fileCount(), 2);
    }
    const funkgui::Point examples = panel.centreOfExamples();
    host.click(examples.x, examples.y);
    const funkgui::MenuRequest* menu = host.pendingMenu();
    P.eq("examples.menu", menu != nullptr ? 1 : 0, 1);
    if (menu != nullptr)
    {
        P.eq("examples.items", static_cast<int64_t>(menu->items.size()), static_cast<int64_t>(std::size(pg::kExamples)));
        P.eq("examples.chosen", host.chooseMenuItem(2) ? 1 : 0, 1);
        const funkgui::MenuRequest* ask = host.pendingMenu();
        P.eq("examples.asks_first", ask != nullptr && ask->items.size() == 1 ? 1 : 0, 1);
        P.eq("examples.nothing_yet", port.draft().files.size() == 2 ? 1 : 0, 1);   // until the menu's choice
        P.eq("examples.confirmed", ask != nullptr && host.chooseMenuItem(1) ? 1 : 0, 1);
        while (port.compiling())                                // the compile, without the processor's poll
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        host.tick(2);
        P.eq("examples.running_before_poll", panel.statusText().rfind("RUNNING", 0) == 0 ? 1 : 0, 1);
        const pg::CompileStatus compiled = port.status();
        int wanted = 0, shown = 0;
        for (int c = 0; c < pg::kMaxControls; ++c)
        {
            wanted += compiled.controls[static_cast<std::size_t>(c)].used ? 1 : 0;
            shown += panel.centreOfDial(c).has_value() ? 1 : 0;
        }
        P.eq("examples.dials_before_poll", shown, wanted);
        settleRun(processor, host);
        const pg::Sources files = pg::withLibraryIncludes(pg::singleFile(pg::kExamples[1].source));
        P.eq("examples.replaces_text", editor.text() == pg::kExamples[1].source ? 1 : 0, 1);
        P.eq("examples.only_its_files", panel.fileCount() == static_cast<int>(files.size()) && port.draft().files == files
                                            ? 1 : 0, 1);
        P.eq("examples.runs_it", port.running() == files ? 1 : 0, 1);
        P.eq("examples.no_undo_back", editor.canUndo() ? 0 : 1, 1);
        P.eq("examples.caret_at_top", editor.caret() == funkgui::TextPos{ 0, 0 } ? 1 : 0, 1);
        int moved = 0;
        const pg::CompileStatus now = port.status();
        for (int c = 0; c < pg::kMaxControls; ++c)
        {
            const pg::Control& k = now.controls[static_cast<std::size_t>(c)];
            const float want = k.used ? pg::normOf(k, k.def) : processor.ports()[static_cast<std::size_t>(c)]->default01();
            moved += std::fabs(processor.ports()[static_cast<std::size_t>(c)]->value01() - want) > 1e-6f ? 1 : 0;
        }
        P.eq("examples.dials_at_defaults", moved, 0);
        P.eq("examples.nothing_to_lose", port.project().changed ? 0 : 1, 1);
        P.eq("examples.status_running", panel.statusText().rfind("RUNNING", 0) == 0 ? 1 : 0, 1);
        writePng(P, host, "gui.dump.edited.png", "examples");
        // Again, with nothing changed since: no question.
        host.click(examples.x, examples.y);
        P.eq("examples.again_chosen", host.chooseMenuItem(2) ? 1 : 0, 1);
        P.eq("examples.again_asks_nothing", host.pendingMenu() == nullptr ? 1 : 0, 1);
        settleRun(processor, host);
    }

    // DIAL: the first.
    {
        const auto at = panel.centreOfDial(0);
        P.eq("dial.found", at.has_value() ? 1 : 0, 1);
        if (at)
        {
            funkgui::ParamPort& p = *processor.ports()[0];
            p.beginGesture();
            p.setValue01(0.25f);
            p.endGesture();
            host.settle();
            host.drag(at->x, at->y, at->x, at->y - 60.0f);
            host.settle();
            P.near("dial.drag_up_60px", static_cast<double>(p.value01() - 0.25f), 0.25, 0.02);
            host.doubleClick(at->x, at->y);
            host.settle();
            const pg::Control c = processor.control(0);
            P.near("dial.double_click_default", static_cast<double>(p.value01()), static_cast<double>(pg::normOf(c, c.def)),
                   1e-6);
        }
    }

    // FILES
    {
        const std::string program = editor.text();
        const funkgui::Point plus = panel.centreOfNewTab();
        host.click(plus.x, plus.y);
        host.settle();
        P.eq("files.plus_adds", panel.fileCount(), 2);
        P.eq("files.new_shown", panel.activeFile(), 1);
        P.eq("files.new_named", panel.fileName(1) == "file2.fm" ? 1 : 0, 1);
        P.eq("files.new_renaming", panel.renamingFile() ? 1 : 0, 1);
        host.keys("p,r,o,g,r,a,m,.,f,m,return");                  // taken: refused, the edit goes on
        P.eq("files.taken_refused", panel.renamingFile() && panel.fileName(1) == "file2.fm" ? 1 : 0, 1);
        host.keys("escape");
        P.eq("files.escape_cancels", !panel.renamingFile() && panel.fileName(1) == "file2.fm" ? 1 : 0, 1);
        const funkgui::Point tab1 = panel.centreOfTab(1);
        host.doubleClick(tab1.x, tab1.y);
        P.eq("files.double_click_renames", panel.renamingFile() ? 1 : 0, 1);
        host.keys("f,i,l,t,e,r,s,.,f,m,return");
        host.settle();
        P.eq("files.renamed", panel.fileName(1) == "filters.fm" && !panel.renamingFile() ? 1 : 0, 1);

        // Text into the second file; the program includes it.
        panel.editor().insert("float quarter(float x)\n{\n    return x * 0.25f;\n}\n");
        host.tick(1);                                             // no input event: a frame's refresh sends it
        P.eq("files.typed_into_second", port.draft().files.size() == 2 && port.draft().files[0].text == program &&
                                            port.draft().files[1].text.find("quarter") != std::string::npos
                                            ? 1 : 0,
             1);
        const funkgui::Point tab0 = panel.centreOfTab(0);
        host.click(tab0.x, tab0.y);
        host.settle();
        P.eq("files.first_tab_shows_program", panel.activeFile() == 0 && panel.editor().text() == program ? 1 : 0, 1);
        panel.editor().setCaret({ 0, 0 });
        panel.editor().insert("#include \"filters.fm\"\n");
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("files.run_plays_both", port.running().size() == 2 && port.status().ok ? 1 : 0, 1);
        P.eq("files.status_running", panel.statusText().rfind("RUNNING", 0) == 0 ? 1 : 0, 1);

        // An error in the included file.
        host.click(tab1.x, tab1.y);
        host.settle();
        panel.editor().selectAll();
        panel.editor().insert("float quarter(float x)\n{\n    return y;\n}\n");
        host.click(tab0.x, tab0.y);                               // the program shown while it runs
        host.keys("cmd+return");
        settleRun(processor, host);
        for (const pg::ui::Problem& p : panel.problems())
            std::printf("problem %s:%d:%d %s\n", p.file.c_str(), p.line, p.column, p.text.c_str());
        P.eq("files.error_listed", panel.problems().empty() ? 0 : 1, 1);
        P.eq("files.error_names_file", !panel.problems().empty() && panel.problems()[0].file == "filters.fm" &&
                                           panel.problems()[0].line == 3
                                           ? 1 : 0,
             1);
        {
            const funkgui::PrimList& frame = host.draw();
            P.eq("files.no_gutter_mark_in_program", static_cast<int64_t>(panel.editor().lineMarks().size()), 0);
            P.ge("files.tabs_drawn", countTag(frame, pg::ui::kTabTag), 2.0);
        }
        const funkgui::Point inFile = panel.centreOfProblem(0);
        host.click(inFile.x, inFile.y);
        host.settle();
        P.eq("files.problem_shows_file", panel.activeFile(), 1);
        P.eq("files.problem_caret_line", panel.editor().caret().line, 2);
        {
            const funkgui::PrimList& frame = host.draw();
            P.ge("files.gutter_mark_in_file", static_cast<double>(panel.editor().lineMarks().size()), 1.0);
            P.ge("files.marks_drawn", countTag(frame, funkgui::tags::editMark), 1.0);
            P.eq("files.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
            writePng(P, host, "gui.dump.files.png", "files");
        }
        P.eq("files.draft_has_tab", port.draft().active, 1);

        // Closing: a file with text asks first.
        const funkgui::Point x1 = panel.centreOfCloseTab(1);
        host.click(x1.x, x1.y);
        P.eq("files.close_asks", host.pendingMenu() != nullptr ? 1 : 0, 1);
        P.eq("files.dismissed_stays", host.cancelMenu() && panel.fileCount() == 2 ? 1 : 0, 1);
        host.click(x1.x, x1.y);
        P.eq("files.close_chosen", host.chooseMenuItem(1) && panel.fileCount() == 1 ? 1 : 0, 1);
        host.settle();
        P.eq("files.closed_shows_before", panel.activeFile(), 0);
        P.eq("files.draft_one_file", static_cast<int64_t>(port.draft().files.size()), 1);
        // An empty file closes at once.
        host.click(plus.x, plus.y);
        host.keys("escape");
        host.settle();
        const funkgui::Point x2 = panel.centreOfCloseTab(1);
        host.click(x2.x, x2.y);
        host.settle();
        P.eq("files.empty_closes_at_once", host.pendingMenu() == nullptr && panel.fileCount() == 1 ? 1 : 0, 1);
        // The program as it was before this section, running.
        panel.editor().selectAll();
        panel.editor().insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
    }

    // ROWS, from a program of three dials and no panel line.
    {
        const std::string program = editor.text();
        editor.selectAll();
        editor.insert(dialsProgram(3));
        host.keys("cmd+return");
        settleRun(processor, host);
        const float editorH = editor.bounds().h;
        editor.selectAll();
        editor.insert(sixteenDials());
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("rows.compiles", port.status().ok ? 1 : 0, 1);
        std::vector<funkgui::Point> dials = shownDials(panel);
        P.eq("rows.all_shown", static_cast<int64_t>(dials.size()), 16);
        checkRows(P, "rows.default", panel, dials, 2);
        P.near("rows.editor_gives_a_row", static_cast<double>(editorH - editor.bounds().h), 92.0, 0.5);
        {
            const funkgui::PrimList& frame = host.draw();
            P.eq("rows.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
            writePng(P, host, "gui.dump.dials.png", "rows");
        }
        host.resize(pg::ui::kMinWidth, pg::ui::kMinHeight);
        host.settle();
        checkRows(P, "rows.least", panel, shownDials(panel), 2);
        writePng(P, host, "gui.dump.dials.small.png", "rows.least");
        host.resize(1900, 1100);
        host.settle();
        checkRows(P, "rows.wide", panel, shownDials(panel), 1);
        host.resize(pg::ui::kDefaultWidth, pg::ui::kDefaultHeight);
        host.settle();
        // The host's most, 32: full-size rows at the default size; at the least size every one small, still in rows.
        editor.selectAll();
        editor.insert(dialsProgram(pg::kHostControls));
        host.keys("cmd+return");
        settleRun(processor, host);
        dials = shownDials(panel);
        P.eq("rows.most_shown", static_cast<int64_t>(dials.size()), pg::kHostControls);
        std::printf("32 dials: %d rows, %s\n", panel.dialRows(), panel.dialsLayout().allSmall ? "small" : "full size");
        P.eq("rows.most_full_size", panel.dialsLayout().allSmall ? 0 : 1, 1);
        checkRows(P, "rows.most", panel, dials, panel.dialRows());
        P.in("rows.most_rows", static_cast<double>(panel.dialRows()), 3.0, 4.0);
        writePng(P, host, "gui.dump.dials.most.png", "rows.most");
        host.resize(pg::ui::kMinWidth, pg::ui::kMinHeight);
        host.settle();
        std::printf("32 dials at the least size: %d rows, %s\n", panel.dialRows(), panel.dialsLayout().allSmall ? "small" : "full size");
        P.eq("rows.most_least_small", panel.dialsLayout().allSmall ? 1 : 0, 1);
        checkRows(P, "rows.most_least", panel, shownDials(panel), panel.dialRows(), true);
        writePng(P, host, "gui.dump.dials.most.small.png", "rows.most_least");
        host.resize(pg::ui::kDefaultWidth, pg::ui::kDefaultHeight);
        host.settle();
        // The most, 64: the panel's own 32 after the host's.
        editor.selectAll();
        editor.insert(dialsProgram(pg::kMaxControls));
        host.keys("cmd+return");
        settleRun(processor, host);
        dials = shownDials(panel);
        std::printf("64 dials: %d rows, %s\n", panel.dialRows(), panel.dialsLayout().allSmall ? "small" : "full size");
        P.eq("rows.panel_shown", static_cast<int64_t>(dials.size()), pg::kMaxControls);
        checkRows(P, "rows.panel", panel, dials, panel.dialRows(), panel.dialsLayout().allSmall);
        writePng(P, host, "gui.dump.dials.panel.png", "rows.panel");
        {
            // At the least size eight small rows would cover the editor, the tabs and the actions: under the code they
            // fold into the bar, the editor keeping its room.
            host.resize(pg::ui::kMinWidth, pg::ui::kMinHeight);
            host.settle();
            const funkgui::Rect card = panel.programCard();
            std::printf("64 dials at the least size: %d rows, folded %d, the editor %.0f px tall\n", panel.dialRows(),
                        panel.dialsFolded() ? 1 : 0, static_cast<double>(panel.editorArea().h));
            P.eq("rows.panel_least_folded", panel.dialsBarShown() && panel.dialsFolded() && shownDials(panel).empty() ? 1 : 0, 1);
            P.ge("rows.panel_least_editor", static_cast<double>(panel.editorArea().h), 120.0);
            const funkgui::Point bar = panel.centreOfDialsBar();
            P.eq("rows.panel_least_bar_inside", bar.y + 12.0f <= card.bottom() - 10.0f + 0.5f && bar.y - 12.0f > panel.editorArea().bottom() ? 1 : 0, 1);
            writePng(P, host, "gui.dump.dials.panel.least.png", "rows.panel_least");
            // SHOW: the rows under the editor's 80 px floor and the problems list, over the bar; the bar says how many.
            host.click(bar.x, bar.y);
            host.settle();
            dials = shownDials(panel);
            const funkgui::Rect ed = panel.editorArea();
            const float listBottom = panel.centreOfProblem(3).y + 7.5f;
            bool under = !dials.empty();
            for (const funkgui::Point& d : dials)
            {
                const float left = d.x - 27.0f, top = d.y - 20.0f;          // a small knob's cell: 54 x 52
                under = under && top >= ed.bottom() && top >= listBottom && top + 52.0f <= bar.y - 12.0f && left >= card.x
                     && left + 54.0f <= panel.chatCard().x;
            }
            std::printf("64 dials shown at the least size: %zu shown, the editor %.0f px tall\n", dials.size(), static_cast<double>(ed.h));
            P.in("rows.panel_least_shown", static_cast<double>(dials.size()), 8.0, 56.0);
            P.eq("rows.panel_least_under", under ? 1 : 0, 1);
            P.ge("rows.panel_least_shown_editor", static_cast<double>(ed.h), 80.0);
            P.eq("rows.panel_least_last_shown", panel.centreOfDial(pg::kMaxControls - 1) && !panel.centreOfDial(0) ? 1 : 0, 1);
            {
                std::vector<funkgui::A11yItem> items;
                panel.accessibility(items);
                bool said = false;
                for (const funkgui::A11yItem& it : items)
                    said = said || (it.bounds.contains(bar) && it.title == "Hide the dials"
                                    && it.value == "64 dials, " + std::to_string(dials.size()) + " shown");
                P.eq("rows.panel_least_bar_says", said ? 1 : 0, 1);
            }
            writePng(P, host, "gui.dump.dials.panel.shown.png", "rows.panel_least_shown");
            host.click(bar.x, bar.y);
            host.settle();
            P.eq("rows.panel_least_hides", panel.dialsFolded() && shownDials(panel).empty() ? 1 : 0, 1);
            // The PANEL view has every one: eight small rows closer together, inside the column under the actions.
            const funkgui::Point toPanel = panel.centreOfView(true);
            host.click(toPanel.x, toPanel.y);
            host.settle();
            dials = shownDials(panel);
            std::printf("64 dials in the PANEL view at the least size: %d rows, %s\n", panel.dialRows(),
                        panel.dialsLayout().allSmall ? "small" : "full size");
            P.eq("rows.panel_view_shown", static_cast<int64_t>(dials.size()), pg::kMaxControls);
            checkRows(P, "rows.panel_view", panel, dials, panel.dialRows(), true);
            const float actions = panel.centreOfRun().y + 13.0f;
            bool inCard = !dials.empty();
            for (const funkgui::Point& d : dials)
                inCard = inCard && d.y - 20.0f >= actions && d.y - 20.0f + 52.0f <= card.bottom() - 10.0f + 0.01f;
            P.eq("rows.panel_view_in_card", panel.panelView() && !panel.dialsBarShown() && inCard ? 1 : 0, 1);
            writePng(P, host, "gui.dump.dials.panel.view.png", "rows.panel_view");
            const funkgui::Point toCode = panel.centreOfView(false);
            host.click(toCode.x, toCode.y);
            host.settle();
            host.resize(pg::ui::kDefaultWidth, pg::ui::kDefaultHeight);
            host.settle();
            P.eq("rows.panel_back", !panel.panelView() && !panel.dialsBarShown()
                                        && static_cast<int64_t>(shownDials(panel).size()) == pg::kMaxControls ? 1 : 0, 1);
        }
        // Back to three dials: one row, and the editor's height back.
        editor.selectAll();
        editor.insert(dialsProgram(3));
        host.keys("cmd+return");
        settleRun(processor, host);
        dials = shownDials(panel);
        P.eq("rows.fewer_shown", static_cast<int64_t>(dials.size()), 3);
        checkRows(P, "rows.fewer", panel, dials, 1);
        P.near("rows.editor_height_back", static_cast<double>(editor.bounds().h), static_cast<double>(editorH), 0.01);
        editor.selectAll();
        editor.insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
    }

    // PANEL
    {
        const std::string program = editor.text();
        editor.selectAll();
        editor.insert(panelProgram());
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("panel.compiles", port.status().ok ? 1 : 0, 1);
        P.eq("panel.no_notes", port.status().notes.empty() ? 1 : 0, 1);
        if (!port.status().notes.empty())
            std::printf("notes:\n%s", port.status().notes.c_str());
        const std::vector<std::string> titles{ "OSCILLATORS", "FILTER", "LFO", "ENVELOPE", "OUTPUT" };
        const std::vector<std::vector<int>> members{ { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 8, 9 }, { 10, 11, 12, 13 }, { 14, 15 } };
        checkSections(P, "panel.default", panel, titles, members, 2);
        const pg::ui::DialsLayout& L = panel.dialsLayout();
        if (L.sections.size() == 5)
        {
            const float row1 = L.sections[2].r.right() - L.sections[0].r.x, row2 = L.sections[4].r.right() - L.sections[3].r.x;
            std::printf("rows of frames: %.0f and %.0f px wide\n", static_cast<double>(row1), static_cast<double>(row2));
            P.le("panel.rows_even_px", static_cast<double>(std::fabs(row1 - row2)), 1.0);
        }
        P.eq("panel.small_dials", L.dials[2].small && L.dials[3].small && L.dials[7].small && L.dials[14].small
                                      && !L.dials[0].small && !L.dials[4].small ? 1 : 0, 1);
        P.eq("panel.label_asked", dialTitle(panel, 6) == "ENV AMT" ? 1 : 0, 1);
        P.eq("panel.label_name", dialTitle(panel, 4) == "CUTOFF" ? 1 : 0, 1);
        {
            const funkgui::PrimList& frame = host.draw();
            P.ge("panel.frames_drawn", countTag(frame, pg::ui::kSectionTag), 5.0);
            P.eq("panel.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
            writePng(P, host, "gui.dump.panel.png", "panel");
        }
        {
            // PAPER: another panel over the same processor, which shows the program that plays.
            funkgui::UiPreferences::get().setTheme(1);
            pg::ui::Panel paper(processor.ports(), port);
            funkgui::HeadlessHost paperHost(paper, 1, 2.0f);
            paperHost.settle();
            P.eq("panel.paper.sections", static_cast<int64_t>(paper.dialsLayout().sections.size()), 5);
            writePng(P, paperHost, "gui.dump.panel.paper.png", "panel.paper");
            funkgui::UiPreferences::get().setTheme(0);
        }
        host.resize(pg::ui::kMinWidth, pg::ui::kMinHeight);
        host.settle();
        checkSections(P, "panel.least", panel, titles, members, panel.dialRows());
        writePng(P, host, "gui.dump.panel.small.png", "panel.least");
        host.resize(pg::ui::kDefaultWidth, pg::ui::kDefaultHeight);
        host.settle();
        // A line that names no dial: a note on its line; the rest of the panel stands.
        editor.selectAll();
        editor.insert(panelProgram("#pragma panel section \"MORE\" nosuch\n"));
        host.keys("cmd+return");
        settleRun(processor, host);
        bool noted = false;
        for (const pg::ui::Problem& p : panel.problems())
            noted = noted || (!p.error && p.line == 11 && p.text.find("no dial nosuch") != std::string::npos);
        P.eq("panel.bad_line_noted", noted ? 1 : 0, 1);
        P.eq("panel.stands", static_cast<int64_t>(panel.dialsLayout().sections.size()), 5);
        editor.selectAll();
        editor.insert(dialsProgram(3));
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("panel.plain_again", panel.dialsLayout().sections.empty() ? 1 : 0, 1);
        editor.selectAll();
        editor.insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
    }

    // LIBRARY
    {
        const std::string program = editor.text();
        const funkgui::Point button = panel.centreOfLibrary();
        host.click(button.x, button.y);
        const funkgui::MenuRequest* libMenu = host.pendingMenu();
        P.eq("library.menu", libMenu != nullptr ? 1 : 0, 1);
        if (libMenu != nullptr)
        {
            int files = 0, headings = 0;
            for (const funkgui::MenuItem& it : libMenu->items)
            {
                files += it.id > 0 && it.id <= static_cast<int>(std::size(pg::kLibrary)) ? 1 : 0;
                headings += it.header ? 1 : 0;
            }
            P.eq("library.every_file", files, static_cast<int64_t>(std::size(pg::kLibrary)));
            P.ge("library.headings", static_cast<double>(headings), 4.0);
            int svf = 0;
            for (std::size_t i = 0; i < std::size(pg::kLibrary); ++i)
                if (std::string(pg::kLibrary[i].name) == "svf.fm")
                    svf = static_cast<int>(i) + 1;
            P.eq("library.chosen", host.chooseMenuItem(svf) ? 1 : 0, 1);
            host.settle();
            const int tab = panel.fileCount() - 1;
            P.eq("library.tab_added", panel.fileCount() == 2 && panel.fileName(tab) == "svf.fm" ? 1 : 0, 1);
            P.eq("library.tab_shown", panel.activeFile(), tab);
            P.eq("library.library_text", panel.editor().text() == pg::findLibraryFile("svf.fm")->source ? 1 : 0, 1);
            const pg::Draft d = port.draft();
            P.eq("library.in_draft", d.files.size() == 2 && d.files[1].name == "svf.fm" ? 1 : 0, 1);
            // The program includes it, after its description.
            const std::string with = d.files.empty() ? std::string() : d.files[0].text;
            const std::size_t inc = with.find("#include \"svf.fm\"\n");
            P.eq("library.program_includes", inc != std::string::npos ? 1 : 0, 1);
            // After the comment lines it starts with (its description, which may name a module) and before its first
            // line of code: every line above the #include a comment, a blank or a directive.
            std::size_t described = 0;
            while (described < with.size() && with.compare(described, 2, "//") == 0)
            {
                const std::size_t eol = with.find('\n', described);
                described = eol == std::string::npos ? with.size() : eol + 1;
            }
            bool noCode = true;
            for (std::size_t at = 0; inc != std::string::npos && at < inc;)
            {
                const std::size_t eol = std::min(with.find('\n', at), inc);
                const std::size_t first = with.find_first_not_of(" \t", at);
                noCode = noCode && (first >= eol || with[first] == '#' || with.compare(first, 2, "//") == 0);
                at = eol + 1;
            }
            P.eq("library.after_description", inc != std::string::npos && described > 0 && inc >= described && noCode ? 1 : 0, 1);
            host.keys("cmd+return");
            settleRun(processor, host);
            P.eq("library.still_runs", port.status().ok && port.running().size() == 2 ? 1 : 0, 1);
            // Chosen again: ticked, shown, not added twice.
            const funkgui::Point tab0 = panel.centreOfTab(0);
            host.click(tab0.x, tab0.y);
            host.settle();
            host.click(button.x, button.y);
            libMenu = host.pendingMenu();
            bool ticked = false;
            if (libMenu != nullptr)
                for (const funkgui::MenuItem& it : libMenu->items)
                    ticked = ticked || (it.id == svf && it.checked);
            P.eq("library.ticked", ticked ? 1 : 0, 1);
            host.chooseMenuItem(svf);
            host.settle();
            P.eq("library.not_twice", panel.fileCount() == 2 && panel.activeFile() == 1 ? 1 : 0, 1);
            // Cmd-Z in the program takes the #include back, in one step.
            host.click(tab0.x, tab0.y);
            host.settle();
            P.eq("library.undo_include", panel.editor().undo() && panel.editor().text() == program ? 1 : 0, 1);
            panel.editor().redo();
            host.settle();
            // With no room for another tab, the files the program lacks are greyed.
            while (panel.fileCount() < static_cast<int>(pg::kMaxFiles))
            {
                const funkgui::Point plus = panel.centreOfNewTab();
                host.click(plus.x, plus.y);
                host.keys("escape");
                host.settle();
            }
            host.click(button.x, button.y);
            libMenu = host.pendingMenu();
            int open = 0;
            if (libMenu != nullptr)
                for (const funkgui::MenuItem& it : libMenu->items)
                    open += it.id > 0 && it.id <= static_cast<int>(std::size(pg::kLibrary)) && it.enabled ? 1 : 0;
            P.eq("library.full_greyed", open, 1);                  // svf.fm alone, which is there
            host.cancelMenu();
            // Back: the extra tabs closed (empty, at once), svf.fm closed (it asks), the program as before.
            while (panel.fileCount() > 2)
            {
                const funkgui::Point x = panel.centreOfCloseTab(panel.fileCount() - 1);
                host.click(x.x, x.y);
                host.settle();
            }
            const funkgui::Point x1 = panel.centreOfCloseTab(1);
            host.click(x1.x, x1.y);
            host.chooseMenuItem(1);
            host.settle();
            host.click(tab0.x, tab0.y);
            panel.editor().selectAll();
            panel.editor().insert(program);
            host.keys("cmd+return");
            settleRun(processor, host);
            P.eq("library.back", panel.fileCount() == 1 && port.status().ok ? 1 : 0, 1);
        }
    }

    // DISPLAYS: every display and dial style, with audio running.
    {
        const std::string program = editor.text();
        constexpr bool kInstrument = pg::product::kIsInstrument;
        const std::string lines = std::string(kInstrument ? "" : "#pragma panel meter in \"IN\"\n")
                                  + "#pragma panel meter out as bars \"OUT\"\n"
                                    "#pragma panel vu out \"OUTPUT\"\n"
                                    "#pragma panel scope out as screen \"SCOPE\"\n"
                                    "#pragma panel meter gr 0 1 \"GR\"\n"
                                    "#pragma panel led env \"ENV\"\n"
                                    "#pragma panel number lfo -1 1 \"LFO\"\n"
                                    "#pragma panel scope wob -1 1 as trace \"TRACE\"\n"
                                  + std::string(kInstrument ? "#pragma panel section \"SOURCE\" drive tone wave invert\n"
                                                            : "#pragma panel section \"SOURCE\" in drive tone wave invert\n")
                                  + "#pragma panel section \"DYNAMICS\" gr env lfo\n"
                                    "#pragma panel row\n"
                                    "#pragma panel section \"OUTPUT\" level bars out\n"
                                    "#pragma panel section \"MONITOR\" screen trace\n"
                                    "#pragma panel style drive vintage\n"
                                    "#pragma panel style tone fader\n"
                                    "#pragma panel style wave buttons\n"
                                    "#pragma panel options wave \"SINE\" \"TRI\" \"SAW\"\n"
                                    "#pragma panel style invert switch\n"
                                    "#pragma panel color \"DYNAMICS\" orange\n"
                                    "#pragma panel color drive red\n"
                                    "#pragma panel color screen blue\n";
        // gr, env and lfo are fields the program writes; the dials keep the sound fixed (an effect: half its input).
        const std::string members = "    param float drive [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                   "    param float tone [[fminus::range(0, 1)]] [[fminus::default(0.25)]];\n"
                                   "    param int wave [[fminus::range(0, 2)]] [[fminus::default(0)]];\n"
                                   "    param bool invert [[fminus::default(0)]];\n"
                                   "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                   "    float gr;\n    float env;\n    float lfo;\n    float wob;\n    float ph;\n    float t;\n";
        const std::string body = kInstrument
            ? "module Voice\n{\n" + members + "    void start(float n, float v) {}\n"
              "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
              "        for (int i = 0; i < n; ++i)\n        {\n"
              "            const float s = 0.25f * sinf(6.28318531f * ph);\n            ph += 0.0125f;\n"
              "            if (ph >= 1) ph -= 1;\n            left[i] += s;\n            right[i] += s;\n        }\n"
              "        gr = 0.25f;\n        env = 0.75f;\n        lfo = 0.5f;\n"
              "        t += (float)n / 48000;\n        wob = sinf(6.28318531f * 3 * t);\n        return true;\n    }\n};\n"
            : "module Effect\n{\n" + members + "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
              "        for (int i = 0; i < n; ++i)\n        {\n            left[i] *= 0.5f;\n            right[i] *= 0.5f;\n        }\n"
              "        gr = 0.25f;\n        env = 0.75f;\n        lfo = 0.5f;\n"
              "        t += (float)n / 48000;\n        wob = sinf(6.28318531f * 3 * t);\n    }\n};\n";
        editor.selectAll();
        editor.insert(lines + body);
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("displays.compiles", port.status().ok ? 1 : 0, 1);
        P.eq("displays.no_notes", port.status().notes.empty() ? 1 : 0, 1);
        if (!port.status().notes.empty())
            std::printf("notes:\n%s", port.status().notes.c_str());

        // Audio: an effect's input a 600 Hz sine at -6 dBFS (out at -12); an instrument a held note (out at -12).
        constexpr double kRate = 48000.0;
        constexpr int kBlock = 256;
        processor.prepareToPlay(kRate, kBlock);
        juce::AudioBuffer<float> buffer(2, kBlock);
        double phase = 0.0;
        const auto push = [&](int blocks, bool noteOn) {
            for (int b = 0; b < blocks; ++b)
            {
                juce::MidiBuffer midi;
                if (noteOn && b == 0)
                    midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0);
                for (int i = 0; i < kBlock; ++i)
                {
                    const float v = kInstrument ? 0.0f : static_cast<float>(0.5 * std::sin(phase));
                    phase += 2.0 * 3.14159265358979 * 600.0 / kRate;
                    buffer.setSample(0, i, v);
                    buffer.setSample(1, i, v);
                }
                processor.processBlock(buffer, midi);
            }
        };
        // A block, then a frame, as a host plays: 180 of each (the ballistics settle, the field's trace fills).
        push(1, true);
        for (int k = 0; k < 180; ++k)
        {
            push(1, false);
            host.tick(1);
        }
        int displays = 0;
        bool framed = true;
        const pg::ui::DialsLayout& L = panel.dialsLayout();
        for (int d = 0; d < pg::kMaxDisplays; ++d)
        {
            const pg::ui::DisplayItem& item = panel.displayItem(d);
            if (!item.shown())
                continue;
            ++displays;
            const pg::ui::ItemPlace& p = L.displays[static_cast<std::size_t>(d)];
            bool inside = false;
            for (const pg::ui::SectionFrame& f : L.sections)
                inside = inside || (p.x >= f.r.x && p.x + p.w <= f.r.right() && p.top >= f.r.y && p.top + p.h <= f.r.bottom());
            framed = framed && inside;
        }
        P.eq("displays.shown", displays, kInstrument ? 7 : 8);
        const pg::ui::DisplayItem* trace = nullptr;
        for (int d = 0; d < pg::kMaxDisplays; ++d)
            if (panel.displayItem(d).shown() && panel.displayItem(d).display().name == "trace")
                trace = &panel.displayItem(d);
        P.eq("displays.inside_frames", framed ? 1 : 0, 1);
        const auto byName = [&](const std::string& source, pg::DisplayKind kind) -> const pg::ui::DisplayItem* {
            for (int d = 0; d < pg::kMaxDisplays; ++d)
            {
                const pg::ui::DisplayItem& item = panel.displayItem(d);
                if (item.shown() && item.display().source == source && item.display().kind == kind)
                    return &item;
            }
            return nullptr;
        };
        const pg::ui::DisplayItem* outMeter = byName("out", pg::DisplayKind::meter);
        const pg::ui::DisplayItem* grMeter = byName("gr", pg::DisplayKind::meter);
        const pg::ui::DisplayItem* envLed = byName("env", pg::DisplayKind::led);
        const pg::ui::DisplayItem* lfoNumber = byName("lfo", pg::DisplayKind::number);
        const pg::ui::DisplayItem* vu = byName("out", pg::DisplayKind::vu);
        if (outMeter != nullptr)
        {
            std::printf("out meter: %s dBFS (level %.3f)\n", outMeter->readout().c_str(), static_cast<double>(outMeter->level()));
            P.near("displays.out_peak_db", std::atof(outMeter->readout().c_str()), -12.04, 0.3);
        }
        if (grMeter != nullptr)
            P.near("displays.field_meter", static_cast<double>(grMeter->level()), 0.25, 0.01);
        if (envLed != nullptr)
            P.near("displays.field_light", static_cast<double>(envLed->level()), 0.75, 0.01);
        if (lfoNumber != nullptr)
            P.eq("displays.field_number", lfoNumber->readout() == "0.500" ? 1 : 0, 1);
        if (vu != nullptr)
            P.in("displays.vu_needle", static_cast<double>(vu->level()), 0.3, 1.0);   // -15 dBFS RMS: +3 VU, full
        P.eq("displays.field_trace", trace != nullptr && trace->traceSize() == pg::ui::DisplayItem::kHistory ? 1 : 0, 1);
        P.eq("displays.missing_glyphs", static_cast<int64_t>(host.draw().missingGlyphs), 0);
        writePng(P, host, "gui.dump.displays.png", "displays");
        {
            funkgui::UiPreferences::get().setTheme(1);
            pg::ui::Panel paper(processor.ports(), port);
            funkgui::HeadlessHost paperHost(paper, 1, 2.0f);
            push(8, false);
            paperHost.tick(60);
            writePng(P, paperHost, "gui.dump.displays.paper.png", "displays.paper");
            funkgui::UiPreferences::get().setTheme(0);
        }

        // DRAW: while the audio plays the displays move, so frames draw; stopped, they settle and the panel asks for
        // nothing (Panel.h "Unchanged frames").
        {
            push(1, false);
            host.tick(1, 1.0f / 12.0f);
            P.eq("draw.displays_move", panel.needsDraw() ? 1 : 0, 1);
            // At the calm cadence the eases take their last small steps (a display's own thresholds), then nothing:
            // most of a second of frames that ask for none.
            int quietRun = 0, k = 0;
            for (; k < 120 && quietRun < 11; ++k)
            {
                host.tick(1, 1.0f / 12.0f);
                if (panel.needsDraw())
                {
                    quietRun = 0;
                    host.draw();
                }
                else
                    ++quietRun;
            }
            std::printf("displays stopped: quiet after %d calm frames\n", k - quietRun);
            P.eq("draw.displays_stopped_quiet", quietRun >= 11 ? 1 : 0, 1);
        }

        // The controls: slots 0 drive, 1 tone, 2 wave (buttons), 3 invert (switch).
        funkgui::ParamPort& wave = *processor.ports()[2];
        funkgui::ParamPort& invert = *processor.ports()[3];
        funkgui::ParamPort& tone = *processor.ports()[1];
        const funkgui::Point saw = panel.centreOfButton(2, 2);
        host.click(saw.x, saw.y);
        host.settle();
        P.near("displays.button_chooses", static_cast<double>(processor.control(2).min) + 2.0,
               static_cast<double>(pg::plainOf(processor.control(2), wave.value01())), 1e-4);
        P.eq("displays.host_option_name", processor.getParameters()[2]->getCurrentValueAsText() == "SAW" ? 1 : 0, 1);
        const auto sw = panel.centreOfDial(3);
        const float invertBefore = invert.value01();
        if (sw)
            host.click(sw->x, sw->y);
        host.settle();
        P.eq("displays.switch_flips", invert.value01() != invertBefore ? 1 : 0, 1);
        const auto fd = panel.centreOfDial(1);
        const float toneBefore = tone.value01();
        if (fd)
            host.drag(fd->x, fd->y, fd->x, fd->y - 60.0f);
        host.settle();
        P.ge("displays.fader_drags", static_cast<double>(tone.value01() - toneBefore), 0.1);

        // Another program, its first field a light: dark until the audio thread plays it (the last program's first
        // field, gr, is 0.25), then its own.
        {
            const std::string other = kInstrument
                ? "#pragma panel led lit \"LIT\"\nmodule Voice\n{\n    float lit;\n    void start(float n, float v) {}\n"
                  "    bool process(float* restrict left, float* restrict right, int n) { lit = 1; return true; }\n};\n"
                : "#pragma panel led lit \"LIT\"\nmodule Effect\n{\n    float lit;\n"
                  "    void process(float* restrict left, float* restrict right, int n) { lit = 1; }\n};\n";
            editor.selectAll();
            editor.insert(other);
            host.keys("cmd+return");
            settleRun(processor, host);
            host.tick(30);
            const pg::ui::DisplayItem* lit = byName("lit", pg::DisplayKind::led);
            P.near("displays.next_program_waits", lit != nullptr ? static_cast<double>(lit->level()) : -1.0, 0.0, 1e-6);
            push(1, true);
            for (int k = 0; k < 30; ++k)
            {
                push(1, false);
                host.tick(1);
            }
            P.near("displays.then_its_own", lit != nullptr ? static_cast<double>(lit->level()) : -1.0, 1.0, 0.01);
        }

        editor.selectAll();
        editor.insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
    }

    // EXAMPLE: the program Claude's instructions show, as the editor builds it.
    {
        const std::string program = editor.text();
        const pg::Sources example = pg::ChatAgent::promptExample();
        editor.selectAll();
        editor.insert(example.front().text);
        int added = 0;
        for (std::size_t k = 2; k < example.size(); ++k)
            added += panel.addLibraryFile(example[k].name) ? 1 : 0;
        P.eq("example.library_added", added, static_cast<int64_t>(example.size()) - 2);
        // Its interface: a tab of its own, panel.gui, named in place and typed in.
        const funkgui::Point plus = panel.centreOfNewTab();
        host.click(plus.x, plus.y);
        host.settle();
        typeText(host, "panel.gui");
        host.keys("return");
        host.settle();
        panel.editor().insert(example[1].text);
        host.tick(1);                                             // the files go to the processor on a frame
        P.eq("example.program_untouched", port.draft().files[0].text == example.front().text ? 1 : 0, 1);
        const funkgui::Point tab0 = panel.centreOfTab(0);
        host.click(tab0.x, tab0.y);
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("example.runs", port.status().ok ? 1 : 0, 1);
        P.eq("example.no_note", port.status().notes.empty() ? 1 : 0, 1);
        if (!port.status().notes.empty())
            std::printf("%s", port.status().notes.c_str());
        int placed = 0, used = 0;
        const bool titled = everyDialTitled(port.panel(), port.controls(), placed);
        for (const pg::Control& c : port.controls())
            used += c.used ? 1 : 0;
        P.eq("example.has_interface", panel.hasGui() && port.draft().files.size() == example.size() ? 1 : 0, 1);
        P.eq("example.sections_titled", titled ? 1 : 0, 1);
        P.eq("example.every_dial_placed", placed, used);
        writePng(P, host, "gui.dump.example.png", "example");
        // EXAMPLES' Init over it: Init alone, the interface gone with its tab.
        {
            const funkgui::Point at = panel.centreOfExamples();
            host.click(at.x, at.y);
            P.eq("reset.chosen", host.chooseMenuItem(1) ? 1 : 0, 1);
            P.eq("reset.asks_first", host.pendingMenu() != nullptr && host.chooseMenuItem(1) ? 1 : 0, 1);
            settleRun(processor, host);
            const pg::Sources init = pg::withLibraryIncludes(pg::singleFile(pg::kExamples[0].source));
            P.eq("reset.only_init", port.draft().files == init && port.running() == init
                                        && panel.fileCount() == static_cast<int>(init.size()) ? 1 : 0, 1);
            P.eq("reset.no_interface", !panel.hasGui() && port.panel().gui.nodes.empty() ? 1 : 0, 1);
            P.eq("reset.no_project", port.project().name.empty() && !port.project().changed ? 1 : 0, 1);
            writePng(P, host, "gui.dump.reset.png", "reset");
        }
        // Back: the library's tabs closed (each asks), the program as before.
        while (panel.fileCount() > 1)
        {
            const funkgui::Point x = panel.centreOfCloseTab(panel.fileCount() - 1);
            host.click(x.x, x.y);
            host.chooseMenuItem(1);
            host.settle();
        }
        host.click(tab0.x, tab0.y);
        panel.editor().selectAll();
        panel.editor().insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
    }

    // RANDOM: a fresh start, as EXAMPLES makes one.
    {
        const std::string program = editor.text();
        editor.setCaret(editor.endPos());                        // a change, which RANDOM would take away
        editor.insert("\n// mine");
        host.tick(1);
        const pg::random::Program want = pg::random::make(4242);
        P.eq("random.asks_first", !panel.makeRandom(4242) && host.pendingMenu() != nullptr ? 1 : 0, 1);
        P.eq("random.confirmed", host.chooseMenuItem(1) ? 1 : 0, 1);
        settleRun(processor, host);
        P.eq("random.text", panel.editor().text() == want.text ? 1 : 0, 1);
        P.eq("random.program_shown", panel.activeFile(), 0);
        const auto tabOf = [&](const std::string& name) {
            for (int i = 0; i < panel.fileCount(); ++i)
                if (panel.fileName(i) == name)
                    return i;
            return -1;
        };
        bool tabs = true;
        const pg::Draft d = port.draft();
        for (const std::string& f : want.library)
        {
            const int i = tabOf(f);
            tabs = tabs && i > 0 && static_cast<std::size_t>(i) < d.files.size()
                && d.files[static_cast<std::size_t>(i)].text == pg::findLibraryFile(f)->source;
        }
        P.eq("random.library_tabs", tabs ? 1 : 0, 1);
        P.eq("random.only_its_files", panel.fileCount(), 1 + static_cast<int64_t>(want.library.size()));
        P.eq("random.runs", port.status().ok && port.status().notes.empty() ? 1 : 0, 1);
        if (!port.status().ok || !port.status().notes.empty())
            std::printf("%s%s", port.status().errors.c_str(), port.status().notes.c_str());
        P.eq("random.plays_it", !port.running().empty() && port.running().front().text == want.text ? 1 : 0, 1);
        P.eq("random.no_undo_back", panel.editor().canUndo() ? 0 : 1, 1);
        P.eq("random.nothing_to_lose", port.project().changed ? 0 : 1, 1);
        // The button: another program, asking nothing (nothing changed since).
        const funkgui::Point button = panel.centreOfRandom();
        host.click(button.x, button.y);
        P.eq("random.button_asks_nothing", host.pendingMenu() == nullptr ? 1 : 0, 1);
        settleRun(processor, host);
        const std::string made = panel.editor().text();
        P.eq("random.button_new", made != want.text && made.rfind("// ", 0) == 0 && made.find(" (random ") != std::string::npos
                                      ? 1 : 0, 1);
        P.eq("random.button_runs", port.status().ok && port.status().notes.empty() ? 1 : 0, 1);
        std::printf("RANDOM made: %s\n", made.substr(0, made.find('\n')).c_str());
        writePng(P, host, "gui.dump.random.png", "random");
        // Sixteen tabs, the most (the program's and empty ones): RANDOM over them leaves its own only.
        const funkgui::Point tab0 = panel.centreOfTab(0);
        while (panel.fileCount() < static_cast<int>(pg::kMaxFiles))
        {
            const funkgui::Point plus = panel.centreOfNewTab();
            host.click(plus.x, plus.y);
            host.keys("escape");
            host.settle();
        }
        host.click(tab0.x, tab0.y);
        const pg::random::Program other = pg::random::make(77);
        P.eq("random.over_sixteen_asks", !panel.makeRandom(77) && host.chooseMenuItem(1) ? 1 : 0, 1);
        settleRun(processor, host);
        P.eq("random.over_sixteen_its_own", panel.fileCount() == 1 + static_cast<int>(other.library.size())
                                               && panel.editor().text() == other.text && port.status().ok
                                               ? 1 : 0, 1);
        // Back to the program alone, as before.
        while (panel.fileCount() > 1)
        {
            const funkgui::Point x = panel.centreOfCloseTab(panel.fileCount() - 1);
            host.click(x.x, x.y);
            host.chooseMenuItem(1);
            host.settle();
        }
        host.click(tab0.x, tab0.y);
        panel.editor().selectAll();
        panel.editor().insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
        P.eq("random.back", panel.fileCount() == 1 && port.status().ok ? 1 : 0, 1);
    }

    // PROJECTS
    {
        const juce::File folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                      .getChildFile(juce::String(pg::product::kEnvPrefix) + "gui-projects-" + juce::String(juce::Time::currentTimeMillis()));
        folder.deleteRecursively();
        pg::projectstore::setDirectoryForTests(folder);
        const std::string program = editor.text();
        const float W = static_cast<float>(pg::ui::kDefaultWidth), H = static_cast<float>(pg::ui::kDefaultHeight);
        using BL = pg::ui::ProjectBrowser::List;
        pg::ui::ProjectBrowser& browser = panel.projectBrowser();
        const auto click = [&](const funkgui::Rect& r) {
            host.click(r.centreX(), r.centreY());
            host.settle();
        };
        const auto clickRow = [&](BL l, int i) {
            // A project's row scrolled wholly into view first (the list shows so many: its groups make it long), the
            // wheel a notch's third at a time (the list scrolls by px, as the code does).
            const funkgui::Rect list = browser.places(W, H).projects;
            for (int k = 0; k < 64 && l == BL::projects && i >= 0; ++k)
            {
                if (browser.centreOfRow(BL::projects, i, W, H).x > -1.0e3f)
                    break;
                host.wheel(list.centreX(), list.centreY(), i < browser.firstShown(BL::projects) ? 1.0f / 6.0f : -1.0f / 6.0f);
                host.settle();
            }
            const funkgui::Point at = browser.centreOfRow(l, i, W, H);
            host.click(at.x, at.y);
            host.settle();
        };
        // A save (Cmd-S, PROJECTS' Save) reads and writes the project's file off the message thread: it lands at the
        // processor's poll, and the Panel says so at its next frame.
        const auto saved = [&] {
            processor.settle();
            host.tick(2);
        };
        const auto versionsOf = [](const std::string& name) {
            const std::optional<pg::projectstore::Project> p = pg::projectstore::load(name);
            return p ? static_cast<int64_t>(p->versions.size()) : int64_t{ -1 };
        };
        // The user's projects in the list (the factory's follow them, under their caption).
        const auto mine = [&] {
            return static_cast<int64_t>(std::count_if(browser.projectList().begin(), browser.projectList().end(),
                                                      [](const pg::ProjectEntry& e) { return !e.factory; }));
        };
        const funkgui::Point open = panel.centreOfProjects();
        host.click(open.x, open.y);
        host.settle();
        P.eq("projects.opens", browser.isOpen() ? 1 : 0, 1);
        const std::string title = program.substr(3, program.find(':') - 3);   // "// <Title>: ..."
        P.eq("projects.title_in_field", browser.name() == title && browser.saveLabel() == "Save project" ? 1 : 0, 1);
        P.eq("projects.empty_list", mine(), 0);
        host.keys("cmd+a");
        typeText(host, "My Patch");
        host.keys("return");
        host.tick(1);
        saved();
        P.eq("projects.saved_closes", !browser.isOpen() && pg::projectstore::exists("My Patch") ? 1 : 0, 1);
        P.eq("projects.status_says", panel.statusText().find("PROJECT SAVED: MY PATCH") != std::string::npos ? 1 : 0, 1);
        P.eq("projects.pill_names_it", panel.projectText() == "PROJECT  MY PATCH  V1" ? 1 : 0, 1);
        // An edit: EDITED; Cmd-S, version 2; again, nothing new.
        host.click(editor.bounds().x + 200.0f, editor.bounds().y + 40.0f);
        host.keys("end");
        typeText(host, " ");
        host.tick(2);
        P.eq("projects.edited", panel.projectText() == "PROJECT  MY PATCH  V1  EDITED" ? 1 : 0, 1);
        // Held before the store's work (Processor::setSaveGate), the save in flight shows: SAVING, the pill as it was.
        processor.setSaveGate(true);
        host.keys("cmd+s");
        host.tick(2);
        std::printf("cmd-s, in flight: %s / %s\n", panel.statusText().c_str(), panel.projectText().c_str());
        P.eq("projects.cmd_s_in_flight", panel.statusText().find("SAVING MY PATCH...") != std::string::npos
                                             && panel.projectText() == "PROJECT  MY PATCH  V1  EDITED" && versionsOf("My Patch") == 1 ? 1 : 0, 1);
        writePng(P, host, "gui.dump.saving.png", "saving");
        processor.setSaveGate(false);
        saved();
        std::printf("cmd-s: %s / %s\n", panel.statusText().c_str(), panel.projectText().c_str());
        P.eq("projects.cmd_s", panel.statusText().find("SAVED: MY PATCH V2") != std::string::npos
                                   && panel.projectText() == "PROJECT  MY PATCH  V2" && versionsOf("My Patch") == 2 ? 1 : 0, 1);
        host.keys("cmd+s");
        saved();
        P.eq("projects.cmd_s_nothing_new", panel.statusText().find("NOTHING NEW TO SAVE: MY PATCH V2") != std::string::npos
                                               && versionsOf("My Patch") == 2 ? 1 : 0, 1);
        // DRAW: the status's notice runs out (4 s) with no input: that frame draws (Panel.h "Unchanged frames").
        {
            const auto saying = [&] { return panel.statusText().find("NOTHING NEW") != std::string::npos; };
            host.draw();
            for (int k = 0; k < 80 && saying(); ++k)
            {
                host.tick(1, 1.0f / 12.0f);
                if (saying())
                    host.draw();
            }
            P.eq("draw.notice_ends", !saying() && panel.needsDraw() ? 1 : 0, 1);
        }
        // Two more, for the list.
        for (const char* name : { "Another One", "Zebra Pad" })
        {
            host.click(open.x, open.y);
            host.settle();
            host.keys("cmd+a");
            typeText(host, name);
            host.keys("return");
            host.tick(1);
            saved();
        }
        P.eq("projects.three_saved", static_cast<int64_t>(pg::projectstore::list().size()), 3);
        // A preset of the project open (Zebra Pad).
        panel.openProjects(true);
        host.settle();
        P.eq("projects.preset_field", browser.isOpen() && browser.presetMode() && browser.name() == "Preset 1"
                                          && browser.saveLabel() == "Save preset" ? 1 : 0, 1);
        host.keys("cmd+a");
        typeText(host, "Warm");
        host.keys("return");
        host.tick(1);
        P.eq("projects.preset_saved", !browser.isOpen() && panel.statusText().find("PRESET SAVED: WARM") != std::string::npos
                                          && panel.projectText() == "PROJECT  ZEBRA PAD  V1  PRESET  WARM" ? 1 : 0, 1);
        // Open My Patch's version 1 over an edit: asked first, then opened.
        editor.selectAll();
        editor.insert("// an edit no version holds\n" + program);
        host.tick(2);
        host.click(open.x, open.y);
        host.settle();
        const std::vector<pg::ProjectEntry>& list = browser.projectList();
        P.eq("projects.listed_by_name", mine() == 3 && list[0].name == "Another One" && list[1].name == "My Patch"
                                            && list[2].name == "Zebra Pad" ? 1 : 0, 1);
        P.eq("projects.open_chosen", browser.chosen(BL::projects) == browser.rowOf("Zebra Pad") && browser.chosenProject() == "Zebra Pad"
                                         && browser.versionList().size() == 1 && browser.presetList().size() == 1
                                         && browser.chosen(BL::presets) == 0 ? 1 : 0, 1);
        clickRow(BL::projects, browser.rowOf("My Patch"));
        P.eq("projects.row_chosen", browser.chosen(BL::projects) == browser.rowOf("My Patch") && browser.name() == "My Patch"
                                        && browser.versionList().size() == 2 && browser.versionList()[0].number == 2 ? 1 : 0, 1);
        clickRow(BL::versions, 1);
        P.eq("projects.version_chosen", browser.focus() == BL::versions && browser.openLabel() == "Open v1" ? 1 : 0, 1);
        writePng(P, host, "gui.dump.projects.png", "projects");
        click(browser.places(W, H).open);
        P.eq("projects.open_asks", browser.isOpen() && browser.why().find("Open anyway") != std::string::npos ? 1 : 0, 1);
        click(browser.places(W, H).open);
        processor.settle();
        host.tick(2);
        host.settle();
        P.eq("projects.opened", !browser.isOpen() && panel.editor().text() == program ? 1 : 0, 1);   // saved before the edit
        P.eq("projects.opened_runs", port.status().ok ? 1 : 0, 1);
        P.eq("projects.pill_after_open", panel.projectText() == "PROJECT  MY PATCH  V1" ? 1 : 0, 1);
        // Save under another project's name: asked, then a version added to it.
        host.click(open.x, open.y);
        host.settle();
        host.keys("cmd+a");
        typeText(host, "zebra pad");
        click(browser.places(W, H).save);
        P.eq("projects.add_asks", browser.isOpen() && browser.why().find("Add version") != std::string::npos ? 1 : 0, 1);
        click(browser.places(W, H).save);
        saved();
        P.eq("projects.added", !browser.isOpen() && versionsOf("zebra pad") == 2 && pg::projectstore::list().size() == 3 ? 1 : 0, 1);
        // Delete: a project, then a version, each asked first; Escape closes.
        host.click(open.x, open.y);
        host.settle();
        clickRow(BL::projects, browser.rowOf("Another One"));
        click(browser.places(W, H).remove);
        P.eq("projects.delete_asks", browser.isOpen() && pg::projectstore::exists("Another One") ? 1 : 0, 1);
        click(browser.places(W, H).remove);
        P.eq("projects.deleted", browser.isOpen() && !pg::projectstore::exists("Another One") && mine() == 2 ? 1 : 0, 1);
        clickRow(BL::projects, browser.rowOf("My Patch"));
        clickRow(BL::versions, 0);                       // its v2
        click(browser.places(W, H).remove);
        click(browser.places(W, H).remove);
        P.eq("projects.version_deleted", versionsOf("My Patch") == 1 && browser.versionList().size() == 1 ? 1 : 0, 1);
        // A save of the editor's lands while Delete asks (the code window's Cmd-S, through the port): one that changes
        // nothing the card shows leaves the question standing; one that adds a version withdraws it, saying the save
        // changed the lists (never Claude), and deletes nothing.
        {
            clickRow(BL::projects, browser.rowOf("My Patch"));
            click(browser.places(W, H).remove);
            const bool asked = browser.removeLabel() == "Delete it";
            const std::string openName = port.project().name;
            const int openVersion = port.project().version;
            std::string why;
            const bool same = port.startSave(openName, why);
            saved();
            std::printf("save lands, nothing new, Delete asked: %s / [%s] / %s\n", browser.removeLabel().c_str(),
                        browser.why().c_str(), panel.statusText().c_str());
            P.eq("projects.save_lands_question_stands", asked && same && browser.isOpen() && port.project().version == openVersion
                                                            && browser.removeLabel() == "Delete it"
                                                            && browser.why().find("The lists changed") == std::string::npos ? 1 : 0, 1);
            pg::Draft d = port.draft();
            d.files[0].text += "\n// a line the saved version lacks\n";
            port.setDraft(d);
            const bool more = port.startSave(openName, why);
            saved();
            std::printf("save lands, a version more, Delete asked: %s / [%s]\n", browser.removeLabel().c_str(), browser.why().c_str());
            P.eq("projects.save_lands_question_withdrawn", more && browser.isOpen() && port.project().version == openVersion + 1
                                                               && browser.removeLabel() == "Delete"
                                                               && browser.why().find("your save finished") != std::string::npos
                                                               && browser.why().find("Claude") == std::string::npos
                                                               && pg::projectstore::exists("My Patch") ? 1 : 0, 1);
        }
        // FACTORY: its group on top (its header, then the factory projects by name), the user's two after it under
        // UNCATEGORISED.
        {
            const std::vector<pg::ProjectEntry> factory = port.factoryProjects();
            const int header = browser.headerOf("factory"), mineAt = browser.headerOf("uncategorised");
            bool listed = !factory.empty() && header == 0 && mineAt == header + 1 + static_cast<int>(factory.size());
            std::vector<std::string> names;
            for (const pg::ProjectEntry& e : factory)
                names.push_back(e.name);
            std::sort(names.begin(), names.end(), [](const std::string& a, const std::string& b) {
                return pg::ui::projectgroups::lower(a) < pg::ui::projectgroups::lower(b);
            });
            for (std::size_t i = 0; listed && i < names.size(); ++i)
            {
                const pg::ProjectEntry* e = browser.rowProject(header + 1 + static_cast<int>(i));
                listed = e != nullptr && e->name == names[i] && e->factory;
            }
            P.eq("factory.listed", listed ? 1 : 0, 1);
            P.eq("factory.mine_after", mineAt >= 0 && browser.rowProject(mineAt + 1) != nullptr && !browser.rowProject(mineAt + 1)->factory ? 1 : 0, 1);
            // A click on its header folds it (nothing chosen), another opens it.
            const std::string before = browser.chosenProject();
            clickRow(BL::projects, header);
            P.eq("factory.header_folds", browser.headerOf("uncategorised") == 1 && browser.chosenProject() == before ? 1 : 0, 1);
            clickRow(BL::projects, header);
            P.eq("factory.header_opens", browser.headerOf("uncategorised") == mineAt ? 1 : 0, 1);
            if (listed)
            {
                const std::string first = names.front();
                clickRow(BL::projects, browser.rowOf(first));
                P.eq("factory.chosen", browser.chosenProject() == first && browser.versionList().size() == 1
                                           && browser.versionList()[0].number == 1 ? 1 : 0, 1);
                const std::string openName = port.project().name;
                std::printf("factory chosen: field [%s], open [%s], %s\n", browser.name().c_str(), openName.c_str(), browser.why().c_str());
                P.eq("factory.field_keeps_open", !openName.empty() && browser.name() == openName && browser.saveLabel() == "Save version"
                                                     && browser.why().find("open it") != std::string::npos ? 1 : 0, 1);
                const auto f0 = std::find_if(factory.begin(), factory.end(), [&](const pg::ProjectEntry& e) { return e.name == first; });
                P.eq("factory.presets", static_cast<int64_t>(browser.presetList().size()), f0->presets);
                writePng(P, host, "gui.dump.projects.factory.png", "projects_factory");
                click(browser.places(W, H).remove);
                P.eq("factory.delete_refused", browser.isOpen() && browser.why().find("factory project") != std::string::npos
                                                   && pg::projectstore::exists(first) ? 1 : 0, 1);
                host.keys("up");                         // the first row: nothing above it but the header
                host.settle();
                P.eq("factory.up_stays", browser.chosenProject() == first ? 1 : 0, 1);
                clickRow(BL::projects, browser.rowOf(names.back()));
                host.keys("down");                       // past UNCATEGORISED's header, to the user's first
                host.settle();
                P.eq("factory.down_skips_header", browser.chosen(BL::projects) == browser.headerOf("uncategorised") + 1 ? 1 : 0, 1);
                // Save with it chosen: the program open saved under its own name, no project of the factory one's.
                clickRow(BL::projects, browser.rowOf(first));
                const std::size_t projectsBefore = pg::projectstore::list().size();
                click(browser.places(W, H).save);
                saved();
                std::printf("factory chosen, Save: %s\n", panel.statusText().c_str());
                P.eq("factory.save_keeps_program", !browser.isOpen() && pg::projectstore::list().size() == projectsBefore
                                                       && !pg::projectstore::exists(pg::ownName(first))
                                                       && port.project().name == openName ? 1 : 0, 1);
                host.click(open.x, open.y);
                host.settle();
            }
        }
        host.keys("escape");
        host.settle();
        P.eq("projects.escape_closes", browser.isOpen() ? 0 : 1, 1);
        // EXPORT: the card from PROJECTS' Export..., its info typed and chosen, a package written where the chooser
        // says, the info kept; Import... brings it back as a project of its own.
        {
            host.click(open.x, open.y);
            host.settle();
            clickRow(BL::projects, browser.rowOf("My Patch"));
            click(browser.places(W, H).exportIt);
            pg::ui::ExportCard& card = panel.exportCard();
            P.eq("export.opens", card.isOpen() && !browser.isOpen() && card.project() == "My Patch" ? 1 : 0, 1);
            const pg::ui::ExportCard::Places spots = card.places(W, H);
            // A screen reader's ticks, there and back: Every version, the categories and the genres.
            const probe::Ticks ticks = probe::toggleEvery(host, panel, pg::ui::ExportCard::kA11yBase);
            P.eq("export.a11y_ticks", ticks.items, static_cast<int>(1 + spots.categories.size() + spots.genres.size()));
            P.eq("export.a11y_ticks_turn", ticks.turned, ticks.items);
            P.eq("export.a11y_ticks_back", card.isOpen() && card.info().category.empty() && card.info().genres.empty() ? 1 : 0, 1);
            click(spots.description);
            host.setClipboard("A patch for the probe, bright and short.");   // pasted: the keys' list takes no comma
            host.keys("cmd+v");
            host.keys("tab");
            typeText(host, "Probe");
            host.keys("tab");
            host.setClipboard("bright, short");
            host.keys("cmd+v");
            click(spots.categories[1]);
            click(spots.genres[0]);
            click(spots.genres[4]);
            const pg::ProjectInfo entered = card.info();
            std::printf("export info: [%s] [%s] [%s] %zu tags, %zu genres\n", entered.description.c_str(), entered.author.c_str(),
                        entered.category.c_str(), entered.tags.size(), entered.genres.size());
            P.eq("export.info", entered.description == "A patch for the probe, bright and short." && entered.author == "Probe"
                                    && entered.tags == std::vector<std::string>{ "bright", "short" }
                                    && entered.category == pg::ui::ExportCard::categories()[1] && entered.genres.size() == 2 ? 1 : 0, 1);
            writePng(P, host, "gui.dump.export.png", "export");
            // The card says a project's chats never go with it (drawn, and to a screen reader).
            bool says = false;
            for (const funkgui::A11yItem& a : host.accessibility())
                says = says || (a.title == "Export My Patch" && a.help.find("chats with Claude never do") != std::string::npos);
            P.eq("export.says_no_chats", says ? 1 : 0, 1);
            click(card.places(W, H).package);
            const funkgui::FileRequest* asked = host.pendingFiles();
            P.eq("export.asks_where", asked != nullptr && asked->mode == funkgui::FileRequest::Mode::save
                                          && asked->suggestedName == "My Patch.fmpack" ? 1 : 0, 1);
            const juce::File target = folder.getChildFile("out").getChildFile("My Patch.fmpack");
            target.getParentDirectory().createDirectory();
            // The export runs on the processor's own thread (EditorPort::startExport): the card says so until it lands.
            const auto landed = [&] {
                for (const auto by = std::chrono::steady_clock::now() + probe::kWorkWait;
                     (card.running() || port.exporting().busy) && std::chrono::steady_clock::now() < by;)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                    processor.settle();
                    host.tick(1);
                }
                host.settle();
                return !card.running();
            };
            const int parsed0 = pg::projectstore::parses(), reader0 = pg::projectstore::readerParses();
            host.returnFiles({ target.getFullPathName().toStdString() });
            host.settle();
            P.eq("export.landed", landed() ? 1 : 0, 1);
            // The project's file is read on the job's thread, never the message thread (the store's parses there aside
            // from its Reader's: none counted outside the job, which reads through projectstore::load too).
            std::printf("export: %s (%d parse(s), %d by the Reader)\n", card.why().c_str(), pg::projectstore::parses() - parsed0,
                        pg::projectstore::readerParses() - reader0);
            P.eq("export.written", target.existsAsFile() && card.why().find("Exported My Patch.fmpack") != std::string::npos ? 1 : 0, 1);
            P.eq("export.info_kept", port.projectInfo("My Patch").author == "Probe" ? 1 : 0, 1);
            // An export never replaces a file: the same path again is refused in the refusal's words, the card asking for
            // another name, the file as it was.
            {
                const juce::int64 before = target.getSize();
                const juce::Time when = target.getLastModificationTime();
                click(card.places(W, H).package);
                host.returnFiles({ target.getFullPathName().toStdString() });
                host.settle();
                (void)landed();
                std::printf("refused: %s\n", card.why().c_str());
                P.eq("export.refused_there_already", card.isOpen() && card.why().find("is there already: an export never replaces a file") != std::string::npos
                                                         && card.why().find("choose another name") != std::string::npos ? 1 : 0, 1);
                P.eq("export.refused_file_kept", target.getSize() == before && target.getLastModificationTime() == when ? 1 : 0, 1);
                writePng(P, host, "gui.dump.export.refused.png", "export_refused");
            }
            // The name suggested is free where the chooser starts (EditorPort::exportFolder): one there takes a number.
            {
                const juce::File start(juce::String::fromUTF8(port.exportFolder().c_str()));
                const juce::File taken = start.getChildFile("My Patch.fmpack");
                const bool made = taken.replaceWithText("taken");
                click(card.places(W, H).package);
                asked = host.pendingFiles();
                P.eq("export.free_name", made && asked != nullptr && asked->suggestedName == "My Patch 2.fmpack" ? 1 : 0, 1);
                host.cancelFiles();                      // the chooser cancelled: nothing written
                host.settle();
                P.eq("export.chooser_cancelled", !card.running() && taken.loadFileAsString() == "taken"
                                                     && !start.getChildFile("My Patch 2.fmpack").exists() ? 1 : 0, 1);
                (void)taken.deleteFile();
            }
            host.keys("escape");
            host.settle();
            P.eq("export.escape_closes", card.isOpen() ? 0 : 1, 1);
            // A press outside the card closes it as Done does, and reaches nothing under it; one on its edge does not.
            {
                host.click(open.x, open.y);
                host.settle();
                clickRow(BL::projects, browser.rowOf("My Patch"));
                click(browser.places(W, H).exportIt);
                const funkgui::Rect box = card.places(W, H).box;
                host.click(box.x + 2.0f, box.y + box.h * 0.5f);   // the card's edge, inside it
                host.settle();
                P.eq("export.edge_keeps", card.isOpen() ? 1 : 0, 1);
                host.doubleClick(open.x, open.y);   // outside, over the PROJECTS pill: its double-click opens nothing
                host.settle();
                P.eq("export.outside_closes", !card.isOpen() && !browser.isOpen() ? 1 : 0, 1);
            }
            // Import: a project of its own, chosen in PROJECTS.
            host.click(open.x, open.y);
            host.settle();
            click(browser.places(W, H).importIt);
            asked = host.pendingFiles();
            P.eq("import.asks", asked != nullptr && asked->mode == funkgui::FileRequest::Mode::openMany
                                    && asked->pattern.find("*.fmpack") != std::string::npos ? 1 : 0, 1);
            host.returnFiles({ target.getFullPathName().toStdString() });
            host.settle();
            const int chosen = browser.chosen(BL::projects);
            P.eq("import.added", pg::projectstore::exists("My Patch 2") && browser.isOpen() && chosen >= 0
                                     && browser.chosenProject() == "My Patch 2"
                                     && panel.statusText().find("IMPORTED: MY PATCH 2") != std::string::npos ? 1 : 0, 1);
            P.eq("import.info_with_it", port.projectInfo("My Patch 2").tags == entered.tags ? 1 : 0, 1);
            host.keys("escape");
            host.settle();
            // A factory project's: its info shown as it is, read-only; its package written; Done closes.
            if (const std::vector<pg::ProjectEntry> factory = port.factoryProjects(); !factory.empty())
            {
                host.click(open.x, open.y);
                host.settle();
                clickRow(BL::projects, browser.rowOf(factory[0].name));
                click(browser.places(W, H).exportIt);
                P.eq("export.factory_opens", card.isOpen() && card.readOnly() && card.project() == factory[0].name ? 1 : 0, 1);
                const pg::ProjectInfo shown = card.info();
                const pg::ui::ExportCard::Places fs = card.places(W, H);
                click(fs.description);
                typeText(host, "x");
                host.keys("tab");
                typeText(host, "y");
                click(fs.categories[0]);
                click(fs.genres[0]);
                P.eq("export.factory_info_as_is", card.info() == shown && shown == port.projectInfo(factory[0].name) ? 1 : 0, 1);
                writePng(P, host, "gui.dump.export.factory.png", "export_factory");
                click(fs.package);
                asked = host.pendingFiles();
                const std::string file = pg::ownName(factory[0].name) + ".fmpack";
                P.eq("export.factory_asks_where", asked != nullptr && asked->suggestedName == file ? 1 : 0, 1);
                const juce::File packed = folder.getChildFile("out").getChildFile(juce::String(file));
                host.returnFiles({ packed.getFullPathName().toStdString() });
                host.settle();
                (void)landed();
                std::printf("factory export: %s\n", card.why().c_str());
                P.eq("export.factory_written", packed.existsAsFile() && card.why().find("Exported ") != std::string::npos ? 1 : 0, 1);
                click(card.places(W, H).done);
                P.eq("export.factory_done_closes", card.isOpen() ? 0 : 1, 1);
            }
        }
        // Back: the program as it was.
        editor.selectAll();
        editor.insert(program);
        host.keys("cmd+return");
        settleRun(processor, host);
        pg::projectstore::setDirectoryForTests({});
        folder.deleteRecursively();
    }

    // KEYS
    {
        const funkgui::Point inside{ editor.bounds().x + 200.0f, editor.bounds().y + 40.0f };
        host.click(inside.x, inside.y);
        P.eq("keys.click_gives_caret", editor.focused() ? 1 : 0, 1);
        host.keys("escape");
        P.eq("keys.escape_leaves", editor.focused() ? 0 : 1, 1);
        const std::string text = editor.text();
        host.keys("tab,x");
        P.eq("keys.text_untouched", editor.text() == text ? 1 : 0, 1);
        host.keys("escape");                                      // the focus ring off again
    }

    // The footer's line of an item pressed, the pointer gone from it and the focus nowhere (the item last touched's), as
    // its text's primitives: 0 when it says nothing.
    const auto footerOfLast = [&] { return countTag(host.draw(), funkgui::tags::hint); };
    const auto pressAndLeave = [&](funkgui::Point p) {
        const funkgui::Point away{ 10.0f, static_cast<float>(pg::ui::kDefaultHeight) - 4.0f };
        host.click(editor.bounds().x + 200.0f, editor.bounds().y + 40.0f);
        host.click(away.x, away.y);                               // beside everything: the caret goes
        host.click(p.x, p.y);
        host.move(away.x, away.y);
    };

    // FROZEN: blocks with no dial moving until the frozen copy plays (the freezer's delay a quarter second here, as
    // plugin.process has it), then a frame: the snowflake left of the load, the word gone.
    {
        constexpr bool kInstrument = pg::product::kIsInstrument;
        constexpr double kRate = 48000.0;
        constexpr int kBlock = 256;
        processor.compiler().setFreezing(true, 0.25);
        processor.prepareToPlay(kRate, kBlock);
        juce::AudioBuffer<float> buffer(2, kBlock);
        double phase = 0.0;
        const auto frozenBy = std::chrono::steady_clock::now() + probe::kWorkWait;   // the freezer's compile
        for (int k = 0; !processor.engine().frozen() && std::chrono::steady_clock::now() < frozenBy; ++k)
        {
            juce::MidiBuffer midi;
            if (kInstrument && k == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(100)), 0);
            for (int i = 0; i < kBlock; ++i)
            {
                const float v = kInstrument ? 0.0f : static_cast<float>(0.25 * std::sin(phase));
                phase += 2.0 * 3.14159265358979 * 440.0 / kRate;
                buffer.setSample(0, i, v);
                buffer.setSample(1, i, v);
            }
            processor.processBlock(buffer, midi);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        P.eq("frozen.plays", processor.engine().frozen() ? 1 : 0, 1);
        host.tick(2);
        host.settle();
        std::printf("meter: %s\n", panel.meterText().c_str());
        P.eq("frozen.snowflake_shown", panel.frozenShown() ? 1 : 0, 1);
        P.eq("frozen.no_word", panel.meterText().find("FROZEN") == std::string::npos ? 1 : 0, 1);
        P.eq("frozen.load_shown", panel.meterText().find("CPU ") != std::string::npos ? 1 : 0, 1);
        const funkgui::PrimList& frame = host.draw();
        P.ge("frozen.snowflake_drawn", countTag(frame, pg::ui::kFrozenTag), 9.0);   // three strokes and six Vs
        P.eq("frozen.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
        // Left of the load's text and clear of the CODE / PANEL switch (its track 3 px past the PANEL half); its title
        // says what it means.
        const funkgui::Point flake = panel.centreOfFrozen();
        P.ge("frozen.clear_of_switch", static_cast<double>(flake.x) - 9.0, static_cast<double>(panel.centreOfView(true).x) + 42.0 + 3.0);
        bool titled = false;
        std::vector<funkgui::A11yItem> items;
        panel.accessibility(items);
        for (const funkgui::A11yItem& it : items)
            titled = titled || (it.bounds.contains(flake) && it.title == "Frozen: the dials are compiled into the code while they hold still");
        P.eq("frozen.a11y_title", titled ? 1 : 0, 1);
        writePng(P, host, "gui.dump.frozen.png", "frozen");
        {
            // The same in PAPER: a Panel of its own on the copy that still plays.
            funkgui::UiPreferences::get().setTheme(1);
            pg::ui::Panel paper(processor.ports(), port);
            funkgui::HeadlessHost paperHost(paper, 1, 2.0f);
            paperHost.setZoom({ 100, 125, 150, 200 }, 100);
            paperHost.settle();
            P.eq("frozen.paper_shown", paper.frozenShown() ? 1 : 0, 1);
            writePng(P, paperHost, "gui.dump.frozen.paper.png", "frozen.paper");
            funkgui::UiPreferences::get().setTheme(0);
        }
        // The footer keeps the snowflake's line after a press on it, and drops it once the program's own code plays.
        pressAndLeave(flake);
        host.tick(1);
        const int said = panel.frozenShown() ? footerOfLast() : 0;
        processor.engine().setOwnCode(true);
        {
            juce::MidiBuffer none;
            buffer.clear();
            processor.processBlock(buffer, none);
        }
        host.tick(1);
        std::printf("frozen: the footer's line %d glyphs, then %d\n", said, footerOfLast());
        P.eq("frozen.footer_goes_with_it", said > 0 && !panel.frozenShown() && footerOfLast() == 0 ? 1 : 0, 1);
        processor.engine().setOwnCode(false);
        processor.compiler().setFreezing(true);                  // back to its own delay
    }

    // RECORD: the capture tool's recorder, armed as its arm arms it (mode last); the status bar's REC and Mark.
    {
        constexpr double kRate = 48000.0;
        constexpr int kBlock = 256;
        processor.prepareToPlay(kRate, kBlock);
        juce::AudioBuffer<float> buffer(2, kBlock);
        const auto blocks = [&](int count) {
            for (int k = 0; k < count; ++k)
            {
                juce::MidiBuffer midi;
                buffer.clear();
                processor.processBlock(buffer, midi);
            }
        };
        const auto has = [](const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; };
        P.eq("record.off", panel.recordShown() ? 0 : 1, 1);
        const pg::capture::Reply armed = processor.recorder().act(pg::capture::Action::arm, {});
        P.eq("record.armed", armed.armedNow ? 1 : 0, 1);
        host.tick(8);
        host.settle();
        std::printf("record: %s\n", panel.recordText().c_str());
        P.eq("record.waiting", panel.recordShown() && panel.recordText() == "REC   WAITING TO START" ? 1 : 0, 1);
        std::string why;
        P.eq("record.waiting_no_mark", port.markRecording(why) ? 0 : 1, 1);
        blocks(100);                                             // 25,600 samples: 0.53 s
        host.tick(8);
        host.settle();
        std::printf("record: %s\n", panel.recordText().c_str());
        P.eq("record.shown", panel.recordText() == "REC   0.5 S" ? 1 : 0, 1);
        const funkgui::Point mark = panel.centreOfMark();
        host.click(mark.x, mark.y);                              // m1 at 25,600
        host.tick(1);
        P.eq("record.click_marks", has(panel.statusText(), "MARKED M1") ? 1 : 0, 1);
        blocks(60);
        host.keys("cmd+shift+m");                                // m2 at 40,960
        host.tick(1);
        P.eq("record.key_marks", has(panel.statusText(), "MARKED M2") ? 1 : 0, 1);
        blocks(40);
        host.tick(8);
        host.settle();
        std::printf("record: %s; status: %s\n", panel.recordText().c_str(), panel.statusText().c_str());
        P.eq("record.counts", panel.recordText() == "REC   1.1 S   2 MARKS" ? 1 : 0, 1);
        const funkgui::PrimList& frame = host.draw();
        P.ge("record.drawn", countTag(frame, pg::ui::kRecordTag), 2.0);   // the dot and the words
        P.eq("record.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
        bool titled = false;
        std::vector<funkgui::A11yItem> items;
        panel.accessibility(items);
        for (const funkgui::A11yItem& it : items)
            titled = titled || (it.bounds.contains(mark) && it.title == "Mark this moment in the recording for Claude");
        P.eq("record.a11y_title", titled ? 1 : 0, 1);
        writePng(P, host, "gui.dump.recording.png", "recording");
        {
            funkgui::UiPreferences::get().setTheme(1);
            pg::ui::Panel paper(processor.ports(), port);
            funkgui::HeadlessHost paperHost(paper, 1, 2.0f);
            paperHost.setZoom({ 100, 125, 150, 200 }, 100);
            paperHost.tick(8);
            paperHost.settle();
            P.eq("record.paper_shown", paper.recordShown() ? 1 : 0, 1);
            // Mark clear of the zoom's pill, which shows once the host offers its steps (after the Panel's first layout).
            const funkgui::Point m = paper.centreOfMark(), z = paper.centreOfZoom();
            std::printf("record, paper: Mark at %.1f, the zoom at %.1f\n", static_cast<double>(m.x), static_cast<double>(z.x));
            P.ge("record.clear_of_zoom", static_cast<double>(z.x - m.x), 60.0);
            writePng(P, paperHost, "gui.dump.recording.paper.png", "recording.paper");
            funkgui::UiPreferences::get().setTheme(0);
        }
        const pg::capture::Reply stopped = processor.recorder().act(pg::capture::Action::stop, {});
        const std::vector<pg::capture::Mark> marks = stopped.take != nullptr ? stopped.take->marks : std::vector<pg::capture::Mark>{};
        for (const pg::capture::Mark& m : marks)
            std::printf("mark m%d at sample %llu\n", m.number, static_cast<unsigned long long>(m.sample));
        const auto near = [](uint64_t at, uint64_t want) { return at + kBlock >= want && at <= want + kBlock; };
        P.eq("record.take_marks", marks.size() == 2 && marks[0].number == 1 && marks[1].number == 2
                                      && near(marks[0].sample, 100 * kBlock) && near(marks[1].sample, 160 * kBlock) ? 1 : 0, 1);
        host.tick(8);
        host.settle();
        P.eq("record.gone_when_kept", panel.recordShown() ? 0 : 1, 1);
        funkgui::KeyEvent cmdShiftM;
        cmdShiftM.ch = U'm';
        cmdShiftM.mods.cmd = true;
        cmdShiftM.mods.shift = true;
        P.eq("record.key_idle", !panel.key(cmdShiftM) && processor.recorder().act(pg::capture::Action::take, {}).take->marks.size() == 2 ? 1 : 0, 1);
        processor.recorder().act(pg::capture::Action::forget, {});
    }

    // STOPPED: a program whose process never ends, run while blocks play (Compiler.h, "A program that stops"): it
    // stops at its first block, the program before plays again, and the status and the problems list say why.
    {
        constexpr bool kInstrument = pg::product::kIsInstrument;
        constexpr int kBlock = 256;
        const pg::Sources before = port.running();
        const std::string stopping = std::string("module ") + (kInstrument ? "Voice" : "Effect") + "\n{\n    int spins;\n\n"
                                   + (kInstrument ? "    void start(float note, float velocity) {}\n\n" : "")
                                   + "    " + (kInstrument ? "bool" : "void")
                                   + " process(float* restrict left, float* restrict right, int n)\n    {\n        while (1)\n"
                                     "            spins = spins + 1;\n    }\n};\n";
        editor.selectAll();
        editor.insert(stopping);
        host.keys("cmd+return");
        settleRun(processor, host);
        juce::AudioBuffer<float> buffer(2, kBlock);
        const auto stoppedBy = std::chrono::steady_clock::now() + probe::kWorkWait;   // the program before compiled
        for (int k = 0; !(port.status().stopped && port.running() == before) && std::chrono::steady_clock::now() < stoppedBy; ++k)
        {
            juce::MidiBuffer midi;
            if (kInstrument && k == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(100)), 0);
            buffer.clear();
            processor.processBlock(buffer, midi);
            processor.settle();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        host.tick(300);                                           // past a notice an earlier step left (4 s)
        host.settle();
        std::printf("status: %s\n", panel.statusText().c_str());
        for (const pg::ui::Problem& p : panel.problems())
            std::printf("problem %d:%d %s %s\n", p.line, p.column, p.error ? "error" : "note", p.text.c_str());
        P.eq("stopped.status", panel.statusText().rfind("STOPPED: A LOOP THAT NEVER ENDS?   THE PROGRAM BEFORE PLAYS AGAIN", 0) == 0 ? 1 : 0, 1);
        P.eq("stopped.before_plays", port.running() == before ? 1 : 0, 1);
        P.eq("stopped.listed", panel.problems().empty() ? 0 : 1, 1);
        P.eq("stopped.line", panel.problems().empty() ? 0 : panel.problems()[0].line, kInstrument ? 7 : 5);
        const funkgui::PrimList& frame = host.draw();
        P.ge("stopped.problem_drawn", countTag(frame, pg::ui::kProblemTag), 1.0);
        P.eq("stopped.missing_glyphs", static_cast<int64_t>(frame.missingGlyphs), 0);
        writePng(P, host, "gui.dump.stopped.png", "stopped");

        // A program that writes outside its array at its first block (its bounds checks, Patch.h): said so.
        const std::string outside = std::string("module ") + (kInstrument ? "Voice" : "Effect") + "\n{\n    float line[16];\n"
                                    "    int k;\n\n    void init(float rate) { k = 16; }\n\n"
                                  + (kInstrument ? "    void start(float note, float velocity) {}\n\n" : "")
                                  + "    " + (kInstrument ? "bool" : "void")
                                  + " process(float* restrict left, float* restrict right, int n)\n    {\n        line[k] = 1.0f;\n"
                                  + (kInstrument ? "        return true;\n" : "") + "    }\n};\n";
        editor.selectAll();
        editor.insert(outside);
        host.keys("cmd+return");
        settleRun(processor, host);
        const uint64_t stoppedBefore = port.status().stoppedProgram;
        const auto againBy = std::chrono::steady_clock::now() + probe::kWorkWait;
        for (int k = 0; !(port.status().stopped && port.status().stoppedProgram != stoppedBefore && port.running() == before)
                        && std::chrono::steady_clock::now() < againBy;
             ++k)
        {
            juce::MidiBuffer midi;
            if (kInstrument && k == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(100)), 0);
            buffer.clear();
            processor.processBlock(buffer, midi);
            processor.settle();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        host.tick(300);
        host.settle();
        std::printf("status: %s\n", panel.statusText().c_str());
        for (const pg::ui::Problem& p : panel.problems())
            std::printf("problem %d:%d %s %s\n", p.line, p.column, p.error ? "error" : "note", p.text.c_str());
        P.eq("stopped.bounds_status", panel.statusText().rfind("STOPPED: AN INDEX OUTSIDE ITS ARRAY   THE PROGRAM BEFORE PLAYS AGAIN", 0)
                                          == 0 ? 1 : 0, 1);
        P.eq("stopped.bounds_before_plays", port.running() == before ? 1 : 0, 1);
        P.eq("stopped.bounds_line", panel.problems().empty() ? 0 : panel.problems()[0].line, kInstrument ? 12 : 10);
        P.eq("stopped.bounds_column", panel.problems().empty() ? 0 : panel.problems()[0].column, 13);
        P.eq("stopped.bounds_says_it", !panel.problems().empty() && panel.problems()[0].text.find("index 16 out of bounds for 'line'")
                                                                     != std::string::npos ? 1 : 0, 1);
        const funkgui::PrimList& bounded = host.draw();
        P.ge("stopped.bounds_problem_drawn", countTag(bounded, pg::ui::kProblemTag), 1.0);
        P.eq("stopped.bounds_missing_glyphs", static_cast<int64_t>(bounded.missingGlyphs), 0);
        writePng(P, host, "gui.dump.stopped.bounds.png", "stopped_bounds");

        // One a state load brought, which stops with none before it to go back to, then a RUN that does not compile: the
        // status says nothing plays, never that the last program does.
        (void)processor.compiler().compileNow(pg::singleFile(stopping), false);
        const auto silentBy = std::chrono::steady_clock::now() + probe::kWorkWait;
        for (int k = 0; !(port.status().stopped && port.status().silent) && std::chrono::steady_clock::now() < silentBy; ++k)
        {
            juce::MidiBuffer midi;
            if (kInstrument && k == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(100)), 0);
            buffer.clear();
            processor.processBlock(buffer, midi);
            processor.settle();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        editor.selectAll();
        editor.insert("module");
        host.keys("cmd+return");
        settleRun(processor, host);
        host.tick(300);
        host.settle();
        std::printf("status: %s\n", panel.statusText().c_str());
        P.eq("stopped.silent_status", panel.statusText().find(" ERROR") != std::string::npos
                                          && panel.statusText().find("   NOTHING PLAYS") != std::string::npos ? 1 : 0, 1);

        // One that stops after a RUN that does not compile: that RUN's error stays listed, and the status says both.
        port.run(before);
        processor.settle();
        port.run(pg::singleFile(stopping));
        processor.settle();
        host.keys("cmd+return");
        settleRun(processor, host);
        const auto besideBy = std::chrono::steady_clock::now() + probe::kWorkWait;
        for (int k = 0; !(port.status().playedStopped != 0 && port.running() == before) && std::chrono::steady_clock::now() < besideBy; ++k)
        {
            juce::MidiBuffer midi;
            if (kInstrument && k == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(100)), 0);
            buffer.clear();
            processor.processBlock(buffer, midi);
            processor.settle();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        host.tick(300);
        host.settle();
        std::printf("status: %s\n", panel.statusText().c_str());
        P.eq("stopped.beside_status", panel.statusText().rfind("1 ERROR   WHAT PLAYED STOPPED: THE PROGRAM BEFORE PLAYS AGAIN", 0) == 0 ? 1 : 0, 1);
        P.eq("stopped.beside_error_listed", panel.problems().size() == 1 && panel.problems()[0].line == 1
                                                && panel.problems()[0].text.find("syntax error") != std::string::npos ? 1 : 0, 1);
    }

    // ALERTS: a program that writes NaN and 100 (an instrument's low note the NaN, its high one the 100): the alerts'
    // short words are drawn in the load's place, clear of the CODE / PANEL switch with the snowflake's room beside them,
    // and the footer's words are whole, with the load.
    {
        constexpr bool kInstrument = pg::product::kIsInstrument;
        constexpr int kBlock = 256;
        const std::string loud = kInstrument
            ? "module Voice\n{\n    bool bad;\n    void start(float note, float velocity) { bad = note < 60; }\n"
              "    bool process(float* restrict left, float* restrict right, int n)\n    {\n        for (int i = 0; i < n; ++i)\n"
              "        {\n            left[i] += bad ? sqrtf(-1.0f) : 100.0f;\n            right[i] += 100.0f;\n        }\n"
              "        return true;\n    }\n};\n"
            : "module Effect\n{\n    void process(float* restrict left, float* restrict right, int n)\n    {\n"
              "        for (int i = 0; i < n; ++i)\n        {\n            left[i] = i == 0 ? sqrtf(-1.0f) : 100.0f;\n"
              "            right[i] = 100.0f;\n        }\n    }\n};\n";
        editor.selectAll();
        editor.insert(loud);
        host.keys("cmd+return");
        settleRun(processor, host);
        juce::AudioBuffer<float> buffer(2, kBlock);
        for (int k = 0; k < 60; ++k)
        {
            juce::MidiBuffer midi;
            if (kInstrument && k % 10 == 0)
            {
                midi.addEvent(juce::MidiMessage::noteOn(1, 48, static_cast<juce::uint8>(100)), 0);
                midi.addEvent(juce::MidiMessage::noteOn(1, 72, static_cast<juce::uint8>(100)), 0);
            }
            buffer.clear();
            processor.processBlock(buffer, midi);
        }
        processor.settle();
        host.tick(1, 0.3f);                                       // the meter's next look
        host.tick(1);
        const double track = static_cast<double>(panel.centreOfView(true).x) + 42.0 + 3.0;   // as FROZEN's
        const std::string whole = panel.meterText();
        std::printf("alerts: \"%s\" from %.1f, the switch ends at %.1f; the footer \"%s\"\n", panel.meterShown().c_str(),
                    static_cast<double>(panel.meterBox().x), track, whole.c_str());
        P.eq("alerts.short", panel.meterShown() == "NAN, CLIPPED" ? 1 : 0, 1);
        P.eq("alerts.whole", whole.rfind("NAN REPLACED   CLIPPED   CPU ", 0) == 0 ? 1 : 0, 1);
        P.ge("alerts.clear_of_switch", static_cast<double>(panel.meterBox().x) - 6.0 - 11.0, track);   // the snowflake's gap and box
        double left = 1.0e9;                                      // the top bar's text right of the switch, as drawn
        for (const funkgui::Prim& p : host.draw().prims)
            if (p.tag == pg::ui::kHeaderTextTag && static_cast<funkgui::PrimKind>(static_cast<int>(p.d2[2])) == funkgui::PrimKind::text
                && p.y0 < 60.0f && static_cast<double>(p.x0) > static_cast<double>(panel.centreOfView(false).x) - 42.0)
                left = std::min(left, static_cast<double>(p.x0));
        P.in("alerts.drawn_from", left, static_cast<double>(panel.meterBox().x) - 2.0, static_cast<double>(panel.meterBox().x) + 4.0);
        // Pressed, and the pointer gone: the footer goes on saying them, until the guard has rested and they are gone.
        pressAndLeave({ panel.meterBox().centreX(), panel.meterBox().centreY() });
        const int said = footerOfLast();
        const auto restedBy = std::chrono::steady_clock::now() + probe::kWorkWait;
        while (panel.meterShown() == "NAN, CLIPPED" && std::chrono::steady_clock::now() < restedBy)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            processor.settle();
            host.tick(1, 0.3f);
        }
        std::printf("alerts: the footer's line %d glyphs, then %d beside \"%s\"\n", said, footerOfLast(), panel.meterShown().c_str());
        P.eq("alerts.footer_goes_with_them", said > 0 && panel.meterShown().rfind("CPU ", 0) == 0 && footerOfLast() == 0 ? 1 : 0, 1);
    }
    return P.finish();
}
