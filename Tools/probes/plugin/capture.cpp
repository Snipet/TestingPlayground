// PROBE name=plugin.capture timeout=180
//
// plugin.capture: the recorder (plugin/Capture.h, the capture tool) as a host drives the processor, as plugin.process
// does: at 48 kHz, prepared for 256, in blocks of 256, 64, 333, 0, 1061 (over the announced: played in parts), 1, 512
// and 128 in turn, its default program playing, the freezer off (so two processors compare bit for bit). An effect gets
// a sine on the left and noise on the right; an instrument a phrase of notes (MIDI, and the panel's keyboard once), the
// sustain pedal, the mod wheel and the pitch wheel; a dial written by the host every tenth block; the host playing.
//   LAST      armed through the tool (mode last, 1 s) half a second in; stop (through the tool) keeps the last second
//             in whole blocks: their sizes the host's, their dials the values written, their transport the playhead's,
//             one program, the Engine's clock at the take's start; the input (an effect's) and the output bit for bit
//             what the probe gave and got; the events those sent, at their samples (the keyboard's at its block's
//             start); and the output a processor's that never records, bit for bit. status while it records says so
//   NEXT      mode next, a second: nothing recorded while nothing plays (status: waiting); it starts at the block of the
//             first note-on (an effect: the input's first sound), fills its second once and ends by itself;
//             the take bit for bit what came from that block on, the voices sounding at its start counted
//   TRANSPORT mode next, the host starting to play: it starts at that block
//   PREPARE   the host preparing again at the same settings before it starts: it goes on; once it has started: it ends
//             there, its take whole up to there, the Engine's clock counted from the last prepare
//   OVERFLOW  blocks of one sample: next ends when its blocks fill (flagged), what it kept bit for bit; last keeps fewer
//             than its seconds (flagged), bit for bit; an instrument's block of 40,000 events ends next before that
//             block (flagged); the processing never waits, its output a processor's that never records, bit for bit;
//             a host announcing blocks of 65,536 at 44.1 kHz (more than last's second): its newest block kept whole
//   RACE      status copied on another thread while blocks of 16 samples play (the blocks' ring wrapping): every take
//             holds together (its blocks back to back, its samples and events theirs)
//   FREEZE    a frozen copy playing (Compiler::freezeNow) stops the block after arm, one offered while armed is refused,
//             and after forget one plays again
//   SIZE      20 s at 48 kHz: what an armed recording holds (at most 30 MB: each block's ring entry keeps 64 dials, the
//             panel's own 32 too, 3.8 MB more than the host's 32 alone did), and the live status and stop each within
//             a quarter of a second of this thread's CPU time (they copy what was published; a busy machine's waits
//             not counted; skipped under emulation: probe::emulated), the take its 20 s
//   FORGET    forget frees: a recording the audio thread never took at once, one it holds after its next block
//   TOOL      arm's words say to tell the user and that it stays in memory; status and stop are live (mcpLive), at most
//             25 lines, and say they are live; the tool is listed for MCP, destructive (not read-only: an arm changes
//             what plays), titled in words; stop with nothing armed, and an unknown action, are errors
//   PRIVACY   the processor's state holds nothing of a recording, nor the chat's session a picture of it (capture's,
//             view_sound's or compare's of "capture")
//   ANALYSIS  stop's report has the octave bands (in and out), the centroid, the correlation, the largest steps each
//             named by its nearest recorded moment, and the replay's forecast; picture: true draws it, and is not live;
//             the bands in frames fixed in seconds (a 1 kHz sine's level in its band, the same at 48 and 192 kHz)
//   REPLAY    mode next from the default program's fresh state: a take that starts off the voices' 16-sample grid, on a
//             block over the announced (played in parts), with blocks of 0 and 1 samples, a dial written by the host, an
//             instrument's sustain-pedal phrase (keys let go while it is down, then the pedal up), an effect's own input;
//             replayed offline (CaptureReplay.h, a Session of the take's own files) it gives what played bit for bit, and
//             the null test says so; measure_output and compare replay it through scenario::captured ("capture"): the
//             replay's line in their result, compare with what plays identical bits, a part (from, to) named so, and
//             status then reports the replay's line; from and to without "capture" are refused
//             trace's source "capture" replays it through the program that played it, a part of it too; an instrument's
//             part that ends with a key down is measured to its end, saying so; once another program runs, whose first
//             dial has another name and range, status and its picture still say the take's dials by their own program's
//             names and values
//   EMPTY     a take that starts and ends with a block of 0 samples (the host starting to play in one) is replayed whole:
//             measure_output's words name no part of it
//   MARKS     the user's marks (Processor::markRecording, the status bar's Mark): refused before the take starts, two
//             made while it records, each at the samples played when it was made, each returning its number; stop's
//             report names them ("m1 at ..."), LAST's (none made) says "Marks: none"; a scenario's from and to take
//             them by name ("m1", "m2"): the part between them replayed; a mark the take lacks, a later mark before an
//             earlier one and a word that names none refused in words. In a long recording (mode last, 1 s): 32 marks
//             early, the 33rd refused (the status bar's Mark off) while a take could still hold them; once they have
//             left the ring Mark is on again, and m33 and m34 are made a second apart; the take of the last second
//             holds m34 alone, at its sample, and counts 33 before it, as the report does ("33 before the part
//             kept"); from "m33" refused, saying 33 fell before the part it kept
//   CIRCUITS  a program playing a netlist's provisional configuration (AutoClipper.h's clipper, the self-test off),
//             recorded (mode next); the self-test's answer stored after it: the take keeps the configuration its
//             netlist played with (CompileStatus::circuits), and its replay (and trace's "capture") plays it bit for bit,
//             where a compile of its files now would generate the answer's module and differ; compare's and trace's
//             "playing" render the configuration it plays with (the take against it the same bits; trace's render hash
//             of it not the editor's, whose compile takes the answer)
//   VOICES    an instrument's eighteen keys at once: the take's blocks hold the Engine's steals (Meters' counts), and
//             stop's report says them
//   NOTFRESH  LAST's take (it started mid-playing): the synth's replay differs, and the line says why; the effect's
//             default program keeps no state, so its replay matches bit for bit all the same
//   RESTART   mode next with restart after notes and the pedal (an effect: a sine): it waits for the program's fresh
//             compile and its swap, starts at the next note (sound), and replays bit for bit; restart with mode last is
//             refused
//   WHEEL     (an instrument) a take that starts with a racing wheel turned, its throttle down, a gear and buttons in,
//             of a program that reads them, the wheel moving in it: the take's first block holds that state, its replay
//             (the state's off-rest control changes at its first sample) plays it bit for bit, and its moments are
//             named ("steering to +0.41", none "controller 16"); stop's report says what the wheel did ("Played:
//             racing wheel: steering ..."); REPLAY's take, the wheel at rest: no moment for it at the start
//   BEAT      no host transport, a program whose level follows the song's position, run in the editor just before an
//             arm with restart: the restart plays that run's files; the take starts at the Engine's own position and
//             replays bit for bit, twice in one Session (the second after the first ended with the pedal down); a take
//             with no MIDI (a chord held from before) replays no notes of its own
//   HOSTRESET (an instrument) the host's reset in a take, two keys and the pedal down: one of its events, so its replay
//             ends them there and matches bit for bit; stop's report counts it with All Notes Off
//   WIDE      a take in which an int dial of 0 to 2147483647 went from its lowest value to its highest: stop's report
//             gives both numbers
//   TICKS     (an instrument) a take, as the recorder keeps one, of a program whose Shared's tick (fminus/Patch.h,
//             "Shared on its own") moved an LFO its voice reads for half a second before the take's first note: the
//             forecast and the null test say a replay differs because the tick ran before it began (no "exact take" hint:
//             a restart does not help); the same program with its tick renamed (no hook) replays bit for bit
#include "Probe.h"

#include "AutoClipper.h"
#include "Rig.h"

#include "plugin/CaptureReplay.h"
#include "plugin/ChatAgent.h"
#include "plugin/Processor.h"

#include "dsp/Measure.h"
#include "fminus/Circuits.h"

#include "Product.h"

#include "fminus/Circuit.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;
namespace cap = playground::capture;

namespace
{
    constexpr double kFs = 48000.0;
    constexpr int kPrepared = 256;
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr int kPattern[] = { 256, 64, 333, 0, 1061, 1, 512, 128 };

    // The host's playhead: playing at 120 BPM in 4/4 from where the probe says.
    class Head final : public juce::AudioPlayHead
    {
    public:
        bool known = true, playing = true;
        double ppq = 0.0;

        juce::Optional<PositionInfo> getPosition() const override
        {
            if (!known)
                return {};
            PositionInfo pos;
            pos.setBpm(120.0);
            pos.setPpqPosition(ppq);
            pos.setPpqPositionOfLastBarStart(std::floor(ppq / 4.0) * 4.0);
            pos.setTimeSignature(TimeSignature{ 4, 4 });
            pos.setIsPlaying(playing);
            return pos;
        }
    };

    // An event as the processor hands it on (its toEvent), at its sample in the run.
    struct Sent
    {
        uint64_t sample = 0;
        pg::EventKind kind = pg::EventKind::noteOn;
        uint8_t note = 0;
        float velocity = 0.0f;
    };

    Sent sentOf(uint64_t sample, const juce::MidiMessage& m)
    {
        Sent s;
        s.sample = sample;
        if (m.isNoteOn())
        {
            s.kind = pg::EventKind::noteOn;
            s.note = static_cast<uint8_t>(m.getNoteNumber());
            s.velocity = static_cast<float>(m.getVelocity()) / 127.0f;
        }
        else if (m.isNoteOff())
        {
            s.kind = pg::EventKind::noteOff;
            s.note = static_cast<uint8_t>(m.getNoteNumber());
        }
        else if (m.isPitchWheel())
        {
            s.kind = pg::EventKind::pitchBend;
            s.velocity = std::clamp(static_cast<float>(m.getPitchWheelValue() - 8192) / 8191.0f, -1.0f, 1.0f);
        }
        else
        {
            s.kind = pg::EventKind::controller;
            s.note = static_cast<uint8_t>(m.getControllerNumber());
            s.velocity = static_cast<float>(m.getControllerValue()) / 127.0f;
        }
        return s;
    }

    // Two processors driven alike, one that records (`rec`) and one that never does (`ref`); what the probe gave and
    // got, block by block.
    struct Rig
    {
        pg::Processor rec, ref;
        Head head;
        std::vector<int> sizes;
        std::vector<uint64_t> starts;
        std::vector<std::array<float, pg::kMaxControls>> dials;
        std::vector<double> ppqs;
        std::vector<bool> playing;
        std::array<std::vector<float>, 2> in, out, outRef;
        std::vector<Sent> events;
        uint64_t pos = 0;
        bool sameAsRef = true;

        Rig()
        {
            for (pg::Processor* p : { &rec, &ref })
            {
                p->compiler().setFreezing(false);
                p->setRateAndBufferSizeDetails(kFs, kPrepared);
                p->prepareToPlay(kFs, kPrepared);
                p->setPlayHead(&head);
            }
        }
        ~Rig()
        {
            rec.setPlayHead(nullptr);
            ref.setPlayHead(nullptr);
        }

        // One host block of n samples: `x(c, sample)` the input, `midi` its events (offsets in the block), `ui` a note on
        // the panel's keyboard before it, `dial` a host write to P1 before it (< 0: none).
        template <class Input>
        void block(int n, Input&& x, const std::vector<std::pair<int, juce::MidiMessage>>& midi, int ui = -1, float dial = -1.0f)
        {
            if (dial >= 0.0f)
                for (pg::Processor* p : { &rec, &ref })
                    p->getParameters()[0]->setValueNotifyingHost(dial);
            head.ppq = static_cast<double>(pos) * 2.0 / kFs;
            if (ui >= 0)
            {
                rec.editorPort().playNote(ui, 0.75f);
                ref.editorPort().playNote(ui, 0.75f);
                events.push_back({ pos, pg::EventKind::noteOn, static_cast<uint8_t>(ui), 0.75f });
            }
            sizes.push_back(n);
            starts.push_back(pos);
            ppqs.push_back(head.ppq);
            playing.push_back(head.known && head.playing);
            std::array<float, pg::kMaxControls> d{};
            for (int c = 0; c < pg::kMaxControls; ++c)                   // the host's and the panel's own
                d[static_cast<std::size_t>(c)] = rec.ports()[static_cast<std::size_t>(c)]->value01();
            dials.push_back(d);
            juce::MidiBuffer mb;
            for (const auto& [at, m] : midi)
            {
                mb.addEvent(m, at);
                events.push_back(sentOf(pos + static_cast<uint64_t>(at), m));
            }
            juce::AudioBuffer<float> a(2, std::max(n, 1)), b(2, std::max(n, 1));
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float v = x(c, pos + static_cast<uint64_t>(i));
                    a.setSample(c, i, v);
                    b.setSample(c, i, v);
                    in[static_cast<std::size_t>(c)].push_back(v);
                }
            juce::AudioBuffer<float> va(a.getArrayOfWritePointers(), 2, n), vb(b.getArrayOfWritePointers(), 2, n);
            rec.processBlock(va, mb);
            ref.processBlock(vb, mb);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float y = va.getSample(c, i), z = vb.getSample(c, i);
                    out[static_cast<std::size_t>(c)].push_back(y);
                    outRef[static_cast<std::size_t>(c)].push_back(z);
                    sameAsRef = sameAsRef && std::memcmp(&y, &z, sizeof y) == 0;
                }
            pos += static_cast<uint64_t>(n);
        }

        // The index of the block that starts at `sample`, or -1.
        int blockAt(uint64_t sample) const
        {
            for (std::size_t k = 0; k < starts.size(); ++k)
                if (starts[k] == sample && (k + 1 == starts.size() || starts[k + 1] != sample || sizes[k] > 0))
                    return static_cast<int>(k);
            return -1;
        }
    };

    bool sameFloats(const std::vector<float>& a, const float* b, std::size_t n)
    {
        return a.size() == n && (n == 0 || std::memcmp(a.data(), b, n * sizeof(float)) == 0);
    }

    // The take against what the rig gave and got from its block `first` on: sizes, dials, transport, samples, events.
    struct Match
    {
        bool sizes = true, dials = true, transport = true, input = true, output = true, events = true, program = true;
        bool all() const { return sizes && dials && transport && input && output && events && program; }
    };

    Match matchTake(const cap::Take& t, const Rig& r, std::size_t first)
    {
        Match m;
        const uint64_t base = r.starts[first];
        m.sizes = t.blocks.size() + first <= r.sizes.size() && !t.blocks.empty();
        for (std::size_t k = 0; m.sizes && k < t.blocks.size(); ++k)
        {
            const cap::Block& b = t.blocks[k];
            const std::size_t j = first + k;
            m.sizes = m.sizes && static_cast<int>(b.size) == r.sizes[j] && b.sample == r.starts[j] - base;
            m.dials = m.dials && std::memcmp(b.dials.data(), r.dials[j].data(), sizeof(float) * pg::kMaxControls) == 0;
            m.transport = m.transport && b.has(cap::Block::kKnown) == r.head.known && b.has(cap::Block::kPlaying) == r.playing[j]
                       && (r.head.known ? b.beat == r.ppqs[j]   // no transport: the Engine's own, 120 BPM from its start
                                        : std::fabs(b.beat - static_cast<double>(r.starts[j]) * 2.0 / kFs) < 1e-6)
                       && b.bpm == 120.0 && b.beatsPerBar == 4 && b.beatUnit == 4
                       && !b.has(cap::Block::kBypassed) && !b.has(cap::Block::kFrozen);
            m.program = m.program && b.program != 0 && b.program == t.blocks.front().program;
        }
        if (!m.sizes)
            return m;
        const std::size_t n = static_cast<std::size_t>(t.blocks.back().sample + t.blocks.back().size);
        for (std::size_t c = 0; c < 2; ++c)
        {
            m.output = m.output && base + n <= r.out[c].size() && sameFloats(t.out[c], r.out[c].data() + base, n);
            if (t.input)
                m.input = m.input && sameFloats(t.in[c], r.in[c].data() + base, n);
        }
        std::vector<Sent> want;
        for (const Sent& s : r.events)
            if (s.sample >= base && s.sample - base < n + (t.blocks.back().size == 0 ? 1 : 0))
                want.push_back(s);
        m.events = want.size() == t.events.size();
        for (std::size_t k = 0; m.events && k < want.size(); ++k)
        {
            const cap::Note& x = t.events[k];
            m.events = x.sample == want[k].sample - base && x.kind == want[k].kind && x.note == want[k].note
                    && x.velocity == want[k].velocity;
        }
        return m;
    }

    // The first block of the rig's run from `from` on whose samples to the end are at most `seconds`.
    std::size_t lastSeconds(const Rig& r, std::size_t from, double seconds)
    {
        const auto keep = static_cast<uint64_t>(std::llround(seconds * kFs));
        std::size_t k = from;
        while (k < r.starts.size() && r.pos - r.starts[k] > keep)
            ++k;
        return k;
    }

    float sine(int c, uint64_t i)
    {
        if (c == 0)
            return static_cast<float>(0.25 * std::sin(2.0 * 3.14159265358979 * 440.0 * static_cast<double>(i) / kFs));
        uint64_t h = (i + 1) * 6364136223846793005ull + 1442695040888963407ull;   // noise, the same every run
        h ^= h >> 33;
        return static_cast<float>(static_cast<double>(h % 20001u) / 10000.0 - 1.0) * 0.1f;
    }

    float silence(int, uint64_t) { return 0.0f; }

    juce::var object(std::initializer_list<std::pair<const char*, juce::var>> fields)
    {
        auto* o = new juce::DynamicObject();
        for (const auto& [k, v] : fields)
            o->setProperty(k, v);
        return juce::var(o);
    }

    std::string textOf(const pg::ChatAgent::McpResult& r)
    {
        std::string out;
        if (const juce::Array<juce::var>* c = r.content.getArray())
            for (const juce::var& b : *c)
                if (b["type"].toString() == "text")
                    out += b["text"].toString().toStdString();
        return out;
    }

    int lines(const std::string& t)
    {
        return static_cast<int>(std::count(t.begin(), t.end(), '\n')) + (t.empty() || t.back() == '\n' ? 0 : 1);
    }

    bool has(const std::string& t, const char* part) { return t.find(part) != std::string::npos; }

    pg::ChatAgent::McpResult tool(pg::Processor& p, juce::var args)
    {
        return p.chatAgent().mcpCall("capture", args);
    }

    // The phrase an instrument plays from block k (its events in the block of n samples).
    std::vector<std::pair<int, juce::MidiMessage>> phrase(std::size_t k, int n)
    {
        std::vector<std::pair<int, juce::MidiMessage>> m;
        if (!kInstrument || n == 0)
            return m;
        const int note = 48 + static_cast<int>((k * 7) % 25);
        if (k % 6 == 0)
            m.push_back({ n / 3, juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(40 + (k * 13) % 80)) });
        if (k % 6 == 3)
            m.push_back({ 0, juce::MidiMessage::noteOff(1, 48 + static_cast<int>(((k - 3) * 7) % 25)) });
        if (k % 40 == 5)
            m.push_back({ n - 1, juce::MidiMessage::controllerEvent(1, 64, 127) });
        if (k % 40 == 25)
            m.push_back({ 0, juce::MidiMessage::controllerEvent(1, 64, 0) });
        if (k % 9 == 4)
            m.push_back({ n / 2, juce::MidiMessage::pitchWheel(1, static_cast<int>((k * 997) % 16384)) });
        if (k % 11 == 2)
            m.push_back({ std::max(0, n - 2), juce::MidiMessage::controllerEvent(1, 1, static_cast<int>((k * 5) % 128)) });
        return m;
    }

    int patternAt(std::size_t k) { return kPattern[k % std::size(kPattern)]; }

    // An instrument's sustain-pedal phrase from block j on (its events in a block of n samples): a key, the pedal down,
    // the key let go (it sounds on), another key pressed and let go, the pedal up (both stop), the pitch wheel.
    std::vector<std::pair<int, juce::MidiMessage>> pedalPhrase(std::size_t j, int n)
    {
        std::vector<std::pair<int, juce::MidiMessage>> m;
        if (!kInstrument || n == 0)
            return m;
        const int a = 48 + static_cast<int>(((j / 12) * 7) % 24);
        switch (j % 12)
        {
            case 0: m.push_back({ n / 3, juce::MidiMessage::noteOn(1, a, static_cast<juce::uint8>(96)) }); break;
            case 2: m.push_back({ 0, juce::MidiMessage::controllerEvent(1, 64, 127) }); break;
            case 4: m.push_back({ n / 2, juce::MidiMessage::noteOff(1, a) }); break;
            case 5: m.push_back({ n - 1, juce::MidiMessage::noteOn(1, a + 4, static_cast<juce::uint8>(70)) }); break;
            case 7: m.push_back({ n / 3, juce::MidiMessage::noteOff(1, a + 4) }); break;
            case 9: m.push_back({ n / 2, juce::MidiMessage::controllerEvent(1, 64, 0) }); break;
            case 10: m.push_back({ n / 4, juce::MidiMessage::pitchWheel(1, static_cast<int>((j * 811) % 16384)) }); break;
            default: break;
        }
        return m;
    }

    // A take replayed offline in a Session of its own files, against what played: bit for bit.
    bool replaysBitForBit(const cap::Take& t)
    {
        cap::Replay rp;
        std::string why;
        if (!cap::replayOf(t, 0.0, -1.0, rp, why) || rp.files == nullptr)
            return false;
        pg::measure::Session s(*rp.files, t.rate, rp.pins);
        if (!s.compiled())
            return false;
        const pg::measure::Session::Render out = s.render(rp.request, nullptr, nullptr, rp.length);
        return out.l.size() == rp.length && sameFloats(t.out[0], out.l.data(), out.l.size())
            && sameFloats(t.out[1], out.r.data(), out.r.size());
    }

    // A program whose level follows the song's position (host.fm's Host: host->beat, read at each call's start).
    pg::Sources beatProgram()
    {
        if constexpr (kInstrument)
            return pg::singleFile(
                "#include \"host.fm\"\nmodule Voice\n{\n    Host* host;\n    float ph, step;\n    bool held;\n"
                "    void start(float note, float velocity) { step = 440.0f * expf(0.0577622650f * (note - 69)) / 48000; held = true; }\n"
                "    void stop() { held = false; }\n"
                "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                "        const float g = 0.2f + 0.15f * sinf(6.28318531f * host->beat);\n"
                "        for (int i = 0; i < n; ++i)\n        {\n            const float s = g * sinf(6.28318531f * ph);\n"
                "            ph += step;\n            if (ph >= 1) ph -= 1;\n            left[i] += s;\n            right[i] += s;\n        }\n"
                "        return held;\n    }\n};\n");
        else
            return pg::singleFile(
                "#include \"host.fm\"\nmodule Effect\n{\n    Host* host;\n"
                "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                "        const float g = 0.5f + 0.25f * sinf(6.28318531f * host->beat);\n"
                "        for (int i = 0; i < n; ++i)\n        {\n            left[i] *= g;\n            right[i] *= g;\n        }\n"
                "    }\n};\n");
    }

    // A voice whose level and pitch follow a racing wheel (host.fm's steering, throttle, brake, gear and buttons).
    [[maybe_unused]] pg::Sources wheelProgram()
    {
        return pg::singleFile(
            "#include \"host.fm\"\nmodule Voice\n{\n    Host* host;\n    float ph, step;\n    bool held;\n"
            "    void start(float note, float velocity) { step = 440.0f * expf(0.0577622650f * (note - 69)) / 48000; held = true; }\n"
            "    void stop() { held = false; }\n"
            "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
            "        const float g = 0.1f + 0.1f * host->throttle + 0.05f * host->brake + 0.02f * host->gear + 0.01f * (host->buttons & 15);\n"
            "        const float k = step * (1.0f + 0.25f * host->steering);\n"
            "        for (int i = 0; i < n; ++i)\n        {\n            const float s = g * sinf(6.28318531f * ph);\n"
            "            ph += k;\n            if (ph >= 1) ph -= 1;\n            left[i] += s;\n            right[i] += s;\n        }\n"
            "        return held;\n    }\n};\n");
    }

    // The pictures the chat's session keeps (its saved entries' thumbnails).
    int keptPictures(pg::Processor& p)
    {
        int n = 0;
        const juce::var state = juce::JSON::parse(juce::String::fromUTF8(p.chatAgent().saveState().c_str()));
        if (const juce::Array<juce::var>* entries = state["entries"].getArray())
            for (const juce::var& e : *entries)
                if (const juce::Array<juce::var>* pics = e["p"].getArray())
                    n += pics->size();
        return n;
    }

    // A take that holds together: its blocks back to back from 0, its samples and events theirs, each event in its block.
    bool whole(const cap::Take& t)
    {
        if (t.blocks.empty())
            return t.samples() == 0 && t.events.empty();
        uint64_t s = 0, e = 0;
        for (const cap::Block& b : t.blocks)
        {
            if (b.sample != s || b.event != e || e + b.events > t.events.size())
                return false;
            for (uint64_t k = e; k < e + b.events; ++k)
                if (t.events[k].sample < b.sample || t.events[k].sample > b.sample + b.size)
                    return false;
            s += b.size;
            e += b.events;
        }
        return t.out[0].size() == s && t.out[1].size() == s && e == t.events.size()
            && (!t.input || (t.in[0].size() == s && t.in[1].size() == s));
    }

    bool hasImage(const pg::ChatAgent::McpResult& r)
    {
        if (const juce::Array<juce::var>* c = r.content.getArray())
            for (const juce::var& b : *c)
                if (b["type"].toString() == "image")
                    return true;
        return false;
    }
}

PROBE(plugin, capture)
{
    const funkgui::HeadlessGuiScope gui;

    // ---- TOOL (part): listed for MCP, destructive, titled; stop with nothing armed and an unknown action ---------------
    {
        bool listed = false;
        const juce::var tools = pg::ChatAgent::mcpTools();
        if (const juce::Array<juce::var>* t = tools.getArray())
            for (const juce::var& x : *t)
                if (x["name"].toString() == "capture")
                    listed = !x["annotations"].hasProperty("readOnlyHint") && static_cast<bool>(x["annotations"]["destructiveHint"]) && x["title"].toString() == "Record what you play"
                          && x["description"].toString().contains("Tell the user");
        P.eq("tool.listed", listed ? 1 : 0, 1);
        P.eq("tool.live", pg::ChatAgent::mcpLive("capture", object({ { "action", "stop" } }))
                              && pg::ChatAgent::mcpLive("capture", object({ { "action", "status" } }))
                              && !pg::ChatAgent::mcpLive("capture", object({ { "action", "arm" } }))
                              && !pg::ChatAgent::mcpLive("capture", object({ { "action", "forget" } })) ? 1 : 0, 1);
        Rig r;
        const pg::ChatAgent::McpResult s = tool(r.rec, object({ { "action", "stop" } }));
        const pg::ChatAgent::McpResult u = tool(r.rec, object({ { "action", "play" } }));
        std::printf("stop with nothing: %s\nunknown: %s\n", textOf(s).c_str(), textOf(u).c_str());
        P.eq("tool.stop_nothing_error", s.isError ? 1 : 0, 1);
        P.eq("tool.unknown_error", u.isError ? 1 : 0, 1);
    }

    // ---- LAST -----------------------------------------------------------------------------------------------------------
    std::size_t takeBytes = 0;
    {
        Rig r;
        std::size_t armedAt = 0;
        std::string statusText, armText, stopText;
        for (std::size_t k = 0; r.pos < static_cast<uint64_t>(2.5 * kFs); ++k)
        {
            if (r.pos >= static_cast<uint64_t>(0.5 * kFs) && armedAt == 0)
            {
                const pg::ChatAgent::McpResult a = tool(r.rec, object({ { "action", "arm" }, { "seconds", 1 } }));
                armText = textOf(a);
                P.eq("last.armed", a.isError ? 0 : 1, 1);
                armedAt = k;
            }
            if (armedAt != 0 && k == armedAt + 60 && statusText.empty())
                statusText = textOf(tool(r.rec, object({ { "action", "status" } })));
            const int n = patternAt(k);
            r.block(n, kInstrument ? silence : sine, phrase(k, n), kInstrument && k == armedAt + 30 ? 77 : -1,
                    k % 10 == 7 ? static_cast<float>((k * 37) % 100) / 100.0f : -1.0f);
        }
        const pg::ChatAgent::McpResult st = tool(r.rec, object({ { "action", "stop" } }));
        stopText = textOf(st);
        std::printf("arm: %s\nstatus while recording:\n%s\nstop:\n%s", armText.c_str(), statusText.c_str(), stopText.c_str());
        P.eq("marks.none", has(stopText, "Marks: none (the user marks a moment while it records") ? 1 : 0, 1);
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        P.eq("last.kept", taken.state == cap::State::kept && taken.take != nullptr ? 1 : 0, 1);
        if (taken.take != nullptr)
        {
            const cap::Take& t = *taken.take;
            const std::size_t first = lastSeconds(r, armedAt, 1.0);
            const Match m = matchTake(t, r, first);
            std::printf("last: kept %zu blocks (%.4f s) from block %zu, the probe's from %zu; %zu events; clock %llu\n",
                        t.blocks.size(), t.seconds(), armedAt, first, t.events.size(), static_cast<unsigned long long>(t.clock));
            P.eq("last.whole_blocks", t.blocks.size() == r.sizes.size() - first ? 1 : 0, 1);
            P.le("last.seconds", t.seconds(), 1.0);
            P.ge("last.seconds_min", t.seconds(), 1.0 - 1061.0 / kFs);
            P.eq("last.sizes", m.sizes ? 1 : 0, 1);
            P.eq("last.dials", m.dials ? 1 : 0, 1);
            P.eq("last.transport", m.transport ? 1 : 0, 1);
            P.eq("last.program", m.program ? 1 : 0, 1);
            P.eq("last.output_bits", m.output ? 1 : 0, 1);
            P.eq("last.input_bits", m.input ? 1 : 0, 1);
            P.eq("last.events", m.events ? 1 : 0, 1);
            if constexpr (kInstrument)
                P.ge("last.events_some", static_cast<double>(t.events.size()), 20.0);
            P.eq("last.clock", t.clock == r.starts[first] ? 1 : 0, 1);
            P.eq("last.rate_part", t.rate == kFs && t.part == kPrepared ? 1 : 0, 1);
            P.eq("last.end", t.end == cap::End::stopped && t.start == cap::Start::arm ? 1 : 0, 1);
            P.eq("last.programs_files", t.programs.size() == 1 && !t.programs.front().second.empty() ? 1 : 0, 1);
            takeBytes = t.bytes;
        }
        P.eq("last.changes_nothing", r.sameAsRef ? 1 : 0, 1);
        P.eq("tool.arm_words", has(armText, "Tell the user") && has(armText, "memory") ? 1 : 0, 1);
        P.eq("tool.status_live", has(statusText, "Recording now (live") && lines(statusText) <= 25 ? 1 : 0, 1);
        P.eq("tool.stop_words", has(stopText, "(live") && has(stopText, "Alerts:") && has(stopText, "CPU:")
                                    && has(stopText, kInstrument ? "Notes: " : "In: ") && has(stopText, "Dials moved: ")
                                    && lines(stopText) <= 25 && !st.isError ? 1 : 0, 1);
        std::printf("stop: %d lines\n", lines(stopText));
        P.eq("analysis.lines", has(stopText, "Out: octave bands (Hz: dBFS) 31.5: ") && has(stopText, "; centroid ")
                                   && has(stopText, "left/right correlation") && has(stopText, "Largest step")
                                   && (kInstrument || has(stopText, "In: octave bands")) && has(stopText, "Replay: ") ? 1 : 0, 1);
        P.eq("analysis.forecast_mid_playing", has(stopText, "Replay: it started mid-playing (mode last)") ? 1 : 0, 1);
        // The bands and the centroid in frames fixed in seconds: a 1 kHz sine of 0.5 (-9.03 dBFS RMS) for 2 s reads so in
        // its band, and the same, at 48 and at 192 kHz.
        {
            std::array<double, 2> band{}, centroid{};
            int k = 0;
            for (const double rate : { 48000.0, 192000.0 })
            {
                std::vector<float> x(static_cast<std::size_t>(2.0 * rate));
                for (std::size_t i = 0; i < x.size(); ++i)
                    x[i] = 0.5f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 1000.0 * static_cast<double>(i) / rate));
                const cap::Spectrum sp = cap::spectrumOf(x, x, rate);
                band[static_cast<std::size_t>(k)] = sp.bandsDb[5];
                centroid[static_cast<std::size_t>(k++)] = sp.centroidHz;
                std::printf("a 1 kHz sine at %.0f Hz: its band %.3f dBFS, the 500 Hz and 2 kHz bands %.1f and %.1f, centroid %.1f Hz\n",
                            rate, sp.bandsDb[5], sp.bandsDb[4], sp.bandsDb[6], sp.centroidHz);
            }
            P.near("analysis.band_level", band[0], -9.0309, 0.05);
            P.near("analysis.band_rates", band[1] - band[0], 0.0, 0.02);
            P.near("analysis.centroid_rates", centroid[1] / centroid[0], 1.0, 0.002);
        }

        // NOTFRESH: replayed, LAST's take differs (it started mid-playing), and the line says why.
        if (taken.take != nullptr)
        {
            cap::Replay rp;
            std::string why;
            const bool built = cap::replayOf(*taken.take, 0.0, -1.0, rp, why);
            const cap::Fidelity f = built ? cap::nullTest(*taken.take, rp) : cap::Fidelity{};
            std::printf("notfresh: %s\n", f.line.c_str());
            // The synth's voices sounded on: it differs, and says why. The effect's default program (Init: levels and a
            // mix, nothing between) keeps no state, so even this take replays bit for bit: the line is measured, not
            // assumed.
            P.eq("notfresh.measured", f.rendered && (kInstrument ? !f.identical && has(f.line, "mode last") : f.identical) ? 1 : 0, 1);
        }

        // ANALYSIS: picture: true draws the take (status), and does not run live.
        const pg::ChatAgent::McpResult pic = tool(r.rec, object({ { "action", "status" }, { "picture", true } }));
        P.eq("analysis.picture", hasImage(pic) && !pic.isError && has(textOf(pic), "A picture of the recording (what played")
                                     && !pg::ChatAgent::mcpLive("capture", object({ { "action", "stop" }, { "picture", true } })) ? 1 : 0, 1);

        // FORGET: the ring the audio thread held goes after its next block; the take stays until forget.
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> b(2, 64);
        b.clear();
        r.rec.processBlock(b, midi);
        r.rec.poll();
        P.eq("forget.ring_handed_back", r.rec.recorder().rings(), 0);
        P.eq("forget.take_kept", r.rec.recorder().bytes() == takeBytes && takeBytes > 0 ? 1 : 0, 1);
        const pg::ChatAgent::McpResult f = tool(r.rec, object({ { "action", "forget" } }));
        std::printf("forget: %s", textOf(f).c_str());
        P.eq("forget.freed", r.rec.recorder().bytes() == 0 && r.rec.recorder().rings() == 0 ? 1 : 0, 1);
        const pg::ChatAgent::McpResult after = tool(r.rec, object({ { "action", "status" } }));
        P.eq("forget.off", has(textOf(after), "The recorder is off") ? 1 : 0, 1);

        // PRIVACY: the state holds nothing of it (a second of audio is 384 KB).
        juce::MemoryBlock state;
        r.rec.getStateInformation(state);
        P.le("privacy.state_bytes", static_cast<double>(state.getSize()), 100000.0);
        P.eq("privacy.no_picture_kept", keptPictures(r.rec), 0);   // the picture of it (ANALYSIS): not in the session
    }

    // ---- NEXT -----------------------------------------------------------------------------------------------------------
    {
        Rig r;
        r.head.known = false;                                   // no transport: only a note (a sound) starts it
        const pg::ChatAgent::McpResult a = tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "seconds", 1 } }));
        P.eq("next.armed", a.isError ? 0 : 1, 1);
        std::size_t startBlock = 0;
        uint64_t sound = ~uint64_t{ 0 };                          // an effect's input starts there
        std::string waiting;
        for (std::size_t k = 0; r.pos < static_cast<uint64_t>(1.6 * kFs); ++k)
        {
            const int n = patternAt(k);
            const bool before = r.pos < static_cast<uint64_t>(0.4 * kFs);
            if (!before && startBlock == 0 && n > 0)
            {
                startBlock = k;
                sound = r.pos + static_cast<uint64_t>(n / 2);
            }
            if (k == 20)
                waiting = textOf(tool(r.rec, object({ { "action", "status" } })));
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (kInstrument && before && k % 7 == 3 && n > 0)
                midi.push_back({ 0, juce::MidiMessage::controllerEvent(1, 1, 30) });   // no note: nothing starts
            if (kInstrument && k == startBlock && startBlock != 0)
                midi.push_back({ n / 2, juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)) });
            else if (kInstrument && !before)
                midi = phrase(k, n);
            r.block(n, [&](int c, uint64_t i) { return !kInstrument && i >= sound ? sine(c, i) : 0.0f; }, midi);
        }
        std::printf("next, waiting: %s", waiting.c_str());
        P.eq("next.waiting", has(waiting, "waiting for") ? 1 : 0, 1);
        r.rec.poll();
        const pg::ChatAgent::McpResult st = tool(r.rec, object({ { "action", "status" } }));
        std::printf("next, status after:\n%s", textOf(st).c_str());
        const cap::Reply status = r.rec.recorder().act(cap::Action::status, {});
        P.eq("next.ended_itself", status.state == cap::State::ended && status.take != nullptr && status.take->end == cap::End::full ? 1 : 0, 1);
        P.eq("next.own_code_after", r.rec.engine().ownCode() ? 0 : 1, 1);
        tool(r.rec, object({ { "action", "stop" } }));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        if (taken.take != nullptr)
        {
            const cap::Take& t = *taken.take;
            const Match m = matchTake(t, r, startBlock);
            std::printf("next: %zu blocks (%.4f s) from block %zu (sample %llu), started by %d\n", t.blocks.size(), t.seconds(),
                        startBlock, static_cast<unsigned long long>(r.starts[startBlock]), static_cast<int>(t.start));
            P.eq("next.start", t.start == (kInstrument ? cap::Start::note : cap::Start::sound) ? 1 : 0, 1);
            P.eq("next.sizes", m.sizes ? 1 : 0, 1);
            P.eq("next.bits", m.output && m.input && m.dials && m.events ? 1 : 0, 1);
            P.le("next.seconds", t.seconds(), 1.0);
            P.ge("next.seconds_min", t.seconds(), 1.0 - 1061.0 / kFs);
            P.eq("next.clock", t.clock == r.starts[startBlock] ? 1 : 0, 1);
            P.eq("next.voices_at_start", t.voicesAtStart, 0);
        }
        else
            P.eq("next.kept", 0, 1);
        P.eq("next.changes_nothing", r.sameAsRef ? 1 : 0, 1);
    }

    // ---- TRANSPORT ------------------------------------------------------------------------------------------------------
    {
        Rig r;
        r.head.playing = false;
        tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "seconds", 1 } }));
        std::size_t startBlock = 0;
        for (std::size_t k = 0; k < 120; ++k)
        {
            if (k == 50)
            {
                r.head.playing = true;
                startBlock = k;
            }
            r.block(patternAt(k), silence, {});
        }
        const cap::Reply s = r.rec.recorder().act(cap::Action::stop, {});
        P.eq("transport.start", s.take != nullptr && s.take->start == cap::Start::transport ? 1 : 0, 1);
        if (s.take != nullptr)
            P.eq("transport.from_its_block", matchTake(*s.take, r, startBlock).sizes ? 1 : 0, 1);
    }

    // ---- PREPARE: the host prepares again ------------------------------------------------------------------------------
    {
        Rig r;
        r.head.known = false;
        const auto prepare = [&] {
            for (pg::Processor* p : { &r.rec, &r.ref })
                p->prepareToPlay(kFs, kPrepared);
        };
        r.rec.recorder().act(cap::Action::arm, { cap::Mode::next, 1.0, false });
        for (std::size_t k = 0; k < 5; ++k)
            r.block(256, silence, {});
        prepare();                                              // before it starts, the same settings: it goes on
        const uint64_t preparedAt = r.pos;
        const std::size_t startBlock = r.sizes.size();
        for (std::size_t k = 0; k < 40; ++k)
        {
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (kInstrument && k == 0)
                midi.push_back({ 10, juce::MidiMessage::noteOn(1, 62, static_cast<juce::uint8>(90)) });
            r.block(256, [&](int c, uint64_t i) { return kInstrument ? 0.0f : sine(c, i); }, midi);
        }
        const cap::Reply going = r.rec.recorder().act(cap::Action::status, {});
        P.eq("prepare.same_goes_on", going.state == cap::State::recording ? 1 : 0, 1);
        prepare();                                              // once it has started: it ends there
        r.block(256, silence, {});
        const cap::Reply ended = r.rec.recorder().act(cap::Action::status, {});
        P.eq("prepare.ends", ended.state == cap::State::ended && ended.take != nullptr && ended.take->end == cap::End::prepared ? 1 : 0, 1);
        const cap::Reply s = r.rec.recorder().act(cap::Action::stop, {});
        P.eq("prepare.take_to_there", s.take != nullptr && s.take->blocks.size() == 40 && s.take->end == cap::End::prepared
                                          && s.take->clock == r.starts[startBlock] - preparedAt
                                          && matchTake(*s.take, r, startBlock).all() ? 1 : 0, 1);
    }

    // ---- OVERFLOW -------------------------------------------------------------------------------------------------------
    {
        // Blocks of one sample: next fills its blocks' ring first.
        Rig r;
        r.head.known = false;
        r.rec.recorder().act(cap::Action::arm, { cap::Mode::next, 1.0, false });
        std::size_t startBlock = 0;
        for (std::size_t k = 0; k < 2200; ++k)
        {
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (k == 10)
            {
                startBlock = k;
                if (kInstrument)
                    midi.push_back({ 0, juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)) });
            }
            r.block(1, [&](int c, uint64_t i) { return k >= 10 ? sine(c, i) : 0.0f; }, midi);
        }
        const cap::Reply s = r.rec.recorder().act(cap::Action::stop, {});
        const bool ok = s.take != nullptr;
        std::printf("overflow, next: %zu blocks kept, trimmed %d, end %d\n", ok ? s.take->blocks.size() : 0, ok ? s.take->trimmed : -1,
                    ok ? static_cast<int>(s.take->end) : -1);
        P.eq("overflow.next_blocks_flagged", ok && (s.take->trimmed & cap::blocksLimit) != 0 && s.take->end == cap::End::full ? 1 : 0, 1);
        P.eq("overflow.next_bits", ok && matchTake(*s.take, r, startBlock).all() ? 1 : 0, 1);
        P.le("overflow.next_short", ok ? s.take->seconds() : 1.0, 0.1);
        P.eq("overflow.next_changes_nothing", r.sameAsRef ? 1 : 0, 1);
    }
    {
        // last with blocks of one sample: it keeps fewer than its second, flagged, bit for bit.
        Rig r;
        r.rec.recorder().act(cap::Action::arm, { cap::Mode::last, 1.0, false });
        for (std::size_t k = 0; k < 3000; ++k)
            r.block(1, sine, {});
        const cap::Reply s = r.rec.recorder().act(cap::Action::stop, {});
        const bool ok = s.take != nullptr && !s.take->blocks.empty();
        const std::size_t first = ok ? r.sizes.size() - s.take->blocks.size() : 0;
        P.eq("overflow.last_flagged", ok && (s.take->trimmed & cap::blocksLimit) != 0 ? 1 : 0, 1);
        P.eq("overflow.last_bits", ok && matchTake(*s.take, r, first).all() ? 1 : 0, 1);
        P.eq("overflow.last_changes_nothing", r.sameAsRef ? 1 : 0, 1);
    }
    if constexpr (kInstrument)
    {
        // A block of 40,000 events: next ends before it, flagged; the block plays all the same.
        Rig r;
        r.head.known = false;
        r.rec.recorder().act(cap::Action::arm, { cap::Mode::next, 2.0, false });
        for (std::size_t k = 0; k < 12; ++k)
        {
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (k == 2)
                midi.push_back({ 0, juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(90)) });
            if (k == 5)
                for (int e = 0; e < 40000; ++e)
                    midi.push_back({ e % 256, juce::MidiMessage::controllerEvent(1, 1, e % 128) });
            r.block(256, silence, midi);
        }
        const cap::Reply s = r.rec.recorder().act(cap::Action::stop, {});
        const bool ok = s.take != nullptr;
        P.eq("overflow.events_flagged", ok && (s.take->trimmed & cap::eventsLimit) != 0 && s.take->blocks.size() == 3 ? 1 : 0, 1);
        P.eq("overflow.events_bits", ok && matchTake(*s.take, r, 2).all() ? 1 : 0, 1);
        P.eq("overflow.events_changes_nothing", r.sameAsRef ? 1 : 0, 1);
    }
    {
        // A host that announces blocks larger than last's whole ring (65,536 samples at 44.1 kHz, a second asked): the
        // Engine's calls fit it, and the take keeps the newest block whole, bit for bit.
        constexpr double kRate = 44100.0;
        constexpr int kHuge = 65536;
        pg::Processor p;
        p.compiler().setFreezing(false);
        p.setRateAndBufferSizeDetails(kRate, kHuge);
        p.prepareToPlay(kRate, kHuge);
        p.recorder().act(cap::Action::arm, { cap::Mode::last, 1.0, false });
        juce::AudioBuffer<float> b(2, kHuge);
        std::array<std::vector<float>, 2> got;
        for (int k = 0; k < 3; ++k)
        {
            juce::MidiBuffer midi;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < kHuge; ++i)
                    b.setSample(c, i, kInstrument ? 0.0f : sine(c, static_cast<uint64_t>(k * kHuge + i)));
            if (kInstrument)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60 + k, static_cast<juce::uint8>(100)), 100);
            p.processBlock(b, midi);
            for (int c = 0; c < 2; ++c)
                got[static_cast<std::size_t>(c)].assign(b.getReadPointer(c), b.getReadPointer(c) + kHuge);
        }
        const cap::Reply s = p.recorder().act(cap::Action::stop, {});
        const bool ok = s.take != nullptr && s.take->blocks.size() == 1 && s.take->samples() == static_cast<uint64_t>(kHuge);
        std::printf("overflow, huge blocks: %s, %zu blocks, %.3f s\n", ok ? "kept" : "not kept",
                    s.take != nullptr ? s.take->blocks.size() : 0, s.take != nullptr ? s.take->seconds() : 0.0);
        P.eq("overflow.huge_block_kept", ok && sameFloats(s.take->out[0], got[0].data(), got[0].size())
                                             && sameFloats(s.take->out[1], got[1].data(), got[1].size()) ? 1 : 0, 1);
    }

    // ---- RACE: status copied on another thread while the host plays blocks of 16 samples, the blocks' ring wrapping
    // every 0.6 s: every take holds together (its blocks back to back, its samples and events theirs) --------------------
    {
        pg::Processor p;
        p.compiler().setFreezing(false);
        p.setRateAndBufferSizeDetails(kFs, kPrepared);
        p.prepareToPlay(kFs, kPrepared);
        p.recorder().act(cap::Action::arm, { cap::Mode::last, 1.0, false });
        std::atomic<bool> playing{ true };
        std::atomic<int> takes{ 0 };
        int broken = 0;
        std::thread reader([&] {
            while (playing.load())
                if (const cap::Reply st = p.recorder().act(cap::Action::status, {}); st.take != nullptr && !st.take->blocks.empty())
                {
                    takes.fetch_add(1);
                    broken += whole(*st.take) ? 0 : 1;
                }
        });
        juce::AudioBuffer<float> b(2, 16);
        for (uint64_t k = 0; k < 12000 || (takes.load() < 40 && k < 240000); ++k)   // 40 copies at least, however loaded
        {
            juce::MidiBuffer midi;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 16; ++i)
                    b.setSample(c, i, kInstrument ? 0.0f : sine(c, k * 16 + static_cast<uint64_t>(i)));
            if (kInstrument && k % 40 == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 48 + static_cast<int>(k / 40 % 24), static_cast<juce::uint8>(90)), 3);
            if (kInstrument && k % 40 == 20)
                midi.addEvent(juce::MidiMessage::noteOff(1, 48 + static_cast<int>(k / 40 % 24)), 5);
            p.processBlock(b, midi);
        }
        playing.store(false);
        reader.join();
        const cap::Reply s = p.recorder().act(cap::Action::stop, {});
        std::printf("race: %d takes copied while it played, %d broken; the last %.3f s\n", takes.load(), broken,
                    s.take != nullptr ? s.take->seconds() : 0.0);
        P.ge("race.takes", static_cast<double>(takes.load()), 20.0);
        P.eq("race.takes_whole", broken, 0);
        P.eq("race.stop_whole", s.take != nullptr && !s.take->blocks.empty() && whole(*s.take) ? 1 : 0, 1);
    }

    // ---- REPLAY ---------------------------------------------------------------------------------------------------------
    {
        Rig r;
        r.head.known = false;
        const pg::ChatAgent::McpResult a = tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "seconds", 1.5 } }));
        P.eq("replay.armed", a.isError ? 0 : 1, 1);
        // Blocks 256, 64 and 333 of silence first: the take starts at sample 653, off the 16-sample grid, on a block of
        // 1061 (four parts of 256 and one of 37).
        constexpr std::size_t kFrom = 4;
        uint64_t sound = ~uint64_t{ 0 };
        // The user's marks: one before the take starts (refused), two while it records, at the samples played then.
        std::string earlyWhy;
        bool early = true;
        std::vector<uint64_t> markedAt;
        for (std::size_t k = 0; r.pos < static_cast<uint64_t>(2.4 * kFs); ++k)
        {
            if (k == 1)
                early = r.rec.editorPort().markRecording(earlyWhy) != 0;
            if (k == kFrom + 20 || k == kFrom + 45)
            {
                std::string why;
                if (r.rec.editorPort().markRecording(why) == static_cast<int>(markedAt.size()) + 1)   // its number
                    markedAt.push_back(r.pos - r.starts[kFrom]);
            }
            const int n = patternAt(k);
            if (k == kFrom)
                sound = r.pos + static_cast<uint64_t>(n / 3);
            const auto midi = k >= kFrom ? pedalPhrase(k - kFrom, n) : std::vector<std::pair<int, juce::MidiMessage>>{};
            r.block(n, [&](int c, uint64_t i) { return !kInstrument && i >= sound ? sine(c, i) : 0.0f; }, midi, -1,
                    k >= kFrom && k % 10 == 7 ? static_cast<float>((k * 37) % 100) / 100.0f : -1.0f);
        }
        const std::string stopText = textOf(tool(r.rec, object({ { "action", "stop" } })));
        std::printf("replay, stop:\n%s", stopText.c_str());
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        double keyDownTo = 0.0;                              // where a part of it ends with a key down (an instrument's)
        if (taken.take != nullptr)
        {
            const cap::Take& t = *taken.take;
            // The key held longest up to a block's start before its note-off: a part that ends there ends with it down.
            uint64_t on = 0, longest = 0;
            for (const cap::Note& x : t.events)
                if (x.kind == pg::EventKind::noteOn)
                    on = x.sample;
                else if (x.kind == pg::EventKind::noteOff)
                    for (const cap::Block& b : t.blocks)
                        if (b.sample > on + longest && b.sample <= x.sample)
                        {
                            longest = b.sample - on;
                            keyDownTo = static_cast<double>(b.sample) / kFs;
                        }
            bool over = false, empty = false, one = false;
            for (const cap::Block& b : t.blocks)
            {
                over = over || static_cast<int>(b.size) > t.part;
                empty = empty || b.size == 0;
                one = one || b.size == 1;
            }
            int pedals = 0;
            for (const cap::Note& x : t.events)
                pedals += x.kind == pg::EventKind::controller && x.note == 64 ? 1 : 0;
            std::printf("replay: %zu blocks (%.4f s), clock %llu (phase %llu), %zu events, %d of the pedal\n", t.blocks.size(),
                        t.seconds(), static_cast<unsigned long long>(t.clock), static_cast<unsigned long long>(t.clock % 16),
                        t.events.size(), pedals);
            P.eq("replay.take_shape", t.clock == r.starts[kFrom] && t.clock % 16 != 0 && over && empty && one ? 1 : 0, 1);
            if constexpr (kInstrument)
                P.ge("replay.pedal_events", static_cast<double>(pedals), 4.0);
            P.eq("replay.forecast_fresh", has(stopText, kInstrument ? "Replay: no voice sounded when it started"
                                                                    : "Replay: no tail rang when it started") ? 1 : 0, 1);
            P.eq("replay.bits", replaysBitForBit(t) ? 1 : 0, 1);
            P.eq("marks.waiting_refused", !early && has(earlyWhy, "has not started yet") ? 1 : 0, 1);
            P.eq("marks.take", t.marks.size() == 2 && markedAt.size() == 2 && t.marks[0].number == 1 && t.marks[1].number == 2
                                   && t.marks[0].sample == markedAt[0] && t.marks[1].sample == markedAt[1] ? 1 : 0, 1);
            P.eq("marks.report", has(stopText, "The user's marks (a scenario's from and to take one by its name, \"m1\"): m1 at ")
                                     && has(stopText, "; m2 at ") ? 1 : 0, 1);
            cap::Replay rp;
            std::string why;
            const cap::Fidelity f = cap::replayOf(t, 0.0, -1.0, rp, why) ? cap::nullTest(t, rp) : cap::Fidelity{};
            std::printf("replay: %s\n", f.line.c_str());
            P.eq("replay.null_test", f.identical && f.line == "Replay: matches what played bit for bit." ? 1 : 0, 1);
            // A racing wheel at rest sends nothing at the replay's start, so no moment is named there for it.
            bool wheelAtStart = false;
            for (const auto& [at, e] : rp.request.events)
                wheelAtStart = wheelAtStart || (at == 0 && e.kind == pg::EventKind::controller && e.note >= 16 && e.note != 64);
            for (const pg::measure::Mark& mk : cap::timelineOf(t, rp, pg::Controls{}).marks)
                wheelAtStart = wheelAtStart || (mk.at == 0 && (has(mk.what, "controller ") || has(mk.what, "steering")));
            P.eq("replay.wheel_at_rest_no_mark", wheelAtStart ? 0 : 1, 1);
        }
        else
            P.eq("replay.kept", 0, 1);

        // Through the seam: measure_output and compare replay it ("capture"), and say how closely it matches.
        const juce::var capture = object({ { kInstrument ? "phrase" : "input", "capture" } });
        const pg::ChatAgent::McpResult m = r.rec.chatAgent().mcpCall("measure_output", object({ { "scenario", capture } }));
        const std::string mt = textOf(m);
        std::printf("replay, measure_output:\n%s", mt.c_str());
        P.eq("replay.measure_output", !m.isError && has(mt, "the user's recording, ") && has(mt, "its replay matches what played bit for bit") ? 1 : 0, 1);
        const pg::ChatAgent::McpResult c = r.rec.chatAgent().mcpCall("compare", object({ { "a", "capture" }, { "b", "playing" } }));
        const std::string ct = textOf(c);
        std::printf("replay, compare:\n%s", ct.c_str());
        P.eq("replay.compare_identical", !c.isError && has(ct, "Identical bits") ? 1 : 0, 1);
        // trace's source "capture": the recording replayed through the program that played it (and a part of it).
        const pg::ChatAgent::McpResult tr = r.rec.chatAgent().mcpCall("trace", object({ { "source", "capture" } }));
        const std::string tt = textOf(tr);
        std::printf("replay, trace:\n%s", tt.c_str());
        P.eq("replay.trace", !tr.isError && has(tt, "Traced offline (nothing that plays changed): the user's recording, replayed "
                                                    "through the program that played it (the user's recording, ")
                                 && has(tt, "its replay matches what played bit for bit") ? 1 : 0, 1);
        const pg::ChatAgent::McpResult tp = r.rec.chatAgent().mcpCall(
            "trace", object({ { "source", "capture" }, { "scenario", object({ { "from", 0.5 }, { "to", 1.0 } }) } }));
        P.eq("replay.trace_part", !tp.isError && has(textOf(tp), "this part starts mid-take") ? 1 : 0, 1);
        const juce::var part = object({ { kInstrument ? "phrase" : "input", "capture" }, { "from", 0.5 }, { "to", 1.0 } });
        const pg::ChatAgent::McpResult w = r.rec.chatAgent().mcpCall("measure_output", object({ { "scenario", part } }));
        const std::string wt = textOf(w);
        std::printf("replay, a part: %s\n", wt.substr(0, wt.find("Played:")).c_str());
        P.eq("replay.part", !w.isError && has(wt, "this part starts mid-take") && has(wt, " of its 1.49 s (from 0.4") ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            // A part that ends while a key is down (no note-off in it): measured to its end, not over nothing.
            const juce::var down = object({ { "phrase", "capture" }, { "from", 0.0 }, { "to", keyDownTo } });
            const std::string text = textOf(r.rec.chatAgent().mcpCall("measure_output", object({ { "scenario", down } })));
            std::printf("replay, a part to %.3f s, a key down:\n%s", keyDownTo, text.c_str());
            P.eq("replay.key_down_at_the_end", keyDownTo > 0.0 && has(text, "to the end of what it plays, a key still down (")
                                                   && has(text, "Held: peak ") && !has(text, "Held: peak silent") ? 1 : 0, 1);
        }
        // The user's marks as the part's ends: the part between them.
        if (markedAt.size() == 2)
        {
            const auto marked = [&](const juce::var& from, const juce::var& to) {
                return r.rec.chatAgent().mcpCall("measure_output", object({ { "scenario", object({ { kInstrument ? "phrase" : "input", "capture" },
                                                                                                   { "from", from }, { "to", to } }) } }));
            };
            const pg::ChatAgent::McpResult mk = marked("m1", "m2");
            const std::string mkt = textOf(mk);
            char from[64];
            std::snprintf(from, sizeof from, " (from %.2f s to ", static_cast<double>(markedAt[0]) / kFs);
            std::printf("replay, from m1 to m2: %s\n", mkt.substr(0, mkt.find("Played:")).c_str());
            P.eq("marks.part", !mk.isError && has(mkt, from) && has(mkt, "this part starts mid-take") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult missing = marked("m1", "m3");
            P.eq("marks.missing", missing.isError && has(textOf(missing), "to is m3, but the recording has m1, m2") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult order = marked("m2", "m1");
            P.eq("marks.order", order.isError && has(textOf(order), "a mark after from's") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult word = marked("later", "m2");
            P.eq("marks.word", word.isError && has(textOf(word), "one of the user's marks by its name") ? 1 : 0, 1);
        }
        else
            P.eq("marks.made", 0, 1);
        const pg::ChatAgent::McpResult bad = r.rec.chatAgent().mcpCall("measure_output", object({ { "scenario", object({ { "from", 0.5 } }) } }));
        P.eq("replay.from_needs_capture", bad.isError && has(textOf(bad), "scenario.from") ? 1 : 0, 1);
        const pg::ChatAgent::McpResult v = r.rec.chatAgent().mcpCall("view_sound", object({ { "scenario", capture } }));
        P.eq("replay.view_sound", !v.isError && hasImage(v) && has(textOf(v), "the user's recording, ") ? 1 : 0, 1);
        const pg::ChatAgent::McpResult cp =
            r.rec.chatAgent().mcpCall("compare", object({ { "a", "capture" }, { "b", "playing" }, { "picture", true } }));
        P.eq("privacy.replay_pictures_not_kept", !cp.isError && hasImage(cp) && keptPictures(r.rec) == 0 ? 1 : 0, 1);
        const std::string after = textOf(tool(r.rec, object({ { "action", "status" } })));
        P.eq("replay.status_says", has(after, "Replay: matches what played bit for bit.") ? 1 : 0, 1);

        // Another program plays now, its first dial another: the take's blocks are of the one it recorded.
        const std::string own = std::string("Dials moved: ") + r.rec.control(0).name + " ";
        const std::string other = std::string(kInstrument ? "module Voice\n{\n" : "module Effect\n{\n")
                                + "    param float elsewhere [[fminus::range(0, 10)]] [[fminus::default(1)]];\n"
                                + (kInstrument ? "    void start(float note, float velocity) {}\n    bool process(float* restrict left, float* "
                                                 "restrict right, int n) { return false; }\n};\n"
                                               : "    void process(float* restrict left, float* restrict right, int n) {}\n};\n");
        pg::Draft d = r.rec.editorPort().draft();
        d.files = pg::singleFile(other);
        r.rec.editorPort().setDraft(d);
        const pg::ChatAgent::McpResult ran = r.rec.chatAgent().mcpCall("run_program", object({}));
        r.rec.poll();                                        // the run's dials taken
        const pg::ChatAgent::McpResult now = tool(r.rec, object({ { "action", "status" }, { "picture", true } }));
        const std::string nowText = textOf(now);
        std::printf("replay, status after another program ran:\n%s", nowText.c_str());
        P.eq("replay.dials_its_own", !ran.isError && std::string(r.rec.control(0).name) == "elsewhere" && has(stopText, own.c_str())
                                         && has(nowText, own.c_str()) && hasImage(now) && !has(nowText, "elsewhere") ? 1 : 0, 1);
    }

    // ---- EMPTY: a take whose first block and last hold no sample --------------------------------------------------------
    {
        Rig r;
        r.head.playing = false;
        tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "seconds", 2 } }));
        for (int k = 0; k < 4; ++k)
            r.block(256, silence, {});
        r.head.playing = true;
        r.block(0, silence, {});
        for (int k = 0; k < 40; ++k)
            r.block(256, sine, {});
        r.block(0, silence, {});
        const std::string text = textOf(tool(r.rec, object({ { "action", "stop" } })));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        P.eq("empty.take", taken.take != nullptr && taken.take->blocks.size() == 42 && taken.take->blocks.front().size == 0
                               && taken.take->blocks.back().size == 0 && taken.take->samples() == 40u * 256u ? 1 : 0, 1);
        const pg::ChatAgent::McpResult m = r.rec.chatAgent().mcpCall(
            "measure_output", object({ { "scenario", object({ { kInstrument ? "phrase" : "input", "capture" } }) } }));
        const std::string mt = textOf(m);
        std::printf("empty, stop:\n%sempty, measure_output: %s\n", text.c_str(), mt.substr(0, mt.find("Played:")).c_str());
        P.eq("empty.replayed_whole", !m.isError && has(mt, "the user's recording, 0.21 s at 48000 Hz") && !has(mt, "mid-take") ? 1 : 0, 1);
    }

    // ---- MARKS in a long recording (mode last, 1 s): 32 marks, the 33rd refused while they can still be in a take; once
    // they have left the ring, m33 (made in their place) and m34; stop keeps the last second, holding m34 alone -----------
    {
        Rig r;
        const pg::ChatAgent::McpResult a = tool(r.rec, object({ { "action", "arm" }, { "seconds", 1 } }));
        P.eq("marks_last.armed", a.isError ? 0 : 1, 1);
        constexpr std::size_t kMax = static_cast<std::size_t>(cap::kMaxMarks);
        std::vector<int> numbers;                                // what each mark returned
        std::vector<uint64_t> at;                                // the samples played when each was made
        bool fullRefused = false, roomWhileFull = true, roomAgain = false;
        const auto markNow = [&] {
            std::string why;
            const int n = r.rec.editorPort().markRecording(why);
            if (n > 0)
            {
                numbers.push_back(n);
                at.push_back(r.pos);
            }
        };
        for (std::size_t k = 0; r.pos < static_cast<uint64_t>(3.0 * kFs); ++k)
        {
            if (k >= 2 && k < 2 + kMax)                          // a block apart, in the first 0.2 s
                markNow();
            else if (k == 2 + kMax)
            {
                roomWhileFull = r.rec.editorPort().recording().room;
                std::string why;
                fullRefused = r.rec.editorPort().markRecording(why) == 0 && has(why, "32 marks at most");
            }
            else if (numbers.size() == kMax && r.pos >= static_cast<uint64_t>(1.5 * kFs))
            {
                roomAgain = r.rec.editorPort().recording().room;   // the 32 are out of every take now
                markNow();
            }
            else if (numbers.size() == kMax + 1 && r.pos >= static_cast<uint64_t>(2.5 * kFs))
                markNow();
            const int n = patternAt(k);
            r.block(n, kInstrument ? silence : sine, phrase(k, n));
        }
        const int counted = r.rec.editorPort().recording().marks;
        bool inOrder = numbers.size() == kMax + 2;
        for (std::size_t i = 0; inOrder && i < numbers.size(); ++i)
            inOrder = numbers[i] == static_cast<int>(i) + 1;
        std::printf("marks, last: %zu made (the last two at %.3f and %.3f s), REC counts %d\n", numbers.size(),
                    at.size() >= 2 ? static_cast<double>(at[at.size() - 2]) / kFs : 0.0, at.empty() ? 0.0 : static_cast<double>(at.back()) / kFs,
                    counted);
        P.eq("marks_last.numbers", inOrder ? 1 : 0, 1);
        P.eq("marks_last.full_refused", fullRefused && !roomWhileFull ? 1 : 0, 1);
        P.eq("marks_last.room_again", roomAgain ? 1 : 0, 1);
        P.eq("marks_last.counted", counted, static_cast<int64_t>(kMax + 2));
        const std::string stopText = textOf(tool(r.rec, object({ { "action", "stop" } })));
        std::printf("marks, last, stop:\n%s", stopText.c_str());
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        if (taken.take != nullptr && inOrder)
        {
            const cap::Take& t = *taken.take;
            P.eq("marks_last.take", t.marks.size() == 1 && t.marks[0].number == 34 && t.marks[0].sample == at.back() - t.clock
                                        && t.marksBefore == 33 ? 1 : 0, 1);
            P.eq("marks_last.report", has(stopText, "\"m1\"): m34 at ") && has(stopText, "; 33 before the part kept.") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult before = r.rec.chatAgent().mcpCall(
                "measure_output", object({ { "scenario", object({ { kInstrument ? "phrase" : "input", "capture" }, { "from", "m33" } }) } }));
            P.eq("marks_last.before_refused", before.isError && has(textOf(before), "from is m33, but the recording has m34 (33 fell before "
                                                                                    "the part it kept)") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult kept = r.rec.chatAgent().mcpCall(
                "measure_output", object({ { "scenario", object({ { kInstrument ? "phrase" : "input", "capture" }, { "from", "m34" } }) } }));
            P.eq("marks_last.kept_part", !kept.isError ? 1 : 0, 1);
        }
        else
            P.eq("marks_last.kept", 0, 1);
    }

    // ---- WHEEL: a take that starts with the racing wheel turned and its pedal down, replayed bit for bit -----------------
    if constexpr (kInstrument)
    {
        Rig r;
        r.head.known = false;
        const pg::Sources prog = wheelProgram();
        r.ref.editorPort().run(prog);
        r.ref.settle();
        const auto cc = [](int number, int value) { return juce::MidiMessage::controllerEvent(1, number, value); };
        // Before it: steering 90/33 (a quarter right and a bit), the throttle 100/5, the gear 2, buttons 0 and 3.
        r.block(256, silence, { { 0, cc(16, 90) }, { 0, cc(48, 33) }, { 0, cc(17, 100) }, { 1, cc(49, 5) }, { 2, cc(20, 2) },
                                { 3, cc(21, 9) } });
        r.rec.editorPort().run(prog);
        tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "restart", true }, { "seconds", 1 } }));
        r.rec.compiler().wait();
        r.rec.poll();
        const bool compiled = r.rec.compiler().status().ok && r.rec.compiler().status().sources == prog;
        for (std::size_t k = 0; r.pos < static_cast<uint64_t>(1.6 * kFs); ++k)
        {
            const int n = patternAt(k);
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (k == 12 && n > 0)
                midi.push_back({ n / 2, juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(100)) });   // the take starts
            if (k > 12 && k % 5 == 0 && n > 0)                   // the wheel turning on, the throttle easing off
            {
                midi.push_back({ n / 3, cc(16, 90 + static_cast<int>(k % 30)) });
                midi.push_back({ n / 3, cc(48, static_cast<int>((k * 7) % 128)) });
                midi.push_back({ n - 1, cc(17, 100 - static_cast<int>(k % 50)) });
            }
            r.block(n, silence, midi);
        }
        const std::string said = textOf(tool(r.rec, object({ { "action", "stop" } })));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        const bool ok = taken.take != nullptr && !taken.take->blocks.empty();
        std::printf("wheel, stop:\n%s", said.c_str());
        P.eq("wheel.played_said", has(said, "Played: racing wheel: steering +0.41 to +0.") && has(said, ", throttle up to 0.78, gear 2, buttons 0x9.")
                                      && !has(said, "not used") ? 1 : 0, 1);
        const std::array<uint8_t, pg::wheelcc::kStateCcs> turned{ { 90, 33, 100, 5, 0, 0, 0, 0, 2, 9, 0, 0, 0 } };
        P.eq("wheel.compiled", compiled ? 1 : 0, 1);
        P.eq("wheel.take_mid_turn", ok && taken.take->restarted && taken.take->blocks.front().racing == turned ? 1 : 0, 1);
        P.eq("wheel.bits", ok && replaysBitForBit(*taken.take) ? 1 : 0, 1);
        bool named = false, numbered = false;
        if (ok)
        {
            cap::Replay rp;
            std::string why;
            if (cap::replayOf(*taken.take, 0.0, -1.0, rp, why, false))
                for (const pg::measure::Mark& mk : cap::timelineOf(*taken.take, rp, pg::Controls{}).marks)
                {
                    named = named || (mk.at == 0 && mk.what == "steering to +0.41");
                    numbered = numbered || has(mk.what, "controller ");
                }
        }
        P.eq("wheel.marks_named", named && !numbered ? 1 : 0, 1);
    }

    // ---- CIRCUITS: a take of a netlist's provisional configuration, replayed once the self-test's answer is stored ------
    {
        pg::circuits::answers().clearForTests();
        Rig r;
        r.head.known = false;
        r.rec.compiler().setSelfTesting(false);                 // the answer is the probe's: no test, no refine
        const pg::Sources files = { { pg::kProgramName, probe::clipperProgram("clipper.cir", "Clipper", false) },
                                    { "clipper.cir", probe::kAutoClipper } };
        r.rec.editorPort().run(files);
        r.rec.settle();
        const pg::CompileStatus s = r.rec.compiler().status();
        const std::string key = fminus::circuit::selfTestKey(probe::kAutoClipper, "clipper.cir", {});
        P.eq("circuits.provisional_pinned", s.ok && has(s.notes, "provisional: ") && s.circuits.size() == 1 && s.circuits[0].key == key
                                                && s.circuits[0].answer.empty() ? 1 : 0, 1);
        const pg::ChatAgent::McpResult a = tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "seconds", 1 } }));
        uint64_t sound = ~uint64_t{ 0 };
        for (std::size_t k = 0; r.pos < static_cast<uint64_t>(1.6 * kFs); ++k)
        {
            const int n = patternAt(k);
            if (k == 4)
                sound = r.pos + static_cast<uint64_t>(n / 3);
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (kInstrument && k == 4)
                midi.push_back({ n / 3, juce::MidiMessage::noteOn(1, 45, static_cast<juce::uint8>(100)) });
            if (kInstrument && k == 60 && n > 0)
                midi.push_back({ 0, juce::MidiMessage::noteOff(1, 45) });
            r.block(n, [&](int c, uint64_t i) { return !kInstrument && i >= sound ? sine(c, i) : 0.0f; }, midi);
        }
        r.rec.poll();
        tool(r.rec, object({ { "action", "stop" } }));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        P.eq("circuits.taken", !a.isError && taken.take != nullptr ? 1 : 0, 1);
        if (taken.take != nullptr)
        {
            const cap::Take& t = *taken.take;
            // The answer lands (another instance's, say): a compile of these files now generates another module.
            fminus::circuit::Choice c;
            c.key = key;
            c.oversample = 4;
            c.adaa = true;
            c.solver.steps = 1;
            pg::circuits::answers().store(key, c.text());
            cap::Replay rp;
            std::string why;
            const bool built = cap::replayOf(t, 0.0, -1.0, rp, why);
            const cap::Fidelity f = built ? cap::nullTest(t, rp) : cap::Fidelity{};
            std::printf("circuits: the take's replay with the answer stored: %s\n", f.line.c_str());
            P.eq("circuits.take_keeps_pins", built && rp.pins != nullptr && *rp.pins == s.circuits ? 1 : 0, 1);
            P.eq("circuits.replay_bits", f.identical && replaysBitForBit(t) ? 1 : 0, 1);
            bool storeDiffers = false;
            if (built && rp.files != nullptr)
            {
                pg::measure::Session now(*rp.files, t.rate);         // no pins: the store's answer
                const pg::measure::Session::Render out = now.compiled() ? now.render(rp.request, nullptr, nullptr, rp.length)
                                                                        : pg::measure::Session::Render{};
                storeDiffers = now.compiled() && !(out.l.size() == rp.length && sameFloats(t.out[0], out.l.data(), out.l.size()));
            }
            P.eq("circuits.store_would_differ", storeDiffers ? 1 : 0, 1);
            const pg::ChatAgent::McpResult tr = r.rec.chatAgent().mcpCall("trace", object({ { "source", "capture" } }));
            P.eq("circuits.trace_replays", !tr.isError && has(textOf(tr), "its replay matches what played bit for bit") ? 1 : 0, 1);
            // "playing" renders the configuration the program plays with, not the store's answer: the take against it is
            // the same bits, and the editor's files (compiled now, with the answer) another render.
            const pg::ChatAgent::McpResult cp = r.rec.chatAgent().mcpCall("compare", object({ { "a", "capture" }, { "b", "playing" } }));
            std::printf("circuits: compare capture, playing:\n%s", textOf(cp).c_str());
            P.eq("circuits.compare_playing", !cp.isError && has(textOf(cp), "Identical bits") ? 1 : 0, 1);
            const auto hashOf = [&](const char* source) {
                const std::string text = textOf(r.rec.chatAgent().mcpCall("trace", object({ { "source", source } })));
                const std::size_t at = text.find("Render hash: ");
                return at == std::string::npos ? std::string() : text.substr(at + 13, 16);
            };
            pg::Draft same;
            same.files = files;                                  // the editor holds what plays
            r.rec.editorPort().setDraft(same);
            const std::string playingHash = hashOf("playing"), editorHash = hashOf("editor");
            std::printf("circuits: trace's render hash, playing %s, editor %s\n", playingHash.c_str(), editorHash.c_str());
            P.eq("circuits.trace_playing_pinned", !playingHash.empty() && !editorHash.empty() && playingHash != editorHash ? 1 : 0, 1);
        }
        pg::circuits::answers().clearForTests();
    }

    // ---- VOICES: an instrument's steals in the take, from the Engine's own counts (Meters::steals) ---------------------
    if constexpr (kInstrument)
    {
        Rig r;
        std::vector<std::pair<int, juce::MidiMessage>> none;
        for (std::size_t k = 0; k < 8; ++k)
            r.block(256, silence, none);
        P.eq("voices.armed", tool(r.rec, object({ { "action", "arm" }, { "seconds", 2 } })).isError ? 0 : 1, 1);
        pg::Meters before{}, after{};
        r.rec.engine().meters(before);
        for (std::size_t k = 0; k < 40; ++k)
        {
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (k == 4)
                for (int j = 0; j < 18; ++j)                 // eighteen keys at once: two more than the voices
                    midi.push_back({ j, juce::MidiMessage::noteOn(1, 40 + j, static_cast<juce::uint8>(90)) });
            r.block(256, silence, midi);
        }
        r.rec.engine().meters(after);
        const std::string stopText = textOf(tool(r.rec, object({ { "action", "stop" } })));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        int steals = 0;
        if (taken.take != nullptr)
            for (const cap::Block& b : taken.take->blocks)
                steals += b.steals;
        const int counted = static_cast<int>(after.steals - before.steals);
        std::printf("voices: %d steals counted by the Engine, %d in the take\n", counted, steals);
        P.ge("voices.engine_steals", static_cast<double>(counted), 2.0);
        P.eq("voices.take_steals", steals, counted);
        P.eq("voices.report", has(stopText, ("Voices: " + std::to_string(counted) + " stolen").c_str()) ? 1 : 0, 1);
    }

    // ---- RESTART ------------------------------------------------------------------------------------------------------
    {
        Rig r;
        r.head.known = false;
        const pg::ChatAgent::McpResult last = tool(r.rec, object({ { "action", "arm" }, { "restart", true } }));
        P.eq("restart.needs_next", last.isError ? 1 : 0, 1);
        // What plays first leaves its state: notes and the pedal, the mod wheel up (an effect: a sine); then quiet.
        for (std::size_t k = 0; k < 60; ++k)
        {
            const int n = patternAt(k);
            auto midi = k < 30 ? pedalPhrase(k, n) : std::vector<std::pair<int, juce::MidiMessage>>{};
            if (kInstrument && k == 31 && n > 0)
            {
                midi.push_back({ 0, juce::MidiMessage::controllerEvent(1, 64, 0) });
                midi.push_back({ 0, juce::MidiMessage::allNotesOff(1) });
                midi.push_back({ 0, juce::MidiMessage::controllerEvent(1, 1, 90) });
            }
            r.block(n, [&](int ch, uint64_t i) { return !kInstrument && k < 30 ? sine(ch, i) : 0.0f; }, midi);
        }
        const pg::ChatAgent::McpResult a = tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "restart", true }, { "seconds", 1 } }));
        const std::string waiting = textOf(tool(r.rec, object({ { "action", "status" } })));
        std::printf("restart, arm: %s\nrestart, waiting: %s", textOf(a).c_str(), waiting.c_str());
        P.eq("restart.armed", !a.isError && has(textOf(a), "restarts now") ? 1 : 0, 1);
        P.eq("restart.waiting", has(waiting, "waiting for the program to restart") ? 1 : 0, 1);
        r.rec.compiler().wait();                                // the fresh compile, offered to the Engine
        r.rec.poll();                                           // and noted (its files, for the replay)
        const std::size_t from = r.sizes.size() + 12;          // the swap's 20 ms over by then
        uint64_t sound = ~uint64_t{ 0 };
        for (std::size_t k = r.sizes.size(); r.pos < static_cast<uint64_t>(3.2 * kFs); ++k)
        {
            const int n = patternAt(k);
            if (k == from)
                sound = r.pos;
            const auto midi = k >= from ? pedalPhrase(k - from, n) : std::vector<std::pair<int, juce::MidiMessage>>{};
            r.block(n, [&](int ch, uint64_t i) { return !kInstrument && i >= sound ? sine(ch, i) : 0.0f; }, midi);
        }
        tool(r.rec, object({ { "action", "stop" } }));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        const bool ok = taken.take != nullptr && !taken.take->blocks.empty();
        if (ok)
            std::printf("restart: from block %zu (the probe's %zu), %.4f s, started by %d, wheels at its start %.3f\n",
                        static_cast<std::size_t>(std::find(r.starts.begin(), r.starts.end(), taken.take->clock) - r.starts.begin()), from,
                        taken.take->seconds(), static_cast<int>(taken.take->start), static_cast<double>(taken.take->blocks.front().wheels[0]));
        P.eq("restart.took", ok && taken.take->restarted && taken.take->start == (kInstrument ? cap::Start::note : cap::Start::sound)
                                 && taken.take->clock == r.starts[from] ? 1 : 0, 1);
        P.eq("restart.bits", ok && replaysBitForBit(*taken.take) ? 1 : 0, 1);
    }

    // ---- BEAT: no host transport (the Standalone), a program whose level follows the song's position, run in the
    // editor just before an arm with restart (its compile on its way) ---------------------------------------------------
    {
        Rig r;
        r.head.known = false;
        const pg::Sources beat = beatProgram();
        r.ref.editorPort().run(beat);
        r.ref.settle();
        for (std::size_t k = 0; k < 9; ++k)
            r.block(patternAt(k), silence, {});                  // the Engine's own position runs on
        r.rec.editorPort().run(beat);                           // compiling when the arm comes: restart waits for it
        const pg::ChatAgent::McpResult a =
            tool(r.rec, object({ { "action", "arm" }, { "mode", "next" }, { "restart", true }, { "seconds", 1 } }));
        r.rec.compiler().wait();
        r.rec.poll();
        P.eq("restart.after_a_run", !a.isError && r.rec.compiler().status().ok && r.rec.compiler().status().sources == beat ? 1 : 0, 1);
        // Keys pressed and let go (no pedal), then the pedal down near the end (it stays down past the take's end).
        const std::size_t from = r.sizes.size() + 12;
        uint64_t sound = ~uint64_t{ 0 };
        bool pedal = false;
        for (std::size_t k = r.sizes.size(); r.pos < static_cast<uint64_t>(2.8 * kFs); ++k)
        {
            const int n = patternAt(k);
            if (k == from)
                sound = r.pos;
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (kInstrument && k >= from && n > 0)
            {
                const std::size_t j = k - from;
                const int key = 52 + static_cast<int>(j / 8 % 12);
                if (j % 8 == 0)
                    midi.push_back({ n / 4, juce::MidiMessage::noteOn(1, key, static_cast<juce::uint8>(100)) });
                if (j % 8 == 5)
                    midi.push_back({ n / 2, juce::MidiMessage::noteOff(1, key) });
                if (j >= 120 && !pedal)
                {
                    midi.push_back({ 0, juce::MidiMessage::controllerEvent(1, 64, 127) });
                    pedal = true;
                }
            }
            r.block(n, [&](int ch, uint64_t i) { return !kInstrument && i >= sound ? sine(ch, i) : 0.0f; }, midi);
        }
        tool(r.rec, object({ { "action", "stop" } }));
        const cap::Reply taken = r.rec.recorder().act(cap::Action::take, {});
        const bool ok = taken.take != nullptr && !taken.take->blocks.empty();
        bool twice = false, beatSet = false;
        if (ok)
        {
            const cap::Take& t = *taken.take;
            beatSet = !t.blocks.front().has(cap::Block::kKnown) && t.blocks.front().beat > 0.05;
            cap::Replay rp;
            std::string why;
            if (cap::replayOf(t, 0.0, -1.0, rp, why) && rp.files != nullptr)
            {
                // One Session, twice (a render after one that ended with the pedal down, at another position).
                pg::measure::Session s(*rp.files, t.rate);
                const pg::measure::Session::Render one = s.render(rp.request, nullptr, nullptr, rp.length);
                const pg::measure::Session::Render two = s.render(rp.request, nullptr, nullptr, rp.length);
                twice = s.compiled() && sameFloats(t.out[0], one.l.data(), one.l.size()) && sameFloats(t.out[0], two.l.data(), two.l.size())
                     && sameFloats(t.out[1], two.r.data(), two.r.size());
            }
            std::printf("beat: %.4f s from beat %.4f (the Engine's own), restarted %d, the pedal at its end %.0f\n", t.seconds(),
                        t.blocks.front().beat, t.restarted ? 1 : 0, static_cast<double>(t.blocks.back().wheels[3]));
        }
        P.eq("beat.take", ok && taken.take->restarted && beatSet ? 1 : 0, 1);
        P.eq("beat.bits", ok && replaysBitForBit(*taken.take) ? 1 : 0, 1);
        P.eq("beat.one_session_twice", twice ? 1 : 0, 1);
        if constexpr (kInstrument)
            P.eq("beat.pedal_down_at_end", ok && taken.take->blocks.back().wheels[3] >= 0.5f ? 1 : 0, 1);

        // A take with no MIDI in it (a chord held from before, mode last): its replay plays no notes of its own.
        if constexpr (kInstrument)
        {
            std::vector<std::pair<int, juce::MidiMessage>> chord = { { 0, juce::MidiMessage::controllerEvent(1, 64, 0) },
                                                                     { 0, juce::MidiMessage::noteOn(1, 57, static_cast<juce::uint8>(90)) },
                                                                     { 0, juce::MidiMessage::noteOn(1, 64, static_cast<juce::uint8>(90)) } };
            r.block(256, silence, chord);
            tool(r.rec, object({ { "action", "arm" }, { "seconds", 1 } }));
            for (std::size_t k = 0; k < 200; ++k)
                r.block(256, silence, {});
            tool(r.rec, object({ { "action", "stop" } }));
            const cap::Reply held = r.rec.recorder().act(cap::Action::take, {});
            int notes = -1;
            bool events = false;
            if (held.take != nullptr && held.take->events.empty())
            {
                cap::Replay rp;
                std::string why;
                if (cap::replayOf(*held.take, 0.0, -1.0, rp, why, false))
                {
                    events = !rp.request.events.empty();
                    notes = 0;
                    for (const auto& [at, e] : cap::timelineOf(*held.take, rp, pg::Controls{}).events)
                        notes += e.kind == pg::EventKind::noteOn ? 1 : 0;
                }
            }
            std::printf("held chord: the take's events %zu; its replay's note-ons %d\n",
                        held.take != nullptr ? held.take->events.size() : 0, notes);
            P.eq("replay.no_midi_no_notes", events && notes == 0 ? 1 : 0, 1);
        }
    }

    // ---- FREEZE ---------------------------------------------------------------------------------------------------------
    {
        Rig r;
        const auto blocks = [&](int k) {
            for (int i = 0; i < k; ++i)
                r.block(256, kInstrument ? silence : sine, {});
        };
        blocks(4);
        const bool offered = r.rec.compiler().freezeNow();
        blocks(1);
        const bool before = r.rec.engine().frozen();
        tool(r.rec, object({ { "action", "arm" } }));
        blocks(1);
        const bool armed = r.rec.engine().frozen();
        const bool offeredArmed = r.rec.compiler().freezeNow();
        blocks(2);
        const bool armedAfterOffer = r.rec.engine().frozen();
        const cap::Reply st = r.rec.recorder().act(cap::Action::status, {});
        bool flags = st.take != nullptr && !st.take->blocks.empty();
        if (flags)
            for (const cap::Block& b : st.take->blocks)
                flags = flags && !b.has(cap::Block::kFrozen);
        tool(r.rec, object({ { "action", "forget" } }));
        r.rec.poll();
        blocks(1);
        const bool again = r.rec.compiler().freezeNow();
        blocks(1);
        const bool after = r.rec.engine().frozen();
        std::printf("freeze: offered %d, plays %d; armed: plays %d, offered %d, plays %d; after forget: offered %d, plays %d\n",
                    offered, before, armed, offeredArmed, armedAfterOffer, again, after);
        P.eq("freeze.plays_before", offered && before ? 1 : 0, 1);
        P.eq("freeze.dropped_when_armed", armed ? 0 : 1, 1);
        P.eq("freeze.refused_while_armed", armedAfterOffer ? 0 : 1, 1);
        P.eq("freeze.take_own_code", flags ? 1 : 0, 1);
        P.eq("freeze.plays_after_forget", again && after ? 1 : 0, 1);
    }

    // ---- SIZE: 20 s at 48 kHz in blocks of 512: what it holds, how long the live calls take ----------------------------
    {
        pg::Processor p;
        p.compiler().setFreezing(false);
        p.setRateAndBufferSizeDetails(kFs, 512);
        p.prepareToPlay(kFs, 512);
        const cap::Reply armed = p.recorder().act(cap::Action::arm, { cap::Mode::last, 20.0, false });
        juce::AudioBuffer<float> b(2, 512);
        juce::MidiBuffer midi;
        for (uint64_t pos = 0; pos < static_cast<uint64_t>(21.0 * kFs); pos += 512)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    b.setSample(c, i, kInstrument ? 0.0f : sine(c, pos + static_cast<uint64_t>(i)));
            midi.clear();
            if (kInstrument && pos % 24576 == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60 + static_cast<int>((pos / 24576) % 12), static_cast<juce::uint8>(100)), 0);
            p.processBlock(b, midi);
        }
        // Both run on this thread (the tool's handler, the recorder's stop): their cost is this thread's CPU time, which
        // a busy machine does not stretch as it does the wall clock's (printed beside it).
        const auto ms = [](auto t0) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
        auto t0 = std::chrono::steady_clock::now();
        double c0 = probe::threadMs();
        const std::string status = textOf(tool(p, object({ { "action", "status" } })));
        const double statusMs = probe::threadMs() - c0, statusWall = ms(t0);
        t0 = std::chrono::steady_clock::now();
        c0 = probe::threadMs();
        const cap::Reply stopped = p.recorder().act(cap::Action::stop, {});
        const double stopMs = probe::threadMs() - c0, stopWall = ms(t0);
        const double heldMb = static_cast<double>(armed.bytes) / 1e6;
        const double takeMb = stopped.take != nullptr ? static_cast<double>(stopped.take->bytes) / 1e6 : 0.0;
        std::printf("size: armed for 20 s it holds %.1f MB; status (its report) took %.1f ms of CPU (%.1f ms on the clock), stop "
                    "%.1f ms (%.1f ms); the take %.2f s, %.1f MB\n",
                    heldMb, statusMs, statusWall, stopMs, stopWall, stopped.take != nullptr ? stopped.take->seconds() : 0.0, takeMb);
        P.le("size.held_mb", heldMb, 30.0);
        if (const std::string emulated = probe::emulated(); emulated.empty())
        {
            P.le("size.status_ms", statusMs, 250.0);
            P.le("size.stop_ms", stopMs, 250.0);
        }
        else
            for (const char* row : { "size.status_ms", "size.stop_ms" })
                probe::skip(P, row, "a time budget: " + emulated);
        P.ge("size.take_seconds", stopped.take != nullptr ? stopped.take->seconds() : 0.0, 20.0 - 512.0 / kFs);
    }

    // ---- FORGET: one the audio thread never took goes at once -----------------------------------------------------------
    {
        Rig r;
        r.rec.recorder().act(cap::Action::arm, {});
        P.eq("forget.armed_ring", r.rec.recorder().rings(), 1);
        r.rec.recorder().act(cap::Action::forget, {});
        P.eq("forget.untaken_at_once", r.rec.recorder().rings() == 0 && r.rec.recorder().bytes() == 0 ? 1 : 0, 1);
        r.rec.recorder().act(cap::Action::arm, {});
        r.block(256, silence, {});
        r.rec.recorder().act(cap::Action::forget, {});
        const int held = r.rec.recorder().rings();
        r.block(256, silence, {});
        r.rec.poll();
        P.eq("forget.held_then_freed", held == 1 && r.rec.recorder().rings() == 0 ? 1 : 0, 1);
        P.eq("forget.own_code_off", r.rec.engine().ownCode() ? 0 : 1, 1);
    }

    // ---- HOSTRESET: the host's reset while a take records ----------------------------------------------------------------
    if constexpr (kInstrument)
    {
        Rig r;
        r.head.known = false;
        r.rec.recorder().act(cap::Action::arm, { cap::Mode::next, 2.0, false });
        const auto on = [](int note) { return juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(100)); };
        for (int k = 0; k < 40; ++k)
        {
            std::vector<std::pair<int, juce::MidiMessage>> midi;
            if (k == 2)
                midi = { { 10, on(60) }, { 20, on(64) }, { 30, juce::MidiMessage::controllerEvent(1, 64, 127) } };
            if (k == 20)
                for (pg::Processor* p : { &r.rec, &r.ref })
                    p->reset();
            if (k == 24)
                midi = { { 0, on(67) } };
            r.block(256, silence, midi);
        }
        const std::string stopText = textOf(tool(r.rec, object({ { "action", "stop" } })));
        const cap::Reply s = r.rec.recorder().act(cap::Action::take, {});
        const auto kept = [&](pg::EventKind kind) {
            return s.take == nullptr ? int64_t{ -1 } : static_cast<int64_t>(std::count_if(s.take->events.begin(), s.take->events.end(),
                                                                                          [&](const cap::Note& n) { return n.kind == kind; }));
        };
        P.eq("hostreset.in_the_take", kept(pg::EventKind::reset), 1);
        P.eq("hostreset.silent_after", s.take != nullptr && s.take->out[0].size() >= 22 * 256
                                           && std::all_of(s.take->out[0].begin() + 19 * 256, s.take->out[0].begin() + 22 * 256,
                                                          [](float x) { return x == 0.0f; }) ? 1 : 0, 1);
        P.eq("hostreset.report", has(stopText, "all notes off 1 times") ? 1 : 0, 1);
        cap::Replay replay;
        std::string why;
        const cap::Fidelity f = s.take != nullptr && cap::replayOf(*s.take, 0.0, -1.0, replay, why) ? cap::nullTest(*s.take, replay)
                                                                                                      : cap::Fidelity{};
        std::printf("hostreset: %s\n", f.line.c_str());
        P.eq("hostreset.replays", f.identical ? 1 : 0, 1);
    }

    // ---- WIDE: an int dial of 2^31 values, moved from one end to the other -----------------------------------------------
    {
        Rig r;
        r.rec.editorPort().run(pg::singleFile(
            kInstrument ? "module Voice\n{\n    param int seed [[fminus::range(0, 2147483647)]];\n"
                          "    void start(float n, float v) {}\n    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n"
                        : "module Effect\n{\n    param int seed [[fminus::range(0, 2147483647)]];\n"
                          "    void process(float* restrict left, float* restrict right, int n) {}\n};\n"));
        r.rec.settle();
        for (int k = 0; k < 4; ++k)
            r.block(256, silence, {}, -1, 0.0f);
        const bool armed = !tool(r.rec, object({ { "action", "arm" }, { "seconds", 1 } })).isError;
        for (int k = 0; k < 8; ++k)
            r.block(256, silence, {}, -1, k < 4 ? 0.0f : 1.0f);
        const std::string stopText = textOf(tool(r.rec, object({ { "action", "stop" } })));
        std::printf("wide: %s", stopText.c_str());
        P.eq("wide.report", armed && has(stopText, "Dials moved: seed 0 to 2147483647") ? 1 : 0, 1);
    }

    // ---- TICKS: a take of a program whose Shared ticks never starts fresh ------------------------------------------------
    if constexpr (kInstrument)
    {
        const auto program = [](bool hook) {
            return std::string("module Shared\n{\n    float phase;\n    void ") + (hook ? "tick" : "step")
                 + "(int n) { phase += 0.0005f * (float)n; if (phase >= 1) phase -= 1; }\n};\n\n"
                   "module Voice\n{\n    Shared* shared;\n    float p, step, env;\n    bool held;\n"
                   "    void start(float note, float velocity) { step = 440 * expf(0.0577622650f * (note - 69)) / 48000; held = true; }\n"
                   "    void stop() { held = false; }\n"
                   "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n"
                   "            env += held ? 0.01f * (1 - env) : -0.01f * env;\n"
                   "            p += step * (1 + 0.05f * sinf(6.28318531f * shared->phase));\n"
                   "            if (p >= 1)\n                p -= 1;\n"
                   "            left[i] += 0.2f * env * sinf(6.28318531f * p);\n            right[i] += 0.2f * env * sinf(6.28318531f * p);\n"
                   "        }\n        return held || env > 0.0001f;\n    }\n};\n";
        };
        // Half a second with no note, then the take: whole blocks of 256 from a note at its first sample.
        const auto takeOf = [&](const std::string& source, cap::Take& t) {
            probe::Rig rig(kFs, 512);
            std::string errors;
            if (!rig.load(source, &errors))
            {
                std::printf("%s", errors.c_str());
                return false;
            }
            constexpr std::size_t kBefore = 24064, kLength = 24064;
            rig.run(probe::Stereo(kBefore), 256);
            const std::vector<probe::Note> notes = { { 0, pg::EventKind::noteOn, 60, 0.8f }, { 12000, pg::EventKind::noteOff, 60, 0.0f } };
            const probe::Stereo played = rig.run(probe::Stereo(kLength), 256, notes);
            t = cap::Take{};
            t.rate = kFs;
            t.part = 512;
            t.channels = 2;
            t.start = cap::Start::note;
            t.clock = kBefore;
            for (std::size_t at = 0; at < kLength; at += 256)
            {
                cap::Block b;
                b.sample = at;
                b.event = t.events.size();
                b.program = rig.program();
                b.size = 256;
                b.dials = rig.defaults();
                for (int i = 0; i < pg::wheelcc::kStateCcs; ++i)
                    b.racing[static_cast<std::size_t>(i)] = pg::wheelcc::restOf(i);
                for (const probe::Note& n : notes)
                    if (n.at >= at && n.at < at + 256)
                    {
                        cap::Note x;
                        x.sample = n.at;
                        x.kind = n.kind;
                        x.note = static_cast<uint8_t>(n.note);
                        x.velocity = n.velocity;
                        t.events.push_back(x);
                        ++b.events;
                    }
                t.blocks.push_back(b);
            }
            t.out[0] = played.l;
            t.out[1] = played.r;
            t.programs.push_back({ rig.program(), pg::singleFile(source) });
            t.programDials.push_back({ rig.program(), rig.controls() });
            return true;
        };
        cap::Take ticking, still;
        const bool made = takeOf(program(true), ticking) && takeOf(program(false), still);
        P.eq("ticks.takes", made ? 1 : 0, 1);
        cap::Replay a, b;
        std::string why;
        const cap::Fidelity fa = made && cap::replayOf(ticking, 0.0, -1.0, a, why) ? cap::nullTest(ticking, a) : cap::Fidelity{};
        const cap::Fidelity fb = made && cap::replayOf(still, 0.0, -1.0, b, why) ? cap::nullTest(still, b) : cap::Fidelity{};
        const std::string forecastA = made ? cap::forecast(ticking) : std::string(), forecastB = made ? cap::forecast(still) : std::string();
        std::printf("ticks: %s\n  %s\n  still: %s\n  %s\n", forecastA.c_str(), fa.line.c_str(), forecastB.c_str(), fb.line.c_str());
        P.eq("ticks.forecast_says", has(forecastA, "its Shared's tick() runs from the program's first block") && !has(forecastA, "bit for bit") ? 1 : 0, 1);
        P.eq("ticks.replay_differs_says_why", fa.rendered && !fa.identical && has(fa.line, "its Shared's tick() runs from the program's first block")
                                                  && !has(fa.line, "For an exact take") ? 1 : 0, 1);
        P.eq("ticks.renamed_replays", fb.identical && has(forecastB, "no voice sounded when it started") ? 1 : 0, 1);
    }
    return P.finish();
}
