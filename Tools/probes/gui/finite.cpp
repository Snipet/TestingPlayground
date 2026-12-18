// PROBE name=gui.finite timeout=240
//
// gui.finite: numbers that are not finite (NaN, +inf, -inf) at every source the editor's displays draw from. Since
// FunkGui v0.29.0 a Canvas call that would record one records nothing and counts in PrimList::rejected
// (editor/DrawChecks.h): a display handed one would lose what it draws. It checks:
//   PROGRAM  a program whose field is NaN, +inf and -inf in turn (Patch::tapOf reads it as 0): every display of it (a
//            number, a meter, a light, a trace, a knob's live= mark, a shader's input) draws what it draws for 0, and
//            no frame refuses a call
//   STATE    a picture's state (Panel::showState, the one way a value reaches the displays unread by the Engine) planted
//            at each source in turn: a field's taps, a live= mark's, a shader's input, the output's scope samples (the
//            scope and the spectrum), the levels, the pointer over the shader; each a NaN, +inf or -inf after finite
//            frames: no frame refuses a call (before the drawing's own guards a NaN field's trace, and the scope's and
//            the spectrum's NaN and infinite samples, did)
//   DIAL     a host's NaN and infinities on a dial: no frame refuses a call
//   LOOKS    the drawing itself handed them, as no source hands them (looks::vintage, fader, toggle, meter, vu, led,
//            scope, drawSpectrum, sch::trace): no call refused (a NaN is 0 there, as at every source)
// and prints, for each, what the display drew it as (0, the last finite value, or neither: a readout's "nan").
#include "Probe.h"

#include "editor/DisplayItem.h"
#include "editor/DrawChecks.h"
#include "editor/GuiItems.h"
#include "editor/Looks.h"
#include "editor/Panel.h"
#include "editor/SchematicDraw.h"
#include "dsp/Controls.h"
#include "plugin/EditorPort.h"
#include "plugin/Processor.h"

#include "Product.h"

#include <funkgui/canvas/Canvas.h>
#include <funkgui/canvas/FrameCompare.h>
#include <funkgui/canvas/PrimList.h>
#include <funkgui/panel/HeadlessGuiScope.h>
#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/prefs/UiPreferences.h>
#include <funkgui/text/FontService.h>
#include <funkgui/core/Theme.h>

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
    constexpr float kInf = std::numeric_limits<float>::infinity();

    struct Bad
    {
        float v;
        const char* name;
    };
    constexpr Bad kBad[] = { { kNaN, "nan" }, { kInf, "inf" }, { -kInf, "neg_inf" } };

    uint64_t rejectedNow() { return pg::drawchecks::rejected.load(); }

    // A field `f` the program sets from its dial `mode`: 0 a finite 0.25, 1 NaN, 2 +inf, 3 -inf, 4 exactly 0.
    std::string program()
    {
        const std::string members = "    param int mode [[fminus::range(0, 4)]] [[fminus::default(0)]];\n"
                                    "    param float gain [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                    "    float f;\n    float zero;\n";
        const std::string set = "        zero = zero * 0.0f;\n"
                                "        const int m = mode[0];\n"
                                "        if (m == 0) f = 0.25f;\n"
                                "        if (m == 1) f = zero / zero;\n"
                                "        if (m == 2) f = 1.0f / zero;\n"
                                "        if (m == 3) f = -1.0f / zero;\n"
                                "        if (m == 4) f = 0.0f;\n";
        return kInstrument
                   ? "// Finite: a field that is not\nmodule Voice\n{\n" + members
                         + "    void start(float n, float v) {}\n"
                           "    bool process(float* restrict left, float* restrict right, int n)\n    {\n" + set
                         + "        return true;\n    }\n};\n"
                   : "// Finite: a field that is not\nmodule Effect\n{\n" + members
                         + "    void process(float* restrict left, float* restrict right, int n)\n    {\n" + set
                         + "    }\n};\n";
    }

    const char* const kGui = R"GUI(panel {
    row {
        section "FIELD" {
            knob gain live=f
            number f label="NUMBER"
            meter f label="METER"
            led f label="LIGHT"
            scope f label="TRACE"
        }
        section "OUT" {
            meter out label="OUT"
            vu out label="VU"
            scope out label="SCOPE"
            spectrum out
        }
        section "SHADER" { shader "still.sc" inputs="f" width=120 height=80 }
    }
}
)GUI";
    const char* const kShader = "// still.sc: its input as a shade\n"
                                "void main()\n"
                                "{\n"
                                "    gl_FragColor = vec4(vec3(in_f * v_uv.x), 1.0);\n"
                                "}\n";

    // The audio thread's blocks: the field published, the ballistics run.
    void play(pg::Processor& p, funkgui::HeadlessHost& host, int blocks)
    {
        juce::AudioBuffer<float> buffer(2, 256);
        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            juce::MidiBuffer midi;
            if (kInstrument && b == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0);
            p.processBlock(buffer, midi);
            host.tick(1);
        }
        host.settle();
    }

    void setMode(pg::Processor& p, int mode)
    {
        p.getParameters()[0]->setValueNotifyingHost(pg::normOf(p.control(0), static_cast<float>(mode)));
    }

    std::string readouts(const pg::ui::Panel& panel)
    {
        std::string s;
        for (int d = 0; d < pg::kMaxDisplays; ++d)
            if (const pg::ui::DisplayItem& item = panel.displayItem(d); item.shown())
                s += item.display().name + "=" + item.readout() + " ";
        return s;
    }
}

PROBE(gui, finite)
{
    const funkgui::HeadlessGuiScope gui;
    funkgui::UiPreferences::get().setBackend(funkgui::UiPreferences::memoryBackend());   // never the user's file
    funkgui::UiPreferences::get().setTheme(0);

    pg::Processor processor;
    processor.compiler().setFreezing(false);
    processor.prepareToPlay(48000.0, 256);
    pg::EditorPort& port = processor.editorPort();
    const pg::Sources files{ { pg::kProgramName, program() }, { "panel.gui", kGui }, { "still.sc", kShader } };
    port.setDraft({ files, 0 });
    port.run(files);
    processor.settle();
    P.eq("setup.compiles", port.status().ok ? 1 : 0, 1);
    if (!port.status().ok)
        std::printf("errors:\n%s\n", port.status().errors.c_str());

    pg::ui::Panel panel(processor.ports(), port);
    funkgui::HeadlessHost host(panel, 0, 2.0f);
    host.settle();
    panel.setPanelView(true);
    host.settle();

    // ---- PROGRAM -------------------------------------------------------------------------------------------------------
    {
        setMode(processor, 4);                           // exactly 0: the reference
        processor.settle();
        play(processor, host, 120);
        const std::string zero = readouts(panel);
        const float zeroLive = panel.hasGui() ? panel.guiControl(1).live01() : -2.0f;
        std::printf("program: f = 0 drawn as: %s live %.3f\n", zero.c_str(), static_cast<double>(zeroLive));
        for (int mode = 1; mode <= 3; ++mode)
        {
            const Bad& b = kBad[mode - 1];
            setMode(processor, 0);                       // a finite value first
            processor.settle();
            play(processor, host, 60);
            const uint64_t before = rejectedNow();
            setMode(processor, mode);
            processor.settle();
            play(processor, host, 120);
            const std::string shown = readouts(panel);
            const float live = panel.hasGui() ? panel.guiControl(1).live01() : -2.0f;
            std::printf("program: f = %s drawn as: %s live %.3f\n", b.name, shown.c_str(), static_cast<double>(live));
            P.eq(std::string("program.") + b.name + ".none_refused", static_cast<int64_t>(rejectedNow() - before), 0);
            P.eq(std::string("program.") + b.name + ".as_zero", shown == zero ? 1 : 0, 1);
            P.eq(std::string("program.") + b.name + ".live_as_zero", live == zeroLive ? 1 : 0, 1);
        }
        setMode(processor, 0);
        processor.settle();
    }

    // ---- STATE ---------------------------------------------------------------------------------------------------------
    // A picture's Panel fed 40 frames: 20 finite, then 20 of `last` (a bad value, or a finite reference), at one source.
    const pg::PanelSpec spec = port.status().panel;
    std::vector<int> fieldTaps;
    int liveTap = -1, shaderTap = -1;
    for (const pg::PanelDisplay& x : spec.displays)
        if (x.source == "f")
        {
            if (x.hidden)
                liveTap = liveTap < 0 ? x.tap : liveTap;
            fieldTaps.push_back(x.tap);
        }
    for (const pg::PanelDisplay& x : spec.displays)
        if (x.source == "f" && x.hidden && x.tap != liveTap)
            shaderTap = x.tap;
    std::printf("taps: %zu of f, live= mark %d, shader %d\n", fieldTaps.size(), liveTap, shaderTap);
    P.ge("state.taps", static_cast<double>(fieldTaps.size()), 5.0);

    enum class Source { field, live, shader, scope, levels, pointer };
    struct Fed
    {
        funkgui::PrimList frame;
        std::string readouts;
        uint64_t rejected = 0;
    };
    const auto feed = [&](Source src, float last) {
        const uint64_t before = rejectedNow();
        auto pic = std::make_unique<pg::ui::Panel>(processor.ports(), port, true);
        pg::ui::Panel::ShownState st;
        for (int k = 0; k < 40; ++k)
        {
            const float v = k < 20 ? 0.5f : last;
            pg::Meters m;
            if (src == Source::field)
                for (const int t : fieldTaps)
                    if (t >= 0 && t != liveTap && t != shaderTap)
                        m.taps[t] = v;
            if (src == Source::live && liveTap >= 0)
                m.taps[liveTap] = v;
            if (src == Source::shader && shaderTap >= 0)
                m.taps[shaderTap] = v;
            m.frame = static_cast<uint32_t>(k + 1);
            st.frames.push_back(m);
        }
        if (src == Source::scope)
        {
            st.scopeOut.assign(2048, 0.5f);
            for (int i = 1024; i < 2048; i += 3)
                st.scopeOut[static_cast<std::size_t>(i)] = last;
            st.scopeIn = st.scopeOut;
        }
        if (src == Source::levels)
            st.outLevel = st.inLevel = last;
        if (src == Source::pointer)
            st.pointer = { last, last, last, last };
        pic->showState(st);
        funkgui::HeadlessHost h(*pic, 0, 1.5f);
        h.settle(120);
        pic->setPanelView(true);
        h.settle(120);
        pic->playShown();
        for (int k = 0; k < 200 && !pic->shownDone(); ++k)
            h.tick(1);
        h.tick(2);
        Fed out;
        out.frame = h.draw();
        out.readouts = readouts(*pic);
        out.rejected = rejectedNow() - before;
        return out;
    };
    const struct
    {
        Source src;
        const char* name;
    } kSources[] = { { Source::field, "field" },   { Source::live, "live" },     { Source::shader, "shader" },
                     { Source::scope, "scope" },   { Source::levels, "levels" }, { Source::pointer, "pointer" } };
    for (const auto& s : kSources)
    {
        const Fed zero = feed(s.src, 0.0f), held = feed(s.src, 0.5f);
        for (const Bad& b : kBad)
        {
            const Fed bad = feed(s.src, b.v);
            const bool asZero = funkgui::sameDrawing(bad.frame, zero.frame);
            const bool asHeld = funkgui::sameDrawing(bad.frame, held.frame);
            std::printf("state.%s %s: refused %llu, drawn as %s; %s\n", s.name, b.name,
                        static_cast<unsigned long long>(bad.rejected),
                        asZero ? "0" : asHeld ? "the last finite value" : "neither 0 nor the last finite value",
                        bad.readouts.c_str());
            const std::string key = std::string("state.") + s.name + "." + b.name;
            // What it is drawn as is printed above, not checked: a picture's state is drawn as it always was (a
            // number's readout says "nan" or "inf", a live= mark hides, a level's readout says "inf"); only what the
            // Canvas would refuse changed, and nothing is.
            P.eq(key + ".none_refused", static_cast<int64_t>(bad.rejected), 0);
        }
    }

    // ---- DIAL ----------------------------------------------------------------------------------------------------------
    {
        juce::AudioProcessorParameter* gain = processor.getParameters()[1];
        gain->setValueNotifyingHost(0.3f);
        host.tick(4);
        host.settle();
        for (const Bad& b : kBad)
        {
            const uint64_t refusedBefore = rejectedNow();
            gain->setValue(b.v);
            host.tick(4);
            host.settle();
            host.draw();
            std::printf("dial: a host's %s: the parameter %.3f, its text \"%s\"\n", b.name,
                        static_cast<double>(gain->getValue()), gain->getCurrentValueAsText().toRawUTF8());
            P.eq(std::string("dial.") + b.name + ".none_refused", static_cast<int64_t>(rejectedNow() - refusedBefore), 0);
            gain->setValueNotifyingHost(0.3f);
            host.tick(4);
            host.settle();
        }
    }

    // ---- LOOKS ---------------------------------------------------------------------------------------------------------
    {
        const funkgui::Theme th = funkgui::Theme::graphite();
        funkgui::Canvas c(funkgui::FontService::get().atlas());
        const auto record = [&](const std::function<void(float)>& draw, float v) {
            funkgui::FrameInfo info;
            info.logicalW = 400;
            info.logicalH = 300;
            info.dpi = 2.0f;
            c.begin(info);
            draw(v);
            return c.end();                              // a copy: the Canvas's own list is reused
        };
        const funkgui::Rect cell{ 20.0f, 20.0f, 120.0f, 120.0f };
        const pg::ui::sch::Inks inks = pg::ui::sch::inksFor(th, th.signal, th.ink70, th.ink52, false);
        const auto knob = [&](float v) {
            pg::ui::looks::Knob k;
            k.cell = cell;
            k.t = v;
            return k;
        };
        const auto display = [&] {
            pg::ui::looks::Display d;
            d.cell = cell;
            return d;
        };
        using Draw = std::function<void(float)>;
        const struct
        {
            const char* name;
            Draw draw;
        } kLooks[] = {
            { "vintage", [&](float v) { pg::ui::looks::vintage(c, th, knob(v)); } },
            { "fader", [&](float v) { pg::ui::looks::fader(c, th, knob(v)); } },
            { "toggle", [&](float v) { pg::ui::looks::toggle(c, th, knob(v), "ON"); } },
            { "meter", [&](float v) {
                  const float levels[2] = { v, v }, holds[2] = { v, v };
                  pg::ui::looks::meter(c, th, display(), 2, levels, holds, "0.0");
              } },
            { "vu", [&](float v) { pg::ui::looks::vu(c, th, display(), v, true, "", ""); } },
            { "led", [&](float v) { pg::ui::looks::led(c, th, display(), v); } },
            { "scope", [&](float v) {
                  std::array<float, 64> ys{};
                  for (std::size_t i = 0; i < ys.size(); i += 4)
                      ys[i] = v;
                  pg::ui::looks::scope(c, th, display(), ys.data(), static_cast<int>(ys.size()));
              } },
            { "spectrum", [&](float v) {
                  std::array<float, 64> db{};
                  db.fill(-40.0f);
                  for (std::size_t i = 0; i < db.size(); i += 4)
                      db[i] = v;
                  pg::ui::drawSpectrum(c, th, cell, "SPECTRUM", db.data(), static_cast<int>(db.size()), th.accent, false);
              } },
            { "trace", [&](float v) {
                  std::array<float, 64> volts{};
                  for (std::size_t i = 0; i < volts.size(); i += 4)
                      volts[i] = v;
                  pg::ui::sch::trace(c, cell, volts.data(), static_cast<int>(volts.size()), 0.0f, 1.0f, inks);
              } },
            { "trace_centre", [&](float v) {
                  std::array<float, 64> volts{};
                  pg::ui::sch::trace(c, cell, volts.data(), static_cast<int>(volts.size()), v, 1.0f, inks);
              } },
        };
        for (const auto& l : kLooks)
            for (const Bad& b : kBad)
            {
                const funkgui::PrimList zero = record(l.draw, 0.0f);
                const funkgui::PrimList bad = record(l.draw, b.v);
                std::printf("looks.%s %s: refused %u, %s\n", l.name, b.name, bad.rejected,
                            funkgui::sameDrawing(bad, zero) ? "drawn as for 0" : "drawn otherwise than for 0");
                const std::string key = std::string("looks.") + l.name + "." + b.name;
                P.eq(key + ".none_refused", static_cast<int64_t>(bad.rejected), 0);
            }
    }

    processor.releaseResources();
    return P.finish();
}
