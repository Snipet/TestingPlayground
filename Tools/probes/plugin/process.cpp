// PROBE name=plugin.process timeout=180
//
// plugin.process: the processor as a host drives it, at 48 kHz in blocks of 256, playing its default program (the first
// of the EXAMPLES, Init: an effect's input, mix and output levels around nothing, an instrument's sawtooth through a
// low-pass wide open). An effect gets a 1 kHz sine at -12 dBFS on the left and a 3 kHz sine at -18 dBFS on the right; an
// instrument plays A4 (440 Hz) at full velocity.
//   DEFAULT a new processor plays the first example, Init, its dials at their defaults: an effect gives its input back
//           bit for bit; an instrument's A4 sounds at 440 Hz, within a cent
//   NAMES   P1 to P32 are the program's dials to a host: P1's name is "1 input" (an instrument's "1 wave"), its text
//           the plain value (an instrument's its option's name, SAW); an unused slot's name is its number alone (the
//           first after the program's dials, and the last, P32)
//   HOST    a value written through the host (setValueNotifyingHost) reaches the program: an effect's input at +6 dB
//           puts the left out at -6 dBFS and the right at -12 dBFS; an instrument's wave at SINE and its volume at
//           -6 dB put the note at -6 dBFS; within 0.05 dB, once the dial's 20 ms glide is over
//   NAN     a NaN written by a host is ignored: the output stays finite at the last good value's level, and the
//           host's text for it is a dash
//   EMPTY   a block of 0 samples between two blocks changes nothing (an instrument's note-on in it still plays)
//   OVER    a block of 1,061 samples after prepareToPlay announced 256 reaches the Engine in parts of at most 256,
//           and the output is the run's in blocks of 256, bit for bit
//   BYPASS  bypassed (processBlockBypassed) from the first block, an effect's input passes through bit for bit and
//           an instrument is silent; bypass and un-bypass mid-stream do not click: around each edge no step between
//           neighbouring samples exceeds the steady signal's own steepest by more than 5 %, and 20 ms after the
//           un-bypass edge the output is the never-bypassed run's, bit for bit (the Engine ran through the bypass)
//   EARLY   a block before any prepareToPlay: an effect passes its input, NaN and inf as 0; an instrument is silent
//   FREEZE  the freezer: dials still for its delay, the frozen copy plays (the port says so), the same sound as a
//           processor that never freezes (finite, the difference 80 dB under the signal: the copy's math is
//           Math::Fast); a host's write drops it that block, and it comes back after the delay
//   MIDI    (an instrument) a note-on at velocity 0 is a note-off; All Notes Off (CC 123) releases every note
//   STOP    the host stopping and preparing again at the settings it had: an effect's delay line gives nothing of what it
//           held (exactly silent), an instrument's held note is gone and its keys are up. The host's reset() alone: an
//           instrument's held notes, one under the pedal and one released, are silent a block later, a key pressed then
//           sounds and ends as it is let go; called on another thread while blocks run, it never leaves one sounding; an
//           effect's memory stays (prepareToPlay clears it)
//   HOSTDATA the host's playhead (100 BPM, 7/8, from beat 8, playing) reaches the Engine's Host block; an
//           instrument's mod wheel (CC 1), pitch wheel (both ends), channel pressure and sustain pedal (CC 64) too,
//           and the keyboard's wheels through EditorPort::playWheel
#include "Probe.h"

#include "Audio.h"

#include "plugin/Processor.h"

#include "Examples.h"
#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr double kAmpL = 0.25118864315095801;             // -12 dBFS
    constexpr double kAmpR = 0.12589254117941673;             // -18 dBFS

    void setPlain(pg::Processor& p, int slot, float plain)
    {
        p.getParameters()[slot]->setValueNotifyingHost(pg::normOf(p.control(slot), plain));
    }

    struct HostPlan
    {
        std::vector<int> blocks;
        int prepared = kBlock;
        std::size_t bypassFrom = 0, bypassTo = 0;
        std::vector<std::pair<std::size_t, juce::MidiMessage>> midi;   // absolute samples
    };

    // `in` through a fresh processor as `plan` says.
    probe::Stereo hostRun(const probe::Stereo& in, const HostPlan& plan, int* largest = nullptr)
    {
        pg::Processor p;
        p.setRateAndBufferSizeDetails(kFs, plan.prepared);
        p.prepareToPlay(kFs, plan.prepared);
        probe::Stereo out(in.size());
        std::size_t pos = 0, next = 0;                          // next: the first event not delivered yet
        for (std::size_t block = 0; block < plan.blocks.size(); ++block)
        {
            const int len = plan.blocks[block];
            juce::AudioBuffer<float> buffer(2, std::max(len, 1));
            for (int i = 0; i < len; ++i)
            {
                buffer.setSample(0, i, in.l[pos + static_cast<std::size_t>(i)]);
                buffer.setSample(1, i, in.r[pos + static_cast<std::size_t>(i)]);
            }
            juce::MidiBuffer midi;                              // each event once: an empty block takes those at its start
            while (next < plan.midi.size()
                   && (plan.midi[next].first < pos + static_cast<std::size_t>(len) || (len == 0 && plan.midi[next].first == pos)))
            {
                midi.addEvent(plan.midi[next].second, static_cast<int>(plan.midi[next].first - std::min(pos, plan.midi[next].first)));
                ++next;
            }
            juce::AudioBuffer<float> view(buffer.getArrayOfWritePointers(), 2, len);
            if (block >= plan.bypassFrom && block < plan.bypassTo)
                p.processBlockBypassed(view, midi);
            else
                p.processBlock(view, midi);
            for (int i = 0; i < len; ++i)
            {
                out.l[pos + static_cast<std::size_t>(i)] = view.getSample(0, i);
                out.r[pos + static_cast<std::size_t>(i)] = view.getSample(1, i);
            }
            pos += static_cast<std::size_t>(len);
        }
        if (largest != nullptr)
            *largest = p.largestEngineCall();
        return out;
    }

    std::vector<int> blocksOf(std::size_t n, int size)
    {
        std::vector<int> b(n / static_cast<std::size_t>(size), size);
        if (const int rest = static_cast<int>(n % static_cast<std::size_t>(size)); rest > 0)
            b.push_back(rest);
        return b;
    }

    double levelDb(const std::vector<float>& x, double hz, double fromSec, double toSec)
    {
        const auto from = static_cast<std::size_t>(fromSec * kFs), to = static_cast<std::size_t>(toSec * kFs);
        return probe::dbFromLin(probe::toneAmplitude(x, hz, kFs, from, to - from));
    }
}

PROBE(plugin, process)
{
    const funkgui::HeadlessGuiScope gui;
    const std::size_t n = static_cast<std::size_t>(1.0 * kFs);
    probe::Stereo in(n);
    if constexpr (!kInstrument)
    {
        in.l = probe::sine(1000.0, kAmpL, kFs, n);
        in.r = probe::sine(3000.0, kAmpR, kFs, n);
    }
    const auto noteOn = [](int note, uint8_t velocity) { return juce::MidiMessage::noteOn(1, note, velocity); };
    std::vector<std::pair<std::size_t, juce::MidiMessage>> a4;
    if constexpr (kInstrument)
        a4.push_back({ 0, noteOn(69, 127) });

    // DEFAULT
    {
        pg::Processor p;
        P.eq("default.first_example_init", static_cast<int64_t>(std::string(pg::kExamples[0].title) == "Init"), 1);
        P.eq("default.plays_it", p.editorPort().running() == pg::singleFile(pg::kExamples[0].source) ? 1 : 0, 1);
        bool atDefaults = true;
        for (int c = 0; c < pg::kMaxControls; ++c)
            if (const pg::Control k = p.control(c); k.used)
                atDefaults = atDefaults && p.getParameters()[c]->getValue() == pg::normOf(k, k.def);
        P.eq("default.dials_at_defaults", atDefaults ? 1 : 0, 1);
        HostPlan plan;
        plan.blocks = blocksOf(n, kBlock);
        plan.midi = a4;
        const probe::Stereo out = hostRun(in, plan);
        if constexpr (kInstrument)
        {
            const double hz = probe::frequencyHz(out.l, kFs, static_cast<std::size_t>(0.1 * kFs), static_cast<std::size_t>(0.8 * kFs));
            std::printf("a new instrument's A4: %.4f Hz\n", hz);
            P.near("default.a4_cents", 1200.0 * std::log2(std::max(hz, 1.0) / 440.0), 0.0, 1.0);
        }
        else
            P.eq("default.passes_input_bits", probe::sameBits(out.l, in.l) && probe::sameBits(out.r, in.r) ? 1 : 0, 1);
    }

    // NAMES
    {
        pg::Processor p;
        int used = 0;
        for (int c = 0; c < pg::kMaxControls; ++c)
            used += p.control(c).used ? 1 : 0;
        const juce::String name = p.getParameters()[0]->getName(100);
        const juce::String unused = p.getParameters()[used]->getName(100);
        std::printf("P1 is \"%s\", its default's text \"%s\"; P%d is \"%s\"\n", name.toRawUTF8(),
                    p.getParameters()[0]->getCurrentValueAsText().toRawUTF8(), used + 1, unused.toRawUTF8());
        P.eq("names.p1", name == (kInstrument ? "1 wave" : "1 input") ? 1 : 0, 1);
        P.eq("names.first_unused", used < pg::kHostControls && unused == juce::String(used + 1) ? 1 : 0, 1);
        P.eq("names.params", static_cast<int64_t>(p.getParameters().size()), pg::kHostControls);   // the panel's own: none
        P.eq("names.last_unused",
             p.getParameters()[pg::kHostControls - 1]->getName(100) == juce::String(pg::kHostControls) ? 1 : 0, 1);
        P.eq("names.p1_text", p.getParameters()[0]->getCurrentValueAsText() == (kInstrument ? "SAW" : "0.00") ? 1 : 0,
             1);
    }

    // HOST and NAN
    {
        pg::Processor p;
        p.setRateAndBufferSizeDetails(kFs, kBlock);
        p.prepareToPlay(kFs, kBlock);
        const int slot = kInstrument ? 8 : 0;                   // volume, input
        if constexpr (kInstrument)
            setPlain(p, 0, 3.0f);                               // wave: SINE
        P.eq("host.slot", std::string(p.control(slot).name) == (kInstrument ? "volume" : "input") ? 1 : 0, 1);
        setPlain(p, slot, kInstrument ? -6.0f : 6.0f);
        probe::Stereo out(n);
        juce::MidiBuffer midi;
        for (std::size_t pos = 0; pos < n; pos += kBlock)
        {
            if (pos <= n / 2 && n / 2 < pos + kBlock)           // NAN, half way
                p.getParameters()[slot]->setValueNotifyingHost(std::numeric_limits<float>::quiet_NaN());
            const int len = static_cast<int>(std::min<std::size_t>(kBlock, n - pos));   // the last block: what is left
            juce::AudioBuffer<float> buffer(2, len);
            for (int i = 0; i < len; ++i)
            {
                buffer.setSample(0, i, in.l[pos + static_cast<std::size_t>(i)]);
                buffer.setSample(1, i, in.r[pos + static_cast<std::size_t>(i)]);
            }
            midi.clear();
            if (kInstrument && pos == 0)
                midi.addEvent(noteOn(69, 127), 0);
            p.processBlock(buffer, midi);
            for (int i = 0; i < len; ++i)
            {
                out.l[pos + static_cast<std::size_t>(i)] = buffer.getSample(0, i);
                out.r[pos + static_cast<std::size_t>(i)] = buffer.getSample(1, i);
            }
        }
        if constexpr (kInstrument)
        {
            P.near("host.level_db", levelDb(out.l, 440.0, 0.1, 0.4), -6.0, 0.05);
            P.near("nan.level_db", levelDb(out.l, 440.0, 0.6, 0.9), -6.0, 0.05);
        }
        else
        {
            P.near("host.left_db", levelDb(out.l, 1000.0, 0.1, 0.4), -6.0, 0.05);
            P.near("host.right_db", levelDb(out.r, 3000.0, 0.1, 0.4), -12.0, 0.05);
            P.near("nan.left_db", levelDb(out.l, 1000.0, 0.6, 0.9), -6.0, 0.05);
        }
        P.eq("nan.finite", probe::allFinite(out.l) && probe::allFinite(out.r) ? 1 : 0, 1);
        P.eq("nan.text_dash", p.getParameters()[slot]->getCurrentValueAsText() == juce::String::fromUTF8("\xE2\x80\x93")
                                  ? 1 : 0, 1);
    }

    // EMPTY
    {
        HostPlan with, without;
        without.blocks = blocksOf(n, kBlock);
        with.blocks = without.blocks;
        with.blocks.insert(with.blocks.begin() + 3, 0);
        with.midi = a4;
        without.midi = a4;
        if constexpr (kInstrument)                             // a note-on in the empty block, at sample 768
        {
            with.midi.push_back({ 3 * kBlock, noteOn(76, 100) });
            without.midi.push_back({ 3 * kBlock, noteOn(76, 100) });
        }
        const probe::Stereo a = hostRun(in, with), b = hostRun(in, without);
        P.eq("empty.same_bits", probe::sameBits(a.l, b.l) && probe::sameBits(a.r, b.r) ? 1 : 0, 1);
    }

    // OVER
    {
        HostPlan big, normal;
        big.blocks = blocksOf(n, 1061);
        normal.blocks = blocksOf(n, kBlock);
        big.midi = normal.midi = a4;
        int largest = 0;
        const probe::Stereo a = hostRun(in, big, &largest), b = hostRun(in, normal);
        P.le("over.largest_engine_call", largest, kBlock);
        P.eq("over.same_bits", probe::sameBits(a.l, b.l) && probe::sameBits(a.r, b.r) ? 1 : 0, 1);
    }

    // BYPASS
    {
        HostPlan all;
        all.blocks = blocksOf(n, kBlock);
        all.bypassTo = all.blocks.size();
        all.midi = a4;
        const probe::Stereo a = hostRun(in, all);
        if constexpr (kInstrument)
            P.le("bypass.silent_peak", probe::peak(a.l), 0.0);
        else
            P.eq("bypass.passes_input", probe::sameBits(a.l, in.l) && probe::sameBits(a.r, in.r) ? 1 : 0, 1);

        HostPlan edge, steady;
        edge.blocks = steady.blocks = blocksOf(n, kBlock);
        edge.bypassFrom = 40;
        edge.bypassTo = 120;
        edge.midi = steady.midi = a4;
        const probe::Stereo e = hostRun(in, edge), s = hostRun(in, steady);
        const std::size_t fade = static_cast<std::size_t>(0.020 * kFs);
        const double steep = std::max(probe::maxStep(s.l, 2048, n - 4096), kInstrument ? 0.0 : probe::maxStep(in.l, 0, n));
        for (const std::size_t at : { edge.bypassFrom * kBlock, edge.bypassTo * kBlock })
        {
            const std::string k = "bypass.edge" + std::to_string(at);
            P.le(k + ".max_step", probe::maxStep(e.l, at - 48, fade + 96), steep * 1.05);
        }
        bool back = true;
        for (std::size_t i = edge.bypassTo * kBlock + fade + 1; i < n; ++i)
            back = back && e.l[i] == s.l[i] && e.r[i] == s.r[i];
        P.eq("bypass.unbypassed_is_steady_bits", back ? 1 : 0, 1);
    }

    // EARLY
    {
        pg::Processor p;
        juce::AudioBuffer<float> buffer(2, 64);
        for (int i = 0; i < 64; ++i)
        {
            buffer.setSample(0, i, i == 5 ? std::numeric_limits<float>::quiet_NaN() : 0.25f);
            buffer.setSample(1, i, i == 9 ? std::numeric_limits<float>::infinity() : -0.25f);
        }
        juce::MidiBuffer midi;
        p.processBlock(buffer, midi);
        if constexpr (kInstrument)
            P.le("early.silent", static_cast<double>(std::max(buffer.getMagnitude(0, 0, 64), buffer.getMagnitude(1, 0, 64))),
                 0.0);
        else
        {
            P.near("early.passes", static_cast<double>(buffer.getSample(0, 0)), 0.25, 0.0);
            P.near("early.nan_zero", static_cast<double>(buffer.getSample(0, 5)), 0.0, 0.0);
            P.near("early.inf_zero", static_cast<double>(buffer.getSample(1, 9)), 0.0, 0.0);
        }
    }

    // MIDI (an instrument)
    if constexpr (kInstrument)
    {
        HostPlan off, cc;
        off.blocks = cc.blocks = blocksOf(n, kBlock);
        off.midi = { { 0, noteOn(69, 127) }, { 4800, noteOn(69, 0) } };
        cc.midi = { { 0, noteOn(60, 127) }, { 0, noteOn(64, 127) }, { 4800, juce::MidiMessage::controllerEvent(1, 123, 0) } };
        const probe::Stereo a = hostRun(in, off), b = hostRun(in, cc);
        const auto tailDb = [&](const probe::Stereo& x) { return probe::rmsDb(x.l, n - 4800, 4800); };
        P.le("midi.velocity0_releases_db", tailDb(a), -100.0);
        P.le("midi.cc123_releases_db", tailDb(b), -100.0);
    }
    // STOP: the host's stop, and its reset
    {
        pg::Processor p;
        p.compiler().setFreezing(false);
        // An effect: its input a tenth of a second later; an instrument: 0.1 a voice, half a second more once let go.
        const std::string text = kInstrument
            ? "module Voice\n{\n    int left0;\n    bool held;\n    void start(float note, float velocity) { held = true; }\n"
              "    void stop()\n    {\n        held = false;\n        left0 = 24000;\n    }\n"
              "    bool process(float* restrict left, float* restrict right, int n)\n    {\n        for (int i = 0; i < n; ++i)\n        {\n"
              "            left[i] += 0.1f;\n            right[i] += 0.1f;\n        }\n        if (!held)\n            left0 -= n;\n"
              "        return held || left0 > 0;\n    }\n};\n"
            : "module Effect\n{\n    float line[4800];\n    int at;\n    void process(float* restrict left, float* restrict right, int n)\n    {\n"
              "        for (int i = 0; i < n; ++i)\n        {\n            const float y = line[at];\n            line[at] = left[i];\n"
              "            at = at + 1 == 4800 ? 0 : at + 1;\n            left[i] = y;\n            right[i] = y;\n        }\n    }\n};\n";
        p.editorPort().run(pg::singleFile(text));
        p.settle();
        P.eq("stop.compiles", p.compiler().status().ok ? 1 : 0, 1);
        p.setRateAndBufferSizeDetails(kFs, kBlock);
        p.prepareToPlay(kFs, kBlock);
        // `count` blocks of the constant `given`, the events in the first: the largest sample out of them.
        const auto blocks = [&p](int count, float given, const std::vector<juce::MidiMessage>& first = {}) {
            double most = 0.0;
            for (int k = 0; k < count; ++k)
            {
                juce::AudioBuffer<float> buffer(2, kBlock);
                for (int c = 0; c < 2; ++c)
                    juce::FloatVectorOperations::fill(buffer.getWritePointer(c), given, kBlock);
                juce::MidiBuffer midi;
                if (k == 0)
                    for (const juce::MidiMessage& m : first)
                        midi.addEvent(m, 0);
                p.processBlock(buffer, midi);
                most = std::max(most, static_cast<double>(buffer.getMagnitude(0, kBlock)));
            }
            return most;
        };
        const auto stopped = [&p] {
            p.releaseResources();
            p.prepareToPlay(kFs, kBlock);
        };
        if constexpr (kInstrument)
        {
            const juce::MidiMessage down = juce::MidiMessage::controllerEvent(1, 64, 127), up = juce::MidiMessage::controllerEvent(1, 64, 0);
            const auto off = [](int note) { return juce::MidiMessage::noteOff(1, note); };
            const auto playThree = [&] {                         // one held, one the pedal holds, one released
                return blocks(4, 0.0f, { noteOn(60, 100), noteOn(62, 100), noteOn(64, 100), off(64), down, off(62) });
            };
            P.near("stop.sounding", playThree(), 0.3, 1e-6);
            stopped();
            P.near("stop.silent", blocks(8, 0.0f), 0.0, 0.0);
            (void)blocks(1, 0.0f, { noteOn(67, 100), off(67) });
            (void)blocks(96, 0.0f);                              // its half second, no pedal holding it
            P.eq("stop.no_pedal_held", p.engine().activeVoices(), 0);
            P.near("reset.sounding", playThree(), 0.3, 1e-6);
            p.reset();
            (void)blocks(1, 0.0f);
            P.near("reset.silent_a_block_later", blocks(8, 0.0f), 0.0, 0.0);
            P.eq("reset.voices_free", p.engine().activeVoices(), 0);
            P.near("reset.then_a_key_sounds", blocks(4, 0.0f, { up, noteOn(60, 100) }), 0.1, 1e-6);
            (void)blocks(1, 0.0f, { off(60) });
            (void)blocks(96, 0.0f);
            P.eq("reset.and_ends", p.engine().activeVoices(), 0);
            std::atomic<bool> done{ false };
            std::thread other([&] {
                while (!done.load())
                    p.reset();
            });
            for (int k = 0; k < 200; ++k)
                (void)blocks(1, 0.0f, { noteOn(40 + k % 40, 100) });
            done.store(true);
            other.join();
            p.reset();
            (void)blocks(1, 0.0f);
            P.near("reset.from_another_thread", blocks(8, 0.0f), 0.0, 0.0);
        }
        else
        {
            P.near("stop.sounding", blocks(40, 0.5f), 0.5, 1e-6);
            p.reset();
            P.near("reset.keeps_the_memory", blocks(4, 0.0f), 0.5, 1e-6);
            stopped();
            P.near("stop.silent", blocks(40, 0.0f), 0.0, 0.0);
        }
    }
    // HOSTDATA: the host's playhead and an instrument's controllers reach the program's Host block (host.fm)
    {
        class Head final : public juce::AudioPlayHead
        {
        public:
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo pos;
                pos.setBpm(100.0);
                pos.setPpqPosition(8.0);
                pos.setPpqPositionOfLastBarStart(7.0);
                pos.setTimeSignature(TimeSignature{ 7, 8 });
                pos.setIsPlaying(true);
                return pos;
            }
        };
        Head head;
        pg::Processor p;
        p.setPlayHead(&head);
        p.prepareToPlay(kFs, kBlock);
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        if constexpr (kInstrument)
        {
            midi.addEvent(juce::MidiMessage::controllerEvent(1, 1, 64), 10);
            midi.addEvent(juce::MidiMessage::pitchWheel(1, 16383), 20);
            midi.addEvent(juce::MidiMessage::channelPressureChange(1, 127), 30);
            midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 40);
        }
        buffer.clear();
        p.processBlock(buffer, midi);
        const pg::HostBlock& h = p.engine().host();
        P.near("hostdata.bpm", static_cast<double>(h.bpm), 100.0, 1e-4);
        // The position of the last call's first sample: an instrument's last part on the 16-sample grid, an effect's
        // block.
        P.near("hostdata.beat", static_cast<double>(h.beat), 8.0 + (kInstrument ? kBlock - 16 : 0) * 100.0 / (60.0 * kFs), 1e-4);
        P.eq("hostdata.signature", h.beatsPerBar == 7 && h.beatUnit == 8 ? 1 : 0, 1);
        P.near("hostdata.bar_start", static_cast<double>(h.barStart), 7.0, 1e-6);
        P.eq("hostdata.playing", h.playing ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            P.near("hostdata.modwheel", static_cast<double>(h.modwheel), 64.0 / 127.0, 1e-6);
            P.near("hostdata.pitchbend_top", static_cast<double>(h.pitchbend), 1.0, 1e-6);
            P.near("hostdata.aftertouch", static_cast<double>(h.aftertouch), 1.0, 1e-6);
            P.eq("hostdata.sustain", h.sustain ? 1 : 0, 1);
            juce::MidiBuffer rest;
            rest.addEvent(juce::MidiMessage::pitchWheel(1, 8192), 0);
            rest.addEvent(juce::MidiMessage::pitchWheel(1, 0), 100);
            p.processBlock(buffer, rest);
            P.near("hostdata.pitchbend_bottom", static_cast<double>(p.engine().host().pitchbend), -1.0, 1e-3);
            // The keyboard's wheels (EditorPort::playWheel) reach it too, at the next block's start.
            p.editorPort().playWheel(true, 0.25f);
            p.editorPort().playWheel(false, 0.75f);
            juce::MidiBuffer none;
            p.processBlock(buffer, none);
            P.near("hostdata.ui_pitch", static_cast<double>(p.engine().host().pitchbend), 0.25, 1e-6);
            P.near("hostdata.ui_mod", static_cast<double>(p.engine().host().modwheel), 0.75, 1e-6);
        }
        else
            P.eq("hostdata.effect_wheels_rest", h.modwheel == 0.0f && h.pitchbend == 0.0f ? 1 : 0, 1);
        p.setPlayHead(nullptr);
    }
    // FREEZE: the processor's freezer (Compiler.h): its dials still for its delay (a quarter second here), the
    // frozen copy plays, the same sound as a processor that never freezes; a host's write: the program's own code that
    // block, and the copy again after the delay
    {
        pg::Processor a, b;
        for (pg::Processor* p : { &a, &b })
        {
            p->setRateAndBufferSizeDetails(kFs, kBlock);
            p->prepareToPlay(kFs, kBlock);
        }
        a.compiler().setFreezing(true, 0.25);
        b.compiler().setFreezing(false);
        juce::AudioBuffer<float> ba(2, kBlock), bb(2, kBlock);
        double signal = 0.0, difference = 0.0;
        bool finite = true;
        const auto sameSound = [&] {
            const double db = difference == 0.0 ? -300.0 : signal == 0.0 ? 300.0 : 10.0 * std::log10(difference / signal);
            std::printf("freeze: the difference %.1f dB\n", db);
            return finite && db <= -80.0;
        };
        std::size_t at = 0;
        const auto block = [&](bool note) {
            juce::MidiBuffer ma, mb;
            if (note && kInstrument)
            {
                ma.addEvent(noteOn(57, 100), 0);
                mb.addEvent(noteOn(57, 100), 0);
            }
            for (int i = 0; i < kBlock; ++i)
            {
                const float v = kInstrument ? 0.0f : static_cast<float>(kAmpL * std::sin(2.0 * 3.14159265358979 * 440.0 * static_cast<double>(at + static_cast<std::size_t>(i)) / kFs));
                for (int c = 0; c < 2; ++c)
                {
                    ba.setSample(c, i, v);
                    bb.setSample(c, i, v);
                }
            }
            a.processBlock(ba, ma);
            b.processBlock(bb, mb);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kBlock; ++i)
                {
                    const double x = static_cast<double>(bb.getSample(c, i)), y = static_cast<double>(ba.getSample(c, i));
                    finite = finite && std::isfinite(x) && std::isfinite(y);
                    signal += x * x;
                    difference += (x - y) * (x - y);
                }
            at += static_cast<std::size_t>(kBlock);
        };
        const auto waitFrozen = [&] {
            for (int k = 0; k < 400 && !a.engine().frozen(); ++k)
            {
                block(false);
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return a.engine().frozen();
        };
        block(true);
        for (int k = 0; k < 60; ++k)
            block(false);
        P.eq("freeze.plays", waitFrozen() ? 1 : 0, 1);
        P.eq("freeze.offered", a.compiler().freezes() >= 1 ? 1 : 0, 1);
        P.eq("freeze.port_says", a.editorPort().frozen() ? 1 : 0, 1);
        P.eq("freeze.never_in_the_other", b.engine().frozen() || b.compiler().freezes() > 0 ? 0 : 1, 1);
        for (int k = 0; k < 40; ++k)
            block(false);
        P.eq("freeze.same_sound", sameSound() ? 1 : 0, 1);
        const pg::Control c0 = a.control(0);
        setPlain(a, 0, pg::plainOf(c0, 0.4f));
        setPlain(b, 0, pg::plainOf(c0, 0.4f));
        block(false);
        P.eq("freeze.write_drops_it", a.engine().frozen() ? 0 : 1, 1);
        P.eq("freeze.again", waitFrozen() && a.compiler().freezes() >= 2 ? 1 : 0, 1);
        for (int k = 0; k < 40; ++k)
            block(false);
        P.eq("freeze.same_sound_after", sameSound() ? 1 : 0, 1);
    }
    return P.finish();
}
