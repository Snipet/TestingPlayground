// PROBE name=dsp.swap timeout=120
//
// dsp.swap: the Engine (Engine.h) at 48 kHz in blocks of 256, with programs written for each row.
// An effect:
//   NONE    with no program the input passes through, bit for bit
//   FIRST   the first program fades in from the input over 20 ms: the input before the offer, the program's output
//           (the input at half) from 20 ms after it, bit for bit; no step between neighbouring samples larger than
//           the input's own steepest (a 440 Hz sine at -6 dBFS)
//   SWAP    a second program (the input at a quarter) takes over the same way, the two crossfaded; afterwards the old
//           one is handed back (collect() destroys it) and no swap is under way
// An instrument:
//   SWAP    a held note's voice fades out over 20 ms when another program arrives, which starts the key again: from
//           20 ms after the offer the output is the new program's alone. DIALS: its start() reads the new program's
//           dials as its first process does (an int where the old one had a real dial, one that moved to another
//           slot, one the old one had not), and so does one from a block of no samples just after prepare()
//   STEAL   seventeen held notes: sixteen sound, the seventeenth steals the oldest, which fades out over 2 ms (the
//           whole fade, though its process returns false from the stop() its steal gave it)
//   STOPS   a program whose voices keep a key stack in Shared (start pushes the key, stop pops it) and count, per
//           instance, a start before the last start's stop and a stop with no start since the last stop: twenty keys
//           held (four steals, each voice's stop() at its steal; the stolen first key let go inside its 2 ms fade);
//           the quietest cut with all 32 instances taken (a voice that had no stop() yet, its instance the new
//           note's); a voice dropped for going non-finite; then every key up. Every start has exactly one stop before
//           its instance's next start, none twice, and the stack ends empty. And four keys held while a dial glides,
//           then prepare() again (the block size it had, and a larger one): a stop() each, before anything goes, so it
//           reads the gliding dial as the last block left it (the last of the four fails a bounds check, so that the
//           program stays as it stopped, to be read, and is not made new)
//   RESET   the host's reset (EventKind::reset) mid-block: three voices that end only with a fade (one held, one held by
//           the pedal, one let go) fall silent within 2 ms and a grid's 16 samples, with no step larger than that fade's
//           own; no key or pedal is down after it (another program starts none, a key let go then ends), and a key pressed
//           in the same block sounds; one of a program going out falls silent as soon
//   START   a note 48 samples into a block in which a dial glides: its start() reads the dial at that sample
//   RELEASE a voice whose process returns false (here: once its key is up) is free again
//   HELD    a key and the pedal down over prepare(): neither is after it: a program offered then starts nothing, and a
//           key pressed and let go ends at once
// Both:
//   PREPARE prepare() at the rate it had makes a program that played as new: an effect's delay line gives nothing of
//           what it held (exactly 0), an instrument's Shared counts from 0; one that has not played since is not made
//           new again (a mark put in its state stays there), and once it plays, it is
//   MOVING  a program swapped in while a dial of the one before glides: that one goes with the dial where it was,
//           so nothing steps beyond the glide's own
//   GLIDE   a real dial moved from 0 to 1 reaches the program as a stream that glides there in 20 ms, linearly,
//           sample by sample: half way at 10 ms, exactly 1 from 20 ms, never stepping back
//   KNOB    an integer dial reaches the program once a block, unsmoothed: the block after the move reads the new value
//   GUARD   a program that writes a NaN, an infinity or 10 leaves the Engine as 0, 0 and 4, and raises the alerts
#include "Probe.h"

#include "Rig.h"

#include "Product.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr double kFs = 48000.0;
    constexpr bool kInstrument = pg::product::kIsInstrument;

    // A program whose output (an effect's, or a held voice's) is `expr`, with `params` in its main module.
    std::string program(const std::string& params, const std::string& expr)
    {
        if constexpr (kInstrument)
            return "module Voice\n{\n" + params +
                   "    bool held;\n    void start(float n, float v) { held = true; }\n    void stop() { held = false; }\n"
                   "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n            const float x = 1;\n"
                   "            left[i] = " + expr + ";\n            right[i] = " + expr + ";\n        }\n"
                   "        return held;\n    }\n};\n";
        else
            return "module Effect\n{\n" + params +
                   "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n            const float x = left[i];\n"
                   "            left[i] = " + expr + ";\n            right[i] = " + expr + ";\n        }\n    }\n};\n";
    }

    std::unique_ptr<pg::Patch> compile(const std::string& source, float rate)
    {
        pg::Patch::Result r = pg::Patch::compile(source, rate);
        if (!r.errors.empty())
            std::printf("%s", r.errors.c_str());
        return std::move(r.patch);
    }

    // A program whose voices keep the keys held in a stack in Shared and count what start and stop see (STOPS).
    const char* const kKeyStack = R"(module Shared
{
    int stack[128];                            // the keys whose voices have had a start and no stop since
    int open[32];                              // per instance: 1 between its start and its stop
    int depth, starts, stops, unstopped, twice, next;
    float dial;                                // the dial as the last stop() read it
};

module Voice
{
    param float level [[fminus::range(0, 1)]] [[fminus::default(0)]];
    Shared* shared;
    int me, key;
    bool held;
    float env;

    void init(float rate)
    {
        me = shared->next;
        shared->next += 1;
    }

    void start(float note, float velocity)
    {
        shared->starts += 1;
        if (shared->open[me] != 0)
            shared->unstopped += 1;            // a start before the last start's stop
        shared->open[me] = 1;
        key = (int)note;
        if (shared->depth < 128)
        {
            shared->stack[shared->depth] = key;
            shared->depth += 1;
        }
        held = true;
        env = 1;
    }

    void stop()
    {
        shared->stops += 1;
        if (shared->open[me] == 0)
            shared->twice += 1;                // a stop with no start since the last stop
        shared->open[me] = 0;
        int at = -1;
        for (int k = 0; k < shared->depth; ++k)
            if (shared->stack[k] == key)
                at = k;
        if (at >= 0)
        {
            for (int k = at; k + 1 < shared->depth; ++k)
                shared->stack[k] = shared->stack[k + 1];
            shared->depth -= 1;
        }
        held = false;
        shared->dial = level[0];
    }

    bool process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (!held)
                env *= 0.99f;
            float out = 0.01f * env;
            if (key == 99)
                out = env / (env - env);       // key 99 goes non-finite: the plugin drops its voice
            left[i] += out;
            right[i] += out;
        }
        return held || env > 0.001f;
    }
};
)";

    // A field of the program's Shared, read through its field map (Patch::fieldMap: "shared->depth"); -1 when none.
    double sharedField(const pg::Patch* p, const std::string& path)
    {
        if (p == nullptr)
            return -1.0;
        for (const pg::Patch::Field& f : p->fieldMap())
            if (f.path == path)
                return p->read(f, 0);
        return -1.0;
    }

    double peakOf(const std::vector<float>& x) { return static_cast<double>(probe::peak(x)); }

    probe::Stereo sineInput(std::size_t n)
    {
        probe::Stereo s(n);
        s.l = probe::sine(440.0, 0.5, kFs, n);
        s.r = s.l;
        return s;
    }
}

PROBE(dsp, swap)
{
    const std::size_t fade = static_cast<std::size_t>(0.020 * kFs);
    const probe::Note held{ 0, pg::EventKind::noteOn, 60, 1.0f };

    if constexpr (!kInstrument)
    {
        const std::size_t n = static_cast<std::size_t>(kFs);
        const probe::Stereo in = sineInput(n);
        const double steep = probe::maxStep(in.l, 0, n);

        // NONE
        probe::Rig none(kFs, 512);
        const probe::Stereo dry = none.run(in, 256);
        P.eq("none.passes", probe::sameBits(dry.l, in.l) && probe::sameBits(dry.r, in.r) ? 1 : 0, 1);

        // FIRST and SWAP: offers at blocks 40 and 120 (samples 10240 and 30720).
        probe::Rig rig(kFs, 512);
        pg::Engine& e = rig.engine();
        auto half = compile(program("", "0.5f * x"), e.rate());
        auto quarter = compile(program("", "0.25f * x"), e.rate());
        P.eq("programs.compile", half && quarter ? 1 : 0, 1);
        const std::size_t first = 40 * 256, second = 120 * 256;
        const probe::Stereo out = rig.run(in, 256, {}, {}, [&](std::size_t pos, std::array<float, pg::kMaxControls>&) {
            if (pos == first)
                e.offer(std::move(half));
            if (pos == second)
            {
                P.eq("first.done_before_swap", e.swapping() ? 0 : 1, 1);
                e.offer(std::move(quarter));
            }
        });
        bool before = true, afterFirst = true, afterSecond = true;
        for (std::size_t i = 0; i < first; ++i)
            before = before && out.l[i] == in.l[i];
        for (std::size_t i = first + fade + 1; i < second; ++i)
            afterFirst = afterFirst && out.l[i] == 0.5f * in.l[i];
        for (std::size_t i = second + fade + 1; i < n; ++i)
            afterSecond = afterSecond && out.l[i] == 0.25f * in.l[i];
        P.eq("first.input_before", before ? 1 : 0, 1);
        P.eq("first.program_after_20ms", afterFirst ? 1 : 0, 1);
        P.eq("swap.program_after_20ms", afterSecond ? 1 : 0, 1);
        P.le("first.max_step", probe::maxStep(out.l, first - 8, fade + 16), steep * 1.0001);
        P.le("swap.max_step", probe::maxStep(out.l, second - 8, fade + 16), steep * 1.0001);
        e.collect();
        P.eq("swap.over", e.swapping() ? 0 : 1, 1);
    }
    else
    {
        // SWAP: a held note on a program of 1s, then one of 0.5s.
        probe::Rig rig(kFs, 512);
        rig.load(program("", "1.0f"));
        pg::Engine& e = rig.engine();
        auto next = compile(program("", "0.5f"), e.rate());
        const std::size_t offer = 20 * 256;
        const probe::Stereo out = rig.run(probe::Stereo(static_cast<std::size_t>(0.25 * kFs)), 256, { held }, {},
                                          [&](std::size_t pos, std::array<float, pg::kMaxControls>&) {
                                              if (pos == offer)
                                                  e.offer(std::move(next));
                                          });
        P.near("swap.before", static_cast<double>(out.l[offer - 1]), 1.0, 0.0);
        bool after = true;
        for (std::size_t i = offer + fade + 1; i < out.size(); ++i)
            after = after && out.l[i] == 0.5f;
        P.eq("swap.new_alone_after_20ms", after ? 1 : 0, 1);
        P.eq("swap.one_voice", e.activeVoices(), 1);

        // DIALS: a program whose start() keeps what it reads of its dials, and its first process what that reads,
        // started on a key held since a program whose only dial was the first slot's.
        const std::string cutoff = "    param float cutoff [[fminus::range(20, 20000)]] [[fminus::default(1000)]];\n";
        const std::string dials = "module Voice\n{\n    param int wave [[fminus::range(0, 3)]] [[fminus::default(1)]];\n" + cutoff
            + "    param float attack [[fminus::range(1, 1000)]] [[fminus::default(50)]];\n    int wave0, wave1;\n"
              "    float cutoff0, cutoff1, attack0, attack1;\n    bool held, played;\n"
              "    void start(float n, float v)\n    {\n        held = true;\n        wave0 = wave[0];\n"
              "        cutoff0 = cutoff[0];\n        attack0 = attack[0];\n    }\n    void stop() { held = false; }\n"
              "    bool process(float* restrict left, float* restrict right, int n)\n    {\n        if (!played)\n        {\n"
              "            wave1 = wave[0];\n            cutoff1 = cutoff[0];\n            attack1 = attack[0];\n"
              "            played = true;\n        }\n        return held;\n    }\n};\n";
        std::array<float, pg::kMaxControls> three{};
        three[0] = 0.5f;                             // cutoff 10010, then wave 2
        three[1] = 0.25f;                            // cutoff 5015
        three[2] = 0.5f;                             // attack 500.5
        const auto reads = [&](const std::string& key, const pg::Patch* p, bool played) {
            P.near(key + ".int", sharedField(p, "wave0"), 2.0, 0.0);
            P.near(key + ".moved", sharedField(p, "cutoff0"), 5015.0, 0.01);
            P.near(key + ".new", sharedField(p, "attack0"), 500.5, 0.01);
            if (played)
                P.eq(key + ".as_process", sharedField(p, "wave1") == sharedField(p, "wave0")
                                              && sharedField(p, "cutoff1") == sharedField(p, "cutoff0")
                                              && sharedField(p, "attack1") == sharedField(p, "attack0") ? 1 : 0, 1);
        };
        {
            probe::Rig r(kFs, 512);
            r.load(program(cutoff, "0.0f"));
            auto to = compile(dials, r.engine().rate());
            P.eq("swap.dials.compiles", to ? 1 : 0, 1);
            r.run(probe::Stereo(8 * 256), 256, { held }, {}, [&](std::size_t pos, std::array<float, pg::kMaxControls>& norm) {
                norm = three;
                if (pos == 4 * 256)
                    r.engine().offer(std::move(to));
            });
            reads("swap.dials", r.engine().playingPatch(), true);
        }
        {
            probe::Rig r(kFs, 512);
            r.load(dials);
            r.engine().setControls(three);
            float none = 0.0f;
            float* channels[2] = { &none, &none };
            const std::vector<pg::Event> on{ { 0, pg::EventKind::noteOn, 60, 1.0f } };
            r.engine().process(channels, 2, 0, on);
            reads("swap.dials.no_samples", r.engine().playingPatch(), false);
        }

        // START: the glide begins with the block, so its 49th sample is 49 of the glide's 960 steps on.
        {
            const std::string keeps = "module Voice\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0)]];\n"
                                      "    float at;\n    void start(float n, float v) { at = level[0]; }\n"
                                      "    bool process(float* restrict left, float* restrict right, int n) { return true; }\n};\n";
            probe::Rig r(kFs, 512);
            P.eq("start.compiles", r.load(keeps) ? 1 : 0, 1);
            r.run(probe::Stereo(6 * 256), 256, { { 4 * 256 + 48, pg::EventKind::noteOn, 60, 1.0f } }, {},
                  [](std::size_t pos, std::array<float, pg::kMaxControls>& norm) { norm[0] = pos >= 4 * 256 ? 1.0f : 0.0f; });
            P.near("start.reads_the_dial_at_its_sample", sharedField(r.engine().playingPatch(), "at"), 49.0 / 960.0, 1e-5);
        }

        // STEAL: seventeen held notes of 1/16 each.
        probe::Rig steal(kFs, 512);
        steal.load(program("", "0.0625f"));
        std::vector<probe::Note> notes;
        for (int k = 0; k < 17; ++k)
            notes.push_back({ static_cast<std::size_t>(k) * 256, pg::EventKind::noteOn, 40 + k, 1.0f });
        const probe::Stereo s = steal.run(probe::Stereo(32 * 256), 256, notes);
        P.near("steal.sixteen_sound_db", static_cast<double>(s.l.back()), 1.0, 1e-6);
        // Half way through the 2 ms (96 samples) the stolen voice is at half, though its process returns false from
        // the stop() its steal gave it: the fade runs whole.
        P.near("steal.fades_whole", static_cast<double>(s.l[16 * 256 + 47]), 1.0 + 0.5 * 0.0625, 1e-4);
        P.eq("steal.voices", steal.engine().activeVoices(), 16);

        // STOPS: twenty keys, the quietest cut and a dropped voice, on a program that keeps a key stack in Shared.
        const auto stops = [&](const std::string& key, const std::vector<probe::Note>& played, std::size_t length,
                               int starts) {
            probe::Rig r(kFs, 512);
            std::string errors;
            P.eq(key + ".compiles", r.load(kKeyStack, &errors) ? 1 : 0, 1);
            if (!errors.empty())
                std::printf("%s", errors.c_str());
            r.run(probe::Stereo(length), 256, played);
            const pg::Patch* p = r.engine().playingPatch();
            P.eq(key + ".starts", static_cast<int64_t>(sharedField(p, "shared->starts")), starts);
            P.eq(key + ".a_stop_each", static_cast<int64_t>(sharedField(p, "shared->stops")), starts);
            P.eq(key + ".no_start_unstopped", static_cast<int64_t>(sharedField(p, "shared->unstopped")), 0);
            P.eq(key + ".no_stop_twice", static_cast<int64_t>(sharedField(p, "shared->twice")), 0);
            P.eq(key + ".stack_empty", static_cast<int64_t>(sharedField(p, "shared->depth")), 0);
            P.eq(key + ".voices_free", r.engine().activeVoices(), 0);
            pg::Meters m;
            r.engine().meters(m);
            return m;
        };
        {
            // Twenty keys a block apart: the 17th to 20th steal the oldest (keys 40 to 43, each its stop() then); key
            // 40, stolen at block 16, is let go 32 samples into its 2 ms fade; the rest come up at block 24.
            std::vector<probe::Note> keys;
            for (int k = 0; k < 20; ++k)
            {
                keys.push_back({ static_cast<std::size_t>(k) * 256, pg::EventKind::noteOn, 40 + k, 1.0f });
                if (k == 16)
                    keys.push_back({ 16 * 256 + 32, pg::EventKind::noteOff, 40, 0.0f });
            }
            for (int k = 1; k < 20; ++k)
                keys.push_back({ 24 * 256 + static_cast<std::size_t>(k), pg::EventKind::noteOff, 40 + k, 0.0f });
            const pg::Meters m = stops("stops.twenty", keys, 40 * 256, 20);
            P.eq("stops.twenty.steals", static_cast<int64_t>(m.steals), 4);
        }
        {
            // The quietest cut: at 0, key 30 and sixteen more (the last steals key 30, whose voice is free from its fade
            // on: slot and instance 0). At 1024, all at one sample: key 60 (instance 0) steals the oldest, key 61 (let
            // go at once) the next, keys 62 to 75 the rest, so sixteen fade, none rendered yet, and sixteen sound. Key
            // 76 steals key 61 (the oldest released), finds no instance free, and cuts the quietest: of equal gains the
            // first voice, key 60's, which has had no stop() yet; key 76 starts on its instance.
            std::vector<probe::Note> keys;
            for (int k = 0; k < 17; ++k)
                keys.push_back({ 0, pg::EventKind::noteOn, 30 + k, 1.0f });
            for (int k = 0; k < 17; ++k)
            {
                keys.push_back({ 1024, pg::EventKind::noteOn, 60 + k, 1.0f });
                if (k == 1)
                    keys.push_back({ 1024, pg::EventKind::noteOff, 61, 0.0f });
            }
            probe::Rig r(kFs, 512);
            r.load(kKeyStack);
            r.run(probe::Stereo(1280), 256, keys);
            std::vector<pg::Engine::VoiceInfo> voices;
            r.engine().voices(voices);
            int cutTo = -1;
            for (const pg::Engine::VoiceInfo& v : voices)
                if (v.key == 76)
                    cutTo = v.instance;
            P.eq("stops.cut.on_the_cut_instance", cutTo, 0);
            for (int k = 0; k < 17; ++k)
                keys.push_back({ 2048 + static_cast<std::size_t>(k), pg::EventKind::noteOff, 30 + k, 0.0f });
            for (int k = 0; k < 17; ++k)
                keys.push_back({ 2560 + static_cast<std::size_t>(k), pg::EventKind::noteOff, 60 + k, 0.0f });
            const pg::Meters m = stops("stops.cut", keys, 16 * 256, 34);
            P.eq("stops.cut.steals", static_cast<int64_t>(m.steals), 19);   // 1 + 16 + 1 stolen, 1 cut
        }
        {
            // Key 99's voice goes non-finite at once: dropped, its stop() then; its key-up later finds no voice.
            const pg::Meters m = stops("stops.dropped",
                                       { { 0, pg::EventKind::noteOn, 99, 1.0f }, { 512, pg::EventKind::noteOff, 99, 0.0f } },
                                       4 * 256, 1);
            P.eq("stops.dropped.dropped", static_cast<int64_t>(m.dropped), 1);
        }
        // The same program, its fourth stop() writing outside an array once it is done: the program stays as it stopped,
        // where prepare() would make it new.
        std::string fourth = kKeyStack;
        const std::string last = "        shared->dial = level[0];\n";
        fourth.insert(fourth.find(last) + last.size(), "        if (shared->stops == 4)\n            shared->open[1000 * shared->stops] = 0;\n");
        for (const int block : { 512, 2048 })
        {
            // Four keys held while the dial glides from 0 to 1 (from two blocks before the end), then the host prepares
            // again, at the block size it had and at a larger one (the dials' streams move): each voice gets its stop()
            // first, which reads the dial as the last block left it, between 0.27 and 0.53 of the way.
            const std::string key = "stops.prepare" + std::to_string(block);
            probe::Rig r(kFs, 512);
            P.eq(key + ".compiles", r.load(fourth) ? 1 : 0, 1);
            std::vector<probe::Note> keys;
            for (int k = 0; k < 4; ++k)
                keys.push_back({ static_cast<std::size_t>(k), pg::EventKind::noteOn, 60 + k, 1.0f });
            const std::size_t move = 6 * 256;
            r.run(probe::Stereo(8 * 256), 256, keys, {}, [&](std::size_t pos, std::array<float, pg::kMaxControls>& norm) {
                norm[0] = pos >= move ? 1.0f : 0.0f;
            });
            P.eq(key + ".none_stopped_before", static_cast<int64_t>(sharedField(r.engine().playingPatch(), "shared->stops")), 0);
            r.engine().prepare(kFs, block);
            const pg::Patch* p = r.engine().playingPatch();
            P.eq(key + ".a_stop_each", static_cast<int64_t>(sharedField(p, "shared->stops")), 4);
            P.eq(key + ".no_stop_twice", static_cast<int64_t>(sharedField(p, "shared->twice")), 0);
            P.eq(key + ".stack_empty", static_cast<int64_t>(sharedField(p, "shared->depth")), 0);
            P.eq(key + ".voices_free", r.engine().activeVoices(), 0);
            P.near(key + ".stop_reads_the_dial", sharedField(p, "shared->dial"), 0.4, 0.135);
        }

        // RELEASE
        probe::Rig rel(kFs, 512);
        rel.load(program("", "1.0f"));
        rel.run(probe::Stereo(4 * 256), 256,
                { held, { 2 * 256, pg::EventKind::noteOff, 60, 0.0f } });
        P.eq("release.voice_free", rel.engine().activeVoices(), 0);
    }

    if constexpr (kInstrument)
    {
        // RESET: each voice 0.1 until the Engine fades it (its process never says it ended).
        {
            const std::string endless = "module Voice\n{\n    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                                        "        for (int i = 0; i < n; ++i)\n        {\n            left[i] += 0.1f;\n"
                                        "            right[i] += 0.1f;\n        }\n        return true;\n    }\n    void start(float n, float v) {}\n};\n";
            const std::size_t at = 8 * 256 + 100, steal = 96, silent = at + steal + 16;
            const auto run = [&](probe::Rig& r, std::vector<probe::Note> after, std::size_t length) {
                std::vector<probe::Note> notes = { { 0, pg::EventKind::noteOn, 60, 1.0f },
                                                   { 1, pg::EventKind::noteOn, 62, 1.0f },
                                                   { 2, pg::EventKind::noteOn, 64, 1.0f },
                                                   { 300, pg::EventKind::noteOff, 64, 0.0f },
                                                   { 400, pg::EventKind::controller, 64, 1.0f },
                                                   { 500, pg::EventKind::noteOff, 62, 0.0f },
                                                   { at, pg::EventKind::reset, 0, 0.0f } };
                notes.insert(notes.end(), after.begin(), after.end());
                return r.run(probe::Stereo(length), 256, notes);
            };
            {
                probe::Rig r(kFs, 512);
                P.eq("reset.compiles", r.load(endless) ? 1 : 0, 1);
                const probe::Stereo out = run(r, {}, 16 * 256);
                P.near("reset.sounding_before", static_cast<double>(out.l[at - 1]), 0.3, 1e-6);
                double most = 0.0;
                for (std::size_t i = silent; i < out.size(); ++i)
                    most = std::max({ most, std::fabs(static_cast<double>(out.l[i])), std::fabs(static_cast<double>(out.r[i])) });
                P.near("reset.silent_in_2ms", most, 0.0, 0.0);
                P.le("reset.no_step", probe::maxStep(out.l, at - 256, 512), 0.3 / static_cast<double>(steal) * 1.01);
                P.eq("reset.voices_free", r.engine().activeVoices(), 0);
                r.engine().offer(compile(endless, r.engine().rate()));
                r.run(probe::Stereo(2 * 256), 256);
                P.eq("reset.no_key_held", r.engine().activeVoices(), 0);
                std::vector<pg::Engine::VoiceInfo> voices;
                r.run(probe::Stereo(256), 256, { { 0, pg::EventKind::noteOn, 60, 1.0f }, { 100, pg::EventKind::noteOff, 60, 0.0f } });
                r.engine().voices(voices);
                P.eq("reset.no_pedal", voices.size() == 1 && voices[0].released ? 1 : 0, 1);
            }
            {
                probe::Rig r(kFs, 512);
                r.load(endless);
                const probe::Stereo out = run(r, { { at, pg::EventKind::noteOn, 67, 1.0f } }, 16 * 256);
                P.near("reset.then_a_key_sounds", static_cast<double>(out.l.back()), 0.1, 1e-6);
                P.eq("reset.its_voice_alone", r.engine().activeVoices(), 1);
            }
            {
                // A program going out (its swap's fade 20 ms), the reset at the first block's end: silent 2 ms on.
                probe::Rig r(kFs, 512);
                r.load(endless);
                r.run(probe::Stereo(256), 256, { { 0, pg::EventKind::noteOn, 60, 1.0f } });
                r.engine().offer(compile(program("", "0.0f"), r.engine().rate()));
                const probe::Stereo out = r.run(probe::Stereo(1024), 256, { { 256, pg::EventKind::reset, 0, 0.0f } });
                P.ge("reset.going_out_sounds", static_cast<double>(out.l[255]), 0.07);
                double most = 0.0;
                for (std::size_t i = 256 + steal + 16; i < out.size(); ++i)
                    most = std::max(most, std::fabs(static_cast<double>(out.l[i])));
                P.near("reset.going_out_silent", most, 0.0, 0.0);
            }
        }

        // HELD
        {
            probe::Rig r(kFs, 512);
            r.load(program("", "0.5f"));
            r.run(probe::Stereo(512), 256, { held, { 300, pg::EventKind::controller, 64, 1.0f } });
            P.eq("held.sounds_before", r.engine().activeVoices(), 1);
            r.engine().prepare(kFs, 512);
            P.eq("held.voices_free", r.engine().activeVoices(), 0);
            r.engine().offer(compile(program("", "0.5f"), r.engine().rate()));
            const probe::Stereo out = r.run(probe::Stereo(1024), 256);
            P.near("held.no_key_starts", peakOf(out.l), 0.0, 0.0);
            r.run(probe::Stereo(512), 256, { { 0, pg::EventKind::noteOn, 62, 1.0f }, { 100, pg::EventKind::noteOff, 62, 0.0f } });
            P.eq("held.no_pedal", r.engine().activeVoices(), 0);
        }
    }

    // PREPARE: the program as new, once it has played.
    {
        const std::string line = kInstrument ? std::string(kKeyStack)
                                             : "module Effect\n{\n    float line[4800];\n    int at;\n    float mark;\n"
                                               "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                                               "        for (int i = 0; i < n; ++i)\n        {\n            const float y = line[at];\n"
                                               "            line[at] = left[i];\n            at = at + 1 == 4800 ? 0 : at + 1;\n"
                                               "            left[i] = y;\n            right[i] = y;\n        }\n    }\n};\n";
        const char* const marked = kInstrument ? "shared->dial" : "mark";
        probe::Rig rig(kFs, 512);
        P.eq("prepare.compiles", rig.load(line) ? 1 : 0, 1);
        const std::vector<probe::Note> notes = kInstrument ? std::vector<probe::Note>{ held, { 512, pg::EventKind::noteOff, 60, 0.0f } }
                                                           : std::vector<probe::Note>{};
        const probe::Stereo before = rig.run(sineInput(40 * 256), 256, notes);
        const pg::Patch* p = rig.engine().playingPatch();
        if constexpr (kInstrument)
            P.eq("prepare.played", static_cast<int64_t>(sharedField(p, "shared->starts")), 1);
        else
            P.ge("prepare.played", peakOf(before.l), 0.4);
        // A mark of the probe's in the program's state: it goes when init runs.
        const auto mark = [&](float x) {
            for (const pg::Patch::Field& f : p->fieldMap())
                if (f.path == marked)
                    std::memcpy(static_cast<char*>(const_cast<void*>(kInstrument ? p->sharedInstance() : p->instance(0))) + f.offset, &x, sizeof x);
        };
        mark(0.5f);
        rig.engine().prepare(kFs, 512);
        P.near("prepare.as_new", sharedField(p, marked), 0.0, 0.0);
        if constexpr (kInstrument)
            P.eq("prepare.shared_as_new", static_cast<int64_t>(sharedField(p, "shared->starts")), 0);
        mark(0.25f);
        rig.engine().prepare(kFs, 512);
        rig.engine().prepare(kFs, 256);
        P.near("prepare.once", sharedField(p, marked), 0.25, 0.0);
        const probe::Stereo after = rig.run(probe::Stereo(40 * 256), 256);
        P.near("prepare.nothing_of_before", std::max(peakOf(after.l), peakOf(after.r)), 0.0, 0.0);
        rig.engine().prepare(kFs, 256);
        P.near("prepare.again_once_played", sharedField(p, marked), 0.0, 0.0);
    }

    // MOVING: a real dial from 0 to 1 at block 8, another program (a silent one) at block 9.
    {
        const std::string dial = "    param float g [[fminus::range(0, 1)]] [[fminus::default(0)]];\n";
        probe::Rig rig(kFs, 512);
        rig.load(program(dial, "x * g[i]"));
        auto silent = compile(program(dial, "0.0f"), rig.engine().rate());
        probe::Stereo ones(20 * 256);
        std::fill(ones.l.begin(), ones.l.end(), 1.0f);
        ones.r = ones.l;
        const probe::Stereo out = rig.run(ones, 256, kInstrument ? std::vector<probe::Note>{ held } : std::vector<probe::Note>{}, {},
                                          [&](std::size_t pos, std::array<float, pg::kMaxControls>& norm) {
                                              norm[0] = pos >= 8 * 256 ? 1.0f : 0.0f;
                                              if (pos == 9 * 256)
                                                  rig.engine().offer(std::move(silent));
                                          });
        P.near("moving.half_way_there", static_cast<double>(out.l[9 * 256 - 1]), 256.0 / 960.0, 1e-4);
        P.le("moving.no_step", probe::maxStep(out.l, 8 * 256, 12 * 256 - 1), 2.0 / static_cast<double>(fade));
        P.near("moving.then_silent", static_cast<double>(out.l.back()), 0.0, 0.0);
    }

    // GLIDE: a real dial from 0 to 1 at block 8.
    {
        probe::Rig rig(kFs, 512);
        rig.load(program("    param float g [[fminus::range(0, 1)]] [[fminus::default(0)]];\n", "g[i]"));
        const std::size_t move = 8 * 256;
        const probe::Stereo out = rig.run(sineInput(32 * 256), 256, kInstrument ? std::vector<probe::Note>{ held }
                                                                                 : std::vector<probe::Note>{},
                                          {}, [&](std::size_t pos, std::array<float, pg::kMaxControls>& norm) {
                                              norm[0] = pos >= move ? 1.0f : 0.0f;
                                          });
        P.near("glide.before", static_cast<double>(out.l[move - 1]), 0.0, 0.0);
        P.near("glide.half_at_10ms", static_cast<double>(out.l[move + fade / 2 - 1]), 0.5, 1e-3);
        P.near("glide.one_at_20ms", static_cast<double>(out.l[move + fade - 1]), 1.0, 0.0);
        bool monotonic = true;
        for (std::size_t i = move; i < move + fade + 8; ++i)
            monotonic = monotonic && out.l[i] >= out.l[i - 1];
        P.eq("glide.monotonic", monotonic ? 1 : 0, 1);
        P.le("glide.max_step", probe::maxStep(out.l, move - 1, fade + 2), 1.0 / static_cast<double>(fade) * 1.01);
    }

    // KNOB: an integer dial over 0..4 from 0 to 4 at block 8.
    {
        probe::Rig rig(kFs, 512);
        rig.load(program("    param int k [[fminus::range(0, 4)]] [[fminus::default(0)]];\n", "(float)k[i]"));
        const std::size_t move = 8 * 256;
        const probe::Stereo out = rig.run(sineInput(16 * 256), 256, kInstrument ? std::vector<probe::Note>{ held }
                                                                                 : std::vector<probe::Note>{},
                                          {}, [&](std::size_t pos, std::array<float, pg::kMaxControls>& norm) {
                                              norm[0] = pos >= move ? 1.0f : 0.0f;
                                          });
        P.near("knob.before", static_cast<double>(out.l[move - 1]), 0.0, 0.0);
        P.near("knob.at_the_block", static_cast<double>(out.l[move]), 4.0, 0.0);
    }

    // GUARD: a NaN, an infinity, 10.
    {
        int index = 0;
        for (const char* expr : { "0.0f / 0.0f", "1.0f / 0.0f", "10.0f" })
        {
            const std::string key = "guard" + std::to_string(++index);
            probe::Rig rig(kFs, 512);
            const bool loaded = rig.load(program("", expr));
            P.eq(key + ".compiles", loaded ? 1 : 0, 1);
            const probe::Stereo out = rig.run(sineInput(4 * 256), 256, kInstrument ? std::vector<probe::Note>{ held }
                                                                                     : std::vector<probe::Note>{});
            const uint32_t alerts = rig.engine().takeAlerts();
            const double want = index == 3 ? 4.0 : 0.0;
            P.near(key + ".output", static_cast<double>(out.l[300]), want, 0.0);
            P.eq(key + ".finite", probe::allFinite(out.l) && probe::allFinite(out.r) ? 1 : 0, 1);
            P.eq(key + ".alert", (alerts & (index == 3 ? pg::Engine::clipped : pg::Engine::nonFinite)) != 0 ? 1 : 0, 1);
        }
    }
    return P.finish();
}
