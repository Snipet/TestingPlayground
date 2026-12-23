// Tools/probes/common/Reader.h: a screen reader over a headless Panel (the gui probes).
#pragma once

#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/panel/Panel.h>

#include <cstdint>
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

    // The reader turning each item that ticks in the group `parent` (a card's box: its first accessibility id), there
    // and back. JUCE sends such an item the toggle action alone, never a press (funkgui/gpu/A11yBridge.h), so a card
    // that takes the press alone leaves every one as it was. `turned`: those that ticked and unticked, of `items`.
    struct Ticks
    {
        int items = 0, turned = 0;
    };
    inline Ticks toggleEvery(funkgui::HeadlessHost& host, funkgui::Panel& panel, uint32_t parent)
    {
        const auto ticked = [&host](uint32_t id) {
            for (const funkgui::A11yItem& it : host.accessibility())
                if (it.id == id)
                    return it.checked;
            return false;
        };
        const auto toggle = [&](uint32_t id) {
            panel.a11yAction(id, funkgui::A11yAction::toggle, 0.0);
            host.tick(1);
            return ticked(id);
        };
        Ticks t;
        for (const funkgui::A11yItem& it : host.accessibility())
            if (it.parent == parent && it.checkable && it.enabled)
            {
                const bool was = ticked(it.id), there = toggle(it.id) != was, back = toggle(it.id) == was;
                ++t.items;
                t.turned += there && back ? 1 : 0;
            }
        return t;
    }
}
