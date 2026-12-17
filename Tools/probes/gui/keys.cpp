// PROBE name=gui.keys timeout=240
//
// gui.keys: the keys FunkGui's EditorHost delivers since v0.29.0 that it never asked the Panel about before: F1 to F12
// and Insert. The editor never uses them, so a plug-in's host keeps them as it always did (a DAW's F-keys: its windows,
// its transport). Panel::key answers false for each, before anything else: no input noted (wantsFullRate unchanged),
// nothing drawn again (needsDraw unchanged, the next frame's recording the same: funkgui::sameDrawing), and the state
// it was in unchanged (a card still open, a field still taking keys). It checks, for F1, F5, F12 and Insert, in each
// place that takes every other key:
//   CODE       the code editor with the caret in it; its find bar; its go-to-line bar; a tab being renamed
//   SCHEMATIC  a netlist's Schematic view
//   CHAT       the chat's message box
//   CARDS      each card open: the key dialog, SETTINGS, PROJECTS, the presets' list, EXPORT, GIT, the name card, the
//              update card, What's new, A/B and COMPARE (the website's offer is no card: the panel takes every key)
// The installer's Panel answers the same (installer.gui KEYS).
#include "Probe.h"

#include "editor/AbCard.h"
#include "editor/CodeAssist.h"
#include "editor/DiffCard.h"
#include "editor/ExportCard.h"
#include "editor/GitCard.h"
#include "editor/NameCard.h"
#include "editor/Panel.h"
#include "editor/PresetPicker.h"
#include "editor/ProjectBrowser.h"
#include "editor/SettingsCard.h"
#include "editor/UpdateCards.h"
#include "plugin/EditorPort.h"
#include "plugin/Processor.h"
#include "plugin/ProjectStore.h"

#include "Library.h"
#include "Product.h"

#include <funkgui/canvas/FrameCompare.h>
#include <funkgui/canvas/PrimList.h>
#include <funkgui/panel/HeadlessGuiScope.h>
#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/prefs/UiPreferences.h>
#include <funkgui/widgets/TextEditor.h>

#include <juce_core/juce_core.h>

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace pg = playground;

namespace
{
    struct Named
    {
        funkgui::Key key;
        const char* name;
    };
    constexpr Named kKeys[] = { { funkgui::Key::f1, "f1" }, { funkgui::Key::f5, "f5" }, { funkgui::Key::f12, "f12" },
                                { funkgui::Key::insert, "insert" } };

    void settle(funkgui::HeadlessHost& host)
    {
        host.tick(2);
        host.settle();
    }

    // Each key, plain and with each modifier, answered false with nothing noted, drawn or changed. `still` says the
    // place is as it was (a card open, a field taking keys); it is asked before and after.
    void check(funkgui::test::Probe& P, pg::ui::Panel& panel, funkgui::HeadlessHost& host, const std::string& place,
               const std::function<bool()>& still)
    {
        settle(host);
        P.eq(place + ".there", still() ? 1 : 0, 1);
        const funkgui::PrimList before = host.draw();
        const bool needed = panel.needsDraw(), full = panel.wantsFullRate();
        for (const Named& k : kKeys)
        {
            int answered = 0;
            for (int m = 0; m < 4; ++m)
            {
                funkgui::KeyEvent e;
                e.key = k.key;
                e.mods.shift = m == 1;
                e.mods.cmd = m == 2;
                e.mods.alt = m == 3;
                answered += panel.key(e) ? 1 : 0;
                e.repeat = true;                         // the system's repeat of a held key: the same answer
                answered += panel.key(e) ? 1 : 0;
            }
            P.eq(place + "." + k.name + "_not_taken", answered, 0);
        }
        const bool neededAfter = panel.needsDraw(), fullAfter = panel.wantsFullRate();
        P.eq(place + ".no_input_noted", fullAfter == full ? 1 : 0, 1);
        P.eq(place + ".nothing_due", neededAfter == needed ? 1 : 0, 1);
        if (neededAfter != needed)
            std::printf("%s: needsDraw %d -> %d: %s\n", place.c_str(), needed ? 1 : 0, neededAfter ? 1 : 0,
                        panel.drawReason().c_str());
        const funkgui::PrimList& after = host.draw();
        P.eq(place + ".same_frame", funkgui::sameDrawing(before, after) ? 1 : 0, 1);
        P.eq(place + ".still_there", still() ? 1 : 0, 1);
    }

    std::string program()
    {
        return pg::product::kIsInstrument
                   ? "// Keys: a voice\nmodule Voice\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                     "    float phase;\n    void start(float note, float velocity) { phase = 0.0f; }\n"
                     "    bool process(float* l, float* r, int n)\n    {\n        for (int i = 0; i < n; ++i)\n        {\n"
                     "            phase = phase + 0.01f;\n            if (phase > 1.0f)\n                phase = phase - 1.0f;\n"
                     "            l[i] = level * (phase - 0.5f);\n            r[i] = l[i];\n        }\n        return true;\n    }\n}\n"
                   : "// Keys: a gain\nmodule Effect\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                     "    void process(float* l, float* r, int n)\n    {\n        for (int i = 0; i < n; ++i)\n        {\n"
                     "            l[i] = l[i] * level;\n            r[i] = r[i] * level;\n        }\n    }\n}\n";
    }
}

PROBE(gui, keys)
{
    const funkgui::HeadlessGuiScope gui;
    funkgui::UiPreferences::get().setBackend(funkgui::UiPreferences::memoryBackend());   // never the user's file
    funkgui::UiPreferences::get().setTheme(0);
    const juce::File temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile(juce::String(pg::product::kEnvPrefix) + "gui-keys-"
                                              + juce::String(juce::Time::currentTimeMillis()));
    temp.deleteRecursively();
    temp.createDirectory();
    pg::projectstore::setDirectoryForTests(temp.getChildFile("projects"));

    pg::Processor processor;
    processor.compiler().setFreezing(false);
    pg::EditorPort& port = processor.editorPort();
    const pg::LibraryFile* tone = pg::findLibraryFile("diodetone.cir");
    P.eq("setup.netlist", tone != nullptr ? 1 : 0, 1);
    pg::Sources files{ { pg::kProgramName, program() } };
    if (tone != nullptr)
        files.push_back({ "tone.cir", tone->source });
    port.setDraft({ files, 0 });
    port.run(files);
    processor.settle();
    const std::string project = "Keys";
    std::string why;
    pg::SavedVersion saved;
    P.eq("setup.v1", port.saveVersion(project, saved, why) ? 1 : 0, 1);
    files[0].text += "// a second version\n";
    port.setDraft({ files, 0 });
    port.run(files);
    processor.settle();
    P.eq("setup.v2", port.saveVersion(project, saved, why) && saved.number == 2 ? 1 : 0, 1);
    P.eq("setup.preset", port.savePreset("Bright", why) ? 1 : 0, 1);
    processor.settle();

    pg::ui::Panel panel(processor.ports(), port);
    funkgui::HeadlessHost host(panel, 0, 2.0f);
    host.settle();
    processor.settle();
    settle(host);

    // ---- CODE ----------------------------------------------------------------------------------------------------------
    {
        funkgui::TextEditor& ed = panel.editor();
        const funkgui::Rect a = ed.textArea();
        host.click(a.x + 30.0f, a.y + 4.0f);
        const std::string text = ed.text();
        check(P, panel, host, "code.editor", [&] { return ed.focused() && ed.text() == text; });

        pg::ui::CodeAssist& code = panel.codeAssist();
        host.keys("cmd+f");
        check(P, panel, host, "code.find", [&] { return code.findOpen() && code.takesKeys(); });
        host.keys("escape");
        settle(host);

        host.keys("ctrl+g");
        check(P, panel, host, "code.goto", [&] { return code.goToOpen(); });
        host.keys("escape");
        settle(host);

        const funkgui::Point t0 = panel.centreOfTab(0);
        host.doubleClick(t0.x, t0.y);
        check(P, panel, host, "code.rename", [&] { return panel.renamingFile(); });
        host.keys("escape");
        settle(host);
        P.eq("code.rename_closed", panel.renamingFile() ? 0 : 1, 1);
    }

    // ---- SCHEMATIC -----------------------------------------------------------------------------------------------------
    if (tone != nullptr)
    {
        const funkgui::Point t1 = panel.centreOfTab(1);
        host.click(t1.x, t1.y);
        settle(host);
        panel.setSchematic(true);
        check(P, panel, host, "schematic", [&] { return panel.schematicShown() && panel.activeFile() == 1; });
        panel.setSchematic(false);
        const funkgui::Point back = panel.centreOfTab(0);
        host.click(back.x, back.y);
        settle(host);
    }

    // ---- CHAT ----------------------------------------------------------------------------------------------------------
    {
        const funkgui::Rect r = panel.chatInput().bounds();
        host.click(r.centreX(), r.centreY());
        check(P, panel, host, "chat.box", [&] { return panel.chatInput().focused(); });
        host.keys("escape");
        settle(host);
    }

    // ---- CARDS ---------------------------------------------------------------------------------------------------------
    const auto card = [&](const std::string& name, const std::function<void()>& open, const std::function<bool()>& isOpen) {
        open();
        settle(host);
        check(P, panel, host, "card." + name, isOpen);
        host.keys("escape");
        settle(host);
        if (isOpen())                                    // a card Escape does not close: a press outside it
        {
            host.click(2.0f, static_cast<float>(panel.height()) - 2.0f);
            settle(host);
        }
        P.eq("card." + name + ".closed", isOpen() ? 0 : 1, 1);
    };
    card("key", [&] { const funkgui::Point k = panel.centreOfKey(); host.click(k.x, k.y); },
         [&] { return panel.keyDialogOpen(); });
    card("settings", [&] { panel.openSettings("general"); }, [&] { return panel.settingsCard().isOpen(); });
    card("projects", [&] { panel.openProjects(); }, [&] { return panel.projectBrowser().isOpen(); });
    card("presets", [&] { panel.openPresets(); }, [&] { return panel.presetPicker().isOpen(); });
    card("export", [&] { panel.openExport(project); }, [&] { return panel.exportCard().isOpen(); });
    card("git", [&] { panel.openGit(project); }, [&] { return panel.gitCard().isOpen(); });
    card("name", [&] { panel.nameCard().open(); }, [&] { return panel.nameCard().isOpen(); });
    card("update", [&] { panel.updateCard().open(port.updateState()); }, [&] { return panel.updateCard().isOpen(); });
    card("whatsnew", [&] { panel.openWhatsNew(); }, [&] { return panel.whatsNewCard().isOpen(); });
    card("compare", [&] { panel.openCompare(project, 1, 2); }, [&] { return panel.compareCard().isOpen(); });
    {
        panel.openAb(project, 0);
        settle(host);
        processor.settle();
        check(P, panel, host, "card.ab", [&] { return panel.abCard().isOpen(); });
    }

    temp.deleteRecursively();
    return P.finish();
}
