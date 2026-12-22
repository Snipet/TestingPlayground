// Tools/probes/common/Reader.h: a screen reader over a headless Panel (the gui probes).
#pragma once

#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/panel/Panel.h>

#include <vector>

namespace probe
{
    // The reader moving onto every item the panel speaks of, in turn (FunkGui gives each a focus action, which JUCE
    // runs as the reader arrives). A focus presses nothing (editor/Items.h): a row compares what the panel shows and
    // did before and after. Returns how many items there were.
    inline int focusEvery(funkgui::HeadlessHost& host, funkgui::Panel& panel)
    {
        const std::vector<funkgui::A11yItem> items = host.accessibility();
        for (const funkgui::A11yItem& it : items)
        {
            panel.a11yAction(it.id, funkgui::A11yAction::focus, 0.0);
            host.tick(1);
        }
        return static_cast<int>(items.size());
    }
}
