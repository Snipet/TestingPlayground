// PROBE name=dsp.budget timeout=900
//
// dsp.budget: runaway-loop protection (Patch.h, "The loop budget"; Engine.h and Compiler.h, "A program that stops").
// Programs whose loops never end, played at 48 kHz in blocks of 256:
//   PROCESS  a loop in process that never ends once a dial is on (a phase wrap whose step is infinite): the call
//            returns, the program stops (Patch::stopped, the Engine's stop: process, not gone back from), its output
//            fades from its last samples to its input (an effect) or to silence (an instrument's voice) with no step
//            larger than the signal's own, then is the input exactly (silence exactly); it is called no more (blocks
//            after it take no budget's time) and an instrument starts no note on it
//   ENDLESS  loops whose condition never changes, in the ways a slip makes them (a ++k forgotten, a nested loop's, one that
//            counts the wrong way, one that steps past its end, a flag never set, a value that never settles, an empty body,
//            one after a guarded write to an array): in process, in an instrument's start, in the frozen copy (once it plays), each the budget's
//            stop of that call, never an array's index; two of them in init, which fails the compile; and none leaves an
//            `unreachable` in the IR, the program's or the copy's (a loop the optimiser took to end, whose call would run
//            on past the function's code)
//   PARALLEL an effect's process whose parallel for's body never ends: every thread's part stops, and the call returns
//   BUDGET   a call's budget: 2^32 a second of its samples (89,478 iterations a sample at 48 kHz), 16 samples' worth
//            at least
//   INIT     an init that never ends, and Shared's: the compile fails with its message (Patch::Result::stopped), in
//            seconds; one that never ends at another rate (reset()): it is the last init called (Shared's first, then
//            the instances': none after it); an end that never ends: the last end called (no other instance's, nor
//            Shared's), and the program is destroyed in seconds
//   STOPPED  a Patch that a call stopped calls no end, its state being any: its reset() calls none (and makes it new),
//            and destroying it calls none (an end that never ends, which would take a second of a core: none taken)
//   FIRST    a program that stops at its first block, offered revertible while another plays: the Engine goes back to
//            that one, which plays on (an effect: the same bits as it alone; an instrument: its held key sounds again),
//            the stop published as gone back from (settle() then says so); offered otherwise, it stops and fades out.
//            LATER: one that stops at its fourth block, the swap still under way (an effect's crossfade turned back from
//            where it stood, the stopped side's exit under it, from its own last samples; an instrument's old voices
//            fading): no step larger than the signal's, and then the program before alone (an effect: the same bits as
//            it alone). STARTS: an instrument's voices of the program before that ended during the swap (one that ends
//            by itself; every one, in a block longer than the fade) have their stop() as the Engine goes back, so once
//            every key is up each start() has had one
//   GLIDE    an instrument's dial gliding as it goes back: from its start() at the block's start, the glide goes on as
//            if nothing had stopped (it advances once a block); from a voice's part mid-block, the program gone back to
//            goes on from the value its instances held since the swap (where the dial was then, part of its way),
//            gliding to the dial's new value from the part's end (no snap); the held key's start() and its Shared's
//            noteOn read that value and that sample's beat, whichever part of the block the stop came in, though the
//            stopped program's dial was gliding over another range. An effect's dial that moves in the crossfade, or
//            glides as the swap comes: gone back to, it glides on from where it was held, with no step
//   RUN      through a Compiler with an audio thread: a RUN of a program that stops at once fails (ok false, stopped,
//            its message) and the program before plays on (the status's program, the Engine's); a RUN of one that stops
//            only when a dial turns: ok, and once it turns, a status of its own says it stopped, and the program
//            before plays again (restored: its files, its dials, a new id, the Engine's, sounding); one that stops while
//            compileNow (a host's state load) compiles on another thread: the program compileNow offers plays, the
//            compiler is free after it, and the next RUN compiles
//   TWO      the program that plays stops (its dial turned) while the next RUN compiles, and that RUN's stops at its first
//            block: the program before both plays again, sounding, and the status is of the RUN (its files, its stop); so
//            when that RUN does not compile, or stops in its init (its own errors, the other's stop beside them:
//            playedStopped), and when the program that plays stops after a RUN that did not compile; the answer to such
//            a RUN (Compiler::answer: what run_program says) has the program played again, a check waiting meanwhile
//   SILENT   a program compileNow brought (no RUN's before it to go back to) stops: the status says nothing plays
//            (CompileStatus::silent), and so does a RUN after it that does not compile, or that stops in its init; one
//            that compiles plays
//   WORDS    the message at the method's line ("program.fm:L:C: error: process() ran past its budget: a loop that never
//            ends?"), Shared's init()'s; measure_output's report begins with it and says when; trace's lines too
//   COST     each example with and without the budget (an instrument's eight voices, two seconds): the same bits, its
//            own code and its frozen copy; the CPU time of each (the thread's, the best of seven, printed) and the
//            sums' ratio within kCostRatio; the most of its budget a call took (printed). PROBE_BUDGET_PROGRAM, a folder
//            holding a program's files (program.fm first, then the others by name), adds it to what is printed, not
//            asserted.
#include "Probe.h"

#include "Rig.h"

#include "dsp/Compiler.h"
#include "dsp/Debug.h"
#include "dsp/Engine.h"
#include "dsp/Measure.h"
#include "fminus/LibraryIncludes.h"
#include "fminus/Patch.h"

#include "Examples.h"
#include "Product.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;
    constexpr double kCostRatio = 1.15;           // the examples' time with the budget over without, at most
    constexpr double kSecondsAtMost = 60.0;       // a stuck init or end, stopped (2^32 iterations, a few seconds)

    using Clock = std::chrono::steady_clock;
    double msSince(Clock::time_point t0) { return std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); }

    // ---- the programs ----------------------------------------------------------------------------------------------
    // The main module's head and its plain body (an effect: half its input; an instrument: a sine at 0.3 while held),
    // with `extra` declarations and `before` at the top of process, and `hooks` (start, stop, init, end) as given.
    std::string effect(const std::string& extra, const std::string& before, const std::string& hooks = {})
    {
        return "module Effect\n{\n" + extra + hooks
             + "    void process(float* restrict left, float* restrict right, int n)\n    {\n" + before
             + "        for (int i = 0; i < n; ++i)\n        {\n            left[i] = 0.5f * left[i];\n"
               "            right[i] = 0.5f * right[i];\n        }\n    }\n};\n";
    }

    std::string voice(const std::string& extra, const std::string& before, const std::string& start = {},
                      const std::string& hooks = {})
    {
        return "module Voice\n{\n    float phase, inc;\n    bool on;\n" + extra + hooks
             + "    void start(float note, float velocity)\n    {\n" + start
             + "        inc = 440.0f * expf(0.0577622650f * (note - 69.0f)) / 48000.0f;\n        on = true;\n    }\n\n"
               "    void stop() { on = false; }\n\n"
               "    bool process(float* restrict left, float* restrict right, int n)\n    {\n" + before
             + "        for (int i = 0; i < n; ++i)\n        {\n            const float s = 0.3f * sinf(6.2831853f * phase);\n"
               "            phase = phase + inc;\n            if (phase >= 1.0f)\n                phase = phase - 1.0f;\n"
               "            left[i] = left[i] + s;\n            right[i] = right[i] + s;\n        }\n        return on;\n    }\n};\n";
    }

    std::string program(const std::string& extra, const std::string& before, const std::string& hooks = {})
    {
        return kInstrument ? voice(extra, before, {}, hooks) : effect(extra, before, hooks);
    }

    // A loop that never ends once the dial `blow` is on: a phase wrap whose step is infinite (FMinus's own example).
    const char* kBlowDial = "    param bool blow [[fminus::default(0)]];\n    float wrap;\n\n";
    const char* kBlow = "        const float step = blow[0] ? 1.0e30f * 1.0e30f : 0.001f;\n"
                        "        for (int i = 0; i < n; ++i)\n        {\n            wrap = wrap + step;\n"
                        "            while (wrap >= 1.0f)\n                wrap = wrap - 1.0f;\n        }\n";
    // One that never ends at all, and one from the 12,000th sample on (a quarter of a second at 48 kHz).
    const char* kSpinField = "    int spins;\n    int count;\n\n";
    const char* kSpin = "        while (1)\n            spins = spins + 1;\n";
    const char* kSpinLater = "        count = count + n;\n        if (count > 12000)\n            while (1)\n"
                             "                spins = spins + 1;\n";
    // One from its 769th sample on (an effect's fourth block of 256; a voice's 49th part), and from its 601st.
    const char* kSpinFourth = "        count = count + n;\n        if (count > 768)\n            while (1)\n"
                              "                spins = spins + 1;\n";
    [[maybe_unused]] const char* kSpinAfter600 = "        count = count + n;\n        if (count > 600)\n            while (1)\n"
                                "                spins = spins + 1;\n";

    // The method's position in `source` ("process(" in its declaration), as the message cites it: "L:C".
    std::string positionOf(const std::string& source, const std::string& declaration, const std::string& name)
    {
        const std::size_t at = source.find(declaration);
        if (at == std::string::npos)
            return "?";
        const std::size_t word = source.find(name, at);
        const std::size_t lineStart = source.rfind('\n', word);
        const std::size_t line = static_cast<std::size_t>(std::count(source.begin(), source.begin() + static_cast<std::ptrdiff_t>(word), '\n')) + 1;
        const std::size_t col = word - (lineStart == std::string::npos ? 0 : lineStart + 1) + 1;
        return std::to_string(line) + ":" + std::to_string(col);
    }

    probe::Stereo sineIn(std::size_t n)
    {
        probe::Stereo s(n);
        if constexpr (!kInstrument)
        {
            s.l = probe::sine(220.0, 0.5, kFs, n);
            s.r = s.l;
        }
        return s;
    }

    // `in` through `engine` in blocks of kBlock from sample `from`: the dials `norm` from the block at `blowAt` on (0:
    // all), a note-on of 60 at the first block when `note`.
    probe::Stereo play(pg::Engine& engine, const probe::Stereo& in, std::size_t blowAt = static_cast<std::size_t>(-1),
                       bool note = false, std::size_t* stoppedAt = nullptr)
    {
        probe::Stereo out = in;
        const uint64_t stops = engine.stops();
        for (std::size_t pos = 0; pos < in.size(); pos += kBlock)
        {
            const int n = static_cast<int>(std::min<std::size_t>(kBlock, in.size() - pos));
            std::array<float, pg::kMaxControls> norm{};
            norm[0] = pos >= blowAt ? 1.0f : 0.0f;
            engine.setControls(norm);
            std::vector<pg::Event> events;
            if (note && pos == 0)
            {
                pg::Event e;
                e.kind = pg::EventKind::noteOn;
                e.note = 60;
                e.velocity = 0.8f;
                events.push_back(e);
            }
            float* ch[2] = { out.l.data() + pos, out.r.data() + pos };
            engine.process(ch, 2, n, events);
            if (stoppedAt != nullptr && *stoppedAt == static_cast<std::size_t>(-1) && engine.stops() != stops)
                *stoppedAt = pos;
        }
        return out;
    }

    // (GLIDE's.) One block of `n` samples of silence with the dial 0 at `dial`, a note-on of 60 when `note`.
    [[maybe_unused]] probe::Stereo block(pg::Engine& engine, float dial, bool note = false, int n = kBlock)
    {
        probe::Stereo out(static_cast<std::size_t>(n));
        std::array<float, pg::kMaxControls> norm{};
        norm[0] = dial;
        engine.setControls(norm);
        std::vector<pg::Event> events;
        if (note)
        {
            pg::Event e;
            e.kind = pg::EventKind::noteOn;
            e.note = 60;
            e.velocity = 0.8f;
            events.push_back(e);
        }
        float* ch[2] = { out.l.data(), out.r.data() };
        engine.process(ch, 2, n, events);
        return out;
    }

    // The field `path` of the newest voice that is not fading out, in the program that plays; -1 when none.
    [[maybe_unused]] double newestVoiceField(const pg::Engine& engine, const std::string& path)
    {
        std::vector<pg::Engine::VoiceInfo> vs;
        engine.voices(vs);
        const pg::Engine::VoiceInfo* newest = nullptr;
        for (const pg::Engine::VoiceInfo& v : vs)
            if (!v.fading && (newest == nullptr || v.age > newest->age))
                newest = &v;
        const pg::Patch* p = engine.playingPatch();
        if (newest == nullptr || p == nullptr)
            return -1.0;
        for (const pg::Patch::Field& f : p->fieldMap())
            if (f.path == path)
                return p->read(f, newest->instance);
        return -1.0;
    }

    std::unique_ptr<pg::Patch> compiled(const std::string& source, uint64_t id, std::string* errors = nullptr)
    {
        pg::Patch::Result r = pg::Patch::compile(pg::singleFile(source), static_cast<float>(kFs));
        if (errors != nullptr)
            *errors = r.errors;
        if (r.patch)
            r.patch->setProgram(id);
        return std::move(r.patch);
    }

    double maxStepOf(const probe::Stereo& s, std::size_t from, std::size_t count)
    {
        return std::max(probe::maxStep(s.l, from, count), probe::maxStep(s.r, from, count));
    }

    // ---- the cost ------------------------------------------------------------------------------------------------
    std::vector<probe::Note> chord(int voices)
    {
        std::vector<probe::Note> notes;
        if constexpr (kInstrument)
            for (int k = 0; k < voices; ++k)
                notes.push_back({ 0, pg::EventKind::noteOn, 40 + 3 * k, 0.8f });
        return notes;
    }

    probe::Stereo costInput(std::size_t n)
    {
        if constexpr (kInstrument)
            return probe::Stereo(n);
        else
            return probe::noise(n, 0.25, 31);
    }

    // The CPU time each rig takes to play `in`, the best of `tries`, taken in turn.
    std::vector<double> timeEach(const std::vector<probe::Rig*>& rigs, const probe::Stereo& in, const std::vector<probe::Note>& notes,
                                 int tries)
    {
        std::vector<double> best(rigs.size(), 1e9);
        for (int k = 0; k < tries; ++k)
            for (std::size_t r = 0; r < rigs.size(); ++r)
            {
                const double t0 = probe::threadMs();
                rigs[r]->run(in, kBlock, notes);
                best[r] = std::min(best[r], probe::threadMs() - t0);
            }
        return best;
    }

    // The most of its budget the program's last call of each block took, over `in` (an effect's one call a block).
    double mostTaken(probe::Rig& rig, const probe::Stereo& in, const std::vector<probe::Note>& notes)
    {
        double most = 0.0;
        std::size_t pos = 0;
        probe::Stereo out = in;
        std::vector<pg::Event> events;
        for (const probe::Note& n : notes)
        {
            pg::Event e;
            e.kind = n.kind;
            e.note = static_cast<uint8_t>(n.note);
            e.velocity = n.velocity;
            events.push_back(e);
        }
        while (pos < in.size())
        {
            const int n = static_cast<int>(std::min<std::size_t>(kBlock, in.size() - pos));
            rig.engine().setControls(rig.defaults());
            float* ch[2] = { out.l.data() + pos, out.r.data() + pos };
            rig.engine().process(ch, 2, n, pos == 0 ? std::span<const pg::Event>(events) : std::span<const pg::Event>());
            if (const pg::Patch* p = rig.engine().playingPatch(); p != nullptr && p->lastBudget() > 0)
                most = std::max(most, static_cast<double>(p->lastBudget() - p->budgetLeft()) / static_cast<double>(p->lastBudget()));
            pos += static_cast<std::size_t>(n);
        }
        return most;
    }

    struct Cost
    {
        double on = 0, off = 0, frozenOn = 0, frozenOff = 0, taken = 0;
        bool sameBits = false, sameFrozenBits = false, loaded = false;
    };

    Cost costOf(const pg::Sources& files, int voices, double seconds)
    {
        Cost c;
        probe::Rig on(kFs, kBlock), off(kFs, kBlock), fon(kFs, kBlock), foff(kFs, kBlock);
        if (!on.load(files) || !off.load(files, nullptr, false) || !fon.load(files) || !foff.load(files, nullptr, false))
            return c;
        c.loaded = true;
        const std::vector<probe::Note> notes = chord(voices);
        for (probe::Rig* r : { &on, &off, &fon, &foff })
            r->run(costInput(4096), kBlock, notes);
        fon.freeze();
        foff.freeze();
        const probe::Stereo in = costInput(static_cast<std::size_t>(seconds * kFs));
        // The same bits: each pair from the program as new, its notes struck again.
        for (probe::Rig* r : { &on, &off, &fon, &foff })
            r->engine().restart();
        const probe::Stereo a = on.run(in, kBlock, notes), b = off.run(in, kBlock, notes);
        c.sameBits = probe::sameBits(a.l, b.l) && probe::sameBits(a.r, b.r);
        fon.freeze();
        foff.freeze();
        fon.run(costInput(kBlock), kBlock);               // the copies taken at a block's start
        foff.run(costInput(kBlock), kBlock);
        const probe::Stereo fa = fon.run(in, kBlock, notes), fb = foff.run(in, kBlock, notes);
        c.sameFrozenBits = fon.engine().frozen() && foff.engine().frozen() && probe::sameBits(fa.l, fb.l) && probe::sameBits(fa.r, fb.r);
        const std::vector<double> t = timeEach({ &on, &off, &fon, &foff }, in, notes, 7);
        c.on = t[0];
        c.off = t[1];
        c.frozenOn = t[2];
        c.frozenOff = t[3];
        on.engine().restart();
        c.taken = mostTaken(on, in, notes);
        return c;
    }

    // A program's files from a folder: program.fm first, then the others by name.
    pg::Sources folderProgram(const std::filesystem::path& dir)
    {
        pg::Sources files;
        std::vector<std::filesystem::path> others;
        for (const auto& e : std::filesystem::directory_iterator(dir))
            if (e.is_regular_file())
                others.push_back(e.path());
        std::sort(others.begin(), others.end());
        const auto add = [&files](const std::filesystem::path& p) {
            std::ifstream f(p, std::ios::binary);
            std::stringstream ss;
            ss << f.rdbuf();
            files.push_back({ p.filename().string(), ss.str() });
        };
        for (const auto& p : others)
            if (p.filename() == pg::kProgramName)
                add(p);
        for (const auto& p : others)
        {
            const std::string ext = p.extension().string();
            if (p.filename() != pg::kProgramName && (ext == ".fm" || ext == ".cir" || ext == ".gui" || ext == ".sc" || ext == ".sh"))
                add(p);
        }
        return files;
    }
}

PROBE(dsp, budget)
{
    const std::size_t second = static_cast<std::size_t>(kFs);

    // ---- BUDGET ------------------------------------------------------------------------------------------------------
    P.eq("budget.a_sample_48k", pg::Patch::budgetOf(1, 48000.0f) / pg::Patch::kBudgetFloor, int64_t{ 89'478 });
    P.eq("budget.a_call_of_1", pg::Patch::budgetOf(1, 48000.0f), int64_t{ 89'478 } * 16);
    P.eq("budget.a_call_of_2048", pg::Patch::budgetOf(2048, 48000.0f), int64_t{ 89'478 } * 2048);

    // ---- PROCESS ------------------------------------------------------------------------------------------------------
    {
        pg::Engine engine;
        engine.prepare(kFs, kBlock);
        std::string errors;
        engine.offer(compiled(program(kBlowDial, kBlow), 1, &errors));
        engine.prepare(kFs, kBlock);
        P.eq("process.compiles", engine.playingPatch() != nullptr ? 1 : 0, 1);
        if (!errors.empty())
            std::printf("%s", errors.c_str());
        const probe::Stereo in = sineIn(second);
        const std::size_t blowAt = 40 * kBlock;
        std::size_t stoppedAt = static_cast<std::size_t>(-1);
        const auto t0 = Clock::now();
        const probe::Stereo out = play(engine, in, blowAt, kInstrument, &stoppedAt);
        const double ms = msSince(t0);
        pg::Engine::Stopped st;
        const bool read = engine.lastStop(st);
        P.eq("process.stops", engine.stops() == 1 && read ? 1 : 0, 1);
        P.eq("process.call", static_cast<int>(st.call), static_cast<int>(pg::Patch::Method::process));
        P.eq("process.not_reverted", st.reverted ? 1 : 0, 0);
        P.eq("process.patch_stopped", engine.playingPatch() != nullptr
                                          && engine.playingPatch()->stopped() == pg::Patch::Method::process ? 1 : 0, 1);
        P.eq("process.at_the_blow", static_cast<int64_t>(stoppedAt), static_cast<int64_t>(blowAt));
        P.ge("process.at_sample", static_cast<double>(st.at), static_cast<double>(blowAt));
        P.le("process.at_sample_by", static_cast<double>(st.at), static_cast<double>(blowAt + kBlock));
        P.eq("process.finite", probe::allFinite(out.l) && probe::allFinite(out.r) ? 1 : 0, 1);
        // No step beyond the signal's own: a sine of 220 Hz at 0.5 steps 0.0144 at most (the synth's 0.3 at 262 Hz less).
        P.le("process.no_step", maxStepOf(out, blowAt - kBlock, 6 * kBlock), 0.03);
        // Then the input exactly (an effect), silence exactly (an instrument), from 20 ms after.
        const std::size_t after = blowAt + kBlock + 960 + 64;
        bool exact = true;
        for (std::size_t i = after; i < out.size() && exact; ++i)
            exact = kInstrument ? out.l[i] == 0.0f && out.r[i] == 0.0f : out.l[i] == in.l[i] && out.r[i] == in.r[i];
        P.eq(kInstrument ? "process.then_silent" : "process.then_its_input", exact ? 1 : 0, 1);
        // Called no more: the second's blocks after the stop take no budget's time (one stopped call took up to it).
        const auto t1 = Clock::now();
        play(engine, sineIn(second), 0, kInstrument);    // the dial on, a note again: nothing starts on it
        const double afterMs = msSince(t1);
        P.le("process.called_no_more_ms", afterMs, 200.0);
        std::printf("process: the stopped block and the second around it took %.0f ms; a second after it %.1f ms\n", ms, afterMs);
        if constexpr (kInstrument)
        {
            const probe::Stereo again = play(engine, sineIn(kBlock * 8), static_cast<std::size_t>(-1), true);
            P.le("process.no_note_on_it", probe::peak(again.l), 0.0);
        }
    }

    // ---- ENDLESS -----------------------------------------------------------------------------------------------------
    {
        const std::string fields = "    float x, sum;\n    float table[8];\n    float grid[2][3];\n    int count;\n\n";
        const std::vector<std::pair<std::string, std::string>> slips = {
            { "no_step", "        int k = 0;\n        while (k < 8)\n            sum = sum + table[k];\n" },
            { "no_step_writes", "        int k = 0;\n        while (k < 4)\n            table[k] = 0;\n" },
            { "nested", "        for (int row = 0; row < 2; row)\n            for (int col = 0; col < 3; ++col)\n"
                        "                grid[row][col] = 0.25f;\n" },
            { "step_unused", "        for (int k = 0; k < 8; k + 1)\n            x = x + 0.1f;\n" },
            { "wrong_way", "        for (int k = 7; k >= 0; ++k)\n            x = x + 0.1f;\n" },
            { "flag", "        bool done = false;\n        while (!done)\n        {\n            x = x + 0.1f;\n"
                      "            done = false;\n        }\n" },
            { "never_settles", "        float e = 1;\n        while (e > 0.001f)\n        {\n"
                               "            x = 0.5f * (x + 2 / (x + 1));\n            e = 1;\n        }\n" },
            { "empty", "        while (x < 1)\n            ;\n" },
            { "steps_past", "        for (int k = 2 * count + 1; k != 0; k -= 2)\n            x = x + 0.1f;\n" },
            { "after_a_guarded_write", "        if (count > 1000000)\n            table[count] = 1;\n        int k = 0;\n"
                                       "        while (k < 4)\n            x = x + 0.1f;\n" },
        };
        const std::vector<probe::Note> note = kInstrument ? std::vector<probe::Note>{ { 0, pg::EventKind::noteOn, 60, 0.8f } }
                                                          : std::vector<probe::Note>{};
        // What stopped the program that `rig` plays: the call, or -1 for none and -2 for an array's index.
        const auto stoppedBy = [](probe::Rig& rig) {
            pg::Engine::Stopped st;
            if (rig.engine().stops() == 0 || !rig.engine().lastStop(st))
                return -1;
            return st.bounds.failed ? -2 : static_cast<int>(st.call);
        };
        const auto unreachables = [](const std::string& ir) {
            int n = 0;
            for (std::size_t at = ir.find("\n  unreachable"); at != std::string::npos; at = ir.find("\n  unreachable", at + 1))
                ++n;
            return n;
        };
        const auto t0 = Clock::now();
        for (const auto& [name, slip] : slips)
        {
            const std::string row = "endless." + name;
            const std::string text = program(fields, slip);
            {
                probe::Rig rig(kFs, kBlock);
                P.eq(row + ".compiles", rig.load(text) ? 1 : 0, 1);
                rig.run(probe::Stereo(2 * kBlock), kBlock, note);
                P.eq(row + ".process", stoppedBy(rig), static_cast<int>(pg::Patch::Method::process));
            }
            if constexpr (kInstrument)
            {
                probe::Rig rig(kFs, kBlock);
                P.eq(row + ".start_compiles", rig.load(voice(fields, "", slip)) ? 1 : 0, 1);
                rig.run(probe::Stereo(2 * kBlock), kBlock, note);
                P.eq(row + ".start", stoppedBy(rig), static_cast<int>(pg::Patch::Method::start));
            }
            {
                // From the 2,049th sample on, where the frozen copy plays.
                probe::Rig rig(kFs, kBlock);
                P.eq(row + ".later_compiles",
                     rig.load(program(fields, "        count = count + n;\n        if (count > 2048)\n        {\n" + slip + "        }\n")) ? 1 : 0, 1);
                rig.run(probe::Stereo(kBlock), kBlock, note);
                const bool made = rig.freeze();
                rig.run(probe::Stereo(kBlock), kBlock);
                P.eq(row + ".frozen_plays", made && rig.engine().frozen() && rig.engine().stops() == 0 ? 1 : 0, 1);
                rig.run(probe::Stereo(8 * kBlock), kBlock);
                P.eq(row + ".frozen", stoppedBy(rig), static_cast<int>(pg::Patch::Method::process));
            }
            const pg::Patch::Result r = pg::Patch::compile(pg::singleFile(text), static_cast<float>(kFs), true);
            std::string copy, why;
            const bool printed = r.patch != nullptr && pg::Patch::frozenIr(r.patch->recipe(), {}, copy, why);
            P.eq(row + ".ir_whole", printed ? unreachables(r.ir.optimised) + unreachables(copy) : -1, 0);
        }
        for (std::size_t k : { std::size_t{ 0 }, std::size_t{ 2 } })
        {
            const pg::Patch::Result r = pg::Patch::compile(
                pg::singleFile(program(fields, "", "    void init(float rate)\n    {\n" + slips[k].second + "    }\n\n")), static_cast<float>(kFs));
            P.eq("endless." + slips[k].first + ".init", r.patch == nullptr && !r.bounds.failed ? static_cast<int>(r.stopped) : -1,
                 static_cast<int>(pg::Patch::Method::init));
        }
        std::printf("endless: %zu loops that never end, each stopped in process%s, the frozen copy and (two) init, in %.0f ms\n",
                    slips.size(), kInstrument ? ", start" : "", msSince(t0));
    }

    // ---- PARALLEL (an effect's: regions in a voice's calls cost more than they split, ChatPrompt.cpp) ----------------
    if constexpr (!kInstrument)
    {
        pg::Engine engine;
        engine.prepare(kFs, kBlock);
        std::string errors;
        engine.offer(compiled("module Effect\n{\n    float acc[4];\n\n"
                              "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                              "        parallel for (int k = 0; k < 4; ++k)\n        {\n            while (1)\n"
                              "                acc[k] = acc[k] + 1.0f;\n        }\n    }\n};\n",
                              1, &errors));
        engine.prepare(kFs, kBlock);
        P.eq("parallel.compiles", engine.playingPatch() != nullptr ? 1 : 0, 1);
        if (!errors.empty())
            std::printf("%s", errors.c_str());
        const auto t0 = Clock::now();
        const probe::Stereo out = play(engine, sineIn(4 * kBlock));
        std::printf("parallel: a region whose parts never end stopped in %.0f ms\n", msSince(t0));
        pg::Engine::Stopped st;
        P.eq("parallel.stops", engine.lastStop(st) && st.call == pg::Patch::Method::process ? 1 : 0, 1);
        P.eq("parallel.finite", probe::allFinite(out.l) ? 1 : 0, 1);
    }

    // ---- INIT and END -----------------------------------------------------------------------------------------------
    {
        const std::string init = program(kSpinField, "", "    void init(float rate)\n    {\n" + std::string(kSpin) + "    }\n\n");
        auto t0 = Clock::now();
        pg::Patch::Result r = pg::Patch::compile(pg::singleFile(init), static_cast<float>(kFs));
        const double initMs = msSince(t0);
        P.eq("init.fails", r.patch == nullptr ? 1 : 0, 1);
        P.eq("init.stopped", static_cast<int>(r.stopped), static_cast<int>(pg::Patch::Method::init));
        const std::string at = std::string(pg::kProgramName) + ":" + positionOf(init, "void init(", "init");
        P.eq("init.message", r.errors.rfind(at + ": error: init() ran past its budget: a loop that never ends?\n", 0) == 0 ? 1 : 0, 1);
        P.le("init.seconds", initMs / 1000.0, kSecondsAtMost);
        std::printf("init: %s(stopped in %.0f ms)\n", r.errors.c_str(), initMs);

        const std::string shared = "module Shared\n{\n    int spins;\n\n    void init(float rate)\n    {\n" + std::string(kSpin)
                                 + "    }\n};\n\n" + program("    Shared* shared;\n\n", "");
        t0 = Clock::now();
        r = pg::Patch::compile(pg::singleFile(shared), static_cast<float>(kFs));
        const double sharedMs = msSince(t0);
        P.eq("shared_init.fails", r.patch == nullptr ? 1 : 0, 1);
        P.eq("shared_init.stopped", static_cast<int>(r.stopped), static_cast<int>(pg::Patch::Method::sharedInit));
        const std::string sat = std::string(pg::kProgramName) + ":" + positionOf(shared, "void init(", "init");
        P.eq("shared_init.message",
             r.errors.rfind(sat + ": error: Shared's init() ran past its budget: a loop that never ends?\n", 0) == 0 ? 1 : 0, 1);
        P.le("shared_init.seconds", sharedMs / 1000.0, kSecondsAtMost);
        std::printf("shared init: stopped in %.0f ms\n", sharedMs);

        // An init that never ends at 96 kHz (reset()): the last init called, the instances after it never initialised;
        // Shared's: before every instance's, so the only one called.
        const std::string at96 = "        if (rate > 50000.0f)\n" + std::string(kSpin);
        const std::string plainShared = "module Shared\n{\n    int spins;\n\n    void init(float rate)\n    {\n"
                                        "        spins = 0;\n    }\n};\n\n";
        const std::string spinShared = "module Shared\n{\n    int spins;\n\n    void init(float rate)\n    {\n" + at96
                                     + "    }\n};\n\n";
        const std::string withShared = std::string("    Shared* shared;\n") + kSpinField;
        const std::string plainInit = "    void init(float rate)\n    {\n        spins = 0;\n    }\n\n";
        const std::string spinInit = "    void init(float rate)\n    {\n" + at96 + "    }\n\n";
        const int instances = kInstrument ? pg::Patch::kInstances : 1;
        for (const bool sharedSpins : { false, true })
        {
            const std::string text = (sharedSpins ? spinShared : plainShared) + program(withShared, "", sharedSpins ? plainInit : spinInit);
            const std::string row = sharedSpins ? "shared_init_at_96k" : "init_at_96k";
            r = pg::Patch::compile(pg::singleFile(text), static_cast<float>(kFs));
            P.eq(row + ".compiles", r.patch != nullptr ? 1 : 0, 1);
            if (!r.patch)
            {
                std::printf("%s", r.errors.c_str());
                continue;
            }
            P.eq(row + ".all_called_at_48k", r.patch->initsCalled(), 1 + instances);
            r.patch->reset(96000.0f);
            P.eq(row + ".stopped", static_cast<int>(r.patch->stopped()),
                 static_cast<int>(sharedSpins ? pg::Patch::Method::sharedInit : pg::Patch::Method::init));
            P.eq(row + ".none_after_it", r.patch->initsCalled(), sharedSpins ? 1 : 2);
            r.patch->reset(static_cast<float>(kFs));
            P.eq(row + ".new_again_at_48k", r.patch->stopped() == pg::Patch::Method::none && r.patch->initsCalled() == 1 + instances ? 1 : 0, 1);
        }

        // An end that never ends: the first instance's is stopped, and no other end is called (no other instance's, nor
        // Shared's): reset() calls one, and destroying it takes one's budget.
        const std::string endShared = "module Shared\n{\n    int ends;\n\n    void end()\n    {\n        ends = ends + 1;\n"
                                      "    }\n};\n\n";
        const std::string end = endShared + program(withShared, "", "    void end()\n    {\n" + std::string(kSpin) + "    }\n\n");
        r = pg::Patch::compile(pg::singleFile(end), static_cast<float>(kFs));
        P.eq("end.compiles", r.patch != nullptr ? 1 : 0, 1);
        if (r.patch)
        {
            r.patch->reset(static_cast<float>(kFs));
            P.eq("end.one_called", r.patch->endsCalled(), 1);
        }
        t0 = Clock::now();
        r.patch.reset();
        const double endMs = msSince(t0);
        P.le("end.seconds", endMs / 1000.0, kSecondsAtMost);
        std::printf("end: destroyed in %.0f ms\n", endMs);
    }

    // ---- STOPPED: a Patch a call stopped calls no end ----------------------------------------------------------------
    {
        // Its start (an instrument's) or process never ends, and its end never would.
        const std::string hooks = "    void end()\n    {\n" + std::string(kSpin) + "    }\n\n";
        const std::string text = kInstrument ? voice(kSpinField, "", kSpin, hooks) : program(kSpinField, kSpin, hooks);
        pg::Patch::Result r = pg::Patch::compile(pg::singleFile(text), static_cast<float>(kFs));
        P.eq("stopped.compiles", r.patch != nullptr ? 1 : 0, 1);
        if (r.patch)
        {
            std::vector<float> l(kBlock, 0.0f), rr(kBlock, 0.0f);
            const auto stopIt = [&] {
                if constexpr (kInstrument)
                    r.patch->start(0, 60.0f, 0.8f);
                else
                    r.patch->process(l.data(), rr.data(), kBlock);
            };
            const pg::Patch::Method call = kInstrument ? pg::Patch::Method::start : pg::Patch::Method::process;
            stopIt();
            P.eq("stopped.stops", static_cast<int>(r.patch->stopped()), static_cast<int>(call));
            r.patch->reset(static_cast<float>(kFs));
            P.eq("stopped.reset_calls_no_end", r.patch->endsCalled(), 0);
            P.eq("stopped.reset_makes_it_new", r.patch->stopped() == pg::Patch::Method::none ? 1 : 0, 1);
            stopIt();
            P.eq("stopped.stops_again", static_cast<int>(r.patch->stopped()), static_cast<int>(call));
            const double t0 = probe::threadMs();
            r.patch.reset();
            const double ms = probe::threadMs() - t0;
            P.le("stopped.destroyed_without_end_ms", ms, 250.0);
            std::printf("stopped: destroyed in %.1f ms of the thread's time (an end would take its budget)\n", ms);
        }
    }

    // ---- FIRST --------------------------------------------------------------------------------------------------------
    {
        // A, which plays; B, whose process (an instrument: its start) never ends.
        const std::string a = program("", "");
        const std::string b = kInstrument ? voice(kSpinField, "", kSpin) : program(kSpinField, kSpin);
        pg::Engine engine, alone;
        for (pg::Engine* e : { &engine, &alone })
        {
            e->prepare(kFs, kBlock);
            e->offer(compiled(a, 1));
            e->prepare(kFs, kBlock);
        }
        const probe::Stereo in = sineIn(second);
        const std::size_t half = second / 2 / kBlock * kBlock;
        probe::Stereo first(half), rest(in.size() - half);
        std::copy_n(in.l.begin(), half, first.l.begin());
        std::copy_n(in.r.begin(), half, first.r.begin());
        std::copy(in.l.begin() + static_cast<std::ptrdiff_t>(half), in.l.end(), rest.l.begin());
        std::copy(in.r.begin() + static_cast<std::ptrdiff_t>(half), in.r.end(), rest.r.begin());
        const probe::Stereo o1 = play(engine, first, static_cast<std::size_t>(-1), kInstrument);
        engine.offer(compiled(b, 2), true);
        const probe::Stereo o2 = play(engine, rest);
        const probe::Stereo r1 = play(alone, first, static_cast<std::size_t>(-1), kInstrument);
        const probe::Stereo r2 = play(alone, rest);
        pg::Engine::Stopped st;
        P.eq("first.stops", engine.lastStop(st) && st.program == 2 ? 1 : 0, 1);
        P.eq("first.call", static_cast<int>(st.call), static_cast<int>(kInstrument ? pg::Patch::Method::start : pg::Patch::Method::process));
        P.eq("first.reverted", st.reverted ? 1 : 0, 1);
        P.eq("first.at_its_first_block", static_cast<int64_t>(st.at), static_cast<int64_t>(half));
        P.eq("first.previous_plays", engine.playingPatch() != nullptr ? static_cast<int>(engine.playingPatch()->program()) : 0, 1);
        P.eq("first.settle_says_reverted", engine.settle(2) ? 1 : 0, 0);
        if constexpr (kInstrument)
        {
            // Its held key sounds again on it: a sine at 0.3 from the block after (its voice there restarted).
            P.ge("first.held_key_sounds_db", probe::rmsDb(o2.l, 4 * kBlock, rest.size() - 4 * kBlock), -15.0);
            P.le("first.no_step", maxStepOf(o2, 0, 8 * kBlock), 0.03);
        }
        else
            P.eq("first.same_bits_as_alone", probe::sameBits(o2.l, r2.l) && probe::sameBits(o2.r, r2.r) ? 1 : 0, 1);
        (void) o1;
        (void) r1;

        // Not revertible (compileNow's): it stops, and fades out (its input, or silence).
        engine.offer(compiled(b, 3));
        const probe::Stereo o3 = play(engine, rest);
        P.eq("first.unrevertible_stops", engine.lastStop(st) && st.program == 3 && !st.reverted ? 1 : 0, 1);
        P.le("first.unrevertible_no_step", maxStepOf(o3, 0, 8 * kBlock), 0.03);
        bool exact = true;
        for (std::size_t i = 6 * kBlock; i < o3.size() && exact; ++i)
            exact = kInstrument ? o3.l[i] == 0.0f : o3.l[i] == rest.l[i];
        P.eq("first.unrevertible_then_input_or_silence", exact ? 1 : 0, 1);
    }

    // ---- FIRST, LATER: a program that stops while the swap is under way, gone back from -----------------------------
    {
        // A, which plays (an effect: a quiet lowpass, its state its own); B: its fourth block (a voice's 49th part) never
        // ends (an effect: 0.5 throughout, far from A, so that the stopped side's exit from A's samples would step: its
        // crossfade turned back at 0.8, the stopped side weighs half in the block after).
        const std::string a = kInstrument ? program("", "")
                                          : "module Effect\n{\n    float zl, zr;\n\n"
                                            "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                                            "        for (int i = 0; i < n; ++i)\n        {\n"
                                            "            zl = zl + 0.2f * (left[i] - zl);\n            zr = zr + 0.2f * (right[i] - zr);\n"
                                            "            left[i] = 0.1f * zl;\n            right[i] = 0.1f * zr;\n        }\n    }\n};\n";
        const std::string b = kInstrument ? voice(kSpinField, kSpinFourth)
                                          : "module Effect\n{\n" + std::string(kSpinField)
                                            + "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                                            + kSpinFourth
                                            + "        for (int i = 0; i < n; ++i)\n        {\n"
                                              "            left[i] = 0.5f;\n            right[i] = 0.5f;\n"
                                              "        }\n    }\n};\n";
        pg::Engine engine, alone;
        for (pg::Engine* e : { &engine, &alone })
        {
            e->prepare(kFs, kBlock);
            e->offer(compiled(a, 1));
            e->prepare(kFs, kBlock);
        }
        const probe::Stereo in = sineIn(second / 2);
        const std::size_t half = in.size() / 2 / kBlock * kBlock;
        probe::Stereo first(half), rest(in.size() - half);
        std::copy_n(in.l.begin(), half, first.l.begin());
        std::copy_n(in.r.begin(), half, first.r.begin());
        std::copy(in.l.begin() + static_cast<std::ptrdiff_t>(half), in.l.end(), rest.l.begin());
        std::copy(in.r.begin() + static_cast<std::ptrdiff_t>(half), in.r.end(), rest.r.begin());
        play(engine, first, static_cast<std::size_t>(-1), kInstrument);
        play(alone, first, static_cast<std::size_t>(-1), kInstrument);
        engine.offer(compiled(b, 2), true);
        const probe::Stereo o2 = play(engine, rest);
        const probe::Stereo r2 = play(alone, rest);
        pg::Engine::Stopped st;
        P.eq("later.stops", engine.lastStop(st) && st.program == 2 && st.call == pg::Patch::Method::process ? 1 : 0, 1);
        P.eq("later.reverted", st.reverted ? 1 : 0, 1);
        P.eq("later.at_its_769th_sample", static_cast<int64_t>(st.at), static_cast<int64_t>(half + 768));
        P.eq("later.previous_plays", engine.playingPatch() != nullptr ? static_cast<int>(engine.playingPatch()->program()) : 0, 1);
        P.le("later.no_step", maxStepOf(o2, 0, 12 * kBlock), 0.03);
        P.eq("later.finite", probe::allFinite(o2.l) && probe::allFinite(o2.r) ? 1 : 0, 1);
        const std::size_t after = 8 * kBlock;                // the stop at 768, then 768 samples to go back
        if constexpr (kInstrument)
            P.ge("later.held_key_sounds_db", probe::rmsDb(o2.l, after, rest.size() - after), -15.0);
        else
        {
            const auto tail = [](const std::vector<float>& x) {
                return std::vector<float>(x.begin() + static_cast<std::ptrdiff_t>(after), x.end());
            };
            P.eq("later.then_same_bits_as_alone",
                 probe::sameBits(tail(o2.l), tail(r2.l)) && probe::sameBits(tail(o2.r), tail(r2.r)) ? 1 : 0, 1);
        }
    }

    // ---- STARTS: a voice that ended while the swap ran, its program then gone back to --------------------------------
    if constexpr (kInstrument)
    {
        // Two keys held; key 60's voice falls silent `decay` samples on (0: never) and its process then says it ended.
        // The program after stops past its `stopsAt`th sample.
        const auto counted = [&](const std::string& key, int size, int blocks, int decay, int stopsAt) {
            const std::string counts =
                "module Shared\n{\n    int starts, stops;\n};\n\nmodule Voice\n{\n    Shared* shared;\n    int left0;\n    bool held;\n"
                "    void start(float note, float velocity)\n    {\n        shared->starts += 1;\n        held = true;\n"
                "        left0 = note == 60 ? " + std::to_string(decay) + " : 0;\n    }\n"
                "    void stop()\n    {\n        shared->stops += 1;\n        held = false;\n    }\n"
                "    bool process(float* restrict left, float* restrict right, int n)\n    {\n        if (left0 > 0)\n        {\n"
                "            left0 -= n;\n            if (left0 <= 0)\n                return false;\n        }\n        return held;\n    }\n};\n";
            const std::string stopping = voice(kSpinField, "        count = count + n;\n        if (count > " + std::to_string(stopsAt)
                                                               + ")\n            while (1)\n                spins = spins + 1;\n");
            pg::Engine engine;
            engine.prepare(kFs, size);
            engine.offer(compiled(counts, 1));
            engine.prepare(kFs, size);
            const auto play = [&](const std::vector<pg::Event>& events) {
                probe::Stereo out(static_cast<std::size_t>(size));
                float* ch[2] = { out.l.data(), out.r.data() };
                engine.process(ch, 2, size, events);
            };
            const auto shared = [&engine](const char* path) {
                for (const pg::Patch::Field& f : engine.playingPatch()->fieldMap())
                    if (f.path == path)
                        return static_cast<int64_t>(engine.playingPatch()->read(f, 0));
                return int64_t{ -1 };
            };
            play({ { 0, pg::EventKind::noteOn, 60, 0.8f }, { 0, pg::EventKind::noteOn, 64, 0.8f } });
            for (int k = 1; k < blocks; ++k)
                play({});
            engine.offer(compiled(stopping, 2), true);
            for (int k = 0; k < 2048 / size + 2; ++k)
                play({});
            pg::Engine::Stopped st;
            P.eq(key + ".reverted", engine.lastStop(st) && st.program == 2 && st.reverted && engine.playingProgram() == 1 ? 1 : 0, 1);
            play({ { 0, pg::EventKind::noteOff, 60, 0.0f }, { 0, pg::EventKind::noteOff, 64, 0.0f } });
            play({});
            P.eq(key + ".started_again", shared("shared->starts"), int64_t{ 4 });
            P.eq(key + ".a_stop_each", shared("shared->stops"), int64_t{ 4 });
        };
        counted("starts.ends_by_itself", kBlock, 26, 26 * kBlock + 64, 600);
        counted("starts.block_past_the_fade", 2048, 2, 0, 1200);
    }

    // ---- GLIDE: an instrument's dial gliding as the Engine goes back ------------------------------------------------
    if constexpr (kInstrument)
    {
        // A voice that keeps the dial's last value of each call (`seen`), its program A; B the same, but its start
        // never ends (at the block's start), or its process from its 601st sample (mid-block).
        const std::string dial = "    param float level [[fminus::range(0, 1)]] [[fminus::default(0)]];\n    float seen;\n";
        const std::string keep = "        seen = level[n - 1];\n";
        const std::string a = voice(dial, keep);
        const double step = 1.0 / 960.0;                     // the glide's: 20 ms at 48 kHz
        {
            pg::Engine engine;
            engine.prepare(kFs, kBlock);
            engine.offer(compiled(a, 1));
            engine.prepare(kFs, kBlock);
            block(engine, 0.0f, true);
            for (int k = 1; k < 4; ++k)
                block(engine, 0.0f);
            block(engine, 1.0f);                             // the glide starts: 256 of its 960 samples
            const double before = newestVoiceField(engine, "seen");
            engine.offer(compiled(voice(dial + kSpinField, keep, kSpin), 2), true);
            block(engine, 1.0f);                             // B's start stops at once: A again, 512 of them
            pg::Engine::Stopped st;
            P.eq("glide.start.reverted", engine.lastStop(st) && st.program == 2 && st.reverted && st.call == pg::Patch::Method::start ? 1 : 0, 1);
            P.in("glide.start.before", before, 256.0 * step - 1e-4, 256.0 * step + 1e-4);
            const double seen = newestVoiceField(engine, "seen");
            P.in("glide.start.once_a_block", seen, 512.0 * step - 1e-4, 512.0 * step + 1e-4);
            std::printf("glide: from a start at the block's start, %.4f after a block of %.4f (a block's glide %.4f)\n", seen, before, 256.0 * step);
        }
        {
            pg::Engine engine;
            engine.prepare(kFs, kBlock);
            engine.offer(compiled(a, 1));
            engine.prepare(kFs, kBlock);
            block(engine, 0.0f, true);
            for (int k = 1; k < 4; ++k)
                block(engine, 0.0f);
            block(engine, 1.0f);                             // A's glide to 1 starts: 256 of its 960 samples, where A holds
            engine.offer(compiled(voice(dial + kSpinField, keep + kSpinAfter600), 2), true);
            block(engine, 1.0f);                             // B: its dials snap to 1
            block(engine, 1.0f);
            block(engine, 0.5f);                             // B glides to 0.5, and stops in it (its 601st sample)
            pg::Engine::Stopped st;
            const bool read = engine.lastStop(st);
            P.eq("glide.part.reverted", read && st.program == 2 && st.reverted && st.call == pg::Patch::Method::process ? 1 : 0, 1);
            const int from = static_cast<int>(st.at) - 7 * kBlock;   // its part's first sample in the block
            P.in("glide.part.mid_block", from, 1.0, kBlock - 1.0);
            const int to = from + 16;
            const double held = 256.0 * step;
            const double want = held + static_cast<double>(kBlock - to) * (0.5 - held) * step;   // from what A held to 0.5
            const double seen = newestVoiceField(engine, "seen");
            P.in("glide.part.from_what_it_held", seen, want - 1e-4, want + 1e-4);
            std::printf("glide: from a part at %d, %.4f at the block's end (from %.4f to 0.5 from %d: %.4f)\n", from, seen, held, to, want);
        }
        for (const int part : { 7, 15 })                     // of the block's sixteen: one mid-block, and its last
        {
            // A over 0 to 1, still at 0.5, its hooks keeping the dial and the beat; B's dial over 20 to 20000, gliding
            // in the block its process stops in, at that part. A's held key starts again at the part's end, from 0.5 on
            // the way to 0.6 (at the block's end: no glide yet).
            const std::string hooks = "#include \"host.fm\"\nmodule Shared\n{\n    param float level;\n    float at;\n"
                                      "    void noteOn(float note, float velocity) { at = level[0]; }\n};\n\n"
                                      "module Voice\n{\n    Shared* shared;\n    Host* host;\n"
                                      "    param float level [[fminus::range(0, 1)]] [[fminus::default(0)]];\n    float at, beat;\n"
                                      "    void start(float note, float velocity)\n    {\n        at = level[0];\n        beat = host->beat;\n    }\n"
                                      "    bool process(float* restrict left, float* restrict right, int n) { return true; }\n};\n";
            const std::string wide = voice("    param float freq [[fminus::range(20, 20000)]] [[fminus::default(20)]];\n" + std::string(kSpinField),
                                           "        count = count + n;\n        if (count > " + std::to_string(kBlock + 16 * part)
                                               + ")\n            while (1)\n                spins = spins + 1;\n");
            const std::string key = "glide.restart" + std::to_string(part);
            pg::Engine engine;
            engine.prepare(kFs, kBlock);
            engine.offer(compiled(hooks, 1));
            engine.prepare(kFs, kBlock);
            block(engine, 0.5f, true);
            for (int k = 1; k < 4; ++k)
                block(engine, 0.5f);
            engine.offer(compiled(wide, 2), true);
            block(engine, 0.5f);
            block(engine, 0.6f);
            pg::Engine::Stopped st;
            P.eq(key + ".reverted", engine.lastStop(st) && st.program == 2 && st.reverted
                                        && st.at == static_cast<uint64_t>(5 * kBlock + 16 * part) ? 1 : 0, 1);
            const int from = 16 * (part + 1);                // in the block, where the held key starts again
            const double want = 0.5 + (from < kBlock ? 0.1 * step : 0.0);
            P.near(key + ".start", newestVoiceField(engine, "at"), want, 1e-5);
            P.near(key + ".shared_note_on", newestVoiceField(engine, "shared->at"), want, 1e-5);
            P.near(key + ".beat", newestVoiceField(engine, "beat"), (5.0 * kBlock + from) * 2.0 / kFs, 1e-6);
        }
    }
    else
    {
        // The input held at 1 through a gain at 0, then 1: moved a block before the swap (gliding as it comes) or one
        // after it (in the crossfade). The program after, the same, stops in its third block.
        const std::string gain = "    param float gain [[fminus::range(0, 1)]] [[fminus::default(0)]];\n";
        const auto turned = [&gain](const std::string& extra, const std::string& before) {
            return "module Effect\n{\n" + gain + extra + "    void process(float* restrict left, float* restrict right, int n)\n    {\n" + before
                 + "        for (int i = 0; i < n; ++i)\n        {\n            left[i] = gain[i] * left[i];\n"
                   "            right[i] = gain[i] * right[i];\n        }\n    }\n};\n";
        };
        for (const bool before : { true, false })
        {
            const std::string key = before ? "glide.effect_gliding" : "glide.effect_in_the_fade";
            pg::Engine engine;
            engine.prepare(kFs, kBlock);
            engine.offer(compiled(turned("", ""), 1));
            engine.prepare(kFs, kBlock);
            probe::Stereo out(24 * kBlock);
            std::fill(out.l.begin(), out.l.end(), 1.0f);
            out.r = out.l;
            const int swap = 8, moves = before ? swap - 1 : swap + 1;
            for (int k = 0; k < 24; ++k)
            {
                if (k == swap)
                    engine.offer(compiled(turned(kSpinField, "        count = count + n;\n        if (count > 512)\n            while (1)\n"
                                                             "                spins = spins + 1;\n"), 2), true);
                std::array<float, pg::kMaxControls> norm{};
                norm[0] = k >= moves ? 1.0f : 0.0f;
                engine.setControls(norm);
                float* ch[2] = { out.l.data() + k * kBlock, out.r.data() + k * kBlock };
                engine.process(ch, 2, kBlock, {});
            }
            pg::Engine::Stopped st;
            P.eq(key + ".reverted", engine.lastStop(st) && st.program == 2 && st.reverted && engine.playingProgram() == 1 ? 1 : 0, 1);
            const double most = maxStepOf(out, kBlock, out.size() - kBlock);
            P.le(key + ".no_step", most, 0.006);
            P.near(key + ".gets_there", static_cast<double>(out.l.back()), 1.0, 0.0);
            std::printf("%s: the largest step %.4f\n", key.c_str(), most);
        }
    }

    // ---- RUN: through a Compiler, its audio thread running ----------------------------------------------------------
    {
        pg::Engine engine;
        engine.prepare(kFs, kBlock);
        pg::Compiler compiler(engine);
        compiler.setFreezing(false);
        compiler.setSelfTesting(false);
        std::atomic<bool> done{ false };
        std::atomic<float> blow{ 0.0f };
        std::atomic<double> level{ 0.0 };                // the last block's RMS
        std::atomic<double> worstGap{ 0.0 };             // the longest wait between two blocks' starts, ms
        std::atomic<int64_t> lastStart{ 0 };             // the last block's start, steady_clock ns
        std::thread audio([&] {
            probe::asAudioThread();                      // as a host's: above the threads that compile
            const probe::Stereo in = sineIn(kBlock);
            probe::Stereo out(kBlock);
            bool struck = false;
            auto last = std::chrono::steady_clock::now();
            while (!done.load())
            {
                const auto now = std::chrono::steady_clock::now();
                const double gap = std::chrono::duration<double, std::milli>(now - last).count();
                last = now;
                if (gap > worstGap.load())
                    worstGap.store(gap);
                // After worstGap, so that a reader who sees this start sees the wait that ended at it (waitedMs).
                lastStart.store(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count());
                out = in;
                std::array<float, pg::kMaxControls> norm{};
                norm[0] = blow.load();
                engine.setControls(norm);
                std::vector<pg::Event> events;
                if (kInstrument && !struck && engine.playing())
                {
                    pg::Event e;
                    e.kind = pg::EventKind::noteOn;
                    e.note = 60;
                    e.velocity = 0.8f;
                    events.push_back(e);
                    struck = true;
                }
                float* ch[2] = { out.l.data(), out.r.data() };
                engine.process(ch, 2, kBlock, events);
                double s = 0.0;
                for (const float x : out.l)
                    s += static_cast<double>(x) * static_cast<double>(x);
                level.store(std::sqrt(s / kBlock));
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        });
        // The longest wait between two blocks' starts since worstGap was cleared, the one still under way counted. When
        // the Compiler takes the thread for stopped, the thread is 20 ms or more into a wait that only its next block's
        // start puts in worstGap, so worstGap alone misses it while the thread is still kept from a core as this is
        // read. The start is read first: if it is the newest, the wait that ended at it is in worstGap already.
        const auto waitedMs = [&] {
            const int64_t began = lastStart.load();
            const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                                    std::chrono::steady_clock::now().time_since_epoch()).count();
            return std::max(worstGap.load(), static_cast<double>(now - began) * 1e-6);
        };
        // The newest block's meters. A read fails while the audio thread publishes them (Engine::meters), and a busy
        // machine can keep the thread from a core halfway through, so the read is tried again, for a second at most.
        const auto metersNow = [&](pg::Meters& out) {
            for (int k = 0; k < 1000; ++k)
            {
                if (engine.meters(out))
                    return true;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            return false;
        };
        const auto settle = [&] { std::this_thread::sleep_for(std::chrono::milliseconds(120)); };
        const pg::Sources fa = pg::singleFile(program("", ""));
        // A RUN of a program that stops at once: it fails, A plays on. The Compiler waits for the RUN's first blocks
        // unless the audio thread has called none for 20 ms (Compiler.h, "A program that stops": a host that calls
        // none); this thread, kept from a core that long (a busy hosted runner), lets it say how the RUN went before B
        // played, and B's stop is then a later one's (A again, under a new id). So the RUN is tried again, after A is
        // compiled again, when the thread waited kStarvedMs or more meanwhile: three times at most.
        const std::string bText = kInstrument ? voice(kSpinField, kSpin) : program(kSpinField, kSpin);
        pg::CompileStatus sa, sb;
        double starved = 0.0;                            // the last attempt's wait, when every one was starved
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            sa = compiler.compileNow(fa);
            settle();
            worstGap.store(0.0);
            compiler.request(pg::singleFile(bText));
            compiler.wait();
            sb = compiler.status();
            const double gap = waitedMs();
            starved = gap;
            if (gap < probe::kStarvedMs)
            {
                starved = 0.0;
                break;
            }
            std::printf("run: the audio thread waited %.1f ms between two blocks during the RUN: A again, the RUN again\n", gap);
            for (int k = 0; k < 300 && !compiler.status().stopped; ++k)   // B's stop said, A played again
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            settle();
        }
        P.eq("run.a_plays", sa.ok ? 1 : 0, 1);
        // Every attempt starved: the Compiler took the thread for stopped, as it should a host that calls no block, and
        // said how the RUN went before B played. The rows that need B to have played are skipped then, saying so.
        const auto judged = [&](const char* key) {
            if (starved == 0.0)
                return true;
            char why[200];
            std::snprintf(why, sizeof why, "the audio thread waited %.0f ms or more between two blocks in each of three RUNs "
                          "(the last %.1f ms; a busy machine): the Compiler took it for stopped, as a host that calls none",
                          probe::kStarvedMs, starved);
            probe::skip(P, key, why);
            return false;
        };
        if (judged("run.at_once_fails"))
            P.eq("run.at_once_fails", !sb.ok && sb.stopped ? 1 : 0, 1);
        if (judged("run.at_once_a_plays_on"))
            P.eq("run.at_once_a_plays_on", static_cast<int64_t>(sb.program), static_cast<int64_t>(sa.program));
        const std::string where = std::string(pg::kProgramName) + ":"
                                + positionOf(bText, kInstrument ? "bool process(" : "void process(", "process");
        if (judged("run.at_once_message"))
            P.eq("run.at_once_message",
                 sb.errors.rfind(where + ": error: process() ran past its budget: a loop that never ends?\n", 0) == 0 ? 1 : 0, 1);
        std::printf("run: %s", sb.errors.c_str());
        settle();
        pg::Meters m;
        const bool metered = metersNow(m);
        if (judged("run.at_once_engine_plays_a"))
            P.eq("run.at_once_engine_plays_a", metered && m.program == sa.program ? 1 : 0, 1);
        P.ge("run.at_once_sounding_db", probe::dbFromLin(level.load()), -30.0);
        // A RUN of one that stops when its dial turns: it plays, then it stops, and A plays again.
        const pg::Sources fc = pg::singleFile(program(kBlowDial, kBlow));
        compiler.request(fc);
        compiler.wait();
        const pg::CompileStatus sc = compiler.status();
        P.eq("run.later_plays", sc.ok ? 1 : 0, 1);
        settle();
        blow.store(1.0f);
        pg::CompileStatus later;
        for (int k = 0; k < 300; ++k)
        {
            later = compiler.status();
            if (later.stopped)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        blow.store(0.0f);
        P.eq("run.later_says_stopped", !later.ok && later.stopped ? 1 : 0, 1);
        P.eq("run.later_stopped_program", static_cast<int64_t>(later.stoppedProgram), static_cast<int64_t>(sc.program));
        P.eq("run.later_restored_a", later.restored == fa ? 1 : 0, 1);
        P.eq("run.later_new_program", later.program != sc.program && later.program != sa.program ? 1 : 0, 1);
        P.eq("run.later_message", later.errors.find("process() ran past its budget: a loop that never ends?") != std::string::npos ? 1 : 0, 1);
        settle();
        P.eq("run.later_engine_plays_it", metersNow(m) && m.program == later.program ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            // The held key starts again on the program played again.
            P.ge("run.later_sounding_db", probe::dbFromLin(level.load()), -30.0);
        }
        else
            P.ge("run.later_sounding_db", probe::dbFromLin(level.load()), -30.0);
        // One that stops while compileNow compiles, as a host's state load does on its own thread: compileNow's compile
        // long enough for the compiler's thread to look meanwhile (every 100 ms), and the program before the one that
        // stops slower still to compile, so that a compile of it begun then would end last.
        const auto slow = [](const std::string& tag, int functions) {
            std::string head = "// " + tag + "\n", through = "        for (int i = 0; i < n; ++i)\n        {\n            float y = left[i];\n";
            for (int k = 0; k < functions; ++k)
            {
                const std::string f = "f" + std::to_string(k);
                head += "float " + f + "(float x) { float y = x; for (int i = 0; i < " + std::to_string(3 + k % 5)
                      + "; ++i) y = y * 0.5f + sinf(y * " + std::to_string(k + 1) + ".0f) * 0.1f; return y; }\n";
                through += "            y = " + f + "(y);\n";
            }
            return pg::singleFile(head + program("    float seen;\n\n", through + "            seen = y;\n        }\n"));
        };
        bool free = true;
        int loadedPlay = 0, landed = 0, tries = 0;
        for (; tries < 2 && free; ++tries)
        {
            compiler.request(slow("before " + std::to_string(tries), 40));
            compiler.wait();
            const auto slowMs = static_cast<int>(compiler.status().ms);
            compiler.request(fc);
            compiler.wait();
            settle();
            blow.store(1.0f);                            // it stops within a few blocks, while the next line compiles
            const pg::CompileStatus state = compiler.compileNow(slow("loaded " + std::to_string(tries), 12), false);
            blow.store(0.0f);
            // The stop looked at, and a compile it began, which is not always seen as busy, done.
            std::this_thread::sleep_for(std::chrono::milliseconds(300 + 3 * slowMs));
            for (const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                 compiler.busy() && std::chrono::steady_clock::now() < until;)
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            free = !compiler.busy();
            const pg::CompileStatus after = compiler.status();
            loadedPlay += state.ok && after.ok && after.program == state.program ? 1 : 0;
            if (!free)
                break;                                   // (a RUN now would never land, and wait() never return)
            compiler.request(fa);
            compiler.wait();
            landed += compiler.status().ok && compiler.status().sources == fa ? 1 : 0;
        }
        P.eq("run.stop_while_loading_frees", free ? 1 : 0, 1);
        P.eq("run.stop_while_loading_plays", loadedPlay, 2);
        P.eq("run.stop_while_loading_next_run", landed, 2);

        // TWO. The RUN's compile is long enough (the functions) for the program that plays to stop meanwhile; a try in
        // which it did not is made again.
        {
            pg::Sources next = slow("two", 40);
            const std::string end = "            seen = y;\n        }\n";
            next[0].text.insert(next[0].text.find(end) + end.size(), "        while (1)\n            seen = seen + 1.0f;\n");
            pg::CompileStatus after;
            bool premise = false;
            for (int attempt = 0; attempt < 5 && !premise; ++attempt)
            {
                compiler.request(fa);
                compiler.wait();
                compiler.request(fc);
                compiler.wait();
                const uint64_t playing = compiler.status().program;
                settle();
                const uint64_t id = compiler.request(next);
                blow.store(1.0f);
                for (const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                     !engine.hasStopped(playing) && compiler.status().request != id && std::chrono::steady_clock::now() < until;)
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                premise = engine.hasStopped(playing) && compiler.status().request != id;
                compiler.wait();
                for (const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                     (after = compiler.status()).restored.empty() && std::chrono::steady_clock::now() < until;)
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                blow.store(0.0f);
            }
            P.eq("two.it_stopped_meanwhile", premise ? 1 : 0, 1);
            P.eq("two.status_of_the_run", !after.ok && after.stopped && after.sources == next && after.stoppedProgram == after.request ? 1 : 0, 1);
            P.eq("two.last_that_worked_again", after.restored == fa ? 1 : 0, 1);
            P.eq("two.not_silent", after.silent ? 0 : 1, 1);
            settle();
            P.eq("two.engine_plays_it", metersNow(m) && m.program == after.program ? 1 : 0, 1);
            P.ge("two.sounding_db", probe::dbFromLin(level.load()), -30.0);

            // Asked for before the compiler's thread has looked at the stop (every 100 ms: a try it was quicker in is made
            // again), a RUN that does not compile, and one that stops in its init.
            const pg::Sources broken = pg::singleFile("module");
            const pg::Sources spins = pg::singleFile(
                program(kSpinField, "", "    void init(float rate)\n    {\n" + std::string(kSpin) + "    }\n\n"));
            for (const bool init : { false, true })
            {
                const std::string row = init ? "two.stopped_in_init" : "two.not_compiled";
                const pg::Sources& failing = init ? spins : broken;
                uint64_t playing = 0, id = 0;
                premise = false;
                for (int attempt = 0; attempt < 5 && !premise; ++attempt)
                {
                    compiler.request(fa);
                    compiler.wait();
                    compiler.request(fc);
                    compiler.wait();
                    playing = compiler.status().program;
                    settle();
                    const uint64_t stops = engine.stops();
                    blow.store(1.0f);
                    for (const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                         engine.stops() == stops && std::chrono::steady_clock::now() < until;)
                        std::this_thread::sleep_for(std::chrono::microseconds(100));
                    premise = engine.stops() != stops && !compiler.busy() && compiler.status().ok;
                    id = compiler.request(failing);
                    compiler.wait();
                    after = compiler.status();
                    blow.store(0.0f);
                }
                std::printf("%s: %s  %s", row.c_str(), after.errors.c_str(), after.playedErrors.c_str());
                P.eq(row + ".premise", premise ? 1 : 0, 1);
                P.eq(row + ".its_own_status", !after.ok && after.request == id && after.sources == failing && after.stopped == init
                                                  && after.stoppedProgram == (init ? id : 0)
                                                  && (after.errors.find("init() ran past its budget") != std::string::npos) == init
                                                  && after.errors.find("process() ran past its budget") == std::string::npos ? 1 : 0, 1);
                P.eq(row + ".the_stop_beside", after.playedStopped == playing
                                                   && after.playedErrors.find("process() ran past its budget") != std::string::npos ? 1 : 0, 1);
                P.eq(row + ".last_that_worked_again", after.restored == fa && !after.silent ? 1 : 0, 1);
                settle();
                P.eq(row + ".engine_plays_it", metersNow(m) && m.program == after.program ? 1 : 0, 1);
            }
            // The program that plays stops while a RUN that does not compile is read, and the editor's check waits behind
            // it: the RUN's answer has what plays after it. A try in which it did not stop meanwhile is made again, twice
            // as long to read (how long a call takes to run past its budget is the machine's).
            {
                std::string functions;
                premise = false;
                for (int attempt = 0, k = 0; attempt < 5 && !premise; ++attempt)
                {
                    for (const int most = 6000 << attempt; k < most; ++k)
                        functions += "float g" + std::to_string(k) + "(float x) { return x * " + std::to_string(k) + ".5f + sinf(x) * cosf(x); }\n";
                    const pg::Sources slowBroken = pg::singleFile(functions + "module");
                    compiler.request(fa);
                    compiler.wait();
                    compiler.request(fc);
                    compiler.wait();
                    const uint64_t playing = compiler.status().program;
                    settle();
                    const uint64_t id = compiler.request(slowBroken);
                    blow.store(1.0f);
                    for (const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                         !engine.hasStopped(playing) && compiler.status().request != id && std::chrono::steady_clock::now() < until;)
                        std::this_thread::sleep_for(std::chrono::microseconds(100));
                    (void)compiler.check(slowBroken);
                    premise = engine.hasStopped(playing) && compiler.status().request != id;
                    after = compiler.answer(id);
                    blow.store(0.0f);
                }
                P.eq("two.check_waiting.premise", premise ? 1 : 0, 1);
                P.eq("two.check_waiting.answer", !after.ok && !after.silent && after.playedStopped != 0 && after.restored == fa ? 1 : 0, 1);
                P.eq("two.check_waiting.plays", after.plays != nullptr && after.plays->ok && after.plays->program == after.program
                                                    && after.plays->sources == fa ? 1 : 0, 1);
            }
            // The program that plays stops after a RUN that did not compile: that one's errors stay the draft's.
            compiler.request(fc);
            compiler.wait();
            const uint64_t playing = compiler.status().program;
            settle();
            compiler.request(broken);
            compiler.wait();
            const std::string errors = compiler.status().errors;
            blow.store(1.0f);
            for (const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                 (after = compiler.status()).restored.empty() && std::chrono::steady_clock::now() < until;)
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            blow.store(0.0f);
            P.eq("two.stops_later", !after.stopped && after.errors == errors && after.sources == broken && after.playedStopped == playing
                                        && after.restored == fa && !after.silent ? 1 : 0, 1);
        }

        // SILENT
        {
            const auto until = [&](auto&& said) {
                for (const auto by = std::chrono::steady_clock::now() + probe::kWorkWait; std::chrono::steady_clock::now() < by;)
                {
                    if (said(compiler.status()))
                        return true;
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
                return false;
            };
            const pg::CompileStatus loaded = compiler.compileNow(fc, false);
            P.eq("silent.plays_at_first", loaded.ok && !loaded.silent ? 1 : 0, 1);
            settle();
            blow.store(1.0f);
            P.eq("silent.stop_says_so", until([](const pg::CompileStatus& s) { return s.stopped && s.silent && s.restored.empty(); }) ? 1 : 0, 1);
            blow.store(0.0f);
            compiler.request(pg::singleFile("module"));
            compiler.wait();
            const pg::CompileStatus broken = compiler.status();
            P.eq("silent.failed_run_says_so", !broken.ok && !broken.stopped && broken.silent ? 1 : 0, 1);
            compiler.request(pg::singleFile(program(kSpinField, "", "    void init(float rate)\n    {\n" + std::string(kSpin) + "    }\n\n")));
            compiler.wait();
            const pg::CompileStatus init = compiler.status();
            P.eq("silent.stopped_run_says_so", !init.ok && init.stopped && init.silent && init.program != init.stoppedProgram ? 1 : 0, 1);
            compiler.request(fa);
            compiler.wait();
            P.eq("silent.then_plays", compiler.status().ok && !compiler.status().silent ? 1 : 0, 1);
            compiler.request(pg::singleFile("module"));
            compiler.wait();
            P.eq("silent.not_when_one_plays_on", !compiler.status().ok && !compiler.status().silent ? 1 : 0, 1);
        }
        done.store(true);
        audio.join();
    }

    // ---- WORDS: measure_output and trace ---------------------------------------------------------------------------
    {
        const pg::Sources files = pg::singleFile(program(kSpinField, kSpinLater));
        pg::measure::Request req;
        req.holdSeconds = 0.5f;
        req.tailSeconds = 0.2f;
        const std::string report = pg::measure::run(files, req);
        P.eq("words.measure_begins_with_it", report.rfind("Stopped: " + std::string(pg::kProgramName) + ":", 0) == 0 ? 1 : 0, 1);
        const std::size_t when = report.find("It stopped ");
        const double seconds = when == std::string::npos ? -1.0 : std::atof(report.c_str() + when + 11);
        P.in("words.measure_when_s", seconds, 0.24, 0.27);
        std::printf("measure: %s", report.substr(0, report.find('\n', when == std::string::npos ? 0 : when) + 1).c_str());

        pg::measure::TraceRequest tq;
        tq.render = req;
        tq.find = pg::measure::TraceFind::any;
        const pg::measure::TraceResult tr = pg::measure::trace(files, tq);
        P.eq("words.trace_call", static_cast<int>(tr.stopCall), static_cast<int>(pg::Patch::Method::process));
        bool line = false;
        for (const std::string& l : tr.lines)
            line = line || l.rfind("Stopped: ", 0) == 0;
        P.eq("words.trace_line", line ? 1 : 0, 1);
    }

    // ---- COST ---------------------------------------------------------------------------------------------------------
    {
        double on = 0, off = 0, fon = 0, foff = 0, most = 0;
        std::string mostName;
        int same = 0, sameFrozen = 0, count = 0;
        const int voices = kInstrument ? 8 : 1;
        for (const pg::Example& e : pg::kExamples)
        {
            const Cost c = costOf(pg::withLibraryIncludes(pg::singleFile(e.source)), voices, 2.0);
            if (!c.loaded)
                continue;
            ++count;
            same += c.sameBits ? 1 : 0;
            sameFrozen += c.sameFrozenBits ? 1 : 0;
            on += c.on;
            off += c.off;
            fon += c.frozenOn;
            foff += c.frozenOff;
            if (c.taken > most)
            {
                most = c.taken;
                mostName = e.title;
            }
            std::printf("cost: %-16s %7.2f ms with the budget, %7.2f without (%+.1f%%); frozen %7.2f, %7.2f (%+.1f%%); "
                        "%s; the most a call took: %.4f%% of its budget\n",
                        e.title, c.on, c.off, 100.0 * (c.on / std::max(c.off, 1e-9) - 1.0), c.frozenOn, c.frozenOff,
                        100.0 * (c.frozenOn / std::max(c.frozenOff, 1e-9) - 1.0),
                        c.sameBits && c.sameFrozenBits ? "the same bits" : "other bits", 100.0 * c.taken);
        }
        P.eq("cost.examples_same_bits", same, count);
        P.eq("cost.examples_frozen_same_bits", sameFrozen, count);
        P.le("cost.examples_ratio", on / std::max(off, 1e-9), kCostRatio);
        P.le("cost.examples_frozen_ratio", fon / std::max(foff, 1e-9), kCostRatio);
        P.le("cost.most_of_a_budget", most, 0.01);
        std::printf("cost: the examples (%d, two seconds each at 48 kHz%s): %.1f ms with the budget, %.1f without (%+.2f%%); "
                    "frozen %.1f, %.1f (%+.2f%%); the most a call took of its budget: %.4f%% (%s)\n",
                    count, kInstrument ? ", eight voices" : "", on, off, 100.0 * (on / std::max(off, 1e-9) - 1.0), fon, foff,
                    100.0 * (fon / std::max(foff, 1e-9) - 1.0), 100.0 * most, mostName.c_str());
        if (const char* dir = std::getenv("PROBE_BUDGET_PROGRAM"); dir != nullptr && *dir != '\0' && std::filesystem::is_directory(dir))
        {
            const pg::Sources files = folderProgram(dir);
            for (const int v : { 1, voices })
            {
                const Cost c = costOf(files, v, 4.0);
                if (!c.loaded)
                {
                    std::printf("cost: the folder's program did not compile\n");
                    break;
                }
                std::printf("cost: the folder's program (%zu files, %d voice%s, four seconds): %.1f ms with the budget, %.1f "
                            "without (%+.2f%%); frozen %.1f, %.1f (%+.2f%%); %s; the most a call took: %.4f%% of its budget\n",
                            files.size(), v, v == 1 ? "" : "s", c.on, c.off, 100.0 * (c.on / std::max(c.off, 1e-9) - 1.0),
                            c.frozenOn, c.frozenOff, 100.0 * (c.frozenOn / std::max(c.frozenOff, 1e-9) - 1.0),
                            c.sameBits && c.sameFrozenBits ? "the same bits" : "other bits", 100.0 * c.taken);
                if (!kInstrument)
                    break;
            }
        }
    }
    return P.finish();
}
