// PROBE name=plugin.ab timeout=240
//
// plugin.ab: A/B listening (EditorPort::ab; plugin/ProcessorAb.cpp, AbMatch.h) through the processor, in a projects
// folder of the probe's own. A project of two versions of a program of two files, a sine at 1 kHz whose level is the
// dial `level` times gain.fm's K (version 1: K 1, level 0.3; version 2: K 0.5, level 0.6), and the editor's files, K
// 0.25 at level 0.5, playing (the synth's a note held):
//   START    begun with A Current and B version 1: on, its sides named, A playing at once with nothing compiled (it is
//            what plays), the draft untouched; a version the project does not keep refused, naming it
//   MATCH    measured offline: both loudnesses, B 12.04 dB louder (four times A's K at the same dials), B's trim that
//            much down, A's none
//   PLAY     B played: on its way, then playing: the program that plays is version 1's files, the editor's draft still
//            A's and the project open as it was; Claude's get_status says the A/B, its sides and that B plays
//   LEVEL    the output (a host's blocks): B matched within 0.2 dB of A, B unmatched 12.04 dB over it; the trim's change
//            a 20 ms ramp, no sample step larger than the sine's own, the level falling period by period
//   OWN      each its own dials: A's as they were (level 0.5) at once; B's version 1's (0.3) when it lands; a move on B
//            (0.4) kept for B after a turn on A; measured again: B 7.6 dB over A (2.4 times); a move on B (0.6) makes the
//            match out of date at once (measuring, in get_status too), and once the dials rest it is measured again
//            (13.6 dB), with nothing switched
//   KEEP     B kept: the draft is version 1's files (the draft's revision moved: an open editor merges it), the project
//            open is version 1, not edited; the A/B off, the output untrimmed (B's level 12.04 dB over the matched)
//   END      begun again (A Current, now version 1's files, playing; B version 2), B played, another project's begun
//            over it (its sides), then ended: version 1's files (what played before the first began) play again, the
//            draft untouched
//   DROP     begun again, and another program run (the folder's run, Claude's): the A/B ends on its own, ended saying
//            why, the other program playing, nothing restored
//   CLAUDE   begun again, B played, and Claude's run_program (the draft): it ends the same way, the draft's files playing
//   SWITCH   B playing, matched; the loudest sample over the matched level, in the host's blocks with no poll() between
//            (what the audio thread does alone), while A plays and B again (the trim turned up only once B has gone,
//            down before B comes in), while A and B again are asked for within one compile (B's old program
//            plays until the new one lands), while B is moved to version 2 (6 dB quieter than version 1, measured again
//            after) and while Close puts back what played before: never more than 0.5 dB, but for the synth's 20 ms when
//            its old voices fade under the new one's (each at most matched: 6.02 dB at most, as on any run); the old
//            code turned B up 12 dB in each
//   REFINE   B a version with a netlist, its configuration the self-test's: B plays provisionally, the self-test's
//            refine (a new program) plays before poll() sees it, still matched (the synth's after its note, which a
//            refine waits for); poll() then sees the refined status first, and B plays (not "on its way" for good)
//   SESSION  a session saved while B (each side its own dials) plays keeps what played before it began and those dials;
//            a session loaded (setStateInformation) ends the A/B, saying so, its program playing untrimmed and its
//            files the draft, and Close then does nothing; loaded again while B is on its way: B never plays over it
//   SHARED   the same dials for both, by name, on a processor and a project of their own whose versions' parameters sit
//            in other slots: Current's drive, cutoff, res and air at 7, 80, 30 and 0.9, version 1 cutoff and res alone,
//            version 2 with cutoff's range 0 to 50. B (version 1) plays cutoff 80 and res 30, not its defaults; res
//            moved on B, and cutoff while A compiles, are where they were put on A, drive and air as they were; a
//            session saved while B plays opens on Current with all four; version 2 plays cutoff 50, its most, and
//            Current has its 60 back; a side that stops (its drive past 8) gives the other its dials by name; Close
//            leaves all four on Current. Version 1 kept, each side its own dials, saved at once (before its compile
//            has landed): the version has version 1's dials alone (cutoff 11, res 22), and a session saved then opens
//            on what played before with its dials; begun again before Keep's compile lands: the same dials, and a
//            session saved while the new one is on (both its sides version 2: what was kept never plays) opens on what
//            was kept, at its dials, as Close plays it
//   OVER     what ends an A/B otherwise than Close and Keep leaves SHARED's four dials where Close would, by name: a
//            program run from elsewhere while version 1 plays, with the same dials for both and with each its own, and
//            Claude's run_program, whose result says those values; the program from before it, played again once a side
//            that was neither stops (the same dials: the drive that stopped it as it was turned; each its own: all four
//            as they were); a run right after Keep, before its compile lands: the kept side's; a preset applied then:
//            the preset's over them, one that only the program on its way has too
//   STOP     B the editor's files, a program that indexes outside its array once its level passes 0.89, A version 1
//            (12.04 dB louder): B playing when it began, the dial turned past it: B stops, the program before it (no
//            side's) plays again, and the A/B ends, saying why; begun again, A played, then B, the dial turned: A's
//            program plays again, and the A/B says so (A plays, B stopped, in get_status too), A at its own trim (12.04
//            dB down, not B's 0 dB); measured again at that dial, B stops in its test: not matched, saying why; B asked
//            for at that dial stops in its first blocks: A plays on, and B "stopped as it began", not "does not compile";
//            B played again and stopped after a run from elsewhere that did not compile: that run's errors stay the
//            status's, and the A/B says the stop as before, as get_status since does; so too when that run comes after
//            the stop and before poll() has looked at it (the status says the run alone)
//   FIRST    what plays from a program's first block, before poll() has written its dials: a side at its own; Current,
//            the same dials for both, at a dial the side before it lacks; a program from elsewhere, and Close's, at those
//            Close puts back; the program played again after a side stopped, at both sides' dials, at its own side's, or,
//            no side's, at those Close puts back (each silent at its dial, and heard at the one before it or at the
//            default)
#include "Probe.h"

#include "plugin/EditorPort.h"
#include "plugin/ProjectStore.h"
#include "plugin/Processor.h"

#include "AutoClipper.h"
#include "Product.h"

#include "fminus/Circuits.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 512;

    // The program: a 1 kHz sine at level * K (gain.fm's), its input ignored; the synth's while a note is held. With
    // `circuit`, it also runs AutoClipper.h's netlist (whose configuration is the self-test's) on silence, adding
    // nothing to the sine; with `stops`, it writes each sample into an array of 4 at level * 4.5, outside it (a bounds
    // check that stops it) once the level passes 0.89.
    pg::Sources program(const std::string& k, bool circuit = false, bool stops = false)
    {
        const std::string body = std::string(circuit ? "    Clipper clip;\n" : "")
                                 + "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                   "    float phase;\n    float step;\n"
                                 + (stops ? "    float slots[4];\n" : "")
                                 + "    void init(float sampleRate) { step = 1000 / sampleRate;"
                                 + (circuit ? " clip.init(sampleRate);" : "") + " }\n";
        const std::string loop = "        for (int i = 0; i < n; ++i)\n        {\n"
                                 "            phase += step;\n            if (phase >= 1) phase -= 1;\n"
                                 "            const float y = gainK() * level[i] * sinf(6.28318531f * phase)"
                                 + std::string(circuit ? " + 0.0f * clip.tick(0.0f)" : "") + ";\n"
                                 + (stops ? "            slots[(int)(level[i] * 4.5f)] = y;\n" : "");
        const std::string head = "// AB: a sine\n#include \"gain.fm\"\n" + std::string(circuit ? "#include \"clipper.cir\"\n" : "");
        const std::string text = kInstrument
            ? head + "module Voice\n{\n" + body
                  + "    bool held;\n    void start(float note, float v) { held = true; phase = 0; }\n"
                    "    void stop() { held = false; }\n"
                    "    bool process(float* restrict left, float* restrict right, int n)\n    {\n" + loop
                  + "            left[i] += y;\n            right[i] += y;\n        }\n        return held;\n    }\n};\n"
            : head + "module Effect\n{\n" + body
                  + "    void process(float* restrict left, float* restrict right, int n)\n    {\n" + loop
                  + "            left[i] = y;\n            right[i] = y;\n        }\n    }\n};\n";
        pg::Sources out = { { pg::kProgramName, text }, { "gain.fm", "float gainK() { return " + k + "f; }\n" } };
        if (circuit)
            out.push_back({ "clipper.cir", probe::kAutoClipper });
        return out;
    }

    // SHARED's program: `params` (each a dial of its name) over a quiet constant; `stops`, one that writes outside an
    // array of 4 once drive passes 8.
    pg::Sources named(const std::string& tag, const std::string& params, bool stops = false)
    {
        const std::string body = params + (stops ? "    float slots[4];\n" : "");
        const std::string loop = std::string("        for (int i = 0; i < n; ++i)\n        {\n            const float y = 0.1f;\n")
                                 + (stops ? "            slots[(int)(drive[i] * 0.5f)] = y;\n" : "");
        const std::string head = "// " + tag + ": named dials\n";
        return { { pg::kProgramName, kInstrument
            ? head + "module Voice\n{\n" + body
                  + "    bool held;\n    void start(float note, float v) { held = true; }\n    void stop() { held = false; }\n"
                    "    bool process(float* restrict left, float* restrict right, int n)\n    {\n" + loop
                  + "            left[i] += y;\n            right[i] += y;\n        }\n        return held;\n    }\n};\n"
            : head + "module Effect\n{\n" + body
                  + "    void process(float* restrict left, float* restrict right, int n)\n    {\n" + loop
                  + "            left[i] = y;\n            right[i] = y;\n        }\n    }\n};\n" } };
    }
    // FIRST's: `params` and `out` from them (`stops`: named()'s).
    pg::Sources heard(const std::string& tag, const std::string& params, const std::string& out, bool stops = false)
    {
        pg::Sources files = named(tag, params, stops);
        const std::string y = "const float y = 0.1f;";
        files.front().text.replace(files.front().text.find(y), y.size(), "const float y = " + out + ";");
        return files;
    }
    std::string param(const std::string& name, const std::string& range, const std::string& def)
    {
        return "    param float " + name + " [[fminus::range(" + range + ")]] [[fminus::default(" + def + ")]];\n";
    }
    int slotOf(const pg::Processor& p, const std::string& name)
    {
        for (int c = 0; c < pg::kMaxControls; ++c)
            if (const pg::Control k = p.control(c); k.used && name == k.name)
                return c;
        return -1;
    }

    float dial(pg::Processor& p, int slot) { return pg::plainOf(p.control(slot), p.getParameters()[slot]->getValue()); }
    void setDial(pg::Processor& p, int slot, float plain)
    {
        p.getParameters()[slot]->setValueNotifyingHost(pg::normOf(p.control(slot), plain));
    }

    // The processor's timer, until `done` or `seconds`.
    template <typename Done>
    bool pump(pg::Processor& p, double seconds, Done&& done)
    {
        const auto from = std::chrono::steady_clock::now();
        while (std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count() < seconds)
        {
            p.poll();
            if (done())
                return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        return done();
    }

    // The host: blocks of kBlock, the synth's note held (sent once, `noteOn`; `release` lets it go at the next block, and
    // the next note-on comes after `noteSent` is cleared); the left channel's samples.
    struct Host
    {
        pg::Processor& p;
        juce::AudioBuffer<float> buffer{ 2, kBlock };
        bool noteSent = false;
        bool release = false;

        std::vector<float> play(int blocks)
        {
            std::vector<float> out;
            for (int b = 0; b < blocks; ++b)
            {
                buffer.clear();
                juce::MidiBuffer midi;
                if (kInstrument && release)
                {
                    midi.addEvent(juce::MidiMessage::noteOff(1, 72), 0);
                    release = false;
                }
                else if (kInstrument && !noteSent)
                {
                    midi.addEvent(juce::MidiMessage::noteOn(1, 72, 0.8f), 0);
                    noteSent = true;
                }
                p.processBlock(buffer, midi);
                out.insert(out.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + kBlock);
            }
            return out;
        }
        // Blocks, paced as a host would (a block each 2 ms), while the compiler has a request and `after` more, with no
        // poll() between (the audio thread alone): the loudest sample of the blocks where one program sounds, and of
        // those where an instrument's old voices fade under the new program's (a swap's 20 ms, and the block after).
        struct Loudest
        {
            float alone = 0.0f, overlap = 0.0f;
        };
        Loudest loudestWhileCompiling(int after)
        {
            Loudest out;
            bool fadedBefore = false;
            const auto keep = [&] {
                const std::vector<float> x = play(1);
                pg::Meters m;
                const bool fading = p.editorPort().meters(m) && m.fading != 0;
                float& peak = fading || fadedBefore ? out.overlap : out.alone;
                fadedBefore = fading;
                for (const float v : x)
                    peak = std::max(peak, std::fabs(v));
            };
            const auto from = std::chrono::steady_clock::now();
            while (p.compiler().busy() && std::chrono::steady_clock::now() - from < std::chrono::seconds(60))
            {
                keep();
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            for (int b = 0; b < after; ++b)
                keep();
            return out;
        }
        float loudest(int blocks)
        {
            float peak = 0.0f;
            for (const float v : play(blocks))
                peak = std::max(peak, std::fabs(v));
            return peak;
        }
        // The level in dBFS (RMS) after a program's swap and the trim's ramp have settled.
        double level()
        {
            (void)play(8);
            const std::vector<float> x = play(20);
            double e = 0.0;
            for (const float v : x)
                e += static_cast<double>(v) * v;
            return 10.0 * std::log10(std::max(1.0e-30, e / static_cast<double>(x.size())));
        }
    };

    bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

    std::string textOf(const pg::ChatAgent::McpResult& r)
    {
        std::string out;
        if (const juce::Array<juce::var>* blocks = r.content.getArray())
            for (const juce::var& b : *blocks)
                if (b.getProperty("type", "").toString() == "text")
                    out += b.getProperty("text", "").toString().toStdString() + "\n";
        return out;
    }

    // A dial by its name (-1 when the program that plays has none), and every one named at its value.
    double dialNamed(pg::Processor& p, const std::string& name)
    {
        const int c = slotOf(p, name);
        return c < 0 ? -1.0 : static_cast<double>(dial(p, c));
    }
    void setNamed(pg::Processor& p, const std::string& name, float plain)
    {
        if (const int c = slotOf(p, name); c >= 0)
            setDial(p, c, plain);
    }
    bool dialsAre(pg::Processor& p, const std::vector<std::pair<std::string, double>>& wanted)
    {
        bool all = true;
        std::string said;
        for (const auto& [name, v] : wanted)
        {
            const double now = dialNamed(p, name);
            all = all && std::fabs(now - v) <= 1.0e-3;
            said += " " + name + "=" + std::to_string(now) + " (" + std::to_string(v) + ")";
        }
        std::printf("dials:%s\n", said.c_str());
        return all;
    }

    std::string statusText(pg::Processor& p)
    {
        return textOf(p.chatAgent().mcpCall("get_status", juce::var(new juce::DynamicObject())));
    }
}

PROBE(plugin, ab)
{
    const funkgui::HeadlessGuiScope gui;
    const juce::File temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile(juce::String(pg::product::kEnvPrefix) + "plugin-ab-" + juce::String(juce::Time::currentTimeMillis()));
    temp.deleteRecursively();
    pg::projectstore::setDirectoryForTests(temp);

    pg::Processor processor;
    processor.compiler().setFreezing(false);             // the program's own code throughout (no frozen copy)
    processor.compiler().setSelfTesting(false);          // REFINE's refine is the probe's (selfTestNow)
    pg::EditorPort& port = processor.editorPort();
    processor.prepareToPlay(kRate, kBlock);
    Host host{ processor };
    const auto runDraft = [&](const pg::Sources& files, float level) {
        pg::Draft d;
        d.files = files;
        port.setDraft(d);
        port.run(files);
        processor.settle();
        setDial(processor, 0, level);
        processor.poll();
    };
    const std::string project = "AB Test";
    pg::SavedVersion saved;
    std::string why;
    const pg::Sources v1 = program("1.0"), v2 = program("0.5"), current = program("0.25"), elsewhere = program("0.75");
    runDraft(elsewhere, 0.5f);
    P.eq("setup.other", port.saveVersion("AB Other", saved, why) && saved.number == 1 ? 1 : 0, 1);
    runDraft(v1, 0.3f);
    P.eq("setup.v1", port.saveVersion(project, saved, why) && saved.number == 1 ? 1 : 0, 1);
    runDraft(v2, 0.6f);
    P.eq("setup.v2", port.saveVersion(project, saved, why) && saved.number == 2 ? 1 : 0, 1);
    runDraft(current, 0.5f);
    (void)host.play(4);

    // ---- START ---------------------------------------------------------------------------------------------------------
    P.eq("start.refused_missing", !port.startAb(project, 0, 99, why) && contains(why, "keeps no version 99") && !port.ab().on ? 1 : 0, 1);
    const uint64_t compiles = port.statusRevision();
    P.eq("start.ok", port.startAb(project, 0, 1, why) ? 1 : 0, 1);
    pg::AbState st = port.ab();
    P.eq("start.on", st.on && st.project == project ? 1 : 0, 1);
    P.eq("start.sides", st.sides[0].label == "Current" && st.sides[0].version == 0 && st.sides[1].label == "v1"
                            && st.sides[1].version == 1 && st.sides[1].files == v1 ? 1 : 0, 1);
    P.eq("start.a_plays_uncompiled", st.playing == 0 && st.pending < 0 && port.statusRevision() == compiles && !port.compiling() ? 1 : 0, 1);
    P.eq("start.draft_untouched", port.draft().files == current ? 1 : 0, 1);

    // ---- MATCH ---------------------------------------------------------------------------------------------------------
    const bool measured = pump(processor, 60.0, [&] { return !port.ab().measuring; });
    st = port.ab();
    P.eq("match.measured", measured && std::isfinite(st.lufs[0]) && std::isfinite(st.lufs[1]) && st.unmatched.empty() ? 1 : 0, 1);
    P.near("match.b_louder_db", st.lufs[1] - st.lufs[0], 20.0 * std::log10(4.0), 0.1);
    P.near("match.b_trim_db", st.trimDb[1], -20.0 * std::log10(4.0), 0.1);
    P.near("match.a_trim_db", st.trimDb[0], 0.0, 1.0e-6);
    const double levelA = host.level();

    // ---- PLAY ----------------------------------------------------------------------------------------------------------
    const pg::ProjectState before = port.project();
    port.playAb(1);
    P.eq("play.pending", port.ab().pending == 1 ? 1 : 0, 1);
    processor.settle();
    st = port.ab();
    P.eq("play.lands", st.playing == 1 && st.pending < 0 && st.why.empty() ? 1 : 0, 1);
    P.eq("play.running_b", port.running() == v1 ? 1 : 0, 1);
    P.eq("play.draft_untouched", port.draft().files == current ? 1 : 0, 1);
    {
        const pg::ProjectState now = port.project();
        P.eq("play.project_unchanged", now.name == before.name && now.version == before.version && now.edited == before.edited ? 1 : 0, 1);
    }
    {
        const std::string s = statusText(processor);
        P.eq("play.get_status", contains(s, "A/B listening (the user's") && contains(s, "B is version 1 of \"AB Test\"") && contains(s, "B plays")
                                    && contains(s, "a side of the user's A/B listening") ? 1 : 0, 1);
    }

    // ---- LEVEL ---------------------------------------------------------------------------------------------------------
    const double levelB = host.level();
    P.near("level.b_matched_to_a_db", levelB - levelA, 0.0, 0.2);
    {
        // The trim off: B at its own level; on again: a 20 ms ramp down, the sine's period peaks falling, no step.
        port.setAbMatch(false);
        const double loud = host.level();
        P.near("level.b_unmatched_db", loud - levelA, 20.0 * std::log10(4.0), 0.2);
        port.setAbMatch(true);
        const std::vector<float> x = host.play(4);
        std::vector<float> peaks;
        for (std::size_t at = 0; at + 48 <= x.size(); at += 48)
        {
            float m = 0.0f;
            for (std::size_t i = at; i < at + 48; ++i)
                m = std::max(m, std::fabs(x[i]));
            peaks.push_back(m);
        }
        bool falling = true;
        for (std::size_t i = 1; i < peaks.size(); ++i)
            falling = falling && peaks[i] <= peaks[i - 1] + 1.0e-4f;
        P.eq("level.ramp_falls", falling ? 1 : 0, 1);
        P.near("level.ramp_ends_db", 20.0 * std::log10(peaks.back() / peaks.front()), -20.0 * std::log10(4.0), 0.2);
        // half way through 20 ms (period 10) the gain is half way in amplitude (smootherstep's middle), not at an end
        P.in("level.ramp_middle", static_cast<double>(peaks[10] / peaks.front()), 0.45, 0.80);
        float steady = 0.0f, ramp = 0.0f;
        for (std::size_t i = 1; i < x.size(); ++i)
            (i < 48 ? steady : ramp) = std::max(i < 48 ? steady : ramp, std::fabs(x[i] - x[i - 1]));
        P.le("level.no_step", ramp, steady * 1.01f);
    }

    // ---- OWN -----------------------------------------------------------------------------------------------------------
    {
        port.playAb(0);
        processor.settle();
        P.eq("own.a_plays", port.ab().playing == 0 ? 1 : 0, 1);
        setDial(processor, 0, 0.8f);                     // the same dials: a move on A
        processor.poll();
        port.setAbOwnDials(true);
        processor.poll();
        P.near("own.a_as_it_was", dial(processor, 0), 0.5, 1.0e-4);
        port.playAb(1);
        processor.settle();
        P.near("own.b_saved", dial(processor, 0), 0.3, 1.0e-4);
        setDial(processor, 0, 0.4f);
        processor.poll();
        port.playAb(0);
        processor.settle();
        P.near("own.back_on_a", dial(processor, 0), 0.5, 1.0e-4);
        port.playAb(1);
        processor.settle();
        P.near("own.b_kept", dial(processor, 0), 0.4, 1.0e-4);
        setDial(processor, 0, 0.3f);                     // B's saved value, for the measure below
        processor.poll();
        port.playAb(0);
        processor.settle();
        port.playAb(1);
        processor.settle();
        const bool again = pump(processor, 60.0, [&] { return !port.ab().measuring; });
        st = port.ab();
        P.eq("own.measured", again && st.ownDials ? 1 : 0, 1);
        P.near("own.b_louder_db", st.lufs[1] - st.lufs[0], 20.0 * std::log10(2.4), 0.1);
        // A move on B with nothing switched: out of date at once, measured again once the dials rest.
        const uint64_t ran = port.statusRevision();
        setDial(processor, 0, 0.6f);
        processor.poll();
        P.eq("own.move_stale", port.ab().measuring && contains(statusText(processor), "measuring the loudness") ? 1 : 0, 1);
        const bool followed = pump(processor, 60.0, [&] { return !port.ab().measuring; });
        st = port.ab();
        P.eq("own.followed", followed && st.playing == 1 && st.pending < 0 && port.statusRevision() == ran ? 1 : 0, 1);
        P.near("own.followed_db", st.lufs[1] - st.lufs[0], 20.0 * std::log10(4.8), 0.1);
        P.near("own.followed_trim_db", st.trimDb[1], -20.0 * std::log10(4.8), 0.1);
        setDial(processor, 0, 0.3f);                     // back, for KEEP
        processor.poll();
        (void)pump(processor, 60.0, [&] { return !port.ab().measuring; });
    }

    // ---- KEEP ----------------------------------------------------------------------------------------------------------
    {
        const uint64_t revision = port.draftRevision();
        P.eq("keep.ok", port.keepAb(1, why) ? 1 : 0, 1);
        processor.settle();
        P.eq("keep.draft_b", port.draft().files == v1 && port.draftRevision() != revision ? 1 : 0, 1);
        const pg::ProjectState now = port.project();
        P.eq("keep.project", now.name == project && now.version == 1 && !now.edited ? 1 : 0, 1);
        P.eq("keep.off", !port.ab().on && port.ab().ended.empty() ? 1 : 0, 1);
        P.near("keep.b_dial", dial(processor, 0), 0.3, 1.0e-4);
        P.near("keep.untrimmed_db", host.level() - levelA, 20.0 * std::log10(4.0 * 0.3 / 0.5), 0.2);
        P.eq("keep.refused_after", !port.keepAb(0, why) ? 1 : 0, 1);
        P.eq("keep.status_none", contains(statusText(processor), "A/B listening (the user's") ? 0 : 1, 1);
    }

    // ---- END -----------------------------------------------------------------------------------------------------------
    {
        P.eq("end.started", port.startAb(project, 0, 2, why) && port.ab().playing == 0 ? 1 : 0, 1);
        port.playAb(1);
        processor.settle();
        P.eq("end.b_plays", port.running() == v2 ? 1 : 0, 1);
        // Another project's A/B while this one is on: its sides anew, what played before this one began kept.
        P.eq("end.other_project", port.startAb("AB Other", 0, 1, why) && port.ab().project == "AB Other"
                                      && port.ab().sides[1].files == elsewhere ? 1 : 0, 1);
        processor.settle();
        port.endAb();
        processor.settle();
        P.eq("end.before_plays", port.running() == v1 && !port.ab().on ? 1 : 0, 1);
        P.eq("end.draft_untouched", port.draft().files == v1 ? 1 : 0, 1);
    }

    // ---- DROP ----------------------------------------------------------------------------------------------------------
    {
        P.eq("drop.started", port.startAb(project, 0, 2, why) ? 1 : 0, 1);
        port.playAb(1);
        processor.settle();
        const pg::Sources other = program("0.75");
        port.run(other);
        processor.settle();
        const pg::AbState s = port.ab();
        P.eq("drop.ended", !s.on && contains(s.ended, "Another program runs now") ? 1 : 0, 1);
        P.eq("drop.other_plays", port.running() == other ? 1 : 0, 1);
    }

    // ---- CLAUDE --------------------------------------------------------------------------------------------------------
    {
        P.eq("claude.started", port.startAb(project, 0, 2, why) ? 1 : 0, 1);
        port.playAb(1);
        processor.settle();
        const pg::Sources draft = port.draft().files;
        const pg::ChatAgent::McpResult r = processor.chatAgent().mcpCall("run_program", juce::var(new juce::DynamicObject()));
        processor.settle();
        const pg::AbState s = port.ab();
        P.eq("claude.ended", !r.isError && !s.on && contains(s.ended, "Another program runs now") ? 1 : 0, 1);
        P.eq("claude.draft_plays", port.running() == draft ? 1 : 0, 1);
    }

    // The A/B as START has it: A Current (K 0.25), B version 1 (K 1, 12.04 dB over), the same dials, B playing matched.
    const auto beginB = [&](const std::string& name) {
        runDraft(current, 0.5f);
        bool ok = port.startAb(name, 0, 1, why);
        ok = ok && pump(processor, 60.0, [&] { return !port.ab().measuring; });
        port.playAb(1);
        processor.settle();
        ok = ok && port.ab().playing == 1;
        (void)host.play(8);
        return ok;
    };
    const auto overDb = [](float peak, float matched) { return 20.0 * std::log10(std::max(1.0e-9f, peak) / matched); };
    // Never over the matched level by more than 0.5 dB; while an instrument's old voices fade (each at most the matched
    // level) under the new program's (at most it too), their sum by at most 6.02 dB (as on any run).
    const auto judge = [&](const std::string& row, const Host::Loudest& l, float matched) {
        P.le(row + "_db", overDb(l.alone, matched), 0.5);
        if (kInstrument)
            P.le(row + "_overlap_db", overDb(l.overlap, matched), 6.2);
    };

    // ---- SWITCH --------------------------------------------------------------------------------------------------------
    {
        P.eq("switch.begun", beginB(project) ? 1 : 0, 1);
        const float matched = host.loudest(8);
        P.near("switch.matched_db", overDb(matched, 0.125f), 0.0, 0.2);
        // A (untrimmed) and B (12 dB down) in turn: the trim moves up once B is out, down before B comes in.
        port.playAb(0);
        judge("switch.to_a", host.loudestWhileCompiling(30), matched);
        processor.settle();
        port.playAb(1);
        judge("switch.to_b", host.loudestWhileCompiling(30), matched);
        processor.settle();
        port.playAb(0);                                  // A, then B again, within one compile
        port.playAb(1);
        judge("switch.flip", host.loudestWhileCompiling(30), matched);
        processor.settle();
        P.eq("switch.flip_lands", port.ab().playing == 1 && port.ab().pending < 0 && port.running() == v1 ? 1 : 0, 1);
        P.le("switch.flip_after_db", overDb(host.loudest(8), matched), 0.2);
        // B moved to version 2 while it plays: its old program, then the new one at B's trim until measured again.
        P.eq("switch.moved", port.setAbSides(0, 2, why) ? 1 : 0, 1);
        judge("switch.moved", host.loudestWhileCompiling(30), matched);
        const bool remeasured = pump(processor, 60.0, [&] { return !port.ab().measuring; });
        P.eq("switch.moved_lands", remeasured && port.ab().playing == 1 && port.running() == v2 ? 1 : 0, 1);
        P.near("switch.moved_matched_db", overDb(host.loudest(20), matched), 0.0, 0.2);
        // Close while B plays: B keeps its trim until what played before (A's files, untrimmed) lands.
        port.endAb();
        judge("switch.close", host.loudestWhileCompiling(30), matched);
        processor.settle();
        P.eq("switch.closed", !port.ab().on && port.running() == current ? 1 : 0, 1);
        P.near("switch.closed_level_db", overDb(host.loudest(20), matched), 0.0, 0.2);
    }

    // ---- REFINE --------------------------------------------------------------------------------------------------------
    {
        pg::circuits::answers().clearForTests();         // the netlist's configuration unknown: B compiles provisionally
        const pg::Sources withCircuit = program("1.0", true);
        runDraft(withCircuit, 0.5f);
        P.eq("refine.setup", port.saveVersion("AB Circuit", saved, why) && saved.number == 1 ? 1 : 0, 1);
        P.eq("refine.begun", beginB("AB Circuit") && port.running() == withCircuit ? 1 : 0, 1);
        const float matched = host.loudest(8);
        P.near("refine.matched_db", overDb(matched, 0.125f), 0.0, 0.2);
        // B's compile and its refine before poll() sees either: B played again (the newest compile's status unseen).
        port.playAb(0);
        processor.settle();
        port.playAb(1);
        processor.compiler().wait();
        (void)host.play(8);                              // B (provisional) plays
        if (kInstrument)
        {
            host.release = true;                         // a refine waits for an instrument's silence
            (void)host.play(8);
        }
        const bool refined = processor.compiler().selfTestNow();
        if (kInstrument)
            host.noteSent = false;
        P.eq("refine.refined", refined ? 1 : 0, 1);
        P.le("refine.before_poll_db", overDb(host.loudest(20), matched), 0.2);
        P.near("refine.before_poll_level_db", overDb(host.loudest(20), matched), 0.0, 0.2);
        processor.poll();
        const pg::AbState s = port.ab();
        P.eq("refine.lands", s.playing == 1 && s.pending < 0 && port.status().refined ? 1 : 0, 1);
        P.near("refine.after_poll_level_db", overDb(host.loudest(20), matched), 0.0, 0.2);
        port.endAb();
        processor.settle();
    }

    // ---- SESSION -------------------------------------------------------------------------------------------------------
    {
        runDraft(elsewhere, 0.5f);
        juce::MemoryBlock other;
        processor.getStateInformation(other);           // a session of its own: K 0.75, 9.54 dB over Current
        runDraft(current, 0.5f);
        juce::MemoryBlock plain;
        processor.getStateInformation(plain);           // Current's
        P.eq("session.begun", beginB(project) ? 1 : 0, 1);
        const float matched = host.loudest(8);
        port.setAbOwnDials(true);
        processor.settle();                              // B's own dials (version 1's level 0.3)
        P.near("session.b_dial", dial(processor, 0), 0.3, 1.0e-4);
        {
            juce::MemoryBlock saving;
            processor.getStateInformation(saving);
            pg::Processor reopened;
            reopened.setStateInformation(saving.getData(), static_cast<int>(saving.getSize()));
            reopened.poll();
            P.eq("session.saved_before", reopened.editorPort().running() == current && reopened.editorPort().draft().files == current ? 1 : 0, 1);
            P.near("session.saved_before_dial", dial(reopened, 0), 0.5, 1.0e-4);
        }
        processor.setStateInformation(other.getData(), static_cast<int>(other.getSize()));
        processor.poll();
        pg::AbState s = port.ab();
        P.eq("session.ended", !s.on && contains(s.ended, "saved state was loaded") ? 1 : 0, 1);
        P.eq("session.plays", port.running() == elsewhere && port.draft().files == elsewhere ? 1 : 0, 1);
        P.near("session.untrimmed_db", overDb(host.loudest(20), matched), 20.0 * std::log10(3.0), 0.2);
        port.endAb();                                    // nothing: it ended
        processor.settle();
        P.eq("session.close_nothing", port.running() == elsewhere && !port.compiling() ? 1 : 0, 1);
        // Loaded while B is on its way: B never plays over the session's program.
        P.eq("session.begun_again", port.startAb(project, 0, 1, why) && pump(processor, 60.0, [&] { return !port.ab().measuring; }) ? 1 : 0, 1);
        port.playAb(1);
        processor.setStateInformation(plain.getData(), static_cast<int>(plain.getSize()));
        processor.settle();
        (void)host.play(30);
        processor.settle();
        s = port.ab();
        P.eq("session.pending_ended", !s.on && s.pending < 0 && contains(s.ended, "saved state was loaded") ? 1 : 0, 1);
        P.eq("session.pending_plays", port.running() == current ? 1 : 0, 1);
        P.near("session.pending_level_db", overDb(host.loudest(20), matched), 0.0, 0.2);
    }

    // ---- STOP ----------------------------------------------------------------------------------------------------------
    {
        // The compiler's word that the program that plays stopped, and the program before it played again (no poll()).
        const auto stopsAt = [&](float level) {
            setDial(processor, 0, level);
            (void)host.play(4);                          // the dial glides past 0.89: the program stops
            pg::CompileStatus s;
            for (int k = 0; k < 1000 && s.restored.empty(); ++k)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                s = processor.compiler().status();
            }
            return s;
        };
        const pg::Sources stopper = program("0.25", false, true);
        runDraft(stopper, 0.5f);                         // after Current's: the program before it
        P.eq("stop.begun", port.startAb(project, 1, 0, why) && port.ab().playing == 1
                               && pump(processor, 60.0, [&] { return !port.ab().measuring; }) ? 1 : 0, 1);
        P.near("stop.a_trim_db", port.ab().trimDb[0], -20.0 * std::log10(4.0), 0.1);
        (void)host.play(8);
        // B (playing when it began) stops: what plays again is no side's, and the A/B ends.
        pg::CompileStatus s = stopsAt(0.95f);
        P.eq("stop.ended_restored", s.stopped && s.restored == current ? 1 : 0, 1);
        processor.poll();
        st = port.ab();
        P.eq("stop.ended", !st.on && contains(st.ended, "B (Current) stopped: ") && contains(st.ended, "outside an array")
                               && contains(st.ended, "the A/B ended") && port.running() == current ? 1 : 0, 1);
        // Begun again, A played, then B: the program before B is A's (the dial back first: a run carries it).
        setDial(processor, 0, 0.5f);
        processor.poll();
        runDraft(stopper, 0.5f);
        P.eq("stop.begun_again", port.startAb(project, 1, 0, why) && pump(processor, 60.0, [&] { return !port.ab().measuring; }) ? 1 : 0, 1);
        port.playAb(0);
        processor.settle();
        port.playAb(1);
        processor.settle();
        (void)host.play(8);
        P.eq("stop.b_plays", port.ab().playing == 1 && port.running() == stopper ? 1 : 0, 1);
        s = stopsAt(0.95f);
        P.eq("stop.restored_a", s.stopped && s.restored == v1 ? 1 : 0, 1);
        processor.poll();
        st = port.ab();
        P.eq("stop.a_plays", st.on && st.playing == 0 && st.pending < 0 && port.running() == v1 ? 1 : 0, 1);
        P.eq("stop.label", contains(st.why, "B (Current) stopped: ") && contains(st.why, "outside an array") ? 1 : 0, 1);
        {
            const std::string text = statusText(processor);
            P.eq("stop.get_status", contains(text, "; A plays") && !contains(text, "; B plays") && contains(text, "B (Current) stopped: ") ? 1 : 0, 1);
        }
        // A's program played again at A's trim: the dial carried (0.95) times K 1, 12.04 dB down (B's 0 dB: 12 dB over).
        (void)host.play(8);
        P.near("stop.a_trimmed_db", overDb(host.loudest(20), 0.95f * 0.25f), 0.0, 0.2);
        // Measured again at the dial as it is: B stops in its test, and the loudness is not matched.
        const bool remeasured = pump(processor, 60.0, [&] { return !port.ab().measuring; });
        st = port.ab();
        P.eq("stop.measure_unmatched", remeasured && contains(st.unmatched, "B stops in the test") && contains(st.unmatched, "outside an array")
                                           && st.trimDb[0] == 0.0f && st.trimDb[1] == 0.0f ? 1 : 0, 1);
        // B asked for at that dial: it stops in its first blocks and is gone back from, A playing on.
        port.playAb(1);
        (void)host.loudestWhileCompiling(4);
        processor.settle();
        st = port.ab();
        P.eq("stop.first_blocks", st.on && st.playing == 0 && st.pending < 0 && port.running() == v1 && port.status().stopped ? 1 : 0, 1);
        P.eq("stop.first_blocks_label", contains(st.why, "B (Current) stopped as it began: ") && !contains(st.why, "does not compile") ? 1 : 0, 1);
        // B again at a dial it plays at, a run from elsewhere that does not compile, then the dial turned past it: that
        // run's status stays its own, and the A/B says the stop all the same. And that run after the stop, poll() having
        // seen neither: the status is the run's, which says no stop, and the A/B says it.
        for (const bool after : { false, true })
        {
            const std::string row = after ? "stop.before_a_failed_run" : "stop.beside_a_failed_run";
            const auto broken = [&] { processor.compiler().request(pg::singleFile("module")); };
            setDial(processor, 0, 0.5f);
            processor.poll();
            port.playAb(1);
            processor.settle();
            (void)host.play(8);
            const bool plays = port.ab().playing == 1;
            if (!after)
            {
                broken();
                processor.settle();
            }
            const std::string earlier = statusText(processor);
            const std::size_t token = earlier.rfind("Token: ") + 7;
            s = stopsAt(0.95f);
            const bool said = after ? s.stopped : !s.stopped && s.playedStopped != 0;
            if (after)
            {
                broken();
                processor.compiler().wait();
            }
            const pg::CompileStatus newest = port.status();
            processor.poll();
            st = port.ab();
            P.eq(row, plays && said && s.restored == v1 && !newest.ok && !newest.stopped && newest.restored.empty() == after ? 1 : 0, 1);
            P.eq(row + "_a_plays", st.on && st.playing == 0 && st.pending < 0 && port.running() == v1
                                       && contains(st.why, "B (Current) stopped: ") && contains(st.why, "outside an array") ? 1 : 0, 1);
            juce::var since(new juce::DynamicObject());
            since.getDynamicObject()->setProperty("since", juce::String(earlier.substr(token, earlier.find(' ', token) - token)));
            const std::string changes = textOf(processor.chatAgent().mcpCall("get_status", since));
            P.eq(row + "_journalled", contains(changes, "the program stopped (process() went outside an array: ")
                                          && contains(changes, "); the program before plays again") ? 1 : 0, 1);
        }
        setDial(processor, 0, 0.5f);
        processor.poll();
        port.endAb();
        processor.settle();
    }

    // ---- SHARED --------------------------------------------------------------------------------------------------------
    {
        pg::Processor p;
        p.compiler().setFreezing(false);
        p.compiler().setSelfTesting(false);
        pg::EditorPort& ep = p.editorPort();
        p.prepareToPlay(kRate, kBlock);
        Host h{ p };
        const std::string drive = param("drive", "0, 10", "1"), cutoff = param("cutoff", "0, 100", "50"),
                          narrow = param("cutoff", "0, 50", "25"), res = param("res", "0, 100", "10"), air = param("air", "0, 1", "0.5");
        const pg::Sources one = named("one", cutoff + res), two = named("two", res + narrow), now = named("now", drive + cutoff + res + air),
                          stopper = named("stopper", drive + cutoff + res, true);
        const std::string name = "AB Named";
        const auto play = [&](const pg::Sources& files) {
            pg::Draft d;
            d.files = files;
            ep.setDraft(d);
            ep.run(files);
            p.settle();
        };
        const auto side = [&](int k) {
            ep.playAb(k);
            p.settle();
            return ep.ab().playing == k;
        };
        play(one);
        setNamed(p, "cutoff", 11.0f);
        setNamed(p, "res", 22.0f);
        bool ok = ep.saveVersion(name, saved, why) && saved.number == 1;
        play(two);
        ok = ok && ep.saveVersion(name, saved, why) && saved.number == 2;
        play(now);
        setNamed(p, "drive", 7.0f);
        setNamed(p, "cutoff", 80.0f);
        setNamed(p, "res", 30.0f);
        setNamed(p, "air", 0.9f);
        p.poll();
        P.eq("shared.begun", ok && ep.startAb(name, 0, 1, why) && ep.ab().playing == 0 ? 1 : 0, 1);
        P.eq("shared.b_by_name", side(1) && ep.running() == one && dialsAre(p, { { "cutoff", 80 }, { "res", 30 } }) ? 1 : 0, 1);
        {
            juce::MemoryBlock saving;
            p.getStateInformation(saving);
            pg::Processor reopened;
            reopened.setStateInformation(saving.getData(), static_cast<int>(saving.getSize()));
            reopened.poll();
            P.eq("shared.session", reopened.editorPort().running() == now
                                       && dialsAre(reopened, { { "drive", 7 }, { "cutoff", 80 }, { "res", 30 }, { "air", 0.9 } }) ? 1 : 0, 1);
        }
        setNamed(p, "res", 45.0f);                       // moved on B
        ep.playAb(0);
        setNamed(p, "cutoff", 60.0f);                    // ... and while A compiles
        p.settle();
        P.eq("shared.back_on_a", ep.ab().playing == 0
                                     && dialsAre(p, { { "drive", 7 }, { "cutoff", 60 }, { "res", 45 }, { "air", 0.9 } }) ? 1 : 0, 1);
        P.eq("shared.narrow_side", ep.setAbSides(0, 2, why) && side(1) && ep.running() == two
                                       && dialsAre(p, { { "cutoff", 50 }, { "res", 45 } }) ? 1 : 0, 1);
        ep.endAb();
        p.settle();
        P.eq("shared.closed", ep.running() == now && dialsAre(p, { { "drive", 7 }, { "cutoff", 60 }, { "res", 45 }, { "air", 0.9 } }) ? 1 : 0, 1);

        // Current stops as it plays: version 1 plays again, its dials (in other slots) as they were put.
        play(stopper);
        setNamed(p, "drive", 2.0f);
        setNamed(p, "cutoff", 60.0f);
        setNamed(p, "res", 45.0f);
        p.poll();
        ok = ep.startAb(name, 1, 0, why) && side(0) && side(1) && ep.running() == stopper;
        (void)h.play(8);
        setNamed(p, "drive", 9.0f);
        (void)h.play(4);
        for (int k = 0; k < 1000 && p.compiler().status().restored.empty(); ++k)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        p.poll();
        P.eq("shared.stopped_back", ok && ep.ab().on && ep.ab().playing == 0 && ep.running() == one
                                        && dialsAre(p, { { "cutoff", 60 }, { "res", 45 } }) ? 1 : 0, 1);
        ep.endAb();
        p.settle();

        // Kept (each side its own dials) and saved before its compile has landed.
        play(now);
        setNamed(p, "drive", 7.0f);
        setNamed(p, "cutoff", 80.0f);
        setNamed(p, "res", 30.0f);
        setNamed(p, "air", 0.9f);
        p.poll();
        ok = ep.startAb(name, 0, 1, why);
        ep.setAbOwnDials(true);
        ok = ok && ep.keepAb(1, why);
        juce::MemoryBlock window;
        p.getStateInformation(window);
        ok = ok && ep.startSave(name, why);
        p.settle();
        p.settle();
        const std::optional<pg::projectstore::Project> kept = pg::projectstore::load(name);
        bool dialsSaved = kept && kept->latest().number == 3 && kept->latest().files == one && kept->latest().dials.size() == 2;
        for (const pg::projectstore::Dial& d : kept ? kept->latest().dials : std::vector<pg::projectstore::Dial>())
            dialsSaved = dialsSaved && std::fabs(d.value - (d.name == "cutoff" ? 11.0f : 22.0f)) < 1.0e-3f;
        P.eq("shared.kept_saved_at_once", ok && dialsSaved ? 1 : 0, 1);
        P.eq("shared.kept_plays", ep.running() == one && dialsAre(p, { { "cutoff", 11 }, { "res", 22 } }) && !ep.project().dialsEdited ? 1 : 0, 1);
        {
            pg::Processor reopened;
            reopened.setStateInformation(window.getData(), static_cast<int>(window.getSize()));
            reopened.poll();
            P.eq("shared.kept_window_session", reopened.editorPort().running() == now && reopened.editorPort().draft().files == one
                                                   && dialsAre(reopened, { { "drive", 7 }, { "cutoff", 80 }, { "res", 30 }, { "air", 0.9 } }) ? 1 : 0, 1);
        }

        // Another A/B begun before Keep's compile has landed: Current is what was kept, at the dials it will have.
        play(now);
        setNamed(p, "drive", 7.0f);
        setNamed(p, "cutoff", 80.0f);
        setNamed(p, "res", 30.0f);
        p.poll();
        ok = ep.startAb(name, 0, 1, why);
        ep.setAbOwnDials(true);
        ok = ok && ep.keepAb(1, why) && ep.startAb(name, 0, 2, why);
        p.settle();
        P.eq("shared.begun_at_keep", ok && ep.ab().playing == 0 && ep.running() == one && dialsAre(p, { { "cutoff", 11 }, { "res", 22 } }) ? 1 : 0, 1);
        ok = side(1);
        juce::MemoryBlock during;
        p.getStateInformation(during);
        {
            pg::Processor reopened;
            reopened.setStateInformation(during.getData(), static_cast<int>(during.getSize()));
            reopened.poll();
            P.eq("shared.begun_at_keep_session", ok && reopened.editorPort().running() == one
                                                     && dialsAre(reopened, { { "cutoff", 11 }, { "res", 22 } }) ? 1 : 0, 1);
        }
        ep.endAb();
        p.settle();
        P.eq("shared.begun_at_keep_closed", ep.running() == one && dialsAre(p, { { "cutoff", 11 }, { "res", 22 } }) ? 1 : 0, 1);

        // Again, on another version alone: version 1, kept, never plays, as version 2's request takes its place.
        for (const bool own : { false, true })
        {
            const std::string row = own ? "shared.kept_unplayed_own" : "shared.kept_unplayed";
            play(now);
            setNamed(p, "drive", 7.0f);
            setNamed(p, "cutoff", 80.0f);
            setNamed(p, "res", 30.0f);
            p.poll();
            ok = ep.startAb(name, 0, 1, why);
            ep.setAbOwnDials(own);
            ok = ok && ep.keepAb(1, why) && ep.startAb(name, 2, 2, why);
            p.settle();
            ok = ok && ep.ab().playing == 0 && ep.running() == two;
            juce::MemoryBlock unplayed;
            p.getStateInformation(unplayed);
            const std::vector<std::pair<std::string, double>> wanted{ { "cutoff", own ? 11 : 80 }, { "res", own ? 22 : 30 } };
            pg::Processor reopened;
            reopened.setStateInformation(unplayed.getData(), static_cast<int>(unplayed.getSize()));
            reopened.poll();
            P.eq(row + "_session", ok && reopened.editorPort().running() == one && dialsAre(reopened, wanted) ? 1 : 0, 1);
            ep.endAb();
            p.settle();
            P.eq(row + "_closed", ep.running() == one && dialsAre(p, wanted) ? 1 : 0, 1);
        }

        // ---- OVER ----
        const std::string stops = "AB Stops";
        const std::vector<std::pair<std::string, double>> four{ { "drive", 7 }, { "cutoff", 80 }, { "res", 30 }, { "air", 0.9 } };
        const pg::Sources again = named("again", drive + cutoff + res + air), slots = named("slots", res + drive + cutoff, true);
        const auto playNow = [&] {
            play(now);
            setNamed(p, "drive", 7.0f);
            setNamed(p, "cutoff", 80.0f);
            setNamed(p, "res", 30.0f);
            setNamed(p, "air", 0.9f);
            p.poll();
        };
        play(slots);
        ok = ep.saveVersion(stops, saved, why);
        for (const bool own : { false, true })
        {
            const std::string row = own ? "over.own_" : "over.same_";
            playNow();
            ok = ok && ep.startAb(name, 0, 1, why);
            ep.setAbOwnDials(own);
            ok = ok && side(1) && ep.running() == one;
            ep.run(again);
            p.settle();
            P.eq(row + "elsewhere", ok && !ep.ab().on && ep.running() == again && dialsAre(p, four) ? 1 : 0, 1);

            // Neither the stopping version nor version 1 is the program that played before it began.
            playNow();
            ok = ep.startAb(stops, 1, 1, why);
            ep.setAbOwnDials(own);
            p.settle();
            ok = ok && ep.running() == slots;
            setNamed(p, "drive", 2.0f);
            (void)h.play(8);
            setNamed(p, "drive", 9.0f);
            (void)h.play(4);
            for (int k = 0; k < 1000 && p.compiler().status().restored.empty(); ++k)
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            p.poll();
            P.eq(row + "stopped", ok && !ep.ab().on && contains(ep.ab().ended, "stopped: ") && ep.running() == now
                                      && dialsAre(p, { { "drive", own ? 7 : 9 }, { "cutoff", 80 }, { "res", 30 }, { "air", 0.9 } }) ? 1 : 0, 1);

            // Claude's run of the editor's files, on a thread of its own as its calls run, this one the message thread.
            playNow();
            ok = ep.startAb(name, 0, 1, why);
            ep.setAbOwnDials(own);
            ok = ok && side(1);
            pg::ChatAgent::McpResult r;
            std::atomic<bool> done{ false };
            std::thread claude([&] {
                r = p.chatAgent().mcpCall("run_program", juce::var(new juce::DynamicObject()));
                done = true;
            });
            const bool answered = pump(p, 60.0, [&] { return done.load(); });
            claude.join();
            const std::string said = textOf(r);
            std::printf("%s\n", said.substr(0, 600).c_str());
            P.eq(row + "claude", ok && answered && !r.isError && !ep.ab().on && ep.running() == now && dialsAre(p, four) ? 1 : 0, 1);
            P.eq(row + "claude_said", contains(said, "drive: float [0, 10] default 1.00, now 7.00\n")
                                          && contains(said, "cutoff: float [0, 100] default 50.0, now 80.0\n") ? 1 : 0, 1);

            // Kept, and the files run, or a preset applied, before the kept side's compile has landed.
            playNow();
            ok = ep.startAb(name, 0, 1, why);
            ep.setAbOwnDials(own);
            ok = ok && ep.keepAb(1, why);
            const pg::Sources edited = named("edited", air + cutoff + res);
            ep.run(edited);
            p.settle();
            P.eq(row + "kept_then_run", ok && ep.running() == edited
                                            && dialsAre(p, { { "cutoff", own ? 11 : 80 }, { "res", own ? 22 : 30 } }) ? 1 : 0, 1);
            playNow();
            ok = pg::projectstore::savePreset(name, "High", { { "drive", 5.0f }, { "cutoff", 99.0f } }, 1, &why)
                 && ep.startAb(name, 1, 0, why);
            ep.setAbOwnDials(own);
            ok = ok && side(0) && ep.running() == one && ep.keepAb(1, why);
            ok = ok && ep.project().name == name && ep.applyPreset(name, "High", why);
            p.settle();
            P.eq(row + "kept_then_preset", ok && ep.running() == now && ep.project().preset == "High"
                                               && dialsAre(p, { { "drive", 5 }, { "cutoff", 99 }, { "res", 30 }, { "air", 0.9 } }) ? 1 : 0, 1);
        }
        p.releaseResources();
    }

    // ---- FIRST ---------------------------------------------------------------------------------------------------------
    {
        pg::Processor p;
        p.compiler().setFreezing(false);
        p.compiler().setSelfTesting(false);
        pg::EditorPort& ep = p.editorPort();
        p.prepareToPlay(kRate, kBlock);
        Host h{ p };
        const std::string level = param("level", "0, 1", "0.5"), air = param("air", "0, 1", "0.5"), name = "First";
        const pg::Sources now = heard("now", level, "level[i]"), mute = heard("mute", level, "0.0f * level[i]"),
                          lacks = heard("lacks", air, "0.0f * air[i]");
        const auto edit = [&](const pg::Sources& files, float at) {
            ep.setDraft({ files, 0 });
            ep.run(files);
            p.settle();
            setNamed(p, "level", at);
            p.poll();
        };
        edit(lacks, 0.0f);
        bool ok = ep.saveVersion(name, saved, why);              // 1: no level
        edit(now, 0.0f);
        ok = ok && ep.saveVersion(name, saved, why);             // 2: heard at its level, 0
        edit(mute, 1.0f);
        ok = ok && ep.saveVersion(name, saved, why) && saved.number == 3;   // 3: silent, its level 1
        const std::string drive = param("drive", "0, 10", "1");
        const pg::Sources stops = heard("stops", drive, "0.0f", true), its = heard("stops, a level", drive + level, "0.0f * level[i]", true);
        edit(stops, 0.0f);
        ok = ok && ep.saveVersion(name, saved, why);             // 4: silent, no level, stops once its drive passes 8
        edit(its, 1.0f);
        ok = ok && ep.saveVersion(name, saved, why) && saved.number == 5;   // 5: the same with a level, 1
        P.eq("first.saved", ok ? 1 : 0, 1);
        // Side k asked for, or `begin`: its program compiled, 16 blocks with no poll() between, then poll().
        const auto first = [&](const std::function<void()>& begin) {
            (void)h.play(8);
            begin();
            p.compiler().wait();
            const float peak = h.loudest(16);
            p.settle();
            return static_cast<double>(std::max(peak, h.loudest(8)));
        };
        edit(mute, 1.0f);
        ok = ep.startAb(name, 0, 2, why);
        ep.setAbOwnDials(true);
        ep.setAbMatch(false);
        P.le("first.own_dials", first([&] { ep.playAb(1); }), 1e-6);
        ep.endAb();
        p.settle();
        edit(now, 0.0f);
        ok = ok && ep.startAb(name, 0, 1, why);
        ep.setAbMatch(false);
        (void)first([&] { ep.playAb(1); });
        P.le("first.same_dials", first([&] { ep.playAb(0); }), 1e-6);
        ep.endAb();
        p.settle();
        for (const bool other : { true, false })
        {
            edit(now, 0.0f);
            ok = ok && ep.startAb(name, 0, 3, why);
            ep.setAbOwnDials(true);
            ep.setAbMatch(false);
            (void)first([&] { ep.playAb(1); });
            ok = ok && std::fabs(dialNamed(p, "level") - 1.0) < 1e-3;
            P.le(other ? "first.from_elsewhere" : "first.closed",
                 first([&] { other ? ep.run(heard("elsewhere", level, "level[i]")) : ep.endAb(); }), 1e-6);
            ok = ok && !ep.ab().on && std::fabs(dialNamed(p, "level")) < 1e-3;
        }
        // The program that plays stops, its drive turned past 8, and the one before it plays again: its first 16 blocks
        // with no poll() between, then poll().
        const auto again = [&] {
            const uint64_t was = p.engine().playingProgram();
            setNamed(p, "drive", 9.0f);
            float peak = 0.0f;
            const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
            while (p.engine().playingProgram() == was && std::chrono::steady_clock::now() < until)
            {
                peak = std::max(peak, h.loudest(1));
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            ok = ok && p.engine().playingProgram() != was;
            peak = std::max(peak, h.loudest(16));
            p.settle();
            ok = ok && std::fabs(dialNamed(p, "level")) < 1e-3;
            return static_cast<double>(std::max(peak, h.loudest(8)));
        };
        for (const bool own : { false, true })                   // B stops, A plays again: the same dials; each its own
        {
            edit(now, 0.0f);
            ok = ok && ep.startAb(name, 0, own ? 5 : 4, why);
            ep.setAbOwnDials(own);
            ep.setAbMatch(false);
            (void)first([&] { ep.playAb(1); });
            P.le(own ? "first.again_own_dials" : "first.again_same_dials", again(), 1e-6);
            ok = ok && ep.ab().on && ep.ab().playing == 0;
            ep.endAb();
            p.settle();
        }
        edit(now, 0.0f);                                         // A stops, no side's program before it: the A/B ends
        ok = ok && ep.startAb(name, 5, 3, why);
        ep.setAbOwnDials(true);
        ep.setAbMatch(false);
        p.settle();
        (void)h.play(8);
        ok = ok && std::fabs(dialNamed(p, "level") - 1.0) < 1e-3;
        P.le("first.again_no_side", again(), 1e-6);
        ok = ok && !ep.ab().on;
        P.eq("first.sides_played", ok ? 1 : 0, 1);
        p.releaseResources();
    }

    processor.releaseResources();
    pg::projectstore::setDirectoryForTests({});
    temp.deleteRecursively();
    return P.finish();
}
