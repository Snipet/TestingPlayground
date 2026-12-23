// PROBE name=fminus.contract timeout=120
//
// fminus.contract: what the plugin asks of a program (Patch.h), and what it says when a program does not fit. Each
// row compiles a small program for this plugin's kind (an effect's module Effect, an instrument's module Voice):
//   MODULE     a program without the main module is refused: "the plugin plays a module ...", naming the ones it has
//   METHOD     one without a required method (process; an instrument's start too) is refused: "... needs a method"
//   SIGNATURE  one whose method has other parameters than the plugin calls it with is refused (never called: a call
//              of another type would crash the host), and the message says how the plugin calls it, naming no line
//              of the program's (the plugin's own lines are not the author's)
//   ALLOCATES  one whose audio-thread method could reach calloc is refused: "it runs on the audio thread", with
//              FMinus's note naming the program's line that calls it
//   CHAIN      the look for a call that allocates goes into each function once: 28 functions, each calling the one before
//              twice, compile in the time of 28 (not of the 2^28 ways through them), and with a calloc in the first they
//              are refused, the note at its call
//   SYNTAX     a syntax error is FMinus's message, with the line and column in the program
//   DIALS      65 parameters: the first 64 are the dials, in order (Controls.h: the 32nd the host's last, the 33rd
//              the panel's first own dial, isPanelDial); the 65th gets a note (it keeps its default); the 64th, the
//              panel's last, reaches the program: at its default, then turned, once its glide is over
//   DEFAULTS   a module the main one holds has its parameters at their fminus::default when the program starts
//   INIT       init runs with the sample rate before the first block
//   SHARED     a module Shared is made once for the program: its init runs once, with the rate, before every instance's
//              init, which reads what it made through the main module's Shared* field; again at a new rate; the audio
//              thread reads it through the pointer; a Shared nothing points at is a note; a Shared::init of another
//              type is the plugin's message. An instrument's Shared's hooks (Patch.h, "Shared on its own"): tick, noteOn,
//              noteOff and a param named as a dial compile with no note and are the Patch's; a tick of another type is
//              the program's own, with a note at its place; a param no dial is named as is a note. The effect's: none
//              of them (no note)
//   INCLUDE    a program of several files (Sources.h): one that includes another compiles and plays what it includes;
//              the main module may be in an included file; two files that include a third read it once; an error in
//              an included file names that file and its line, after clang's include stack; an #include of a name no
//              file has is "file not found"; and a method of the wrong type is still the plugin's message, with the
//              shims after an #include
//   DEBUG      the plugin defines DEBUG (lang::kDefines) in every build: a program whose #ifdef DEBUG adds a field and
//              whose #if defined(DEBUG) && LEVEL >= 2 (LEVEL its own #ifndef default) picks a level compiles both ways:
//              as the plugin builds it (the field in its field map, the debug level out) and with #undef DEBUG at its
//              top (no field, the other level); its frozen copy (Patch::freeze) keeps the field, the program's layout
//              (one without DEBUG would not fit its instances); a #pragma panel line in an #if 0 is no panel line; a
//              name the plugin defines used in code is FMinus's error
//   WARNINGS   a switch on an enumerated value that misses a constant (no default) compiles and plays, with FMinus's
//              -Wswitch warning in the notes at its place (clang's note after it left out), and check() says it too
//   LOCALE     in a process whose LC_NUMERIC writes a decimal comma (a host's: CommaLocale.h), a program whose attributes
//              hold fractions compiles, checks, freezes and gives its IR, with the ranges as written, and the process's
//              locale is as it was after each
//   MEMORY     a main module whose instances (an instrument's 32) and Shared would take more than Patch::kMaxMemory is
//              refused before anything is allocated, by compile() and check(), at its largest field's declaration (an
//              #include's file, down through a module it holds), saying what one takes and what they take together; as
//              much in Shared alone, and arrays of arrays past what a size holds (where FMinus's own size wraps), too;
//              what is just within compiles
//   DEEP       programs that a program wrote (a sum of 2,000 terms, 1,000 chained ?:, 1,000 chained else ifs) checked,
//              compiled, frozen and given as IR from a thread of 512 KB, whose stack FMinus and LLVM would run past
//              (DeepStack.h). A program whose init and end hold an array of 1.6 MB runs them there too, whoever asks:
//              offered at another rate than it was compiled for, prepared again, restarted and destroyed from such a
//              thread, each init and end once and what init made read back; and run_function's call of a method as wide
//              (Patch::call); one with neither has no thread started for it. deepstack::run() itself: work on
//              another thread, nested work on the same one, an exception back on the caller's, the caller's
//              floating-point mode and locale there, its CPU time lent to the caller's (probe::threadMs); and on Linux,
//              in a child process that locks its memory (mlockall), the memory it touches alone, not its whole stack
//              (skipped where RLIMIT_MEMLOCK refuses as much)
#include "CommaLocale.h"
#include "Probe.h"

#include "Rig.h"

#include "Product.h"

#include "fminus/DeepStack.h"
#include "fminus/Numbers.h"

#include "fsdsp/core/ScopedFtz.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string>
#include <thread>

#if defined(_WIN32)
#include <windows.h>

#include <process.h>
#undef near                                          // windows.h's 16-bit leftovers
#undef far
#else
#include <pthread.h>
#include <sys/resource.h>
#endif
#if defined(__linux__)
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;

    // A program of this plugin's kind whose main module has `body` (and an instrument's start).
    std::string program(const std::string& before, const std::string& body)
    {
        if constexpr (kInstrument)
            return before + "module Voice\n{\n    float note;\n    void start(float n, float v) { note = n; }\n" + body +
                   "};\n";
        else
            return before + "module Effect\n{\n" + body + "};\n";
    }

    // The process method with `inner` as its loop's body (left[i] and right[i] in scope).
    std::string process(const std::string& inner)
    {
        if constexpr (kInstrument)
            return "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n" + inner + "        }\n        return true;\n    }\n";
        else
            return "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n" + inner + "        }\n    }\n";
    }

    bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

    pg::Patch::Result compile(const std::string& source)
    {
        pg::Patch::Result r = pg::Patch::compile(source, 48000.0f);
        std::printf("----\n%s%s", r.errors.c_str(), r.notes.c_str());
        return r;
    }

    pg::Patch::Result compile(const pg::Sources& files)
    {
        pg::Patch::Result r = pg::Patch::compile(files, 48000.0f);
        std::printf("----\n%s%s", r.errors.c_str(), r.notes.c_str());
        return r;
    }

    // The first sample of `program`'s output for an input of 1s (an effect) or one note (an instrument).
    float firstSample(const std::string& source)
    {
        probe::Rig rig(48000.0, 256);
        if (!rig.load(source))
            return -1.0f;
        probe::Stereo in(256);                           // an instrument's: silence; an effect's: 1s
        if constexpr (!kInstrument)
        {
            std::fill(in.l.begin(), in.l.end(), 1.0f);
            std::fill(in.r.begin(), in.r.end(), 1.0f);
        }
        const probe::Stereo out = rig.run(in, 256, { { 0, pg::EventKind::noteOn, 60, 1.0f } });
        return out.l[16];
    }

    // `work` on a thread of 512 KB, macOS's for one the plugin starts, waited for; false when there was none to be had.
    bool onSmallStack(const std::function<void()>& work)
    {
        constexpr std::size_t kSmall = 512 * 1024;
        void* const p = const_cast<std::function<void()>*>(&work);
#if defined(_WIN32)
        const auto start = [](void* w) -> unsigned {
            (*static_cast<const std::function<void()>*>(w))();
            return 0;
        };
        const std::uintptr_t made = _beginthreadex(nullptr, static_cast<unsigned>(kSmall), start, p, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        if (made == 0)
            return false;
        WaitForSingleObject(reinterpret_cast<HANDLE>(made), INFINITE);
        CloseHandle(reinterpret_cast<HANDLE>(made));
        return true;
#else
        pthread_attr_t how;
        pthread_attr_init(&how);
        pthread_attr_setstacksize(&how, kSmall);
        pthread_t thread{};
        const bool made = pthread_create(&thread, &how, [](void* w) -> void* {
            (*static_cast<const std::function<void()>*>(w))();
            return nullptr;
        }, p) == 0;
        pthread_attr_destroy(&how);
        if (made)
            pthread_join(thread, nullptr);
        return made;
#endif
    }

    // The most memory the process has held, MB (0 where it cannot be asked).
    double mostResidentMb()
    {
#if defined(_WIN32)
        return 0.0;
#else
        rusage u{};
        getrusage(RUSAGE_SELF, &u);
#if defined(__APPLE__)
        return static_cast<double>(u.ru_maxrss) / (1024.0 * 1024.0);
#else
        return static_cast<double>(u.ru_maxrss) / 1024.0;
#endif
#endif
    }

#if defined(__linux__)
    // What the process holds of its memory now, MB.
    double residentMb()
    {
        long total = 0, pages = 0;
        if (std::FILE* f = std::fopen("/proc/self/statm", "r"); f != nullptr)
        {
            if (std::fscanf(f, "%ld %ld", &total, &pages) != 2)
                pages = 0;
            std::fclose(f);
        }
        return static_cast<double>(pages) * static_cast<double>(sysconf(_SC_PAGESIZE)) / (1024.0 * 1024.0);
    }

    // The memory a deepstack::run() adds to a process that locks its own (mlockall with MCL_FUTURE, in a child of this
    // one), MB; -1 when it may not lock as much as the stack takes, 254 when the child ended otherwise.
    int lockedRunMb()
    {
        constexpr int kRefused = 255, kFailed = 254;
        std::fflush(stdout);
        const pid_t child = fork();
        if (child == 0)
        {
            rlimit most{};
            if (getrlimit(RLIMIT_MEMLOCK, &most) == 0)
            {
                most.rlim_cur = most.rlim_max;
                setrlimit(RLIMIT_MEMLOCK, &most);
            }
            int code = kRefused;
            void* room = MAP_FAILED;
            if (mlockall(MCL_FUTURE) == 0)
                room = mmap(nullptr, pg::deepstack::kBytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (room != MAP_FAILED)
            {
                munmap(room, pg::deepstack::kBytes);
                const std::thread::id me = std::this_thread::get_id();
                const double before = residentMb();
                double within = 0.0;
                bool there = false;
                pg::deepstack::run([&] {
                    within = residentMb();
                    there = std::this_thread::get_id() != me;
                });
                code = there && before > 0.0 ? static_cast<int>(std::clamp(within - before, 0.0, 253.0)) : kFailed;
            }
            _exit(code);
        }
        int status = 0;
        if (child < 0 || waitpid(child, &status, 0) != child || !WIFEXITED(status))
            return kFailed;
        return WEXITSTATUS(status) == kRefused ? -1 : WEXITSTATUS(status);
    }
#endif
}

PROBE(fminus, contract)
{
    const char* mod = kInstrument ? "Voice" : "Effect";

    // MODULE
    {
        const auto r = compile("module Other\n{\n    float x;\n};\n");
        P.eq("module.refused", r.patch ? 0 : 1, 1);
        P.eq("module.says_which", has(r.errors, (std::string("plays a module ") + mod).c_str()) ? 1 : 0, 1);
        P.eq("module.names_what_it_has", has(r.errors, "Other") ? 1 : 0, 1);
    }

    // METHOD
    {
        const auto r = compile(kInstrument ? "module Voice\n{\n    bool process(float* l, float* r, int n) { return false; }\n};\n"
                                           : "module Effect\n{\n    float x;\n};\n");
        P.eq("method.refused", r.patch ? 0 : 1, 1);
        P.eq("method.says_needs", has(r.errors, "needs a method") ? 1 : 0, 1);
        P.eq("method.names_it", has(r.errors, kInstrument ? "void start(float note, float velocity)"
                                                          : "void process(float* restrict left") ? 1 : 0, 1);
    }

    // SIGNATURE
    {
        const std::string wrong = kInstrument ? "    bool process(float* restrict left, int n) { return false; }\n"
                                              : "    void process(float* restrict left, int n) { left[0] = 0; }\n";
        const auto r = compile(program("", wrong));
        P.eq("signature.refused", r.patch ? 0 : 1, 1);
        P.eq("signature.says_how", has(r.errors, (std::string(mod) + "::process: the plugin calls it as `").c_str()) ? 1 : 0,
             1);
        P.eq("signature.names_no_plugin_line", has(r.errors, "program.fm:1") || has(r.errors, "program.fm:2") ? 1 : 0, 0);
    }

    // ALLOCATES
    {
        const auto r = compile(program("", process("            float* t = calloc(4, 4);\n            left[i] = t[0];\n")));
        P.eq("allocates.refused", r.patch ? 0 : 1, 1);
        P.eq("allocates.says_audio_thread", has(r.errors, "it runs on the audio thread") ? 1 : 0, 1);
        P.eq("allocates.notes_calloc", has(r.errors, "calloc") ? 1 : 0, 1);
    }

    // CHAIN
    {
        const auto chain = [](const std::string& first) {
            std::string s = "float f0(float x) { " + first + " }\n";
            for (int k = 1; k <= 28; ++k)
            {
                const std::string before = "f" + std::to_string(k - 1);
                s += "float f" + std::to_string(k) + "(float x) { return " + before + "(x) + " + before + "(x + 1); }\n";
            }
            return program(s, process("            left[i] = f28(left[i]);\n"));
        };
        const double t0 = probe::threadMs();
        const auto r = compile(chain("return x * 1.1f;"));
        const double seconds = (probe::threadMs() - t0) / 1000.0;
        P.eq("chain.compiles", r.patch ? 1 : 0, 1);
        P.le("chain.cpu_seconds", seconds, 10.0);
        const auto bad = compile(chain("float* t = calloc(4, 4); return t[0] + x;"));
        P.eq("chain.allocating_refused", bad.patch ? 0 : 1, 1);
        P.eq("chain.notes_the_call", has(bad.errors, "program.fm:1:32: note") && has(bad.errors, "calloc") ? 1 : 0, 1);
    }

    // SYNTAX
    {
        const auto r = compile(program("", process("            left[i] = right[i] +;\n")));
        P.eq("syntax.refused", r.patch ? 0 : 1, 1);
        const int line = kInstrument ? 9 : 7;            // the line of `left[i] = right[i] +;` in program()
        P.eq("syntax.has_line", has(r.errors, ("program.fm:" + std::to_string(line) + ":").c_str()) ? 1 : 0, 1);
    }

    // DIALS
    {
        std::string params;
        for (int k = 1; k <= pg::kMaxControls + 1; ++k)
            params += "    param float p" + std::to_string(k) + " [[fminus::range(0, 100)]] [[fminus::default(" +
                      std::to_string(k) + ")]];\n";
        const auto r = compile(program("", params + process("            left[i] = p1[i];\n")));
        P.eq("dials.compiles", r.patch ? 1 : 0, 1);
        if (r.patch)
        {
            int used = 0;
            for (const pg::Control& c : r.patch->controls())
                used += c.used ? 1 : 0;
            P.eq("dials.all_slots", used, pg::kMaxControls);
            const std::string last = r.patch->controls()[pg::kMaxControls - 1].name;
            P.eq("dials.in_order", last == "p" + std::to_string(pg::kMaxControls) ? 1 : 0, 1);
            P.near("dials.default", static_cast<double>(r.patch->controls()[2].def), 3.0, 1e-6);
        }
        P.eq("dials.next_noted", has(r.notes, "p" + std::to_string(pg::kMaxControls + 1) + " has no dial") ? 1 : 0, 1);
        P.eq("dials.host_then_panel", !pg::isPanelDial(pg::kHostControls - 1) && pg::isPanelDial(pg::kHostControls)
                                          && pg::isPanelDial(pg::kMaxControls - 1) && !pg::isPanelDial(pg::kMaxControls) ? 1 : 0, 1);
        // The last panel dial plays: p64 / 100, at its default (64), then turned to a quarter (25) at 50 ms.
        probe::Rig rig(48000.0, 256);
        const std::string last = "p" + std::to_string(pg::kMaxControls);
        if (rig.load(program("", params + process("            left[i] = 0.01f * " + last + "[i];\n"))))
        {
            probe::Stereo in(4800);
            if constexpr (!kInstrument)
            {
                std::fill(in.l.begin(), in.l.end(), 1.0f);
                std::fill(in.r.begin(), in.r.end(), 1.0f);
            }
            const probe::Stereo out = rig.run(in, 256, { { 0, pg::EventKind::noteOn, 60, 1.0f } }, {},
                                              [](std::size_t at, std::array<float, pg::kMaxControls>& n) {
                                                  if (at >= 2400)
                                                      n[pg::kMaxControls - 1] = 0.25f;
                                              });
            std::printf("DIALS: %s plays %.4f, then %.4f\n", last.c_str(), static_cast<double>(out.l[100]),
                        static_cast<double>(out.l[4700]));
            P.near("dials.last_panel_default", static_cast<double>(out.l[100]), 0.01 * pg::kMaxControls, 1e-5);
            P.near("dials.last_panel_turned", static_cast<double>(out.l[4700]), 0.25, 1e-5);
        }
        else
        {
            P.eq("dials.last_panel_default", 0, 1);
            P.eq("dials.last_panel_turned", 0, 1);
        }
    }

    // DEFAULTS: a held module's parameter at its default (0.25), read in the main module's process.
    {
        const std::string before = "module Gain\n{\n    param float g [[fminus::default(0.25)]];\n"
                                   "    float apply(float x) { return g[0] * x; }\n};\n";
        const std::string inner = kInstrument ? "            left[i] = gain.apply(1);\n" : "            left[i] = gain.apply(left[i]);\n";
        const float y = firstSample(program(before, "    Gain gain;\n" + process(inner)));
        P.near("defaults.held_module_param", static_cast<double>(y), 0.25, 1e-7);
    }

    // INIT: the rate, before the first block.
    {
        const std::string body = "    float rate;\n    void init(float r) { rate = r; }\n" +
                                 process("            left[i] = rate / 100000;\n");
        const float y = firstSample(program("", body));
        P.near("init.rate", static_cast<double>(y), 0.48, 1e-6);
    }
    // SHARED
    {
        const std::string shared = "module Shared\n{\n    float rate;\n    int inits;\n    float table[64];\n"
                                   "    void init(float r)\n    {\n        rate = r;\n        inits += 1;\n"
                                   "        for (int k = 0; k < 64; ++k)\n            table[k] = k;\n    }\n};\n";
        const std::string body = "    Shared* shared;\n    float seenRate;\n    int seenInits;\n"
                                 "    void init(float r)\n    {\n        seenRate = shared->rate;\n        seenInits = shared->inits;\n    }\n"
                                 + process("            left[i] = shared->table[7] / 10 + seenInits * 0.1f + seenRate / 1000000;\n");
        const std::string lines = "#pragma panel number seenInits\n#pragma panel number seenRate 0 200000\n";
        const pg::Patch::Result r = compile(program(lines + shared, body));
        P.eq("shared.compiles", r.patch ? 1 : 0, 1);
        P.eq("shared.no_note", r.notes.empty() ? 1 : 0, 1);
        if (r.patch)
        {
            P.eq("shared.made", r.patch->shared() ? 1 : 0, 1);
            bool every = r.patch->instances() == (kInstrument ? pg::Patch::kInstances : 1);
            for (int i = 0; i < r.patch->instances(); ++i)
                every = every && r.patch->tap(0, i) == 1.0f && r.patch->tap(1, i) == 48000.0f;
            P.eq("shared.init_once_before_every_instance", every ? 1 : 0, 1);
            r.patch->reset(96000.0f);
            bool again = true;
            for (int i = 0; i < r.patch->instances(); ++i)
                again = again && r.patch->tap(0, i) == 1.0f && r.patch->tap(1, i) == 96000.0f;
            P.eq("shared.again_at_a_new_rate", again ? 1 : 0, 1);
        }
        P.near("shared.read_on_the_audio_thread", static_cast<double>(firstSample(program(shared, body))), 0.848, 1e-5);
        const pg::Patch::Result lone = compile(program(shared, process("            left[i] = 0;\n")));
        P.eq("shared.unreached_note", lone.patch && has(lone.notes, std::string("no field of ") + mod) ? 1 : 0, 1);
        P.eq("shared.none_without_it", lone.patch && !compile(program("", process("            left[i] = 0;\n"))).patch->shared() ? 1 : 0, 1);
        const pg::Patch::Result wrong = compile(program("module Shared\n{\n    float x;\n    void init() { x = 1; }\n};\n",
                                                        "    Shared* shared;\n" + process("            left[i] = shared->x;\n")));
        P.eq("shared.init_signature", !wrong.patch && has(wrong.errors, "Shared::init: the plugin calls it as `void init(float rate)`") ? 1 : 0, 1);
        // Its hooks (an instrument's only).
        const std::string hooks = "module Shared\n{\n    param float level;\n    float y;\n    int notes;\n"
                                  "    void tick(int n) { y += level[0] * (float)n; }\n"
                                  "    void noteOn(float note, float velocity) { notes += 1; }\n"
                                  "    void noteOff(float note) { notes -= 1; }\n};\n";
        const std::string reads = "    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n    Shared* shared;\n"
                                  + process("            left[i] = shared->y * 0.0001f;\n");
        const pg::Patch::Result h = compile(program(hooks, reads));
        P.eq("shared.hooks_compile", h.patch && h.notes.empty() ? 1 : 0, 1);
        if constexpr (kInstrument)
            P.eq("shared.hooks_are_its", h.patch && h.patch->sharedTicks() && h.patch->sharedNotes() && h.patch->sharedDials() == 1u ? 1 : 0, 1);
        else
            P.eq("shared.effect_has_none", h.patch && !h.patch->sharedTicks() && !h.patch->sharedNotes() && h.patch->sharedDials() == 0 ? 1 : 0, 1);
        const pg::Patch::Result other = compile(program("module Shared\n{\n    float x;\n    float tick() { x += 1; return x; }\n"
                                                        "    param float stray;\n};\n",
                                                        "    Shared* shared;\n" + process("            left[i] = shared->x;\n")));
        if constexpr (kInstrument)
        {
            P.eq("shared.tick_otherwise_note", other.patch && !other.patch->sharedTicks()
                                                   && has(other.notes, "program.fm:4:11: note: Shared::tick is not declared as the plugin calls it (`void tick(int n)`)") ? 1 : 0, 1);
            P.eq("shared.stray_param_note", other.patch && has(other.notes, "Shared::stray reads no dial") ? 1 : 0, 1);
        }
        else
            P.eq("shared.effect_no_notes", other.patch && other.notes.empty() ? 1 : 0, 1);
    }

    // INCLUDE
    {
        // The output's first sample, scaled by a function from another file.
        const pg::Sources two{ { "program.fm", "#include \"gain.fm\"\n" + program("", process("            left[i] = half(1.0f);\n")) },
                               { "gain.fm", "float half(float x) { return 0.5f * x; }\n" } };
        const auto r = compile(two);
        P.eq("include.compiles", r.patch ? 1 : 0, 1);
        P.eq("include.patch_keeps_files", r.patch && r.patch->sources() == two ? 1 : 0, 1);
        if (r.patch)
        {
            probe::Rig rig(48000.0, 256);
            P.eq("include.rig_loads", rig.load(two) ? 1 : 0, 1);
            const probe::Stereo out = rig.run(probe::Stereo(256), 256, { { 0, pg::EventKind::noteOn, 60, 1.0f } });
            P.near("include.plays_it", static_cast<double>(out.l[16]), 0.5, 1e-6);
        }

        // The main module in an included file: the program's own file only includes it.
        const auto inside = compile(pg::Sources{ { "program.fm", "#include \"main.fm\"\n" },
                                                 { "main.fm", program("", process("            left[i] = 0.25f;\n")) } });
        P.eq("include.main_module_included", inside.patch ? 1 : 0, 1);

        // Two files include a third: read once (a second reading would define its function twice).
        const auto diamond = compile(pg::Sources{
            { "program.fm", "#include \"a.fm\"\n#include \"b.fm\"\n" + program("", process("            left[i] = a() + b();\n")) },
            { "a.fm", "#include \"common.fm\"\nfloat a() { return one(); }\n" },
            { "b.fm", "#include \"common.fm\"\n#include \"program.fm\"\nfloat b() { return one(); }\n" },
            { "common.fm", "float one() { return 1.0f; }\n" } });
        P.eq("include.diamond_once", diamond.patch ? 1 : 0, 1);

        // An error in an included file: its name and line, after the include stack.
        const auto wrong = compile(pg::Sources{ { "program.fm", "#include \"lib.fm\"\n" + program("", process("            left[i] = 0.0f;\n")) },
                                                { "lib.fm", "float f(float x)\n{\n    return y;\n}\n" } });
        P.eq("include.error_refused", wrong.patch ? 0 : 1, 1);
        P.eq("include.error_names_file", has(wrong.errors, "lib.fm:3:12: error: use of undeclared identifier 'y'") ? 1 : 0, 1);
        P.eq("include.error_stack", has(wrong.errors, "In file included from program.fm:1:") ? 1 : 0, 1);

        // A name no file has.
        const auto missing = compile(pg::Sources{ { "program.fm", "#include \"nope.fm\"\n" + program("", process("")) } });
        P.eq("include.missing_refused", missing.patch ? 0 : 1, 1);
        P.eq("include.missing_says", has(missing.errors, "program.fm:1:10: error: 'nope.fm' file not found") ? 1 : 0, 1);

        // The plugin's message for a method of the wrong type, with an #include before the main module.
        const std::string bad = kInstrument ? "    bool process(float* restrict left, int n) { return false; }\n"
                                            : "    void process(float* restrict left, int n) { left[0] = 0; }\n";
        const auto shim = compile(pg::Sources{ { "program.fm", "#include \"gain.fm\"\n" + program("", bad) },
                                               { "gain.fm", "float half(float x) { return 0.5f * x; }\n" } });
        P.eq("include.signature_refused", shim.patch ? 0 : 1, 1);
        P.eq("include.signature_says_how",
             has(shim.errors, (std::string(mod) + "::process: the plugin calls it as `").c_str()) ? 1 : 0, 1);
    }

    // DEBUG
    {
        const std::string source = program("#ifndef LEVEL\n#define LEVEL 2\n#endif\n",
                                           "    param float gain [[fminus::range(0, 1)]] [[fminus::default(1)]];\n"
                                           "#ifdef DEBUG\n    float peak;                          // a debug build's\n#endif\n"
                                           + process("#if defined(DEBUG) && LEVEL >= 2\n            left[i] = 0.25f * gain[i];\n"
                                                     "#else\n            left[i] = 0.5f * gain[i];\n#endif\n"
                                                     "#ifdef DEBUG\n            peak = fmaxf(peak, fabsf(left[i]));\n#endif\n"));
        const auto hasField = [](const pg::Patch::Result& r, const char* name) {
            if (!r.patch)
                return false;
            for (const pg::Patch::Field& f : r.patch->fieldMap())
                if (f.path == name)
                    return true;
            return false;
        };
        const auto debug = compile(source);
        const auto plain = compile("#undef DEBUG\n" + source);
        const float a = firstSample(source), b = firstSample("#undef DEBUG\n" + source);
        std::printf("DEBUG: first sample %.6f with DEBUG, %.6f without\n", static_cast<double>(a), static_cast<double>(b));
        P.eq("debug.compiles", debug.patch && debug.errors.empty() && debug.notes.empty() ? 1 : 0, 1);
        P.eq("debug.field", hasField(debug, "peak") ? 1 : 0, 1);
        P.eq("debug.undef_compiles", plain.patch && plain.errors.empty() ? 1 : 0, 1);
        P.eq("debug.undef_no_field", plain.patch && !hasField(plain, "peak") ? 1 : 0, 1);
        P.eq("debug.both_ways", a > 0.0f && b > 0.0f && std::fabs(b - 2.0f * a) < 1e-6f ? 1 : 0, 1);
        // The frozen copy is built with DEBUG too: the program's layout, so it plays through its instances.
        if (debug.patch)
        {
            std::array<float, pg::kMaxControls> values{};
            values[0] = 1.0f;
            std::string why;
            const auto frozen = pg::Patch::freeze(debug.patch->recipe(), values, why);
            std::printf("DEBUG: frozen %s%s\n", frozen ? "yes" : "no: ", why.c_str());
            P.eq("debug.frozen_keeps_layout", frozen ? 1 : 0, 1);
        }
        else
            P.eq("debug.frozen_keeps_layout", 0, 1);
        // A panel line set aside in an #if 0 is none.
        const auto aside = compile(program("", "    param float gain [[fminus::range(0, 1)]] [[fminus::default(1)]];\n"
                                               "#if 0\n#pragma panel label gain \"HIDDEN\"\n#endif\n"
                                               "#pragma panel label gain \"SHOWN\"\n"
                                               + process("            left[i] = gain[i];\n")));
        P.eq("debug.panel_line_skipped", aside.patch && aside.patch->panel().labels[0] == "SHOWN" ? 1 : 0, 1);
        // A macro is read in conditions only: the plugin's DEBUG named in code is FMinus's error.
        const auto inCode = compile(program("", process("            left[i] = DEBUG;\n")));
        P.eq("debug.macro_in_code_refused", !inCode.patch && has(inCode.errors, "'DEBUG' is a macro") ? 1 : 0, 1);
    }

    // WARNINGS
    {
        const std::string wave = "enum Wave { SAW, SQUARE, NOISE };\n"
                                 "float wave(enum Wave w)\n{\n    switch (w)\n    {\n        case SAW: return 1;\n"
                                 "        case SQUARE: return -1;\n    }\n    return 0;\n}\n";
        const std::string source = program(wave, process("            left[i] = 0.5f * wave(SAW);\n"));
        const auto r = compile(source);
        const std::string at = "program.fm:4:13: warning: enumeration value 'NOISE' not handled in switch [-Wswitch]";
        P.eq("warnings.compiles", r.patch && r.errors.empty() ? 1 : 0, 1);
        P.eq("warnings.in_notes", has(r.notes, at) ? 1 : 0, 1);
        P.eq("warnings.note_left_out", has(r.notes, "add missing switch cases") ? 0 : 1, 1);
        P.eq("warnings.plays", firstSample(source) > 0.0f ? 1 : 0, 1);
        const pg::Patch::Result checked = pg::Patch::check(pg::singleFile(source));
        std::printf("----\ncheck: %s", checked.errors.c_str());
        P.eq("warnings.check_says", has(checked.errors, at) && !has(checked.errors, ": error:") ? 1 : 0, 1);
    }

    // LOCALE
    {
        const probe::CommaLocale comma;
        if (!comma)
            for (const char* key : { "locale.compiles", "locale.checks", "locale.freezes", "locale.ir", "locale.process_stays" })
                probe::skip(P, key, probe::CommaLocale::kNone);
        else
        {
            const std::string source = program("", "    param float gain [[fminus::range(0.5, 8)]] [[fminus::default(2.5)]];\n"
                                                       + process("            left[i] = 0.125f * gain[i];\n"));
            const auto r = compile(source);
            P.eq("locale.compiles", r.patch && r.errors.empty() && r.notes.empty() && r.patch->controls()[0].min == 0.5f
                                        && r.patch->controls()[0].def == 2.5f ? 1 : 0, 1);
            const pg::Patch::Result checked = pg::Patch::check(pg::singleFile(source));
            std::printf("----\ncheck in %s: %s", comma.name().c_str(), checked.errors.c_str());
            P.eq("locale.checks", checked.errors.empty() ? 1 : 0, 1);
            std::array<float, pg::kMaxControls> values{};
            values[0] = 2.5f;
            std::string why, frozenIr;
            pg::Patch::Ir ir;
            const auto frozen = r.patch ? pg::Patch::freeze(r.patch->recipe(), values, why) : nullptr;
            P.eq("locale.freezes", frozen ? 1 : 0, 1);
            P.eq("locale.ir", r.patch && pg::Patch::ir(r.patch->recipe(), ir, why)
                                  && pg::Patch::frozenIr(r.patch->recipe(), values, frozenIr, why) && !ir.optimised.empty() ? 1 : 0, 1);
            char half[8];
            std::snprintf(half, sizeof half, "%.1f", 0.5);
            P.eq("locale.process_stays", probe::CommaLocale::current() == comma.name() && std::string(half) == "0,5" ? 1 : 0, 1);
        }
    }

    // MEMORY
    {
        // A field of `floats` floats in the main module.
        const auto line = [&](const std::string& floats) { return program("", "    float line[" + floats + "];\n" + process("            left[i] += line[i];\n")); };
        const std::string at = "program.fm:" + std::string(kInstrument ? "5" : "3") + ":11: error: " + mod + " takes ";
        const double before = mostResidentMb();
        const auto large = compile(line(kInstrument ? "15000000" : "300000000"));
        P.eq("memory.refused", large.patch == nullptr ? 1 : 0, 1);
        P.eq("memory.says", has(large.errors, at + (kInstrument ? "58 MB (line: 58 MB), and the plugin makes 32 of them: 1.8 GB, past the 1 GB"
                                                                : "1.2 GB (line: 1.2 GB), past the 1 GB")) ? 1 : 0, 1);
        const pg::Patch::Result checked = pg::Patch::check(pg::singleFile(line(kInstrument ? "15000000" : "300000000")));
        P.eq("memory.check_says", checked.errors == large.errors ? 1 : 0, 1);
        // Past what a size holds: FMinus's own size of the main module wraps to a few bytes.
        const std::string wraps = "module A\n{\n    float x[1073741824];\n};\nmodule B\n{\n    A a[1073741824];\n};\n";
        const auto huge = compile(program(wraps, "    B b[4];\n" + process("            left[i] += b[0].a[0].x[i];\n")));
        P.eq("memory.wrapped_refused", huge.patch == nullptr && has(huge.errors, "program.fm:3:11: error: " + std::string(mod)
                                                                                     + " takes over 1000 GB (A::x: 4 GB)") ? 1 : 0, 1);
        const auto shared = compile(program("module Shared\n{\n    float table[300000000];\n};\n",
                                            "    Shared* shared;\n" + process("            left[i] += shared->table[i];\n")));
        P.eq("memory.shared_refused", shared.patch == nullptr && has(shared.errors, "program.fm:3:11: error: Shared takes 1.2 GB (table: 1.2 GB), past the 1 GB")
                                          ? 1 : 0, 1);
        const auto held = compile(pg::Sources{ { pg::kProgramName, program("#include \"tape.fm\"\n", "    Tape tape;\n" + process("            left[i] += tape.line[i];\n")) },
                                               { "tape.fm", "module Tape\n{\n    int at;\n    float line[300000000];\n};\n" } });
        P.eq("memory.at_the_files_line", held.patch == nullptr && has(held.errors, "tape.fm:4:11: error: " + std::string(mod) + " takes 1.2 GB (Tape::line: 1.2 GB)")
                                             ? 1 : 0, 1);
        // Neither too much alone: an instrument's 20 MB 32 times and Shared's 500 MB, an effect's 600 MB and Shared's 500.
        const pg::Patch::Result both = pg::Patch::check(pg::singleFile(
            program("module Shared\n{\n    float table[131072000];\n};\n", "    Shared* shared;\n    float line[" + std::string(kInstrument ? "5242880" : "157286400") + "];\n"
                                                                             + process("            left[i] += line[i] + shared->table[i];\n"))));
        std::printf("----\ncheck: %s", both.errors.c_str());
        P.eq("memory.together", has(both.errors, kInstrument ? "error: Voice takes 21 MB (line: 20 MB), and the plugin makes 32 of them: 641 MB, with Shared's "
                                                               "500 MB 1.2 GB, past the 1 GB"
                                                             : "error: Effect takes 601 MB (line: 600 MB), with Shared's 500 MB 1.1 GB, past the 1 GB") ? 1 : 0, 1);
        if (before > 0.0)
            P.le("memory.nothing_allocated_mb", mostResidentMb() - before, 200.0);
        else
            probe::skip(P, "memory.nothing_allocated_mb", "the process's most memory is not asked for on this system (getrusage, POSIX)");
        // Just within: 31 MB in each of the instrument's instances, or as much as the effect's one takes there.
        P.eq("memory.within_checks", pg::Patch::check(pg::singleFile(line(kInstrument ? "8380000" : "268000000"))).errors.empty() ? 1 : 0, 1);
        P.eq("memory.within_compiles", compile(line(kInstrument ? "250000" : "8000000")).patch != nullptr ? 1 : 0, 1);
    }

    // DEEP
    {
        const auto many = [](int n, const std::string& s) {
            std::string out;
            for (int k = 0; k < n; ++k)
                out += s;
            return out;
        };
        const std::string sum = "            left[i] = 0.001f" + many(2000, " + right[i]") + ";\n";
        const std::string choices = "            left[i] = " + many(1000, "right[i] > 1 ? 2 : ") + "3;\n";
        const std::string elseIfs = "            if (right[i] > 1) left[i] = 1;\n" + many(1000, "            else if (right[i] > 2) left[i] = 3;\n");
        int ran = 0, checks = 0, compiles = 0;
        for (const std::string& body : { sum, choices, elseIfs })
        {
            const pg::Sources files = pg::singleFile(program("", process(body)));
            ran += onSmallStack([&] {
                checks += pg::Patch::check(files).errors.empty() ? 1 : 0;
                const pg::Patch::Result r = pg::Patch::compile(files, 48000.0f);
                compiles += r.patch != nullptr ? 1 : 0;
                std::printf("deep: a body of %zu bytes compiled in %.0f ms%s\n", body.size(), r.compileMs, r.errors.c_str());
            }) ? 1 : 0;
        }
        P.eq("deep.small_stack", ran, 3);
        P.eq("deep.checks", checks, 3);
        P.eq("deep.compiles", compiles, 3);
        bool copied = false;
        onSmallStack([&] {
            const pg::Patch::Result r = pg::Patch::compile(pg::singleFile(program("", process(sum))), 48000.0f);
            if (r.patch == nullptr)
                return;
            const pg::Patch::Recipe recipe = r.patch->recipe();
            std::string why, text;
            pg::Patch::Ir ir;
            copied = pg::Patch::freeze(recipe, {}, why) != nullptr && pg::Patch::ir(recipe, ir, why) && pg::Patch::frozenIr(recipe, {}, text, why);
        });
        P.eq("deep.copies", copied ? 1 : 0, 1);

        // Its own init and end, and a call by name: each needs more stack than the thread that asks has.
        const std::string wide = "    float found;\n    float dig(float x)\n    {\n        float line[400000];\n"
                                 "        for (int i = 0; i < 400000; ++i)\n            line[i] = x + i;\n"
                                 "        return line[((int)x * 2927 + 17) % 400000];\n    }\n"
                                 "    void init(float rate) { found = dig(1); }\n"
                                 "    void end() { found = dig(found); }\n";
        const std::string wideShared = "module Shared\n{\n" + wide + "};\n";
        const std::string plays = process("            left[i] += found;\n");
        const auto run = [](pg::Engine& e) {
            std::array<float, 256> l{}, r{};
            float* channels[2] = { l.data(), r.data() };
            e.process(channels, 2, 256, {});
        };
        int asNew = 0;                                   // times each init and end ran (Shared's too) and init's value stood
        const auto count = [&asNew](const pg::Patch* p) {
            const int each = p->instances() + 1;
            float found = 0.0f;
            for (const pg::Patch::Field& f : p->fieldMap())
                if (f.path == "found")
                    found = static_cast<float>(p->read(f, 0));
            asNew += p->initsCalled() == each && p->endsCalled() == each && found == 2945.0f ? 1 : 0;
        };
        std::string called;
        const bool reached = onSmallStack([&] {
            const std::string files = program(wideShared, "    Shared* shared;\n" + wide + plays);
            pg::Patch::Result other = compile(files), one = compile(files);
            if (other.patch == nullptr || one.patch == nullptr)
                return;
            pg::Patch::CallArg three;
            three.number = 3.0;
            const pg::Patch::CallOutcome c = one.patch->call(std::string(mod) + "::dig", { three });
            called = c.returned ? c.value : c.error;
            pg::Engine engine;
            engine.prepare(44100.0, 256);
            engine.offer(std::move(other.patch));        // compiled at 48 kHz: made again at the Engine's rate
            run(engine);
            const pg::Patch* p = engine.playingPatch();
            count(p);
            engine.prepare(44100.0, 256);                // the host's stop and start, once it has played
            count(p);
            run(engine);
            engine.restart();
            count(p);
        });
        P.eq("deep.inits_and_ends", reached ? asNew : -1, 3);
        std::printf("deep: dig(3) gives %s\n", called.c_str());
        P.eq("deep.called_by_name", called == "8801" ? 1 : 0, 1);
        // Nothing of the program's to run: no thread is made for it (the time lent to this one stands still).
        {
            probe::Rig rig(48000.0, 256);
            rig.load(program("", process("            left[i] *= 0.5f;\n")));
            const double lent = pg::deepstack::lentCpu();
            rig.run(probe::Stereo(256), 256);
            rig.engine().prepare(48000.0, 256);
            P.near("deep.none_without_init", pg::deepstack::lentCpu() - lent, 0.0, 0.0);
        }

        // The helper itself.
        const std::thread::id me = std::this_thread::get_id();
        std::thread::id there, nested;
        bool deep = false;
        pg::deepstack::run([&] {
            there = std::this_thread::get_id();
            deep = pg::deepstack::here();
            pg::deepstack::run([&] { nested = std::this_thread::get_id(); });
        });
        P.eq("deep.one_thread", there != me && deep && nested == there && !pg::deepstack::here() ? 1 : 0, 1);
        std::string caught;
        try
        {
            (void)pg::deepstack::call([]() -> int { throw std::runtime_error("out of its depth"); });
        }
        catch (const std::runtime_error& e)
        {
            caught = e.what();
        }
        P.eq("deep.exception_back", caught == "out of its depth" ? 1 : 0, 1);
        // Half of the least normal number: flushed to zero there exactly when it is here.
        const auto half = [] {
            volatile float least = 1.17549435e-38f;
            volatile float out = least * 0.5f;
            return static_cast<float>(out);
        };
        bool flushed = false;
        {
            const fsdsp::ScopedFtz ftz;
            flushed = half() == 0.0f && pg::deepstack::call(half) == 0.0f;
        }
        P.eq("deep.fp_mode", flushed && (half() == 0.0f) == (pg::deepstack::call(half) == 0.0f) ? 1 : 0, 1);
#if !defined(_WIN32)
        {
            const pg::numbers::InC c;
            const locale_t mine = uselocale(static_cast<locale_t>(nullptr));
            P.eq("deep.locale", pg::deepstack::call([] { return uselocale(static_cast<locale_t>(nullptr)); }) == mine ? 1 : 0, 1);
        }
#else
        probe::skip(P, "deep.locale", "no locale is handed on here (DeepStack.h): what a compile reads is read under Numbers.h's InC");
#endif
        const double ms = probe::threadMs();
        (void)pg::Patch::compile(program("", process(sum)), 48000.0f);
        P.ge("deep.time_lent_ms", probe::threadMs() - ms, 5.0);
#if defined(__linux__)
        if (const int mb = lockedRunMb(); mb >= 0)
            P.le("deep.locked_mb", mb, 16);
        else
            probe::skip(P, "deep.locked_mb", "a process may not lock as much memory as the stack takes (RLIMIT_MEMLOCK)");
#else
        probe::skip(P, "deep.locked_mb", "Linux alone reads all of a locked process's mapping in as it is made");
#endif
    }
    return P.finish();
}
