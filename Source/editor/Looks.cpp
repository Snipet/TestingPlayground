// Source/editor/Looks.cpp: the panel's hardware, drawn (Looks.h).
#include "editor/Looks.h"

#include <funkgui/core/TypeScale.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace playground::ui::looks
{
    namespace
    {
        using funkgui::Col;
        using funkgui::Rect;
        namespace type = funkgui::type;

        constexpr float kPi = std::numbers::pi_v<float>;
        constexpr funkgui::TextStyle kPrint{ 7.0f, 0.4f, 0.10f, true };      // a VU face's figures

        struct Named
        {
            const char* name;
            Col onDark, onLight;
        };
        constexpr Named kColors[] = {
            { "red", { 0xE5, 0x53, 0x3D }, { 0xC8, 0x40, 0x2D } },
            { "orange", { 0xF0, 0x8A, 0x24 }, { 0xD4, 0x6F, 0x0C } },
            { "yellow", { 0xE8, 0xC5, 0x47 }, { 0xB8, 0x94, 0x1C } },
            { "green", { 0x57, 0xC2, 0x6E }, { 0x2E, 0x9A, 0x4B } },
            { "teal", { 0x3F, 0xBF, 0xB0 }, { 0x1F, 0x8F, 0x83 } },
            { "blue", { 0x4A, 0x90, 0xE2 }, { 0x2E, 0x6F, 0xBF } },
            { "violet", { 0x9B, 0x7B, 0xE0 }, { 0x73, 0x50, 0xC2 } },
            { "pink", { 0xE8, 0x6A, 0xA6 }, { 0xC4, 0x46, 0x82 } },
            { "cream", { 0xE9, 0xDF, 0xC4 }, { 0xA8, 0x9A, 0x73 } },
            { "grey", { 0x9A, 0xA0, 0xA6 }, { 0x7C, 0x81, 0x87 } },
        };

        funkgui::Point at(funkgui::Point c, float r, float a) { return { c.x + r * std::cos(a), c.y + r * std::sin(a) }; }

        void radial(funkgui::Canvas& c, funkgui::Point centre, float r0, float r1, float a, float width, Col col)
        {
            const funkgui::Point p0 = at(centre, r0, a), p1 = at(centre, r1, a);
            c.segment(p0.x, p0.y, p1.x, p1.y, width, col);
        }

        void label(funkgui::Canvas& c, const funkgui::Theme& th, const Rect& cell, const char* text, bool hover)
        {
            c.text(text, cell.centreX(), cell.y, type::kCaption, hover ? th.ink70 : th.ink52, funkgui::Align::centre);
        }

        Col capBlack(const funkgui::Theme& th) { return dark(th) ? Col{ 0x0D, 0x0E, 0x10 } : Col{ 0x1E, 0x20, 0x23 }; }

        // A dial's value as FunkGui's Dial draws it: dim at the default, the accent under the hand.
        Col valueColour(const funkgui::Theme& th, const Knob& k)
        {
            return k.hover ? th.accent : (k.atDefault ? th.ink32 : th.ink100);
        }
    }

    bool dark(const funkgui::Theme& th)
    {
        return static_cast<int>(th.ground.r) + static_cast<int>(th.ground.g) + static_cast<int>(th.ground.b) < 3 * 128;
    }

    Col panelColor(const std::string& name, const funkgui::Theme& th, Col fallback)
    {
        for (const Named& n : kColors)
            if (name == n.name)
                return dark(th) ? n.onDark : n.onLight;
        return fallback;
    }

    // A NaN position is 0 here, as at every source (the Engine's taps, the editor's feeds): FunkGui's Canvas records
    // nothing for a number that is not finite (v0.29.0), and an infinity is clamped as before.
    float knobAngle(float t) { return (135.0f + 270.0f * std::clamp(std::isnan(t) ? 0.0f : t, 0.0f, 1.0f)) * kPi / 180.0f; }

    float vuPosition(float vu) { return std::clamp(std::pow(10.0f, (vu - 3.0f) / 20.0f), 0.0f, 1.0f); }

    void focusRing(funkgui::Canvas& c, const funkgui::Theme& th, const Rect& cell)
    {
        c.rrect(cell.x - 2.0f, cell.y - 2.0f, cell.w + 4.0f, cell.h + 4.0f, 0.0f, th.ground.withAlpha(0.0f), 1.0f, th.accent);
    }

    void midiMark(funkgui::Canvas& c, const funkgui::Theme& th, funkgui::Point at, bool mapped, bool learning)
    {
        if (!mapped && !learning)
            return;
        const float x = at.x, y = at.y;
        if (learning)
            c.disc(x, y, kMidiMarkR + 1.0f, th.ground.withAlpha(0.0f), 1.5f, th.accent);
        else
            c.disc(x, y, kMidiMarkR, th.accent);
    }

    // ---- controls ----------------------------------------------------------------------------------------------------
    void vintage(funkgui::Canvas& c, const funkgui::Theme& th, const Knob& k)
    {
        const Rect& r = k.cell;
        const float cx = r.centreX();
        const float cy = k.small ? r.y + 18.0f : r.y + 36.0f;
        const float skirt = k.small ? 11.0f : 15.5f, cap = k.small ? 8.0f : 11.0f;
        const float a = knobAngle(k.t);
        const funkgui::Point centre{ cx, cy };
        if (!k.small)
            label(c, th, r, k.label, k.hover);
        // The printed scale: eleven ticks, the ends and the middle longer.
        const Col print = k.hover ? th.ink52 : th.ink32;
        for (int i = 0; i <= 10; ++i)
        {
            const bool major = i == 0 || i == 5 || i == 10;
            radial(c, centre, skirt + 2.0f, skirt + (major ? 6.0f : 4.0f), knobAngle(static_cast<float>(i) / 10.0f), 1.0f, print);
        }
        // The skirt, its line, the cap and its pointer.
        const Col black = capBlack(th);
        c.disc(cx, cy, skirt, funkgui::mix(black, th.ink16, 0.55f), 1.0f, th.ink32);
        radial(c, centre, cap + 1.0f, skirt - 0.5f, a, 2.0f, k.hover ? th.accent : funkgui::mix(th.ink70, th.ink100, 0.5f));
        const Col capCol = k.tinted ? funkgui::mix(black, k.color, 0.85f) : black;
        c.disc(cx, cy, cap, capCol, 1.0f, funkgui::mix(capCol, Col{ 0xFF, 0xFF, 0xFF }, 0.18f));
        radial(c, centre, k.small ? 2.0f : 3.0f, cap - 1.5f, a, 2.0f, Col{ 0xF2, 0xEF, 0xE8 });
        if (k.small)
            c.text(k.label, cx, r.y + 38.0f, type::kMicro, k.hover ? th.ink70 : th.ink52, funkgui::Align::centre);
        else
            c.text(k.value, cx, r.y + 62.0f, type::kMicro, valueColour(th, k), funkgui::Align::centre);
        if (k.focus)
            focusRing(c, th, r);
    }

    void fader(funkgui::Canvas& c, const funkgui::Theme& th, const Knob& k)
    {
        const Rect& r = k.cell;
        const float cx = r.centreX();
        constexpr float kTop = 17.0f, kLength = 44.0f;
        const float y0 = r.y + kTop;
        label(c, th, r, k.label, k.hover);
        for (int i = 0; i <= 4; ++i)
        {
            const float y = y0 + kLength * static_cast<float>(i) / 4.0f;
            c.hairlineH(cx - 13.0f, y, 5.0f, th.ink32);
            c.hairlineH(cx + 8.0f, y, 5.0f, th.ink32);
        }
        c.rrect(cx - 2.0f, y0, 4.0f, kLength, 2.0f, funkgui::mix(capBlack(th), th.ink16, 0.5f), 1.0f, th.ink32);
        const float y = y0 + kLength * (1.0f - std::clamp(std::isnan(k.t) ? 0.0f : k.t, 0.0f, 1.0f));   // a NaN: 0
        const Col capCol = k.tinted ? k.color : (dark(th) ? th.ink70 : th.ink52);
        c.rrect(cx - 10.0f, y - 5.0f, 20.0f, 10.0f, 2.0f, k.hover ? funkgui::mix(capCol, th.accent, 0.5f) : capCol, 1.0f,
                funkgui::mix(capCol, capBlack(th), 0.4f));
        c.hairlineH(cx - 8.0f, y, 16.0f, capBlack(th));
        c.text(k.value, cx, r.y + 68.0f, type::kMicro, valueColour(th, k), funkgui::Align::centre);
        if (k.focus)
            focusRing(c, th, r);
    }

    void toggle(funkgui::Canvas& c, const funkgui::Theme& th, const Knob& k, const char* state)
    {
        const Rect& r = k.cell;
        const float cx = r.centreX();
        const bool on = k.t >= 0.5f;
        label(c, th, r, k.label, k.hover);
        c.rrect(cx - 8.0f, r.y + 17.0f, 16.0f, 34.0f, 3.0f, funkgui::mix(capBlack(th), th.ink16, 0.6f), 1.0f, th.ink32);
        const Col lever = on && k.tinted ? k.color : (k.hover ? th.accent : (dark(th) ? th.ink70 : th.ink52));
        c.rrect(cx - 4.0f, on ? r.y + 20.0f : r.y + 34.0f, 8.0f, 14.0f, 2.0f, lever);
        c.text(state, cx, r.y + 60.0f, type::kMicro, on ? (k.tinted ? k.color : th.ink100) : th.ink52, funkgui::Align::centre);
        if (k.focus)
            focusRing(c, th, r);
    }

    void buttons(funkgui::Canvas& c, const funkgui::Theme& th, const Knob& k, const std::vector<std::string>& options,
                 int chosen, int hoverRow)
    {
        const Rect& r = k.cell;
        label(c, th, r, k.label, k.hover);
        const Col lit = k.tinted ? k.color : th.accent;
        for (int i = 0; i < static_cast<int>(options.size()); ++i)
        {
            const float y = r.y + 16.0f + static_cast<float>(i) * 14.0f;
            if (i == hoverRow)
                c.rrect(r.x, y, r.w, 14.0f, 0.0f, funkgui::mix(th.ground, th.ink16, 0.6f));
            const bool on = i == chosen;
            c.rrect(r.x + 6.0f, y + 3.0f, 8.0f, 8.0f, 1.0f, on ? lit : funkgui::premix(th.ground, lit, 0.16f), 1.0f,
                    on ? funkgui::mix(lit, Col{ 0xFF, 0xFF, 0xFF }, 0.25f) : th.ink32);
            c.text(options[static_cast<std::size_t>(i)].c_str(), r.x + 20.0f, c.capCentreTop(y + 7.0f, type::kMicro), type::kMicro,
                   on ? th.ink100 : th.ink52);
        }
        if (k.focus)
            focusRing(c, th, r);
    }

    // ---- displays ----------------------------------------------------------------------------------------------------
    void meter(funkgui::Canvas& c, const funkgui::Theme& th, const Display& d, int count, const float* levels,
               const float* holds, const char* readout)
    {
        const Rect& r = d.cell;
        label(c, th, r, d.label, false);
        // The cell, top to bottom: the label, the bars from kTop, kGap, the readout kReadoutUp from the bottom (in an
        // 80 px cell: the bars 46 px, the readout at 68, as they always were). Too short for bars of kMeterLeast px
        // and the readout: the bars alone, to kFoot from the bottom.
        constexpr float kTop = 16.0f, kGap = 6.0f, kFoot = 2.0f, kSegGap = 1.0f, kSegLeast = 2.0f;
        constexpr float kBarW = 8.0f, kBarGap = 4.0f;
        const float readoutUp = kFoot + type::kMicro.px;     // its top above the cell's bottom (12)
        const bool withReadout = r.h - kTop - kGap - readoutUp >= kMeterLeast;
        const float height = r.h - kTop - (withReadout ? kGap + readoutUp : kFoot);
        // The bars: as wide as they were, narrower in a cell narrower than they are (a px either side).
        const float barGap = count > 1 ? std::min(kBarGap, std::max(1.0f, 0.25f * (r.w - 2.0f))) : 0.0f;
        const float barW = std::clamp((r.w - 2.0f - barGap * static_cast<float>(count - 1)) / static_cast<float>(count), 1.0f, kBarW);
        if (height >= 1.0f)
        {
            // Segments of kSegLeast px at least, fifteen at most (an 80 px cell's).
            const int segments = std::clamp(static_cast<int>(std::floor((height + kSegGap) / (kSegLeast + kSegGap))), 1, 15);
            const float segH = (height - kSegGap * static_cast<float>(segments - 1)) / static_cast<float>(segments);
            const float total = static_cast<float>(count) * barW + static_cast<float>(count - 1) * barGap;
            const Col base = d.tinted ? d.color : panelColor("green", th, th.accent);
            const Col warm = panelColor("yellow", th, th.accent), hot = panelColor("red", th, th.accent);
            const float n = static_cast<float>(segments);
            for (int b = 0; b < count; ++b)
            {
                const float x = std::round(r.centreX() - 0.5f * total) + static_cast<float>(b) * (barW + barGap);
                const int litTo = static_cast<int>(std::floor(std::clamp(levels[b], 0.0f, 1.0f) * n + 0.0001f));
                const int hold = static_cast<int>(std::ceil(std::clamp(holds[b], 0.0f, 1.0f) * n)) - 1;
                for (int s = 0; s < segments; ++s)
                {
                    const float p = (static_cast<float>(s) + 0.5f) / n;
                    const Col col = p > 0.87f ? hot : (p > 0.7f ? warm : base);
                    const bool on = s < litTo || s == hold;
                    const float y = r.y + kTop + height - static_cast<float>(s + 1) * segH - static_cast<float>(s) * kSegGap;
                    c.rrect(x, y, barW, segH, 0.0f, on ? col : funkgui::premix(th.ground, col, 0.14f));
                }
            }
        }
        if (!withReadout || readout == nullptr || readout[0] == '\0')
            return;
        // The readout: smaller when it would not fit the cell (a px either side), half size at least, its foot where it
        // was; past that from the cell's left, cut at its right (the leading digits shown).
        funkgui::TextStyle st = type::kMicro;
        const float room = r.w - 2.0f, w = c.textWidth(readout, st);
        bool cut = false;
        if (w > room && w > 0.0f)
        {
            const float k = std::max(0.5f, room / w);
            st.px *= k;
            st.tracking *= k;
            cut = w * k > room;
        }
        const funkgui::Canvas::ClipScope clip(c, r);
        c.text(readout, cut ? r.x + 1.0f : r.centreX(), r.bottom() - kFoot - st.px, st, th.ink52,
               cut ? funkgui::Align::left : funkgui::Align::centre);
    }

    void vu(funkgui::Canvas& c, const funkgui::Theme& th, const Display& d, float needle, bool audio, const char* lo,
            const char* hi)
    {
        const Rect& r = d.cell;
        label(c, th, r, d.label, false);
        const Rect face{ r.x + 2.0f, r.y + 15.0f, r.w - 4.0f, 52.0f };
        const Col cream = d.tinted ? funkgui::mix(Col{ 0xEC, 0xE3, 0xC8 }, d.color, 0.35f) : Col{ 0xEC, 0xE3, 0xC8 };
        const Col ink{ 0x2B, 0x26, 0x20 }, red{ 0xC2, 0x3B, 0x22 };
        c.rrect(face.x, face.y, face.w, face.h, 3.0f, cream, 1.0f, th.ink32);
        const funkgui::Canvas::ClipScope clip(c, face);
        const funkgui::Point pivot{ face.centreX(), face.bottom() + 18.0f };
        constexpr float kR = 60.0f, kSwing = 48.0f * kPi / 180.0f;
        const auto angle = [&](float p) {
            return -0.5f * kPi + (std::clamp(std::isnan(p) ? 0.0f : p, 0.0f, 1.0f) - 0.5f) * 2.0f * kSwing;   // a NaN: 0
        };
        if (audio)
        {
            const float zero = vuPosition(0.0f);
            c.arc(pivot, kR, angle(0.0f), angle(zero), 1.0f, ink);
            c.arc(pivot, kR, angle(zero), angle(1.0f), 2.5f, red);
            const float marks[] = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f };
            for (const float m : marks)
            {
                const bool major = m == -20.0f || m == -10.0f || m == -5.0f || m == 0.0f || m == 3.0f;
                radial(c, pivot, kR, kR + (major ? 6.0f : 4.0f), angle(vuPosition(m)), 1.0f, m >= 0.0f ? red : ink);
            }
            const struct
            {
                float vu;
                const char* text;
            } figures[] = { { -20.0f, "20" }, { -10.0f, "10" }, { -5.0f, "5" }, { 0.0f, "0" }, { 3.0f, "+3" } };
            for (const auto& f : figures)
            {
                const funkgui::Point p = at(pivot, kR - 9.0f, angle(vuPosition(f.vu)));
                c.text(f.text, p.x, c.capCentreTop(p.y, kPrint), kPrint, f.vu >= 0.0f ? red : ink, funkgui::Align::centre);
            }
        }
        else
        {
            c.arc(pivot, kR, angle(0.0f), angle(1.0f), 1.0f, ink);
            for (int i = 0; i <= 4; ++i)
                radial(c, pivot, kR, kR + (i % 2 == 0 ? 6.0f : 4.0f), angle(static_cast<float>(i) / 4.0f), 1.0f, ink);
            const funkgui::Point a0 = at(pivot, kR - 9.0f, angle(0.0f)), a1 = at(pivot, kR - 9.0f, angle(1.0f));
            c.text(lo, a0.x + 4.0f, c.capCentreTop(a0.y, kPrint), kPrint, ink, funkgui::Align::centre);
            c.text(hi, a1.x - 4.0f, c.capCentreTop(a1.y, kPrint), kPrint, ink, funkgui::Align::centre);
        }
        c.text("VU", face.centreX(), c.capCentreTop(face.y + 33.0f, kPrint), kPrint, ink, funkgui::Align::centre);
        // The needle, and the cover over its pivot.
        radial(c, pivot, 12.0f, kR + 5.0f, angle(needle), 1.2f, Col{ 0x1A, 0x17, 0x14 });
        c.rrect(face.x, face.bottom() - 8.0f, face.w, 8.0f, 0.0f, funkgui::mix(cream, ink, 0.22f));
    }

    void led(funkgui::Canvas& c, const funkgui::Theme& th, const Display& d, float brightness)
    {
        const Rect& r = d.cell;
        label(c, th, r, d.label, false);
        const float b = std::clamp(brightness, 0.0f, 1.0f);
        const Col lens = d.tinted ? d.color : panelColor("red", th, th.accent);
        const float cx = r.centreX(), cy = r.y + 38.0f;
        if (b > 0.02f)
            c.rrect(cx - 13.0f, cy - 13.0f, 26.0f, 26.0f, 13.0f, lens.withAlpha(0.45f * b), 0.0f, {}, 9.0f);
        c.disc(cx, cy, 6.5f, funkgui::mix(funkgui::premix(th.ground, lens, 0.22f), lens, b), 1.0f, th.ink32);
        if (b > 0.02f)
            c.disc(cx - 1.8f, cy - 1.8f, 1.6f, funkgui::mix(lens, Col{ 0xFF, 0xFF, 0xFF }, 0.6f * b));
    }

    void number(funkgui::Canvas& c, const funkgui::Theme& th, const Display& d, const char* text)
    {
        const Rect& r = d.cell;
        label(c, th, r, d.label, false);
        const Rect box{ r.x + 2.0f, r.y + 18.0f, r.w - 4.0f, 30.0f };
        c.rrect(box.x, box.y, box.w, box.h, 3.0f, dark(th) ? Col{ 0x0A, 0x0C, 0x0B } : Col{ 0x1B, 0x1E, 0x1C }, 1.0f, th.ink32);
        const Col digits = d.tinted ? d.color : Col{ 0xFF, 0xB3, 0x47 };
        funkgui::TextStyle st = kReadout;
        const float room = box.w - 6.0f, w = c.textWidth(text, st);
        if (w > room && w > 0.0f)
        {
            const float k = std::max(0.5f, room / w);
            st.px *= k;
            st.tracking *= k;
        }
        const funkgui::Canvas::ClipScope clip(c, box);
        c.text(text, box.centreX(), c.capCentreTop(box.centreY(), st), st, digits, funkgui::Align::centre);
    }

    std::string readoutSample(const std::string& unit, int decimals)
    {
        std::string s = "-0000";
        if (decimals > 0)
            s += "." + std::string(static_cast<std::size_t>(std::min(decimals, 4)), '0');
        if (!unit.empty())
            s += " " + (unit == "Hz" ? std::string("kHz") : unit);
        return s;
    }

    namespace
    {
        // A scope's screen in its cell: 52 px high in an 80 px cell.
        Rect scopeScreen(const Rect& r) { return { r.x + 1.0f, r.y + 15.0f, r.w - 2.0f, std::max(24.0f, r.h - 28.0f) }; }
    }

    float scopeScale(const Rect& cell) { return 0.5f * scopeScreen(cell).h - 3.0f; }

    void scope(funkgui::Canvas& c, const funkgui::Theme& th, const Display& d, const float* ys, int n)
    {
        const Rect& r = d.cell;
        label(c, th, r, d.label, false);
        const Rect screen = scopeScreen(r);
        const Col bg{ 0x0B, 0x13, 0x0F };
        const Col trace = d.tinted ? d.color : Col{ 0x6E, 0xEB, 0x83 };
        c.rrect(screen.x, screen.y, screen.w, screen.h, 3.0f, bg, 1.0f, th.ink32);
        const Col grid = funkgui::mix(bg, trace, 0.16f);
        c.hairlineH(screen.x + 2.0f, screen.centreY(), screen.w - 4.0f, funkgui::mix(bg, trace, 0.26f));
        for (int i = 1; i < 4; ++i)
            c.hairlineV(screen.x + screen.w * static_cast<float>(i) / 4.0f, screen.y + 2.0f, screen.h - 4.0f, grid);
        c.hairlineH(screen.x + 2.0f, screen.y + screen.h * 0.25f, screen.w - 4.0f, grid);
        c.hairlineH(screen.x + 2.0f, screen.y + screen.h * 0.75f, screen.w - 4.0f, grid);
        if (n < 2 || ys == nullptr)
            return;
        constexpr int kMaxPoints = 256;
        float xs[kMaxPoints], yy[kMaxPoints];
        const int m = std::min(n, kMaxPoints);
        const float half = scopeScale(r);
        for (int i = 0; i < m; ++i)
        {
            const float y = ys[static_cast<std::size_t>(i * (n - 1) / std::max(m - 1, 1))];
            const float v = std::clamp(std::isnan(y) ? 0.0f : y, -1.0f, 1.0f);   // a NaN: 0, as the scope's ring has it
            xs[i] = screen.x + 2.0f + (screen.w - 4.0f) * static_cast<float>(i) / static_cast<float>(m - 1);
            yy[i] = screen.centreY() - v * half;
        }
        const funkgui::Canvas::ClipScope clip(c, screen);
        c.polyline(xs, yy, m, 1.3f, trace);
    }
}
