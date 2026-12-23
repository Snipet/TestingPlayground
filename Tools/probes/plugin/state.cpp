// PROBE name=plugin.state timeout=240
//
// plugin.state: what a session keeps, and what a run does to the dials.
//   ROUND   a processor running a program of two files (the second example, which includes a second file), its
//           first dial moved and its draft edited (another file added, the second tab shown), saved
//           (getStateInformation) and loaded into a fresh processor (setStateInformation): the new one plays the same
//           files (running), has the same draft (files, names, texts and tab), the same dials with the same names and
//           values, and its output is the first's, bit for bit
//   OLD     a session of the version before files (<PROGRAM source draft>) loads as one file each: the program plays,
//           and the draft is the one it saved
//   TIDY    a session with eleven files, names that are not names, and one name twice loads at most kMaxFiles files,
//           each named validly, no name twice, the program's first
//   SIXTEEN a program of sixteen files (kMaxFiles: the program and fifteen it includes) runs, is saved and loaded into a
//           fresh processor that plays it bit for bit with the same draft; a session of twenty files loads the first
//           sixteen; a seventeenth file is refused by write_file and add_library_file, each naming the cap
//   RENAME  RUN with a program whose first parameter has another name moves that dial to the new parameter's
//           default; one whose first parameter keeps its name keeps the dial where it was
//   CARRY   a dial keeps its value in its units across a run whose declarations change (Controls.h's DialCarry), from
//           the new program's first block, before poll() writes it to the host (a processor playing as a host does;
//           its output says what plays): a log dial's range 10 -> 30 keeps 9.68 L, a dial made log with its range
//           widened (100-3000 linear -> 100-50000 log) keeps 626 kg; the effect's crossfade and the instrument's
//           note after its fade play those values, never the old normalised ones (28.84 L, 309 kg); poll() then
//           writes them, each one gesture, run_program saying "size: 9.68 L -> 9.68 L (range changed)" and "mass:
//           626 kg -> 626 kg (range changed, taper changed)", and a run with the same declarations writes nothing.
//           An int whose values have names keeps its name: KEYS CAR PITCH -> KEYS CAR TRUCK PITCH keeps CAR on CAR
//           (1, never TRUCK) and PITCH on PITCH (2 -> 3, "option moved"), the host's text the name. A range that no
//           longer holds a value clamps it (25 L -> 10 L, "clamped"). Two dials that swap places each start at their
//           default, as before, run_program saying where each moved from. The host's automation: a value the host
//           writes after the compile and before poll() plays as it says (the new declarations read it) and stays. Two
//           runs before one poll(): the second carries from the first program's controls (what the values still mean),
//           never from the one between (9.68 L, never 20 L), and only it is written, one gesture a dial. A state load
//           carries nothing and its values are its program's: a run of the same declarations after it writes nothing.
//           A carry writes once: its status applied again (the self-test giving up: a new revision, the same program)
//           leaves a value the host moved back to the one the carry was made from (an undo) as it is
//   BROKEN  a session whose program does not compile (here: a syntax error) leaves the program that played playing (a
//           run that landed just before it, not seen by poll() yet, too: what the plugin has is that run's program),
//           its errors in the status, and the draft the session's; saved again there (and after that program's dials
//           moved, an A/B listened to and closed, and one whose Current, the session's draft, was kept), the session
//           is still the one loaded, its program and its values (the host's and the panel's own), so where it compiles
//           it plays as it was saved; once another program runs, a session keeps that one
//   QUEUED  a RUN still waiting (behind the editor's check) as the host loads a state is of what was open before: taken
//           back, so the session's program plays once all is done, its files running, its dials its own; one asked after
//           the load runs. What a request came to (Compiler::answer): its own status, a later request's that replaced it,
//           none once a state loaded after it, whether it was taken back or had compiled; and run_program, waiting on
//           its own thread as the state loads, says that its program did not stay, never the session's status as its own
//   EMPTY   a session saved without a program (an older version's) plays the first example
//   NAN     a dial saved as NaN loads as 0.5; a host's NaN on a dial is saved as the last good value, which plays, and
//           "nan" typed for a dial of ints is its default, for a parameter the program has no dial on the parameter's
//   CIRCUITS a program with a netlist whose configuration is the self-test's (AutoClipper.h), refined (the tests off,
//           Compiler::selfTestNow), saved: the state keeps the answer (<PROGRAM><CIRCUITS><ANSWER key text/>); loaded
//           into a fresh processor with the store emptied (circuits::Answers::clearForTests), it restores the answer
//           before it compiles, so that compile wants no self-test and says nothing, and it plays the saved
//           processor's bits (half a second, below the freezer's 3 s); an answer that does not read back as this
//           FMinus's (another key, a damaged line) is not restored, and the program plays its provisional configuration;
//           a state asked for again and a version saved plan and generate no netlist (circuits::plans, generations), and
//           keep the same answers, also once the draft's netlist is drawn otherwise (its *@ lines), which no compile or
//           check has seen; with the keys forgotten a state plans the netlist once, however many ways it is drawn
//   PANEL   the panel's own dials (Controls.h's isPanelDial): a program of 40 dials (d1 to d40, each at its number,
//           of 100), the 33rd and the 40th on the left and the right; the host sees 32 parameters, the panel 64 ports,
//           a panel dial's with no host parameter behind it (native: none); run_program lists them, "panel only"; both
//           play their defaults; the 33rd turned through its port (the editor's way) plays at once and writes no host
//           parameter; set_dial sets the 40th; a session keeps all 32 (<PANEL><DIAL slot value/>, the unused too,
//           as the APVTS keeps every <PARAM>; no <PARAM> of them) and a fresh processor loads them; a session from
//           before them (no <PANEL>) plays their defaults; a run that widens the 33rd's range keeps its value in its
//           units (the carry, as a host dial's). An A/B, its sides without their own dials, B a version of 34 dials
//           playing and A the editor's 40 (the 40th at 12): a session saved then plays A in a fresh processor with
//           the 40th at 12, not at its default
//   FILEVIEWS the netlists' views (EditorPort::fileViews: the view, the zoom, the centre, the pinned probes' nodes) kept in
//           the editor's tree (<FILE> children) and read back the same; a file that is no netlist is not kept, nor more
//           than four probes; a state from before them (no <FILE>) loads as it did, with none
//   OPENED  a version opened, a fresh start, and either run again at once, play the dials they bring from their first
//           block, before poll() has written them (silent at theirs, loud at the ones before); one run again as poll()
//           looks ends at the version's dials too, whenever that look comes; a version's dial over a parameter the host
//           wrote a NaN to plays there too, and is written; a fresh start while a host's thread loads a state and the
//           compiler takes a request: none waits for another
//   COMING  a session saved while a version (its .gui's log taper read) or a fresh start still compiles, or has compiled
//           and poll() has not looked, holds that program at the dials it brings; a version that does not compile leaves
//           the session what plays
//   LOADING a state loaded as audio plays: its program plays the state's dials from its first block, wherever a block
//           falls between the program and its values, and the program going out never plays them as its own; saved in the
//           middle of a run's writes (from the host's callbacks), a session never pairs the run's program with the dials
//           of the one before; loaded on another thread as poll() looks, over a version opened just before, with a program
//           that compiles or does not, the dials are the state's; a dial Claude set before the load does not land on it,
//           one set after it does
//   STOPPED a run landed and not seen by poll(), the next one not compiling, or stopping as it begins (poll() looking
//           meanwhile or not): the first one's program, which plays on, is taken, its dials written to the host
//   XML     a state's text read (plugin/StateXml.h) as JUCE reads it, over states of awkward text, cut short and damaged;
//           one nested deep (on a thread with a small stack), with a document type, an entity that names itself or
//           entities of entities, or a comment, is refused, the plugin as it was; the time in proportion to the text
//   TWICE   each element of a state given twice: what is changed after it loads is in the next session
#include "Probe.h"

#include "Audio.h"
#include "AutoClipper.h"
#include "Rig.h"

#include "dsp/Compiler.h"
#include "fminus/Circuits.h"
#include "plugin/ChatAgent.h"
#include "plugin/EditorPort.h"
#include "plugin/Processor.h"
#include "plugin/ProjectStore.h"
#include "plugin/StateXml.h"

#include "Examples.h"
#include "Library.h"
#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr double kFs = 48000.0;
    constexpr bool kInstrument = pg::product::kIsInstrument;

    // Half a second of the processor's output: an effect over noise, an instrument playing middle C.
    probe::Stereo play(pg::Processor& p)
    {
        p.setRateAndBufferSizeDetails(kFs, 256);
        p.prepareToPlay(kFs, 256);
        const std::size_t n = static_cast<std::size_t>(0.5 * kFs);
        probe::Stereo in = kInstrument ? probe::Stereo(n) : probe::noise(n, 0.25);
        for (std::size_t pos = 0; pos < n; pos += 256)
        {
            const int len = static_cast<int>(std::min<std::size_t>(256, n - pos));   // the last block: what is left
            juce::AudioBuffer<float> buffer(2, len);
            for (int i = 0; i < len; ++i)
            {
                buffer.setSample(0, i, in.l[pos + static_cast<std::size_t>(i)]);
                buffer.setSample(1, i, in.r[pos + static_cast<std::size_t>(i)]);
            }
            juce::MidiBuffer midi;
            if (kInstrument && pos == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<uint8_t>(100)), 0);
            p.processBlock(buffer, midi);
            for (int i = 0; i < len; ++i)
            {
                in.l[pos + static_cast<std::size_t>(i)] = buffer.getSample(0, i);
                in.r[pos + static_cast<std::size_t>(i)] = buffer.getSample(1, i);
            }
        }
        return in;
    }

    void runAndSettle(pg::Processor& p, const pg::Sources& files)
    {
        p.editorPort().run(files);
        p.settle();
    }

    void runAndSettle(pg::Processor& p, const std::string& source)
    {
        runAndSettle(p, pg::singleFile(source));
    }

    // The second example, including a file of its own: lib.fm, a function nothing calls.
    pg::Sources twoFiles()
    {
        return { { "program.fm", "#include \"lib.fm\"\n" + std::string(pg::kExamples[1].source) },
                 { "lib.fm", "float twice(float x) { return x * 2.0f; }\n" } };
    }

    // A state's XML with its <PROGRAM> replaced by `program`.
    juce::MemoryBlock withProgram(const juce::MemoryBlock& saved, std::unique_ptr<juce::XmlElement> program)
    {
        std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(),
                                                                                      static_cast<int>(saved.getSize()));
        juce::MemoryBlock out;
        if (xml == nullptr)
            return out;
        if (juce::XmlElement* old = xml->getChildByName("PROGRAM"))
            xml->removeChildElement(old, true);
        xml->addChildElement(program.release());
        juce::AudioProcessor::copyXmlToBinary(*xml, out);
        return out;
    }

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

    // The most files a program may have: the second example including fifteen of its own, each a function.
    pg::Sources sixteenFiles()
    {
        pg::Sources files;
        std::string includes;
        for (int k = 1; k < static_cast<int>(pg::kMaxFiles); ++k)
        {
            const std::string n = "f" + std::to_string(k);
            files.push_back({ n + ".fm", "float " + n + "(float x) { return x + " + std::to_string(k) + ".0f; }\n" });
            includes += "#include \"" + n + ".fm\"\n";
        }
        files.insert(files.begin(), { "program.fm", includes + std::string(pg::kExamples[1].source) });
        return files;
    }

    // CARRY's programs: dials as `params` declares them (each a line), the left channel `left` and the right `right`
    // (expressions of them), and a panel.gui of `gui` (its controls' lines).
    pg::Sources carryProgram(const std::string& params, const std::string& left, const std::string& right, const std::string& gui)
    {
        const std::string body = "        for (int i = 0; i < n; ++i)\n        {\n"
                                 "            left[i] " + std::string(kInstrument ? "+=" : "=") + " " + left + ";\n"
                                 "            right[i] " + std::string(kInstrument ? "+=" : "=") + " " + right + ";\n        }\n";
        const std::string program = kInstrument
            ? "module Voice\n{\n" + params + "    bool held;\n    void start(float n, float v) { held = true; }\n"
                  "    void stop() { held = false; }\n    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                  + body + "        return held;\n    }\n};\n"
            : "module Effect\n{\n" + params + "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                  + body + "    }\n};\n";
        return { { "program.fm", program }, { "panel.gui", "row {\n" + gui + "}\n" } };
    }

    // The floats: size in litres (log, 0.05 to `sizeMax`) and mass in kilograms (100 to `massMax`, log or linear); the
    // left channel size / 100, the right mass / 100000.
    pg::Sources carryFloats(int sizeMax, int massMax, bool massLog)
    {
        return carryProgram("    param float size [[fminus::range(0.05, " + std::to_string(sizeMax) + ")]] [[fminus::default(1)]];\n"
                            "    param float mass [[fminus::range(100, " + std::to_string(massMax) + ")]] [[fminus::default(100)]];\n",
                            "size[i] * 0.01f", "mass[i] * 0.00001f",
                            "    knob size taper=log unit=\"L\"\n    knob mass" + std::string(massLog ? " taper=log" : "") + " unit=\"kg\"\n");
    }

    // Two ints whose values have names (`names`, each a quoted text): drive and gear, the left channel drive / 10, the
    // right gear / 10.
    pg::Sources carryOptions(const std::string& names, int count)
    {
        const std::string range = "[[fminus::range(0, " + std::to_string(count - 1) + ")]]";
        return carryProgram("    param int drive " + range + ";\n    param int gear " + range + ";\n", "drive[0] * 0.1f",
                            "gear[0] * 0.1f", "    buttons drive " + names + "\n    buttons gear " + names + "\n");
    }

    // A processor as a host drives it (48 kHz, blocks of 256; an instrument holding middle C from its first block), its
    // freezer off: what it plays is its program's own code.
    struct HostRig
    {
        pg::Processor p;
        bool noteOn = false;

        HostRig()
        {
            p.compiler().setFreezing(false);
            p.setRateAndBufferSizeDetails(kFs, 256);
            p.prepareToPlay(kFs, 256);
        }

        probe::Stereo render(double seconds)
        {
            const std::size_t n = static_cast<std::size_t>(seconds * kFs);
            probe::Stereo out(n);
            for (std::size_t pos = 0; pos < n; pos += 256)
            {
                const int len = static_cast<int>(std::min<std::size_t>(256, n - pos));
                juce::AudioBuffer<float> buffer(2, len);
                buffer.clear();
                juce::MidiBuffer midi;
                if (kInstrument && !noteOn)
                {
                    midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<uint8_t>(100)), 0);
                    noteOn = true;
                }
                p.processBlock(buffer, midi);
                for (int i = 0; i < len; ++i)
                {
                    out.l[pos + static_cast<std::size_t>(i)] = buffer.getSample(0, i);
                    out.r[pos + static_cast<std::size_t>(i)] = buffer.getSample(1, i);
                }
            }
            return out;
        }

        void set(int slot, float plain) { p.getParameters()[slot]->setValueNotifyingHost(pg::normOf(p.control(slot), plain)); }
        float value(int slot) const { return pg::plainOf(p.control(slot), p.getParameters()[slot]->getValue()); }

        // run_program on `files` (the draft set to them): its result, the compile done, poll() not yet run.
        std::string run(const pg::Sources& files)
        {
            p.editorPort().setDraft({ files, 0 });
            return textOf(p.chatAgent().mcpCall("run_program", juce::var(new juce::DynamicObject())));
        }
    };

    // The editor's RUN of `files` while the host plays, block after block, until the compiler is done with it; with `look`,
    // poll() once as its first block has played: its carry is made, and its status is not out (it waits for the swap to
    // end). Whether that look came, and the longest the Engine went without a block meanwhile, by its own times.
    struct Ran
    {
        bool looked = false;
        double waitedMs = 0.0;
    };
    Ran runPlaying(HostRig& h, const pg::Sources& files, bool look)
    {
        const auto now = [] {
            return static_cast<int64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                            std::chrono::steady_clock::now().time_since_epoch()).count());
        };
        const pg::Engine& engine = h.p.engine();
        pg::Meters m;
        Ran out;
        const uint64_t before = h.p.compiler().status().program;
        const int64_t asked = now();
        h.p.editorPort().run(files);
        for (;;)
        {
            const int64_t ended = std::max(asked, static_cast<int64_t>(engine.lastBlockNs()));
            const bool busy = h.p.compiler().busy();
            if (busy)
                (void)h.render(256.0 / kFs);
            const int64_t next = busy ? static_cast<int64_t>(engine.lastBlockStartNs()) : now();
            out.waitedMs = std::max(out.waitedMs, static_cast<double>(next - ended) * 1.0e-6);
            if (!busy)
                return out;
            if (look && !out.looked && h.p.editorPort().meters(m) && m.program > before && h.p.compiler().busy())
            {
                h.p.poll();
                out.looked = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    // `attempt`, in a rig of its own each time, made again while the Engine went kStarvedMs or more without a block in it
    // (what it returns): a busy machine kept this thread, which plays them, from a core, and the Compiler takes a host
    // that calls none for 20 ms for one that has stopped, so it says how a RUN went before it has played (Compiler.h, "A
    // program that stops"). False when all five were such: each of `rows` is skipped then, saying so.
    bool unstarved(funkgui::test::Probe& P, const std::vector<std::string>& rows, const std::function<double()>& attempt)
    {
        double waited = 0.0;
        for (int k = 0; k < 5; ++k)
        {
            waited = attempt();
            if (waited < probe::kStarvedMs)
                return true;
            std::printf("%s: %.1f ms between two blocks during the RUN: again\n", rows.front().c_str(), waited);
        }
        char why[200];
        std::snprintf(why, sizeof why, "the blocks came %.0f ms or more apart in each of five RUNs (the last %.1f ms; a busy "
                      "machine): the Compiler took the host for stopped", probe::kStarvedMs, waited);
        for (const std::string& row : rows)
            probe::skip(P, row, why);
        return false;
    }

    // PANEL's program: `count` float dials d1 to d<count>, each 0 to `top` at its number, the left d33 / 100 and the
    // right d<count> / 100 (the panel's first own dial and its last here), a panel.gui of those two knobs.
    pg::Sources panelDials(int count, int top = 100)
    {
        std::string params;
        for (int k = 1; k <= count; ++k)
            params += "    param float d" + std::to_string(k) + " [[fminus::range(0, " + std::to_string(top) + ")]] [[fminus::default("
                    + std::to_string(k) + ")]];\n";
        const std::string last = "d" + std::to_string(count);
        return carryProgram(params, "d33[i] * 0.01f", last + "[i] * 0.01f", "    knob d33\n    knob " + last + "\n");
    }

    // The largest distance of x's samples [from, to) from v.
    double offBy(const std::vector<float>& x, std::size_t from, std::size_t to, double v)
    {
        double worst = 0.0;
        for (std::size_t i = from; i < std::min(to, x.size()); ++i)
            worst = std::max(worst, std::fabs(static_cast<double>(x[i]) - v));
        return worst;
    }

    // The host's view of the parameters: each change (its slot) and each gesture's begin and end, counted.
    struct HostView final : juce::AudioProcessorListener
    {
        std::array<int, pg::kMaxControls> changes{}, begins{}, ends{};
        void audioProcessorParameterChanged(juce::AudioProcessor*, int index, float) override
        {
            if (index >= 0 && index < pg::kMaxControls)
                ++changes[static_cast<std::size_t>(index)];
        }
        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override {}
        void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int index) override
        {
            if (index >= 0 && index < pg::kMaxControls)
                ++begins[static_cast<std::size_t>(index)];
        }
        void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int index) override
        {
            if (index >= 0 && index < pg::kMaxControls)
                ++ends[static_cast<std::size_t>(index)];
        }
        int total() const
        {
            int n = 0;
            for (int c : changes)
                n += c;
            return n;
        }
        void reset()
        {
            changes.fill(0);
            begins.fill(0);
            ends.fill(0);
        }
    };

    bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

    // The host's callbacks, each doing `on` (on the thread that makes them).
    struct HostCalls final : juce::AudioProcessorListener
    {
        std::function<void()> on;
        void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override { on(); }
        void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails&) override { on(); }
        void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, int) override { on(); }
        void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int) override { on(); }
    };

    // One dial, level (0 to 1, its default `def`), and `out` from it on both channels; `tag` in a comment.
    pg::Sources levelled(const std::string& out, const std::string& tag, const std::string& def = "0.5")
    {
        pg::Sources files = carryProgram("    param float level [[fminus::range(0, 1)]] [[fminus::default(" + def + ")]];\n", out, out, "");
        files.front().text = "// " + tag + "\n" + files.front().text;
        files.pop_back();
        return files;
    }

    double loudest(const probe::Stereo& x, double fromSeconds = 0.0)
    {
        return offBy(x.l, static_cast<std::size_t>(fromSeconds * kFs), x.l.size(), 0.0);
    }

    // A state's block holding `text`, as copyXmlToBinary makes one.
    juce::MemoryBlock stateOf(const std::string& text)
    {
        juce::MemoryBlock out;
        juce::MemoryOutputStream to(out, false);
        to.writeInt(0x21324356);
        to.writeInt(static_cast<int>(text.size()));
        to.write(text.data(), text.size());
        to.writeByte(0);
        to.flush();
        return out;
    }
    std::string textOfState(const juce::MemoryBlock& b)
    {
        return b.getSize() > 9 ? std::string(static_cast<const char*>(b.getData()) + 8, b.getSize() - 9) : std::string();
    }
    void load(pg::Processor& p, const juce::MemoryBlock& state) { p.setStateInformation(state.getData(), static_cast<int>(state.getSize())); }

    std::string withFirstParam(const std::string& name, double def)
    {
        const std::string param = "    param float " + name + " [[fminus::range(0, 10)]] [[fminus::default(" +
                                  std::to_string(def) + ")]];\n";
        if constexpr (kInstrument)
            return "module Voice\n{\n" + param +
                   "    void start(float n, float v) {}\n"
                   "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n";
        else
            return "module Effect\n{\n" + param + "    void process(float* restrict left, float* restrict right, int n) {}\n};\n";
    }
}

PROBE(plugin, state)
{
    const funkgui::HeadlessGuiScope gui;
    P.ge("examples", static_cast<double>(std::size(pg::kExamples)), 2.0);

    // ROUND
    {
        pg::Processor a;
        runAndSettle(a, twoFiles());
        P.eq("round.runs_two_files", a.editorPort().running() == twoFiles() ? 1 : 0, 1);
        a.getParameters()[0]->setValueNotifyingHost(0.8f);
        pg::Draft draft;
        draft.files = twoFiles();
        draft.files[0].text += "// an edit not run yet\n";
        draft.files.push_back({ "notes.fm", "// a third file\n" });
        draft.active = 1;
        a.editorPort().setDraft(draft);
        juce::MemoryBlock saved;
        a.getStateInformation(saved);

        pg::Processor b;
        b.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        b.poll();
        P.eq("round.same_program", b.editorPort().running() == twoFiles() ? 1 : 0, 1);
        P.eq("round.same_draft", b.editorPort().draft() == draft ? 1 : 0, 1);
        P.eq("round.draft_files", static_cast<int64_t>(b.editorPort().draft().files.size()), 3);
        P.eq("round.draft_tab", b.editorPort().draft().active, 1);
        P.eq("round.same_dial_name", std::string(b.control(0).name) == a.control(0).name ? 1 : 0, 1);
        P.near("round.same_dial_value", static_cast<double>(b.getParameters()[0]->getValue()), 0.8, 1e-6);
        const probe::Stereo oa = play(a), ob = play(b);
        P.eq("round.same_output_bits", probe::sameBits(oa.l, ob.l) && probe::sameBits(oa.r, ob.r) ? 1 : 0, 1);
    }

    // SIXTEEN
    {
        const pg::Sources files = sixteenFiles();
        P.eq("sixteen.files", static_cast<int64_t>(files.size()), static_cast<int64_t>(pg::kMaxFiles));
        P.eq("sixteen.the_cap", static_cast<int64_t>(pg::kMaxFiles), 16);
        pg::Processor a;
        runAndSettle(a, files);
        P.eq("sixteen.runs", a.editorPort().running() == files && a.editorPort().status().ok ? 1 : 0, 1);
        a.editorPort().setDraft({ files, 15 });
        juce::MemoryBlock saved;
        a.getStateInformation(saved);
        pg::Processor b;
        b.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        b.poll();
        P.eq("sixteen.loads_the_program", b.editorPort().running() == files ? 1 : 0, 1);
        P.eq("sixteen.loads_the_draft", b.editorPort().draft() == pg::Draft{ files, 15 } ? 1 : 0, 1);
        const probe::Stereo oa = play(a), ob = play(b);
        P.eq("sixteen.same_output_bits", probe::sameBits(oa.l, ob.l) && probe::sameBits(oa.r, ob.r) ? 1 : 0, 1);

        // A session of twenty files (a later build's, or crafted): the first sixteen.
        auto program = std::make_unique<juce::XmlElement>("PROGRAM");
        auto* run = program->createNewChildElement("RUN");
        auto* first = run->createNewChildElement("FILE");
        first->setAttribute("name", "program.fm");
        first->setAttribute("text", juce::String::fromUTF8(pg::kExamples[0].source));
        auto* draft = program->createNewChildElement("DRAFT");
        for (int k = 0; k < 20; ++k)
        {
            auto* f = draft->createNewChildElement("FILE");
            f->setAttribute("name", k == 0 ? juce::String("program.fm") : "g" + juce::String(k) + ".fm");
            f->setAttribute("text", "// file " + juce::String(k) + "\n");
        }
        const juce::MemoryBlock twenty = withProgram(saved, std::move(program));
        pg::Processor c;
        c.setStateInformation(twenty.getData(), static_cast<int>(twenty.getSize()));
        c.poll();
        const pg::Draft cut = c.editorPort().draft();
        P.eq("sixteen.twenty_load_sixteen", static_cast<int64_t>(cut.files.size()), static_cast<int64_t>(pg::kMaxFiles));
        P.eq("sixteen.twenty_the_first", cut.files.size() == pg::kMaxFiles && cut.files.back().name == "g15.fm" ? 1 : 0, 1);

        // The seventeenth: refused, the cap named.
        const pg::ChatAgent::McpResult w = a.chatAgent().mcpCall("write_file", object({ { "name", "f16.fm" },
                                                                                       { "content", "// one more\n" } }));
        std::printf("write_file of a seventeenth: %s\n", textOf(w).c_str());
        P.eq("sixteen.write_refused", w.isError && textOf(w).find("at most 16 files") != std::string::npos ? 1 : 0, 1);
        const pg::ChatAgent::McpResult l = a.chatAgent().mcpCall("add_library_file", object({ { "name", pg::kLibrary[0].name } }));
        std::printf("add_library_file of a seventeenth: %s\n", textOf(l).c_str());
        P.eq("sixteen.library_refused", l.isError && textOf(l).find("at most 16 files") != std::string::npos ? 1 : 0, 1);
        P.eq("sixteen.still_sixteen", static_cast<int64_t>(a.editorPort().draft().files.size()), 16);
    }

    // RENAME
    {
        pg::Processor p;
        runAndSettle(p, withFirstParam("alpha", 2.0));
        P.near("rename.default", static_cast<double>(p.getParameters()[0]->getValue()), 0.2, 1e-6);
        p.getParameters()[0]->setValueNotifyingHost(0.7f);
        runAndSettle(p, withFirstParam("alpha", 5.0));          // the same name: the dial stays
        P.near("rename.same_name_keeps", static_cast<double>(p.getParameters()[0]->getValue()), 0.7, 1e-6);
        runAndSettle(p, withFirstParam("beta", 3.0));           // another name: its default
        P.near("rename.new_name_default", static_cast<double>(p.getParameters()[0]->getValue()), 0.3, 1e-6);
        P.eq("rename.host_name", p.getParameters()[0]->getName(100) == "1 beta" ? 1 : 0, 1);
    }

    // CARRY
    {
        // The floats: size 9.68 L (log, to 10) and mass 626 kg (linear, to 3000), then a run that widens size's range
        // to 30 and makes mass log to 50000. The old normalised values would play 28.84 L and 309 kg.
        HostRig h;
        const std::string first = h.run(carryFloats(10, 3000, false));
        h.p.poll();
        P.eq("carry.first_runs", h.p.editorPort().status().ok && pg::Control(h.p.control(0)).taper == pg::ControlTaper::log ? 1 : 0, 1);
        if (!h.p.editorPort().status().ok)
            std::printf("%s\n", first.c_str());
        h.set(0, 9.68f);
        h.set(1, 626.0f);
        h.render(0.1);
        const probe::Stereo before = h.render(0.02);
        P.near("carry.before_size", static_cast<double>(before.l.back()) * 100.0, 9.68, 1e-3);
        P.near("carry.before_mass", static_cast<double>(before.r.back()) * 1e5, 626.0, 0.01);
        HostView view;
        h.p.addListener(&view);
        const std::string ran = h.run(carryFloats(30, 50000, true));
        std::printf("run_program:\n%s\n", ran.c_str());
        const probe::Stereo window = h.render(0.06);                 // the new program plays; poll() has not run
        const std::size_t settled = static_cast<std::size_t>(0.03 * kFs);   // past the effect's crossfade, the voice's fade
        P.eq("carry.window_no_writes", view.total(), 0);
        if constexpr (kInstrument)
            P.le("carry.window_size_never_remapped", offBy(window.l, settled, window.l.size(), 0.0968), 1e-5);
        else
            P.le("carry.window_size_never_remapped", offBy(window.l, 0, window.l.size(), 0.0968), 1e-5);   // the crossfade too
        P.le("carry.window_mass", offBy(window.r, settled, window.r.size(), 0.00626) * 1e5, 0.01);
        h.p.poll();
        P.eq("carry.size_one_gesture", view.changes[0] == 1 && view.begins[0] == 1 && view.ends[0] == 1 ? 1 : 0, 1);
        P.eq("carry.mass_one_gesture", view.changes[1] == 1 && view.begins[1] == 1 && view.ends[1] == 1 ? 1 : 0, 1);
        P.eq("carry.nothing_else_written", view.total(), 2);
        P.near("carry.host_size", static_cast<double>(h.value(0)), 9.68, 1e-3);
        P.near("carry.host_mass", static_cast<double>(h.value(1)), 626.0, 0.01);
        const probe::Stereo after = h.render(0.05);
        P.le("carry.after_size", offBy(after.l, 0, after.l.size(), 0.0968), 1e-5);
        P.le("carry.after_mass", offBy(after.r, 0, after.r.size(), 0.00626) * 1e5, 0.01);
        P.eq("carry.report_size", has(ran, "size: 9.68 L -> 9.68 L (range changed)") ? 1 : 0, 1);
        P.eq("carry.report_mass", has(ran, "mass: 626 kg -> 626 kg (range changed, taper changed)") ? 1 : 0, 1);
        P.eq("carry.report_dial_lines", has(ran, ", now 9.68 L\n") && has(ran, ", now 626 kg\n") ? 1 : 0, 1);

        // The same declarations again: nothing written, no report.
        view.reset();
        const std::string same = h.run(carryFloats(30, 50000, true));
        h.p.poll();
        P.eq("carry.same_writes_nothing", view.total(), 0);
        P.eq("carry.same_no_report", !has(same, "What the new declarations did") ? 1 : 0, 1);

        // A range that no longer holds the value: 25 L to a range of 10, clamped; mass back to linear, 626 kg kept. And
        // the host's automation: size written by the host after the compile and before poll() plays as written (the
        // new declarations read it) and stays.
        h.set(0, 25.0f);
        h.render(0.05);
        const std::string clamped = h.run(carryFloats(10, 3000, false));
        std::printf("run_program:\n%s\n", clamped.c_str());
        h.p.getParameters()[1]->setValueNotifyingHost(0.5f);            // the host's automation, on mass
        const probe::Stereo moved = h.render(0.06);
        P.le("carry.clamped_plays", offBy(moved.l, settled, moved.l.size(), 0.10), 1e-5);
        P.le("carry.automation_plays", offBy(moved.r, settled, moved.r.size(), (100.0 + 0.5 * 2900.0) * 1e-5) * 1e5, 0.05);
        h.p.poll();
        P.near("carry.clamped_host", static_cast<double>(h.value(0)), 10.0, 1e-4);
        P.near("carry.automation_stays", static_cast<double>(h.p.getParameters()[1]->getValue()), 0.5, 1e-7);
        P.eq("carry.report_clamped", has(clamped, "size: 25.0 L -> 10.0 L (range changed, clamped)") ? 1 : 0, 1);
        h.p.removeListener(&view);
    }
    {
        // Ints with names: drive on CAR and gear on PITCH, then TRUCK inserted before PITCH. The old normalised values
        // would play TRUCK (2) for drive.
        HostRig h;
        h.run(carryOptions("\"KEYS\" \"CAR\" \"PITCH\"", 3));
        h.p.poll();
        h.set(0, 1.0f);
        h.set(1, 2.0f);
        h.render(0.1);
        const std::string ran = h.run(carryOptions("\"KEYS\" \"CAR\" \"TRUCK\" \"PITCH\"", 4));
        std::printf("run_program:\n%s\n", ran.c_str());
        const probe::Stereo window = h.render(0.06);
        const std::size_t settled = static_cast<std::size_t>(0.03 * kFs);
        if constexpr (kInstrument)
            P.le("carry.option_car_never_truck", offBy(window.l, settled, window.l.size(), 0.1), 1e-6);
        else
            P.le("carry.option_car_never_truck", offBy(window.l, 0, window.l.size(), 0.1), 1e-6);
        P.le("carry.option_pitch_moved", offBy(window.r, settled, window.r.size(), 0.3), 1e-6);
        h.p.poll();
        P.near("carry.option_car_host", static_cast<double>(h.value(0)), 1.0, 0.0);
        P.near("carry.option_pitch_host", static_cast<double>(h.value(1)), 3.0, 0.0);
        P.eq("carry.option_text", h.p.getParameters()[0]->getCurrentValueAsText() == "CAR"
                                      && h.p.getParameters()[1]->getCurrentValueAsText() == "PITCH" ? 1 : 0, 1);
        P.eq("carry.report_option_moved", has(ran, "gear: PITCH -> PITCH (option moved)") ? 1 : 0, 1);
        P.eq("carry.report_options_changed", has(ran, "drive: CAR -> CAR (options changed)") ? 1 : 0, 1);
    }
    {
        // Two dials that swap places: each at its default, as before.
        HostRig h;
        const auto two = [](const char* a, double da, const char* b, double db) {
            return carryProgram(std::string("    param float ") + a + " [[fminus::range(0, 10)]] [[fminus::default(" + std::to_string(da) + ")]];\n"
                                + "    param float " + b + " [[fminus::range(0, 10)]] [[fminus::default(" + std::to_string(db) + ")]];\n",
                                std::string(a) + "[i] * 0.01f", std::string(b) + "[i] * 0.01f", "");
        };
        h.run(two("alpha", 2.0, "beta", 3.0));
        h.p.poll();
        h.set(0, 7.0f);
        h.set(1, 8.0f);
        h.render(0.05);
        const std::string ran = h.run(two("beta", 3.0, "alpha", 2.0));
        std::printf("run_program:\n%s\n", ran.c_str());
        const probe::Stereo window = h.render(0.06);
        const std::size_t settled = static_cast<std::size_t>(0.03 * kFs);
        P.le("carry.reorder_plays_defaults", std::max(offBy(window.l, settled, window.l.size(), 0.03),
                                                      offBy(window.r, settled, window.r.size(), 0.02)), 1e-6);
        h.p.poll();
        P.near("carry.reorder_beta_default", static_cast<double>(h.value(0)), 3.0, 1e-5);
        P.near("carry.reorder_alpha_default", static_cast<double>(h.value(1)), 2.0, 1e-5);
        P.eq("carry.report_moved", has(ran, "alpha: 7.00 -> 2.00 (moved from dial 1 to 2: its default)") ? 1 : 0, 1);
    }
    {
        // Two runs before one poll(): the second's carry is made from what the host's values still mean (the first
        // program's controls), never from the program between, and only it is written. size 9.68 L (to 10), then to 30,
        // then to 20: carried from the program between, 9.68 L would read as 28.84 L and clamp to 20 L (mass 309 kg).
        HostRig h;
        h.run(carryFloats(10, 3000, false));
        h.p.poll();
        h.set(0, 9.68f);
        h.set(1, 626.0f);
        h.render(0.05);
        HostView view;
        h.p.addListener(&view);
        h.run(carryFloats(30, 50000, true));
        h.render(0.05);
        const std::string ran = h.run(carryFloats(20, 20000, true));
        std::printf("run_program (the second before poll):\n%s\n", ran.c_str());
        const probe::Stereo window = h.render(0.06);
        const std::size_t settled = static_cast<std::size_t>(0.03 * kFs);
        P.eq("carry.twice_window_no_writes", view.total(), 0);
        if constexpr (kInstrument)
            P.le("carry.twice_window_size", offBy(window.l, settled, window.l.size(), 0.0968), 1e-5);
        else
            P.le("carry.twice_window_size", offBy(window.l, 0, window.l.size(), 0.0968), 1e-5);   // the crossfade too
        P.le("carry.twice_window_mass", offBy(window.r, settled, window.r.size(), 0.00626) * 1e5, 0.01);
        h.p.poll();
        P.eq("carry.twice_one_gesture_each", view.changes[0] == 1 && view.begins[0] == 1 && view.ends[0] == 1 && view.changes[1] == 1
                                                 && view.begins[1] == 1 && view.ends[1] == 1 && view.total() == 2 ? 1 : 0, 1);
        P.near("carry.twice_host_size", static_cast<double>(h.value(0)), 9.68, 1e-3);
        P.near("carry.twice_host_mass", static_cast<double>(h.value(1)), 626.0, 0.01);
        P.eq("carry.twice_report", has(ran, "size: 9.68 L -> 9.68 L (range changed)\n") && has(ran, "mass: 626 kg -> 626 kg (range changed)\n")
                                       ? 1 : 0, 1);
        h.p.removeListener(&view);
    }
    {
        // A state load carries nothing, and its values are its program's from then on: a run of the same declarations
        // after it writes nothing and keeps 9.68 L and 626 kg (carried from the program the processor started with,
        // Init, whose dials have other names, both would start at their defaults, 1 L and 100 kg).
        juce::MemoryBlock saved;
        {
            HostRig a;
            a.run(carryFloats(10, 3000, false));
            a.p.poll();
            a.set(0, 9.68f);
            a.set(1, 626.0f);
            a.p.getStateInformation(saved);
        }
        HostRig h;
        h.p.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        h.p.poll();
        P.eq("carry.load_values", std::fabs(h.value(0) - 9.68f) < 1e-3f && std::fabs(h.value(1) - 626.0f) < 0.01f ? 1 : 0, 1);
        HostView view;
        h.p.addListener(&view);
        const std::string ran = h.run(carryFloats(10, 3000, false));
        const probe::Stereo window = h.render(0.06);
        const std::size_t settled = static_cast<std::size_t>(0.03 * kFs);
        P.le("carry.load_run_plays_size", offBy(window.l, settled, window.l.size(), 0.0968), 1e-5);
        P.le("carry.load_run_plays_mass", offBy(window.r, settled, window.r.size(), 0.00626) * 1e5, 0.01);
        h.p.poll();
        P.eq("carry.load_run_writes_nothing", view.total(), 0);
        P.near("carry.load_run_size", static_cast<double>(h.value(0)), 9.68, 1e-3);
        P.near("carry.load_run_mass", static_cast<double>(h.value(1)), 626.0, 0.01);
        P.eq("carry.load_run_unchanged", has(ran, "Its dials: unchanged") && !has(ran, "What the new declarations did") ? 1 : 0, 1);
        h.p.removeListener(&view);
    }
    {
        // A carry writes once: its status applied again (a new revision of the same program: the self-test's notes,
        // here a test that gives up) leaves a value moved back since where it is (an undo in the host, or its
        // automation, back on the value the carry was made from), never writing the carry over it again.
        pg::circuits::Answers& store = pg::circuits::answers();
        store.clearForTests();
        const auto clipped = [](pg::Sources files) {
            files.front().text = "#include \"clipper.cir\"\n" + files.front().text;
            files.push_back({ "clipper.cir", probe::kAutoClipper });
            return files;
        };
        HostRig h;
        h.p.compiler().setSelfTesting(false);
        h.p.compiler().setSelfTestBudget(1);                     // its test stops before its references: no answer
        h.run(clipped(carryFloats(10, 3000, false)));
        h.p.poll();
        h.set(0, 9.68f);
        h.render(0.05);
        const float fromNorm = h.p.getParameters()[0]->getValue();
        h.run(clipped(carryFloats(30, 50000, true)));
        h.p.poll();                                              // the carry written: 9.68 L in the range to 30
        const bool written = h.p.getParameters()[0]->getValue() != fromNorm && std::fabs(h.value(0) - 9.68f) < 1e-3f;
        h.p.getParameters()[0]->setValueNotifyingHost(fromNorm); // the host's undo
        const pg::CompileStatus before = h.p.editorPort().status();
        HostView view;
        h.p.addListener(&view);
        const bool refined = h.p.compiler().selfTestNow();
        const pg::CompileStatus after = h.p.editorPort().status();
        h.p.poll();
        std::printf("carry once: refined %d, revisions %llu -> %llu, notes: %s", refined ? 1 : 0,
                    static_cast<unsigned long long>(before.revision), static_cast<unsigned long long>(after.revision), after.notes.c_str());
        P.eq("carry.once_written", written ? 1 : 0, 1);
        P.eq("carry.once_applied_again", before.ok && has(before.notes, "provisional: ") && !refined && after.ok
                                             && after.revision == before.revision + 1 && after.program == before.program
                                             && after.carry.ticket == before.carry.ticket ? 1 : 0, 1);
        P.eq("carry.once_undo_stands", view.total() == 0 && h.p.getParameters()[0]->getValue() == fromNorm ? 1 : 0, 1);
        h.p.removeListener(&view);
        store.clearForTests();
    }

    // BROKEN
    {
        pg::Processor a;
        juce::MemoryBlock saved;
        a.editorPort().setDraft({ pg::singleFile("draft of a broken one"), 0 });
        a.getStateInformation(saved);
        // The saved state with its program's text replaced by one that does not compile.
        std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(),
                                                                                      static_cast<int>(saved.getSize()));
        P.eq("broken.state_parses", xml != nullptr ? 1 : 0, 1);
        if (xml != nullptr)
        {
            juce::XmlElement* file = nullptr;
            if (juce::XmlElement* program = xml->getChildByName("PROGRAM"))
                if (juce::XmlElement* run = program->getChildByName("RUN"))
                    file = run->getChildByName("FILE");
            P.eq("broken.state_has_file", file != nullptr ? 1 : 0, 1);
            if (file != nullptr)
                file->setAttribute("text", "module {");
            juce::MemoryBlock broken;
            juce::AudioProcessor::copyXmlToBinary(*xml, broken);
            pg::Processor b;
            runAndSettle(b, pg::kExamples[1].source);
            b.setStateInformation(broken.getData(), static_cast<int>(broken.getSize()));
            b.poll();
            const pg::CompileStatus s = b.editorPort().status();
            P.eq("broken.not_ok", s.ok ? 0 : 1, 1);
            P.eq("broken.errors", s.errors.empty() ? 0 : 1, 1);
            P.eq("broken.previous_plays", b.editorPort().running() == pg::singleFile(pg::kExamples[1].source) ? 1 : 0, 1);
            P.eq("broken.draft", b.editorPort().draft().files == pg::singleFile("draft of a broken one") ? 1 : 0, 1);
            // A run that landed before the state, which poll() had not seen: it plays on, and is what the plugin has.
            pg::Processor c;
            c.editorPort().run(twoFiles());
            c.compiler().wait();
            const pg::CompileStatus ran = c.editorPort().status();
            c.setStateInformation(broken.getData(), static_cast<int>(broken.getSize()));
            c.poll();
            P.eq("broken.run_unseen_plays", ran.ok && !c.editorPort().status().ok && c.editorPort().program() == ran.program
                                                && c.editorPort().running() == twoFiles() ? 1 : 0, 1);
        }
    }

    // BROKEN, saved again: panelDials(40), its first dial at 70 and its 40th at 12, loaded where its program does not
    // compile (a word no FMinus knows before its module, as a newer build's might be), saved there, and opened where it
    // does (the word taken out).
    {
        const auto words = [](juce::MemoryBlock& state, const juce::String& from, const juce::String& to) {
            std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
            juce::XmlElement* program = xml != nullptr ? xml->getChildByName("PROGRAM") : nullptr;
            int n = 0;
            for (const char* tag : { "RUN", "DRAFT" })
                if (juce::XmlElement* files = program != nullptr ? program->getChildByName(tag) : nullptr)
                    if (juce::XmlElement* file = files->getChildByName("FILE"))
                    {
                        const juce::String text = file->getStringAttribute("text");
                        n += text.contains(from) ? 1 : 0;
                        file->setAttribute("text", text.replace(from, to));
                    }
            state.reset();
            if (xml != nullptr)
                juce::AudioProcessor::copyXmlToBinary(*xml, state);
            return n;
        };
        const juce::String known = kInstrument ? "module Voice" : "module Effect", unknown = "future " + known;
        const auto load = [](pg::Processor& p, const juce::MemoryBlock& state) {
            p.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
            p.poll();
        };
        const auto opensAsSaved = [&](juce::MemoryBlock state) {
            const int texts = words(state, unknown, known);
            HostRig c;
            load(c.p, state);
            const double first = static_cast<double>(c.value(0));
            const double last = static_cast<double>(pg::plainOf(c.p.control(39), c.p.ports()[39]->value01()));
            std::printf("broken, saved again: %d texts the session's, d1 %.3f, d40 %.3f\n", texts, first, last);
            return texts == 2 && c.p.editorPort().running() == panelDials(40) && std::fabs(first - 70.0) < 1e-3 && std::fabs(last - 12.0) < 1e-3;
        };
        const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile(juce::String(pg::product::kEnvPrefix) + "state-broken-" + juce::String(juce::Time::currentTimeMillis()));
        dir.deleteRecursively();
        pg::projectstore::setDirectoryForTests(dir);
        juce::MemoryBlock session, again;
        {
            HostRig a;
            (void)a.run(panelDials(40));
            a.p.poll();
            a.set(0, 70.0f);
            a.p.ports()[39]->setValue01(0.12f);
            a.p.getStateInformation(session);
        }
        P.eq("broken.unknown_word", words(session, known, unknown), 2);
        HostRig b;
        load(b.p, session);
        P.eq("broken.again_not_ok", b.p.editorPort().status().ok ? 0 : 1, 1);
        b.p.getStateInformation(again);
        P.eq("broken.saved_again", opensAsSaved(again) ? 1 : 0, 1);
        // The program that plays instead has a dial moved, and an A/B is listened to and closed: nothing kept.
        b.p.ports()[0]->setValue01(0.25f);
        std::string why;
        pg::EditorPort& port = b.p.editorPort();
        const bool stored = pg::projectstore::saveVersion("Broken AB", twoFiles(), 0, {}, {}, {}, nullptr, &why).has_value();
        bool heard = stored && port.startAb("Broken AB", 0, 1, why);
        port.playAb(1);
        b.p.settle();
        heard = heard && port.ab().playing == 1 && port.running() == twoFiles();
        juce::MemoryBlock during;
        b.p.getStateInformation(during);
        port.endAb();
        b.p.settle();
        juce::MemoryBlock closed;
        b.p.getStateInformation(closed);
        P.eq("broken.ab_heard", heard ? 1 : 0, 1);
        P.eq("broken.saved_in_ab", opensAsSaved(during) ? 1 : 0, 1);
        P.eq("broken.saved_after_ab", opensAsSaved(closed) ? 1 : 0, 1);
        // Another, and Current kept, which is the session's own draft: it does not compile, so the side heard plays on.
        heard = port.startAb("Broken AB", 0, 1, why);
        port.playAb(1);
        b.p.settle();
        heard = heard && port.running() == twoFiles() && port.keepAb(0, why);
        b.p.settle();
        juce::MemoryBlock kept;
        b.p.getStateInformation(kept);
        P.eq("broken.current_kept", heard && !port.ab().on && !port.status().ok && port.running() == twoFiles() ? 1 : 0, 1);
        P.eq("broken.saved_after_keep", opensAsSaved(kept) ? 1 : 0, 1);
        // Another program runs: a session keeps that one.
        runAndSettle(b.p, twoFiles());
        juce::MemoryBlock ran;
        b.p.getStateInformation(ran);
        pg::Processor d;
        load(d, ran);
        P.eq("broken.then_a_run", d.editorPort().running() == twoFiles() ? 1 : 0, 1);
        pg::projectstore::setDirectoryForTests({});
        dir.deleteRecursively();
    }

    // QUEUED
    {
        const pg::Sources session = carryFloats(10, 3000, false), older = carryFloats(30, 50000, true);
        juce::MemoryBlock saved;
        {
            pg::Processor a;
            a.editorPort().setDraft({ session, 0 });
            runAndSettle(a, session);
            a.getParameters()[0]->setValueNotifyingHost(0.75f);
            a.getStateInformation(saved);
        }
        // A check long enough for the RUN to be waiting still as the state loads (when it is not, the RUN has compiled
        // before the session's program, and the row says nothing): a few tries, all of which must hold.
        std::string functions;
        for (int k = 0; k < 400; ++k)
            functions += "float f" + std::to_string(k) + "(float x) { return x * " + std::to_string(k) + ".5f + sinf(x); }\n";
        const std::string checked = pg::kExamples[1].source + functions;
        constexpr int kTries = 4;
        int plays = 0, dials = 0;
        bool later = false;
        for (int k = 0; k < kTries; ++k)
        {
            pg::Processor p;
            p.editorPort().check(pg::singleFile(checked));
            std::this_thread::sleep_for(std::chrono::milliseconds(10));       // the compiler's thread takes the check
            p.editorPort().run(older);
            p.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
            p.settle();
            const pg::CompileStatus s = p.editorPort().status();
            plays += s.ok && s.sources == session && p.editorPort().running() == session ? 1 : 0;
            dials += p.getParameters()[0]->getValue() == 0.75f ? 1 : 0;
            if (k == kTries - 1)
            {
                runAndSettle(p, older);
                later = p.editorPort().status().ok && p.editorPort().running() == older;
            }
        }
        P.eq("queued.session_plays", plays, kTries);
        P.eq("queued.session_dials", dials, kTries);
        P.eq("queued.later_run_runs", later ? 1 : 0, 1);

        // What each request came to.
        {
            pg::Processor p;
            pg::Compiler& c = p.compiler();
            const uint64_t ran = c.request(older);
            const pg::CompileStatus own = c.answer(ran);
            const uint64_t replaced = c.request(session), last = c.request(older);
            const pg::CompileStatus newer = c.answer(replaced);
            (void)c.compileNow(session, false);
            P.eq("queued.answer_own", own.ok && own.request == ran && own.sources == older ? 1 : 0, 1);
            P.eq("queued.answer_later", newer.ok && newer.request >= replaced && newer.request <= last ? 1 : 0, 1);
            P.eq("queued.answer_played_over", static_cast<int64_t>(c.answer(last).request), 0);
            c.check(pg::singleFile(checked));
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            const uint64_t back = c.request(older);
            const bool took = c.withdraw();
            const pg::CompileStatus loaded = c.compileNow(session, false);
            std::printf("a request %s, then compileNow's %llu: its answer is request %llu's\n", took ? "taken back" : "compiled already",
                        static_cast<unsigned long long>(loaded.request), static_cast<unsigned long long>(c.answer(back).request));
            P.eq("queued.answer_taken_back", loaded.ok && c.status().request == loaded.request ? static_cast<int64_t>(c.answer(back).request) : -1, 0);
        }

        // Claude's run_program waits (behind a check again, its program as long, so that it is still on its way when the
        // load comes to its own compile) on a thread of its own as the state loads. A try whose run had ended before the
        // load says nothing and is made again.
        pg::Sources slow = older;
        slow.front().text += functions;
        int waited = 0, saysSo = 0;
        for (int k = 0; k < 20 && waited < 2; ++k)
        {
            pg::Processor p;
            p.editorPort().setDraft({ slow, 0 });
            p.editorPort().check(pg::singleFile(checked));
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            std::string told;
            std::atomic<bool> done{ false };
            std::thread worker([&] {
                const pg::ChatAgent::McpResult r = p.chatAgent().mcpCall("run_program", object({}));
                told = (r.isError ? "error: " : "") + textOf(r);
                done.store(true);
            });
            while (!p.compiler().busy() && !done.load())
                std::this_thread::sleep_for(std::chrono::microseconds(100));
            const bool ended = done.load();
            p.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
            worker.join();
            p.settle();
            std::printf("run_program as a state loads%s: %s\n", ended ? " (it had ended)" : "", told.substr(0, 120).c_str());
            if (ended)
                continue;
            ++waited;
            saysSo += told.rfind("error: ", 0) == 0 && told.find("It did not stay: the host loaded a saved state") != std::string::npos
                              && p.editorPort().running() == session ? 1 : 0;
        }
        P.eq("queued.run_program_waited", waited, 2);
        P.eq("queued.run_program_says", saysSo, waited);
    }

    // OLD
    {
        pg::Processor a;
        juce::MemoryBlock saved;
        a.getStateInformation(saved);
        auto program = std::make_unique<juce::XmlElement>("PROGRAM");
        program->setAttribute("source", juce::String::fromUTF8(pg::kExamples[1].source));
        program->setAttribute("draft", "// the old draft\n");
        const juce::MemoryBlock old = withProgram(saved, std::move(program));
        pg::Processor b;
        b.setStateInformation(old.getData(), static_cast<int>(old.getSize()));
        b.poll();
        P.eq("old.plays_its_program", b.editorPort().running() == pg::singleFile(pg::kExamples[1].source) ? 1 : 0, 1);
        P.eq("old.its_draft", b.editorPort().draft().files == pg::singleFile("// the old draft\n") ? 1 : 0, 1);
    }

    // TIDY
    {
        pg::Processor a;
        juce::MemoryBlock saved;
        a.getStateInformation(saved);
        auto program = std::make_unique<juce::XmlElement>("PROGRAM");
        program->setAttribute("active", 99);
        auto* run = program->createNewChildElement("RUN");
        auto* file = run->createNewChildElement("FILE");
        file->setAttribute("name", "program.fm");
        file->setAttribute("text", juce::String::fromUTF8(pg::kExamples[0].source));
        auto* draft = program->createNewChildElement("DRAFT");
        const char* names[] = { "../program", "a.fm", "a.fm", "", ".hidden", "b c", "c.fm", "d.fm", "e.fm", "f.fm",
                                "g.fm" };
        for (const char* n : names)
        {
            auto* f = draft->createNewChildElement("FILE");
            f->setAttribute("name", n);
            f->setAttribute("text", "// text\n");
        }
        const juce::MemoryBlock crafted = withProgram(saved, std::move(program));
        pg::Processor b;
        b.setStateInformation(crafted.getData(), static_cast<int>(crafted.getSize()));
        b.poll();
        const pg::Draft d = b.editorPort().draft();
        P.le("tidy.at_most_max", static_cast<double>(d.files.size()), static_cast<double>(pg::kMaxFiles));
        int valid = 0, unique = 0;
        for (std::size_t i = 0; i < d.files.size(); ++i)
        {
            valid += pg::validFileName(d.files[i].name) ? 1 : 0;
            int same = 0;
            for (const pg::SourceFile& g : d.files)
                same += g.name == d.files[i].name ? 1 : 0;
            unique += same == 1 ? 1 : 0;
            std::printf("  tidy file %zu: %s\n", i, d.files[i].name.c_str());
        }
        P.eq("tidy.names_valid", valid, static_cast<int64_t>(d.files.size()));
        P.eq("tidy.names_unique", unique, static_cast<int64_t>(d.files.size()));
        P.eq("tidy.program_first", d.files.empty() ? 0 : (d.files[0].name == pg::kProgramName ? 1 : 0), 1);
        P.in("tidy.tab_in_range", static_cast<double>(d.active), 0.0, static_cast<double>(d.files.size()) - 1.0);
        P.eq("tidy.plays", b.editorPort().running() == pg::singleFile(pg::kExamples[0].source) ? 1 : 0, 1);
    }

    // EMPTY and NAN
    {
        juce::ValueTree state{ "PARAMETERS" };
        juce::ValueTree p1{ "PARAM" };
        p1.setProperty("id", "p1", nullptr);
        p1.setProperty("value", std::numeric_limits<double>::quiet_NaN(), nullptr);
        state.appendChild(p1, nullptr);
        juce::MemoryBlock block;
        juce::AudioProcessor::copyXmlToBinary(*state.createXml(), block);
        pg::Processor p;
        runAndSettle(p, pg::kExamples[1].source);
        p.setStateInformation(block.getData(), static_cast<int>(block.getSize()));
        p.poll();
        P.eq("empty.first_example", p.editorPort().running() == pg::singleFile(pg::kExamples[0].source) ? 1 : 0, 1);
        P.near("nan.half", static_cast<double>(p.getParameters()[0]->getValue()), 0.5, 1e-6);
    }

    // CIRCUITS
    {
        pg::circuits::Answers& store = pg::circuits::answers();
        store.clearForTests();
        const pg::Sources files = { { pg::kProgramName, probe::clipperProgram("clipper.cir", "Clipper", false) },
                                    { "clipper.cir", probe::kAutoClipper } };
        const std::vector<std::string> keys = pg::circuits::keysOf(files);
        const std::string key = keys.empty() ? std::string() : keys.front();
        pg::Processor a;
        a.compiler().setSelfTesting(false);
        runAndSettle(a, files);
        const pg::CompileStatus provisional = a.editorPort().status();
        const bool refined = a.compiler().selfTestNow();
        a.settle();
        const std::string answer = store.find(key).value_or("");
        std::printf("circuits: provisional: %s; refined %d: %s", provisional.notes.c_str(), refined ? 1 : 0,
                    a.editorPort().status().notes.c_str());
        P.eq("circuits.refined", provisional.ok && !provisional.notes.empty() && refined && a.editorPort().status().ok && !answer.empty()
                                     ? 1 : 0, 1);
        juce::MemoryBlock saved;
        a.getStateInformation(saved);
        const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(),
                                                                                            static_cast<int>(saved.getSize()));
        const juce::XmlElement* program = xml != nullptr ? xml->getChildByName("PROGRAM") : nullptr;
        const juce::XmlElement* kept = program != nullptr ? program->getChildByName("CIRCUITS") : nullptr;
        const juce::XmlElement* one = kept != nullptr ? kept->getChildByName("ANSWER") : nullptr;
        P.eq("circuits.saved", kept != nullptr && kept->getNumChildElements() == 1 && one != nullptr
                                   && one->getStringAttribute("key").toStdString() == key
                                   && one->getStringAttribute("text").toStdString() == answer ? 1 : 0, 1);

        // The keys are the compiles': a state asked for and a version saved plan no netlist again (a second each for a
        // large one, on the host's message thread).
        {
            const uint64_t plans = pg::circuits::plans(), generations = pg::circuits::generations();
            juce::MemoryBlock again;
            a.getStateInformation(again);
            pg::SavedVersion version;
            std::string why;
            a.editorPort().setDraft({ files, 0 });
            const bool added = a.editorPort().saveVersion("Clipper", version, why);
            const std::optional<pg::projectstore::Project> project = pg::projectstore::load("Clipper");
            std::printf("circuits: a state and a version: %d planned, %d generated%s%s\n", static_cast<int>(pg::circuits::plans() - plans),
                        static_cast<int>(pg::circuits::generations() - generations), why.empty() ? "" : ": ", why.c_str());
            P.eq("circuits.state_plans_nothing", static_cast<int64_t>(pg::circuits::plans() - plans + pg::circuits::generations() - generations), 0);
            P.eq("circuits.state_again_same", again == saved ? 1 : 0, 1);
            P.eq("circuits.version_keeps_answer", added && project && project->versions.size() == 1 && project->versions[0].circuits.size() == 1
                                                      && project->versions[0].circuits[0].key == key
                                                      && project->versions[0].circuits[0].text == answer ? 1 : 0, 1);
            // The draft drawn otherwise since (a gesture in the Schematic view, which asks for no check): the same key.
            pg::Sources drawn = files;
            drawn[1].text += "*@ schematic 1\n*@ part R1 8 4\n";
            a.editorPort().setDraft({ drawn, 0 });
            const uint64_t still = pg::circuits::plans();
            juce::MemoryBlock redrawn;
            a.getStateInformation(redrawn);
            const bool more = a.editorPort().saveVersion("Clipper", version, why);
            const std::optional<pg::projectstore::Project> both = pg::projectstore::load("Clipper");
            P.eq("circuits.drawing_plans_nothing", static_cast<int64_t>(pg::circuits::plans() - still), 0);
            P.eq("circuits.drawing_keeps_answer", more && both && both->versions.size() == 2 && both->versions[1].files == drawn
                                                      && both->versions[1].circuits.size() == 1 && both->versions[1].circuits[0].text == answer ? 1 : 0, 1);
            // Forgotten, it is planned once more, for the program and the draft, one netlist drawn otherwise.
            pg::circuits::forgetForTests();
            const uint64_t before = pg::circuits::plans();
            juce::MemoryBlock third;
            a.getStateInformation(third);
            P.eq("circuits.state_planned_once", static_cast<int64_t>(pg::circuits::plans() - before), 1);
        }

        store.clearForTests();
        pg::Processor b;
        b.compiler().setSelfTesting(false);
        b.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        b.poll();
        const pg::CompileStatus s = b.editorPort().status();
        std::printf("circuits: loaded: %s%s\n", s.errors.c_str(), s.notes.empty() ? "no messages" : s.notes.c_str());
        P.eq("circuits.restored", store.find(key) == answer ? 1 : 0, 1);
        P.eq("circuits.no_job_no_note", s.ok && s.notes.empty() && !b.compiler().selfTesting() && b.editorPort().running() == files
                                            ? 1 : 0, 1);
        const probe::Stereo oa = play(a), ob = play(b);
        P.eq("circuits.same_bits", probe::sameBits(oa.l, ob.l) && probe::sameBits(oa.r, ob.r) && probe::rmsDb(oa.l, 0, oa.size()) > -80.0
                                       ? 1 : 0, 1);

        // An answer that is not this key's (or not an answer) is not restored: the provisional configuration plays.
        std::unique_ptr<juce::XmlElement> other = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
        if (juce::XmlElement* p = other != nullptr ? other->getChildByName("PROGRAM") : nullptr)
            if (juce::XmlElement* c = p->getChildByName("CIRCUITS"))
                if (juce::XmlElement* x = c->getChildByName("ANSWER"))
                {
                    x->setAttribute("key", "0123456789abcdef");
                    auto* damaged = c->createNewChildElement("ANSWER");
                    damaged->setAttribute("key", juce::String(key));
                    damaged->setAttribute("text", "fminus-circuit-choice 99 nonsense");
                }
        juce::MemoryBlock crafted;
        if (other != nullptr)
            juce::AudioProcessor::copyXmlToBinary(*other, crafted);
        store.clearForTests();
        pg::Processor c;
        c.compiler().setSelfTesting(false);
        c.setStateInformation(crafted.getData(), static_cast<int>(crafted.getSize()));
        c.poll();
        P.eq("circuits.foreign_not_restored", store.size() == 0 && c.editorPort().status().ok
                                                  && c.editorPort().status().notes == provisional.notes && c.compiler().selfTesting()
                                                  ? 1 : 0, 1);
        store.clearForTests();
    }

    // PANEL
    {
        constexpr int first = pg::kHostControls, last = 39;      // d33 and d40
        HostRig h;
        const std::string ran = h.run(panelDials(40));
        h.p.poll();
        std::printf("PANEL: run_program:\n%s\n", ran.c_str());
        P.eq("panel.runs", h.p.editorPort().status().ok && h.p.control(first).used && h.p.control(last).used ? 1 : 0, 1);
        P.eq("panel.host_sees_32", static_cast<int64_t>(h.p.getParameters().size()), pg::kHostControls);
        P.eq("panel.ports", h.p.ports().size() == static_cast<std::size_t>(pg::kMaxControls)
                                && h.p.ports()[first]->native() == nullptr && h.p.ports()[first - 1]->native() != nullptr ? 1 : 0, 1);
        {
            // Each dial a line ("33 d33: float [0, 100] default 33.0, now 33.0, panel only"): the host's without the mark.
            int marked = 0;
            for (std::size_t at = ran.find("panel only"); at != std::string::npos; at = ran.find("panel only", at + 1))
                ++marked;
            const std::size_t d32 = ran.find("32 d32: "), d33 = ran.find("33 d33: ");
            P.eq("panel.listed_panel_only", marked == 8 && d32 != std::string::npos && d33 != std::string::npos
                                                && ran.find("panel only", d32) > d33 ? 1 : 0, 1);
        }
        h.render(0.05);
        probe::Stereo out = h.render(0.02);
        P.near("panel.default_first", static_cast<double>(out.l.back()), 0.33, 1e-5);
        P.near("panel.default_last", static_cast<double>(out.r.back()), 0.40, 1e-5);
        // The editor's way: a gesture on the dial's port. No host parameter is written.
        HostView view;
        h.p.addListener(&view);
        funkgui::ParamPort& port = *h.p.ports()[first];
        port.beginGesture();
        port.setValue01(pg::normOf(h.p.control(first), 70.0f));
        port.endGesture();
        h.render(0.05);
        out = h.render(0.02);
        P.near("panel.port_plays", static_cast<double>(out.l.back()), 0.70, 1e-5);
        P.eq("panel.port_no_host_write", view.total(), 0);
        // Claude's set_dial.
        const std::string set = textOf(h.p.chatAgent().mcpCall("set_dial", object({ { "name", "d40" }, { "value", 12.0 } })));
        h.p.poll();
        h.render(0.05);
        out = h.render(0.02);
        std::printf("PANEL: set_dial: %s\n", set.c_str());
        P.near("panel.set_dial_plays", static_cast<double>(out.r.back()), 0.12, 1e-5);
        P.eq("panel.set_dial_no_host_write", view.total(), 0);
        h.p.removeListener(&view);
        // The session: kept beside the host's parameters, and loaded.
        juce::MemoryBlock saved;
        h.p.getStateInformation(saved);
        std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
        const juce::XmlElement* panel = xml != nullptr ? xml->getChildByName("PANEL") : nullptr;
        int kept = 0;
        uint64_t slots = 0;
        bool firstKept = false;
        for (const juce::XmlElement* d = panel != nullptr ? panel->getFirstChildElement() : nullptr; d != nullptr; d = d->getNextElement())
        {
            ++kept;
            if (const int slot = d->getIntAttribute("slot", -1); pg::isPanelDial(slot))
                slots |= pg::slotBit(slot);
            firstKept = firstKept || (d->getIntAttribute("slot") == first && std::fabs(d->getDoubleAttribute("value")
                                                                                       - pg::normOf(h.p.control(first), 70.0f)) < 1e-6);
        }
        bool paramOf = false;
        for (const juce::XmlElement* c = xml != nullptr ? xml->getFirstChildElement() : nullptr; c != nullptr; c = c->getNextElement())
            paramOf = paramOf || (c->hasTagName("PARAM") && c->getStringAttribute("id") == "p" + juce::String(first + 1));
        // Every one of the 32, as the APVTS keeps every <PARAM>: the 8 the program uses and the 24 it does not.
        P.eq("panel.state_kept", panel != nullptr && kept == pg::kPanelControls && slots == ~(pg::slotBit(pg::kHostControls) - 1u)
                                     && firstKept && !paramOf ? 1 : 0, 1);
        {
            HostRig b;
            b.p.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
            b.p.poll();
            b.render(0.05);
            const probe::Stereo loaded = b.render(0.02);
            P.near("panel.state_loads_first", static_cast<double>(loaded.l.back()), 0.70, 1e-5);
            P.near("panel.state_loads_last", static_cast<double>(loaded.r.back()), 0.12, 1e-5);
        }
        {
            if (xml != nullptr)
                if (juce::XmlElement* p = xml->getChildByName("PANEL"))
                    xml->removeChildElement(p, true);
            juce::MemoryBlock older;
            if (xml != nullptr)
                juce::AudioProcessor::copyXmlToBinary(*xml, older);
            HostRig c;
            c.p.setStateInformation(older.getData(), static_cast<int>(older.getSize()));
            c.p.poll();
            c.render(0.05);
            const probe::Stereo loaded = c.render(0.02);
            P.near("panel.older_state_defaults_first", static_cast<double>(loaded.l.back()), 0.33, 1e-5);
            P.near("panel.older_state_defaults_last", static_cast<double>(loaded.r.back()), 0.40, 1e-5);
        }
        // A run that widens every range to 200: d33 keeps 70 (the carry), at its new turn.
        const std::string wider = h.run(panelDials(40, 200));
        h.p.poll();
        h.render(0.08);
        out = h.render(0.02);
        P.near("panel.carry_keeps_units", static_cast<double>(out.l.back()), 0.70, 1e-5);
        P.near("panel.carry_new_turn", static_cast<double>(h.p.ports()[first]->value01()), 0.35, 1e-6);
    }
    {
        // An A/B whose sides have no dials of their own, its B a version of 34 dials (d35 to d40 unused while it
        // plays), A the editor's 40 with d40 at 12: a session saved while B plays keeps A's files and every panel dial,
        // so a fresh processor plays A with d40 at 12, as a host dial in that case keeps its value, not at its default.
        const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile(juce::String(pg::product::kEnvPrefix) + "state-probe-" + juce::String(juce::Time::currentTimeMillis()));
        dir.deleteRecursively();
        pg::projectstore::setDirectoryForTests(dir);
        {
            HostRig a;
            pg::EditorPort& port = a.p.editorPort();
            (void)a.run(panelDials(34));
            a.p.poll();
            pg::SavedVersion version;
            std::string why;
            P.eq("panel.ab_version", port.saveVersion("Panel AB", version, why) && version.number == 1 ? 1 : 0, 1);
            (void)a.run(panelDials(40));
            a.p.poll();
            (void)textOf(a.p.chatAgent().mcpCall("set_dial", object({ { "name", "d40" }, { "value", 12.0 } })));
            a.p.poll();
            a.render(0.05);
            const bool begun = port.startAb("Panel AB", 0, 1, why);
            port.playAb(1);
            a.p.settle();
            for (int k = 0; k < 3000 && (port.ab().playing != 1 || port.ab().measuring); ++k)
            {
                a.p.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
            a.render(0.05);
            P.eq("panel.ab_b_plays", begun && port.ab().on && port.ab().playing == 1 && !port.ab().ownDials
                                         && a.p.control(33).used && !a.p.control(39).used ? 1 : 0, 1);
            juce::MemoryBlock during;
            a.p.getStateInformation(during);
            HostRig b;
            b.p.setStateInformation(during.getData(), static_cast<int>(during.getSize()));
            b.p.poll();
            b.render(0.05);
            const probe::Stereo loaded = b.render(0.02);
            P.eq("panel.ab_session_a", b.p.control(39).used ? 1 : 0, 1);
            P.near("panel.ab_session_keeps_unused", static_cast<double>(loaded.r.back()), 0.12, 1e-5);
            port.endAb();
            a.p.settle();
        }
        pg::projectstore::setDirectoryForTests({});
        dir.deleteRecursively();
    }

    // FILEVIEWS
    {
        pg::Processor a;
        P.eq("fileviews.none_at_first", static_cast<int64_t>(a.editorPort().fileViews().size()), 0);
        pg::FileView pedal;
        pedal.file = "pedal.cir";
        pedal.schematic = true;
        pedal.zoom = 1.5f;
        pedal.x = 12.25f;
        pedal.y = -3.5f;
        pedal.probes = { "n1", "vout" };
        pg::FileView tone;
        tone.file = "tone.cir";
        tone.zoom = 0.75f;
        pg::FileView notNetlist;
        notNetlist.file = "program.fm";                  // a view only a netlist has: not kept
        pg::FileView manyProbes = pedal;
        manyProbes.file = "many.cir";
        manyProbes.probes = { "a", "b", "c", "d", "e", "f" };
        a.editorPort().setFileViews({ pedal, tone, notNetlist, manyProbes });
        juce::MemoryBlock saved;
        a.getStateInformation(saved);
        pg::Processor b;
        b.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
        const std::vector<pg::FileView> views = b.editorPort().fileViews();
        P.eq("fileviews.count", static_cast<int64_t>(views.size()), 3);
        P.eq("fileviews.round_trip", views.size() == 3 && views[0] == pedal && views[1] == tone ? 1 : 0, 1);
        P.eq("fileviews.probes_capped", views.size() == 3 && views[2].probes.size() == pg::kMaxFileProbes ? 1 : 0, 1);
        // a state from before them: the same state loads, with none
        std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
        bool had = false;
        if (juce::XmlElement* editor = xml != nullptr ? xml->getChildByName("EDITOR") : nullptr)
            for (juce::XmlElement* f = editor->getChildByName("FILE"); f != nullptr; f = editor->getChildByName("FILE"))
            {
                editor->removeChildElement(f, true);
                had = true;
            }
        P.eq("fileviews.in_the_editor_tree", had ? 1 : 0, 1);
        juce::MemoryBlock older;
        if (xml != nullptr)
            juce::AudioProcessor::copyXmlToBinary(*xml, older);
        pg::Processor c;
        c.setStateInformation(older.getData(), static_cast<int>(older.getSize()));
        c.poll();
        P.eq("fileviews.older_state_none", c.editorPort().fileViews().empty() ? 1 : 0, 1);
        P.eq("fileviews.older_state_loads", c.editorPort().draft() == b.editorPort().draft() ? 1 : 0, 1);
    }

    // OPENED, COMING
    {
        const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile(juce::String(pg::product::kEnvPrefix) + "state-opened-" + juce::String(juce::Time::currentTimeMillis()));
        dir.deleteRecursively();
        pg::projectstore::setDirectoryForTests(dir);
        const pg::Sources quiet = levelled("level[i]", "quiet"), loud = levelled("0.0f * level[i]", "before"),
                          fresh = levelled("level[i]", "fresh", "0"), floats = carryFloats(10, 3000, false);
        pg::SavedVersion saved;
        std::string why;
        {
            HostRig a;
            a.run(quiet);
            a.p.poll();
            a.set(0, 0.0f);
            const bool one = a.p.editorPort().saveVersion("Opened", saved, why);
            a.run(floats);
            a.p.poll();
            a.set(0, 9.68f);
            a.set(1, 626.0f);
            const bool two = a.p.editorPort().saveVersion("Opened", saved, why);
            a.p.editorPort().setDraft({ pg::singleFile("no program"), 0 });
            const bool three = a.p.editorPort().saveVersion("Opened", saved, why);
            a.run(carryProgram("    param float level [[fminus::range(0, 1)]];\n    param float gain [[fminus::range(0, 1)]];\n",
                               "gain[i]", "gain[i]", ""));
            a.p.poll();
            a.set(0, 0.0f);
            a.set(1, 0.0f);
            P.eq("opened.saved", one && two && three && a.p.editorPort().saveVersion("Opened", saved, why) && saved.number == 4 ? 1 : 0, 1);
        }
        // `loud` playing with its dial at 1, then what `begin` asks for: what plays before poll() has looked, the fade of
        // the program before (an instrument's voices) left out, and the dial once it has.
        const auto firstBlocks = [&](const char* what, const std::function<void(HostRig&)>& begin) {
            HostRig h;
            h.run(loud);
            h.p.poll();
            h.set(0, 1.0f);
            h.render(0.05);
            begin(h);
            h.p.compiler().wait();
            const double before = loudest(h.render(0.06));
            h.p.poll();
            const double after = loudest(h.render(0.05));
            double dial = 0.0;                                   // the farthest from 0 (a NaN: none)
            for (const int c : { 0, 1 })
                if (const float v = h.value(c); h.p.control(c).used)
                    dial = std::max(dial, std::isfinite(v) ? std::fabs(static_cast<double>(v)) : 1.0e9);
            std::printf("opened, %s: %.6f before poll(), %.6f after, the dial at %.3f\n", what, before, after, dial);
            return std::max({ before, after, dial });
        };
        P.le("opened.version", firstBlocks("a version", [&](HostRig& h) { (void)h.p.editorPort().openProject("Opened", 1, why); }), 1e-6);
        P.le("opened.afresh", firstBlocks("a fresh start", [&](HostRig& h) { h.p.editorPort().startAfresh(fresh, "a probe"); }), 1e-6);
        P.le("opened.run_at_once", firstBlocks("a version run again", [&](HostRig& h) {
                 (void)h.p.editorPort().openProject("Opened", 1, why);
                 h.run(levelled("level[i]", "quiet, edited"));
             }), 1e-6);
        // A version's dial on a parameter `loud` leaves unused, where the host has written a NaN.
        P.le("opened.over_a_nan", firstBlocks("a version over a NaN", [&](HostRig& h) {
                 h.p.getParameters()[1]->setValueNotifyingHost(std::numeric_limits<float>::quiet_NaN());
                 h.p.poll();
                 h.render(0.02);
                 (void)h.p.editorPort().openProject("Opened", 4, why);
             }), 1e-6);
        // Run again, poll() looking while the second program waits for its first blocks (its carry made from the values of
        // the program before the version): the version's dials end in the units of the program that plays.
        {
            bool all = false;
            if (unstarved(P, { "opened.looked_at_between" }, [&] {
                    HostRig h;
                    h.run(loud);
                    h.p.poll();
                    h.render(0.05);
                    (void)h.p.editorPort().openProject("Opened", 2, why);
                    h.p.compiler().wait();
                    const Ran ran = runPlaying(h, carryFloats(30, 50000, true), true);
                    h.p.settle();
                    std::printf("opened, looked at between: size %.4f, mass %.3f\n", static_cast<double>(h.value(0)), static_cast<double>(h.value(1)));
                    all = ran.looked && std::fabs(h.value(0) - 9.68f) < 1e-3f && std::fabs(h.value(1) - 626.0f) < 0.01f;
                    return ran.waitedMs;
                }))
                P.eq("opened.looked_at_between", all ? 1 : 0, 1);
        }
        // A fresh start while a host's thread loads a state (its samples on their way to the compiler, which is taking a
        // request): whoever holds the compiler, as a carrier does, still reads the program that plays.
        {
            pg::Processor p;
            p.compiler().setFreezing(false);
            runAndSettle(p, loud);
            juce::MemoryBlock state;
            p.getStateInformation(state);
            std::atomic<bool> held{ false }, read{ false };
            bool meanwhile = false;
            std::thread host, reader;
            std::thread asker([&] {
                (void)p.compiler().request(loud, false, [&](uint64_t) {
                    host = std::thread([&] { load(p, state); });
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    held.store(true);
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    reader = std::thread([&] {
                        (void)p.control(0);
                        read.store(true);
                    });
                    const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                    while (!read.load() && std::chrono::steady_clock::now() < until)
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    meanwhile = read.load();
                });
            });
            while (!held.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            p.editorPort().startAfresh(fresh, "a probe");
            asker.join();
            host.join();
            reader.join();
            p.settle();
            P.eq("opened.afresh_beside_a_load", meanwhile ? 1 : 0, 1);
        }

        // COMING
        const auto opens = [](const juce::MemoryBlock& state, const pg::Sources& files, float first) {
            pg::Processor b;
            load(b, state);
            b.poll();
            const float v = pg::plainOf(b.control(0), b.getParameters()[0]->getValue());
            std::printf("coming: opened again it plays %s, its first dial at %.4f\n",
                        b.editorPort().running() == files ? "that program" : "another", static_cast<double>(v));
            return b.editorPort().running() == files && std::fabs(v - first) < 1e-3f ? 1 : 0;
        };
        {
            HostRig h;
            h.run(loud);
            h.p.poll();
            h.set(0, 1.0f);
            juce::MemoryBlock atOnce, landed, taken;
            (void)h.p.editorPort().openProject("Opened", 2, why);
            h.p.getStateInformation(atOnce);
            h.p.compiler().wait();
            h.p.getStateInformation(landed);
            h.p.poll();
            h.p.getStateInformation(taken);
            P.eq("coming.version_at_once", opens(atOnce, floats, 9.68f), 1);
            P.eq("coming.version_landed", opens(landed, floats, 9.68f), 1);
            P.eq("coming.version_taken", opens(taken, floats, 9.68f), 1);
            h.p.editorPort().startAfresh(levelled("level[i]", "example", "0.25"), "a probe");
            h.p.getStateInformation(atOnce);
            h.p.settle();
            P.eq("coming.afresh_at_once", opens(atOnce, levelled("level[i]", "example", "0.25"), 0.25f), 1);
            (void)h.p.editorPort().openProject("Opened", 3, why);
            h.p.settle();
            h.p.getStateInformation(taken);
            P.eq("coming.broken_keeps_what_plays", !h.p.editorPort().status().ok
                                                       ? opens(taken, levelled("level[i]", "example", "0.25"), 0.25f) : 0, 1);
        }
        pg::projectstore::setDirectoryForTests({});
        dir.deleteRecursively();
    }

    // LOADING
    {
        const pg::Sources quiet = levelled("level[i]", "quiet"), loud = levelled("0.0f * level[i]", "before");
        const auto stateWith = [](const pg::Sources& files, float level) {
            HostRig a;
            a.run(files);
            a.p.poll();
            a.set(0, level);
            juce::MemoryBlock m;
            a.p.getStateInformation(m);
            return m;
        };
        const juce::MemoryBlock quietState = stateWith(quiet, 0.0f), loudState = stateWith(loud, 1.0f);
        {
            // A block at each of the host's callbacks in the load: after its program and before, between and after its values.
            HostRig h;
            h.run(loud);
            h.p.poll();
            h.set(0, 1.0f);
            h.render(0.05);
            double peak = 0.0;
            int blocks = 0;
            HostCalls calls;
            calls.on = [&] {
                peak = std::max(peak, loudest(h.render(256.0 / kFs)));
                ++blocks;
            };
            h.p.addListener(&calls);
            load(h.p, quietState);
            h.p.removeListener(&calls);
            const double after = loudest(h.render(0.1));
            std::printf("loading: %d blocks in the load, up to %.6f; after it %.6f\n", blocks, peak, after);
            P.ge("loading.blocks_between", blocks, 2);
            P.le("loading.first_blocks", std::max(peak, after), 1e-6);
        }
        {
            // The program going out: `quiet` at 0, taken a block ago, so that the state's (its dial at 1, itself silent)
            // waits for that swap while the values are in.
            HostRig h;
            h.run(quiet);
            h.p.poll();
            h.set(0, 0.0f);
            h.render(0.1);
            h.run(levelled("level[i]", "quiet, again"));
            h.p.poll();
            h.render(256.0 / kFs);
            load(h.p, loudState);
            P.le("loading.going_out", loudest(h.render(0.1)), 1e-6);
            P.near("loading.the_states_dial", static_cast<double>(h.value(0)), 1.0, 1e-6);
            // Its dial moved before the next block, as an offline render's automation is: it plays there from its first
            // block (an instrument's note; the effect's crossfade over).
            load(h.p, quietState);
            h.set(0, 0.5f);
            const probe::Stereo moved = h.render(0.1);
            P.le("loading.moved_since", offBy(moved.l, kInstrument ? 0 : static_cast<std::size_t>(0.03 * kFs), moved.l.size(), 0.5), 1e-6);
        }
        {
            // A session saved at each callback of a run's writes: two dials whose ranges change, both at 8.
            const auto two = [](int a, int b) {
                return carryProgram("    param float one [[fminus::range(0, " + std::to_string(a) + ")]];\n    param float two [[fminus::range(0, "
                                        + std::to_string(b) + ")]];\n", "0.0f * one[i]", "0.0f * two[i]", "");
            };
            HostRig h;
            h.run(two(10, 20));
            h.p.poll();
            h.set(0, 8.0f);
            h.set(1, 8.0f);
            int saves = 0, torn = 0;
            HostCalls calls;
            calls.on = [&] {
                juce::MemoryBlock m;
                h.p.getStateInformation(m);
                const juce::ValueTree t = pg::statexml::read(m.getData(), static_cast<int>(m.getSize()));
                const juce::String text = t.getChildWithName("PROGRAM").getChildWithName("RUN").getChild(0).getProperty("text").toString();
                const bool wide = text.contains("range(0, 40)");
                const double a = static_cast<double>(t.getChildWithProperty("id", "p1").getProperty("value")) * (wide ? 40.0 : 10.0);
                const double b = static_cast<double>(t.getChildWithProperty("id", "p2").getProperty("value")) * (wide ? 100.0 : 20.0);
                ++saves;
                torn += std::fabs(a - 8.0) > 1e-3 || std::fabs(b - 8.0) > 1e-3 ? 1 : 0;
            };
            h.p.addListener(&calls);
            h.run(two(40, 100));
            h.p.poll();
            h.p.removeListener(&calls);
            std::printf("loading: %d sessions saved in a run's writes, %d of them torn\n", saves, torn);
            P.ge("loading.saved_between", saves, 6);
            P.eq("loading.saved_whole", torn, 0);
        }
        {
            // Claude's dial, set before the state and after it.
            HostRig h;
            h.run(quiet);
            h.p.poll();
            const auto set = [&](double v) { (void)h.p.chatAgent().mcpCall("set_dial", object({ { "name", "level" }, { "value", v } })); };
            set(0.9);
            load(h.p, quietState);
            h.p.poll();
            P.near("loading.dial_set_before", static_cast<double>(h.value(0)), 0.0, 1e-6);
            set(0.7);
            h.p.poll();
            P.near("loading.dial_set_after", static_cast<double>(h.value(0)), 0.7, 1e-6);
        }
        {
            // On a thread of the host's, this one polling as its program's status comes out, over a version opened just
            // before (compiled, not looked at): the state's program compiles, or does not (its values are the session's all
            // the same).
            const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile(juce::String(pg::product::kEnvPrefix) + "state-loading-" + juce::String(juce::Time::currentTimeMillis()));
            dir.deleteRecursively();
            pg::projectstore::setDirectoryForTests(dir);
            pg::Processor p;
            p.compiler().setFreezing(false);
            pg::SavedVersion saved;
            std::string why;
            p.editorPort().setDraft({ loud, 0 });
            runAndSettle(p, loud);
            p.getParameters()[0]->setValueNotifyingHost(0.9f);
            const bool stored = p.editorPort().saveVersion("Loading", saved, why);
            const juce::MemoryBlock good = stateWith(quiet, 0.2f);
            std::string text = textOfState(good);
            for (std::size_t at = text.find("module "); at != std::string::npos; at = text.find("module ", at))
                text.replace(at, 7, "modulo ");
            const juce::MemoryBlock broken = stateOf(text);
            int wrong = 0, wrongProgram = 0;
            constexpr int kLoads = 21;
            for (int k = 0; k < kLoads; ++k)
            {
                (void)p.editorPort().openProject("Loading", 1, why);
                p.compiler().wait();
                const uint64_t before = p.compiler().revision();
                std::atomic<bool> done{ false };
                std::thread host([&] {
                    load(p, k % 3 == 2 ? broken : good);
                    done.store(true);
                });
                while (p.compiler().revision() == before && !done.load())
                {
                }
                while (!done.load())
                    p.poll();
                host.join();
                p.settle();
                p.poll();
                wrong += std::fabs(p.getParameters()[0]->getValue() - 0.2f) > 1e-6f ? 1 : 0;
                wrongProgram += k % 3 != 2 && !(p.editorPort().running() == quiet && p.editorPort().program() == p.editorPort().status().program) ? 1 : 0;
            }
            std::printf("loading: beside poll(), %d of %d with other dials, %d with another program\n", wrong, kLoads, wrongProgram);
            P.eq("loading.version_stored", stored ? 1 : 0, 1);
            P.eq("loading.beside_poll_dials", wrong, 0);
            P.eq("loading.beside_poll_program", wrongProgram, 0);
            pg::projectstore::setDirectoryForTests({});
            dir.deleteRecursively();
        }
    }

    // STOPPED
    for (const int how : { 0, 1, 2 })                            // the next one: does not compile; stops; stops, looked at
    {
        const std::string row = "stopped." + std::string(how == 0 ? "does_not_compile" : how == 1 ? "stops" : "looked_at");
        const pg::Sources wider = carryFloats(30, 50000, true);
        // It stops in its third block, the swap to it under way: the Engine goes back to the program before.
        pg::Sources next = carryProgram("    param float size [[fminus::range(0.05, 60)]];\n    int spins;\n    int played;\n",
                                        "size[i] * 0.01f", "0.0f", "");
        const std::string at = "        for (int i = 0; i < n; ++i)\n";
        next.front().text.replace(next.front().text.find(at), 0,
                                  how == 0 ? "        no program;\n"
                                           : "        played = played + n;\n        if (played > 600)\n            while (1)\n"
                                             "                spins = spins + 1;\n");
        bool playsOn = false;
        double size = 0.0, mass = 0.0, kept = 0.0;
        const std::vector<std::string> rows{ row + ".plays_on", row + ".size", row + ".mass", row + ".session_follows" };
        if (!unstarved(P, rows, [&] {
                HostRig h;
                h.run(carryFloats(10, 3000, false));
                h.p.poll();
                h.set(0, 9.68f);
                h.set(1, 626.0f);
                h.render(0.1);
                h.p.editorPort().run(wider);
                h.p.compiler().wait();                           // landed, poll() has not looked
                const Ran ran = runPlaying(h, next, how == 2);
                h.p.settle();
                const pg::CompileStatus s = h.p.editorPort().status();
                size = static_cast<double>(h.value(0));
                mass = static_cast<double>(h.value(1));
                std::printf("stopped %d: poll() looked as it began: %d; %ssize %.4f, mass %.3f\n", how, ran.looked ? 1 : 0,
                            s.errors.c_str(), size, mass);
                playsOn = !s.ok && s.stopped == (how != 0) && h.p.editorPort().running() == wider
                          && h.p.editorPort().program() == s.program && ran.looked == (how == 2);
                juce::MemoryBlock m;
                h.set(0, 5.0f);
                h.p.getStateInformation(m);
                pg::Processor b;
                load(b, m);
                kept = static_cast<double>(pg::plainOf(b.control(0), b.getParameters()[0]->getValue()));
                return how == 0 ? 0.0 : ran.waitedMs;            // (one that does not compile plays no block)
            }))
            continue;
        P.eq(row + ".plays_on", playsOn ? 1 : 0, 1);
        P.near(row + ".size", size, 9.68, 1e-3);
        P.near(row + ".mass", mass, 626.0, 0.01);
        P.near(row + ".session_follows", kept, 5.0, 1e-3);
    }

    // NAN: a host's NaN on a dial at 0.9, saved; and "nan" typed in a host for a dial of ints
    {
        pg::Processor p;
        runAndSettle(p, levelled("level[i]", "nan"));
        p.getParameters()[0]->setValueNotifyingHost(0.9f);
        p.poll();
        p.getParameters()[0]->setValueNotifyingHost(std::numeric_limits<float>::quiet_NaN());
        p.poll();
        juce::MemoryBlock m;
        p.getStateInformation(m);
        pg::Processor b;
        load(b, m);
        P.near("nan.saved_as_it_played", static_cast<double>(b.getParameters()[0]->getValue()), 0.9, 1e-6);
        runAndSettle(p, carryOptions("\"KEYS\" \"CAR\" \"PITCH\"", 3));
        const juce::AudioProcessorParameter& drive = *p.getParameters()[0];
        P.eq("nan.typed_for_an_int", drive.getValueForText("nan") == 0.0f && drive.getValueForText("inf") == 0.0f
                                         && drive.getValueForText("2") == 1.0f ? 1 : 0, 1);
        const juce::AudioProcessorParameter& unused = *p.getParameters()[5];
        P.eq("nan.typed_for_none", !p.control(5).used && unused.getValueForText("nan") == unused.getDefaultValue()
                                       && unused.getValueForText("0.25") == 0.25f ? 1 : 0, 1);
    }

    // XML
    {
        // States of awkward text: every escape JUCE writes, text that looks like markup and like escapes, controls, characters
        // of two, three and four bytes, line ends of each kind; a netlist and its view, a page, a name.
        pg::Sources awkward = levelled("level[i]", "xml");
        std::string controls;
        for (char c = 1; c < 32; ++c)
            controls += c;
        awkward.push_back({ "quotes.fm", "\"a\" 'b' & &amp; &#10; &#x41; &lt;x&gt; <b a=\"1\"/> </FILE> <!-- c --> <![CDATA[ d ]]> <!DOCTYPE e> ?> \t\r\n\n\r end " });
        awkward.push_back({ "bytes.fm", controls + "\x7f \xC2\x80\xC2\x85\xC2\xA0 \xC3\xA9\xC3\x9F \xE2\x80\xA8\xE2\x82\xAC\xEF\xBF\xBD\xEF\xBF\xBE \xF0\x9F\x8E\xB9\xF4\x8F\xBF\xBF" });
        awkward.push_back({ "empty.fm", "" });
        awkward.push_back({ "pedal.cir", "* pedal: \"R1\" & <C1>\nR1 in out 1k\n" });
        pg::Processor p;
        runAndSettle(p, awkward);
        p.editorPort().setDraft({ awkward, 2 });
        p.editorPort().setGuiPages({ "Osc \"1\" & <2>", "\xC3\x89t\xC3\xA9" });
        p.editorPort().setFileViews({ { "pedal.cir", true, 1.25f, -3.5f, 2.0f, { "in", "out" } } });
        juce::MemoryBlock whole, plain;
        p.getStateInformation(whole);
        { pg::Processor q; q.getStateInformation(plain); }
        // As JUCE reads it: 2 the same tree, 1 both refused, 0 this one alone refused, -1 another tree (or one JUCE refused).
        const auto against = [](const juce::MemoryBlock& state) {
            const int size = static_cast<int>(state.getSize());
            const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), size);
            const juce::ValueTree ours = pg::statexml::read(state.getData(), size);
            if (xml == nullptr || !ours.isValid())
                return !ours.isValid() ? (xml == nullptr ? 1 : 0) : -1;
            return ours.isEquivalentTo(juce::ValueTree::fromXml(*xml)) ? 2 : -1;
        };
        P.eq("xml.awkward_same", against(whole), 2);
        P.eq("xml.plain_same", against(plain), 2);
        {
            pg::Processor b;
            load(b, whole);
            P.eq("xml.awkward_loads", b.editorPort().running() == awkward && b.editorPort().draft() == pg::Draft{ awkward, 2 }
                                          && b.editorPort().guiPages() == p.editorPort().guiPages()
                                          && b.editorPort().fileViews() == p.editorPort().fileViews() ? 1 : 0, 1);
        }
        // Cut short, then a character changed, taken out or put in, but in an escape (JUCE makes a character of a damaged
        // one's bytes, often one there is none of; this one leaves it as it stands), and no '&' put in (which JUCE reads
        // on from to the next ';', out of its value and across the elements): JUCE's tree, or both refuse it.
        std::array<int, 4> cuts{}, changed{};
        const std::string text = textOfState(whole);
        const auto inEscape = [&](std::size_t at) {
            const std::size_t open = text.rfind('&', at);
            return open != std::string::npos && at - open < 12 && text.find(';', open) >= at;
        };
        std::mt19937 random(7);
        for (int k = 0; k < 150; ++k)
            ++cuts[static_cast<std::size_t>(against(stateOf(text.substr(0, 1 + random() % text.size()))) + 1)];
        for (int k = 0; k < 500; ++k)
        {
            std::string t = text;
            const std::size_t where = random() % t.size();
            static const char kBytes[] = "<>;\"'/= !?#xa0\n";
            const char c = kBytes[random() % (sizeof kBytes - 1)];
            const unsigned how = random() % 3u;
            if (inEscape(where) || (where > 0 && inEscape(where - 1)))
                continue;
            if (how == 0)
                t[where] = c;
            else if (how == 1)
                t.erase(where, 1);
            else
                t.insert(where, 1, c);
            ++changed[static_cast<std::size_t>(against(stateOf(t)) + 1)];
        }
        std::printf("xml: cut short: %d as JUCE, %d refused by both, %d by this one alone, %d another; a character changed: %d, %d, %d, %d\n",
                    cuts[3], cuts[2], cuts[1], cuts[0], changed[3], changed[2], changed[1], changed[0]);
        P.eq("xml.cut_never_another", cuts[0], 0);
        P.eq("xml.changed_never_another", changed[0], 0);
        P.eq("xml.changed_refused_alone", changed[1], 0);
        P.ge("xml.changed_read", changed[3], 100);

        // Those no plugin wrote, on a thread with a small stack.
        runAndSettle(p, levelled("level[i]", "stays"));
        p.getParameters()[0]->setValueNotifyingHost(0.375f);
        const pg::Draft draft = p.editorPort().draft();
        const auto nested = [](int depth) {
            std::string x = "<PARAMETERS>";
            for (int k = 0; k < depth; ++k)
                x += "<Q>";
            for (int k = 0; k < depth; ++k)
                x += "</Q>";
            return x + "</PARAMETERS>";
        };
        std::string laughs = "<!DOCTYPE PARAMETERS [<!ENTITY a0 \"" + std::string(1000, 'z') + "\">";
        for (int k = 1; k <= 9; ++k)
        {
            std::string ten;
            for (int j = 0; j < 10; ++j)
                ten += "&a" + std::to_string(k - 1) + ";";
            laughs += " <!ENTITY a" + std::to_string(k) + " \"" + ten + "\">";
        }
        const std::string names = [] {
            std::string x = "<PARAMETERS>";
            for (int k = 0; k < 100000; ++k)
                x += "<n" + std::to_string(k) + "/>";
            return x + "</PARAMETERS>";
        }();
        struct OnSmallStack final : juce::Thread
        {
            explicit OnSmallStack(std::function<void()> f) : juce::Thread("a host's", 512u * 1024u), run_(std::move(f)) {}
            void run() override { run_(); }
            std::function<void()> run_;
        };
        int stays = 0, count = 0;
        for (const std::string& x : { nested(100000), nested(80), std::string("<!DOCTYPE PARAMETERS [<!ENTITY a \"&Xa;\">]><PARAMETERS x=\"&a;\"/>"),
                                      laughs + "]><PARAMETERS x=\"&a9;\"/>", std::string("<PARAMETERS><!-- a comment --></PARAMETERS>"), names,
                                      std::string("<OTHER/>"), std::string("<PARAMETERS") })
        {
            const juce::MemoryBlock state = stateOf(x);
            OnSmallStack host([&] { load(p, state); });
            host.startThread();
            host.waitForThreadToExit(-1);
            p.poll();
            ++count;
            stays += p.editorPort().running() == levelled("level[i]", "stays") && p.editorPort().draft() == draft
                             && p.getParameters()[0]->getValue() == 0.375f ? 1 : 0;
        }
        P.eq("xml.refused_stays", stays, count);
        P.eq("xml.nested_64_read", pg::statexml::read(stateOf(nested(63)).getData(), static_cast<int>(stateOf(nested(63)).getSize())).isValid() ? 1 : 0, 1);

        // The time: a text whose every other character is escaped, and one four times as long (its square, 16).
        const auto readMs = [](std::size_t length) {
            std::string t = "<PARAMETERS a=\"";
            for (std::size_t k = 0; k < length; ++k)
                t += k % 2 == 0 ? "x" : "&#10;";
            const juce::MemoryBlock state = stateOf(t + "\"/>");
            double best = 1.0e9;
            for (int k = 0; k < 5; ++k)
            {
                const double from = probe::threadMs();
                const juce::ValueTree tree = pg::statexml::read(state.getData(), static_cast<int>(state.getSize()));
                best = std::min(best, probe::threadMs() - from);
                if (tree.getProperty("a").toString().length() != static_cast<int>(length))
                    return 1.0e9;
            }
            return best;
        };
        const double some = readMs(250000), more = readMs(1000000);
        std::printf("xml: 250,000 characters read in %.2f ms, 1,000,000 in %.2f ms\n", some, more);
        P.le("xml.time_in_proportion", more / std::max(some, 1.0e-3), 9.0);
    }

    // TWICE
    {
        pg::Processor a;
        const pg::Sources files = levelled("level[i]", "twice");
        runAndSettle(a, files);
        a.editorPort().setDraft({ files, 0 });
        a.editorPort().setExplorerWidth(200);
        a.editorPort().setGuiPages({ "One" });
        a.poll();
        juce::MemoryBlock saved;
        a.getStateInformation(saved);
        int kept = 0, tried = 0;
        for (const char* tag : { "PROGRAM", "EDITOR", "PANEL", "CHAT", "PARAM" })
        {
            std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
            juce::XmlElement* one = xml != nullptr ? xml->getChildByName(tag) : nullptr;
            if (one == nullptr)
                continue;
            ++tried;
            xml->addChildElement(new juce::XmlElement(*one));
            juce::MemoryBlock twice, again;
            juce::AudioProcessor::copyXmlToBinary(*xml, twice);
            pg::Processor b;
            load(b, twice);
            b.poll();
            pg::Draft d = b.editorPort().draft();
            d.files.front().text += "// the user's edit\n";
            b.editorPort().setDraft(d);
            b.editorPort().setExplorerWidth(333);
            b.editorPort().setGuiPages({ "Two" });
            b.getParameters()[0]->setValueNotifyingHost(0.875f);
            b.getStateInformation(again);
            pg::Processor c;
            load(c, again);
            const juce::ValueTree t = pg::statexml::read(again.getData(), static_cast<int>(again.getSize()));
            int same = 0;
            for (const juce::ValueTree& child : t)
                same += juce::String(tag) != "PARAM" ? (child.hasType(tag) ? 1 : 0) : child.getProperty("id").toString() == "p1" ? 1 : 0;
            const bool all = c.editorPort().draft() == d && c.editorPort().explorerWidth() == 333
                             && c.editorPort().guiPages() == std::vector<std::string>{ "Two" }
                             && c.getParameters()[0]->getValue() == 0.875f && same == 1;
            std::printf("twice: <%s>: the next session %s, %d of it\n", tag, all ? "has the changes" : "LOST THEM", same);
            kept += all ? 1 : 0;
        }
        P.eq("twice.tried", tried, 5);
        P.eq("twice.changes_kept", kept, tried);
    }
    return P.finish();
}
