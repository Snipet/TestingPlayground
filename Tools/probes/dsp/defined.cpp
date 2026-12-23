// PROBE name=dsp.defined timeout=240
//
// dsp.defined: what C leaves undefined of an int, a program may do and plays on (cmake/FMinusFixes.cmake; README, "What the
// plugin guards, and what it cannot"), with the same numbers on every machine: those arm64's own instructions give.
//   DIVIDE   an int divided by 0 is 0 and its remainder itself, the least int divided by -1 itself with 0 left, the divisor
//            an argument or written in the program (functions called by name, as run_function calls them); every other
//            quotient and remainder C's, toward zero
//   WRAPS    an int that overflows wraps, in two's complement, and the program knows it: a noise generator's
//            seed * 1664525 + 1013904223 goes below 0 half the time, a fixed-point phase too, the least int's negative is
//            itself, and an index summed past the greatest int is outside its array (the bounds check stops it: init's
//            here, which fails the compile), though a test of it from above lets it by
//   CONVERT  a float or a double made an int: toward zero, the least or the greatest int when it is out of an int's range,
//            an infinity too, and 0 for a NaN; the same of a value written in the program
//   PLAYS    the programs that do so with a dial at its least (a counter % an int dial at 0; a period of 1000 / a dial at
//            0, tested; one that divides by a field never set, one in init): in process, the frozen copy (whose dials are
//            constants the optimiser folds) the same samples as the program, no stop, and no `unreachable` left in either
//            one's IR (code the optimiser took for impossible, which a call would run off the end of)
//   REFUSED  a constant of the top level that divides by 0, or is out of an int's range, stays the error it was
//   COST     a divisor written in the program (not 0 or -1) is one plain division in the IR: no test of it; a loop that
//            makes floats ints runs on vectors, in the program and in its frozen copy
#include "Probe.h"

#include "Rig.h"

#include "fminus/Patch.h"

#include "Product.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr double kFs = 48000.0;
    constexpr int kBlock = 256;

    // A program of this plugin's kind: `functions`, then the main module with `fields`, `init`'s body and a process that
    // sets `y` from the counter `t` once a sample (an instrument plays it while its key is held).
    std::string program(const std::string& functions, const std::string& fields = {}, const std::string& each = "y = 0;",
                        const std::string& init = {})
    {
        std::string s = functions + (kInstrument ? "module Voice\n{\n" : "module Effect\n{\n") + fields + "    int t;\n    float y;\n\n"
                      + "    void init(float rate)\n    {\n" + init + "    }\n\n";
        if (kInstrument)
            s += "    void start(float note, float velocity) { t = 0; }\n\n"
                 "    bool process(float* restrict left, float* restrict right, int n)\n    {\n";
        else
            s += "    void process(float* restrict left, float* restrict right, int n)\n    {\n";
        s += "        for (int i = 0; i < n; ++i)\n        {\n            t = t + 1;\n            " + each
           + "\n            left[i] = left[i] + y;\n            right[i] = right[i] + y;\n        }\n";
        return s + (kInstrument ? "        return true;\n    }\n};\n" : "    }\n};\n");
    }

    pg::Patch::CallArg number(double v)
    {
        pg::Patch::CallArg a;
        a.number = v;
        return a;
    }

    int unreachables(const std::string& ir)
    {
        int n = 0;
        for (std::size_t at = ir.find("\n  unreachable"); at != std::string::npos; at = ir.find("\n  unreachable", at + 1))
            ++n;
        return n;
    }
}

PROBE(dsp, defined)
{
    // ---- DIVIDE and CONVERT, called by name ----------------------------------------------------------------------------
    {
        const std::string source = program(
            "int quotient(int a, int b) { return a / b; }\nint remains(int a, int b) { return a % b; }\n"
            "int byZero(int a) { return a / 0; }\nint leftByZero(int a) { return a % 0; }\n"
            "int byLess(int a) { return a / -1; }\nint leftByLess(int a) { return a % -1; }\n"
            "int least() { return (1 << 31) / -1; }\n"
            "int fromFloat(float x) { return (int)x; }\nint fromDouble(double x) { return (int)x; }\n"
            "int fromRatio(float a, float b) { return (int)(a / b); }\nint fromRatio64(double a, double b) { return (int)(a / b); }\n"
            "int next(int a) { return a + 1; }\nint less(int a) { return -a; }\nint square(int a) { return a * a; }\n"
            "int below(int step)\n{\n    int phase = 0, count = 0;\n    for (int i = 0; i < 1000; ++i)\n    {\n"
            "        phase = phase + 98765432;\n        if (phase < 0)\n            count = count + step;\n    }\n    return count;\n}\n"
            "int noise(int step)\n{\n    int seed = 1, count = 0;\n    for (int i = 0; i < 1000; ++i)\n    {\n"
            "        seed = seed * 1664525 + 1013904223;\n        if (seed < 0)\n            count = count + step;\n    }\n    return count;\n}\n"
            "int written() { return (int)3e10f; }\nint writtenLess() { return (int)-3e10f; }\n\n");
        pg::Patch::Result r = pg::Patch::compile(source, static_cast<float>(kFs));
        P.eq("calls.compile", r.patch != nullptr ? 1 : 0, 1);
        if (!r.patch)
        {
            std::printf("%s\n", r.errors.c_str());
            return P.finish();
        }
        const auto gives = [&](const std::string& key, const std::string& name, const std::vector<double>& args, int64_t want) {
            std::vector<pg::Patch::CallArg> a;
            for (const double v : args)
                a.push_back(number(v));
            const pg::Patch::CallOutcome o = r.patch->call(name, a);
            if (!o.error.empty())
                std::printf("%s: %s\n", key.c_str(), o.error.c_str());
            P.eq(key, o.returned ? static_cast<int64_t>(std::atoll(o.value.c_str())) : int64_t{ 1 } << 40, want);
        };
        constexpr int64_t kLeast = -2147483648LL;
        const double least = -2147483648.0;
        gives("divide.by_0", "quotient", { 7, 0 }, 0);
        gives("divide.by_0_left", "remains", { 7, 0 }, 7);
        gives("divide.0_by_0", "quotient", { 0, 0 }, 0);
        gives("divide.least_by_0_left", "remains", { least, 0 }, kLeast);
        gives("divide.least_by_minus_1", "quotient", { least, -1 }, kLeast);
        gives("divide.least_by_minus_1_left", "remains", { least, -1 }, 0);
        gives("divide.7_by_minus_1", "quotient", { 7, -1 }, -7);
        gives("divide.minus_7_by_2", "quotient", { -7, 2 }, -3);
        gives("divide.minus_7_by_2_left", "remains", { -7, 2 }, -1);
        gives("divide.7_by_minus_2_left", "remains", { 7, -2 }, 1);
        gives("divide.least_by_least", "quotient", { least, least }, 1);
        gives("divide.written_0", "byZero", { 7 }, 0);
        gives("divide.written_0_left", "leftByZero", { 7 }, 7);
        gives("divide.written_minus_1", "byLess", { least }, kLeast);
        gives("divide.written_minus_1_of_7", "byLess", { 7 }, -7);
        gives("divide.written_minus_1_left", "leftByLess", { least }, 0);
        gives("divide.all_written", "least", {}, kLeast);

        gives("wraps.next", "next", { 2147483647 }, kLeast);
        gives("wraps.negative_of_the_least", "less", { least }, kLeast);
        gives("wraps.square", "square", { 46341 }, 46341LL * 46341LL - (1LL << 32));
        gives("wraps.phase", "below", { 1 }, 497);
        gives("wraps.noise", "noise", { 1 }, 512);

        gives("convert.toward_0", "fromFloat", { -2.75 }, -2);
        gives("convert.greatest_float", "fromFloat", { 2147483520.0 }, 2147483520);
        gives("convert.past_the_greatest", "fromFloat", { 3e10 }, 2147483647);
        gives("convert.past_the_least", "fromFloat", { -3e10 }, kLeast);
        gives("convert.infinity", "fromRatio", { 1, 0 }, 2147483647);
        gives("convert.minus_infinity", "fromRatio", { -1, 0 }, kLeast);
        gives("convert.nan", "fromRatio", { 0, 0 }, 0);
        gives("convert.double", "fromDouble", { 2147483646.5 }, 2147483646);
        gives("convert.double_past", "fromDouble", { 2147483648.0 }, 2147483647);
        gives("convert.double_minus_infinity", "fromRatio64", { -1, 0 }, kLeast);
        gives("convert.double_nan", "fromRatio64", { 0, 0 }, 0);
        gives("convert.written", "written", {}, 2147483647);
        gives("convert.written_less", "writtenLess", {}, kLeast);
    }

    // An index summed past the greatest int, tested from above alone: what the bounds check stops.
    {
        const pg::Patch::Result r = pg::Patch::compile(
            program({}, "    float line[16];\n    int length;\n", "y = 0;",
                    "        int from = length, by = (int)(rate / (float)length);\n        if (from < 0)\n            from = 0;\n"
                    "        if (by < 0)\n            by = 0;\n        const int at = from + by + 1;\n        if (at < 16)\n"
                    "            line[at] = 1;\n"),
            static_cast<float>(kFs));
        P.eq("wraps.index_stopped", r.patch == nullptr && r.bounds.failed ? static_cast<int64_t>(r.bounds.index) : 0, int64_t{ -2147483648LL });
    }

    // ---- PLAYS ---------------------------------------------------------------------------------------------------------
    // Each program's samples are small whole numbers times 2^-10, so the frozen copy's are the program's to the bit.
    struct Case
    {
        const char* name;
        std::string fields, each, init;
        double at4000;                                 // the output at the 4000th sample (from 1): t is 4000
    };
    const std::string steps = "    param int steps [[fminus::range(0, 8)]] [[fminus::default(0)]];\n";
    const std::string rate = "    param float hz [[fminus::range(0, 10)]] [[fminus::default(0)]];\n";
    const std::string unit = " * 0.0009765625f;";
    for (const Case& c : std::vector<Case>{
             { "remainder", steps, "y = (float)((t & 255) % steps[0])" + unit, {}, 160.0 / 1024.0 },
             { "quotient", steps, "y = (float)(t / steps[0] + 1)" + unit, {}, 1.0 / 1024.0 },
             { "unset_field", "    int length;\n", "y = (float)((t & 255) % length)" + unit, {}, 160.0 / 1024.0 },
             { "period", rate, "const int period = (int)(1000.0f / hz[0]); if (t > period) t = 0; y = (float)(t & 255)" + unit, {}, 160.0 / 1024.0 },
             { "period_loop", rate, "const int most = (int)(1000.0f / hz[0]); int k = 0; while (k < most && k < 5) ++k; y = (float)k" + unit, {}, 5.0 / 1024.0 },
             { "not_a_number", rate, "const int k = (int)(hz[0] / hz[0]); if (k > 3) y = 1; else y = (float)(k + 2)" + unit, {}, 2.0 / 1024.0 },
             { "in_init", "    int length, first;\n", "y = (float)first" + unit, "        first = 9 % length + 4 / length + (int)(rate / (float)length) / 2147483647;\n", 10.0 / 1024.0 },
         })
    {
        const std::string key = "plays." + std::string(c.name);
        const std::string source = program({}, c.fields, c.each, c.init);
        // The program in one, and in the other its frozen copy from the second block on.
        probe::Rig own(kFs, kBlock), other(kFs, kBlock);
        std::string errors;
        if (!own.load(source, &errors) || !other.load(source, &errors))
        {
            std::printf("%s", errors.c_str());
            P.eq(key + ".compiles", 0, 1);
            continue;
        }
        const std::vector<probe::Note> notes = kInstrument ? std::vector<probe::Note>{ { 0, pg::EventKind::noteOn, 60, 0.8f } }
                                                           : std::vector<probe::Note>{};
        for (probe::Rig* r : { &own, &other })
            r->run(probe::Stereo(kBlock), kBlock, notes);
        std::string why;
        const bool made = other.freeze(&why);
        const probe::Stereo a = own.run(probe::Stereo(8192), kBlock), b = other.run(probe::Stereo(8192), kBlock);
        P.near(key, static_cast<double>(a.l[3999 - kBlock]), c.at4000, 0.0);
        P.eq(key + ".stops", static_cast<int64_t>(own.engine().stops() + other.engine().stops()), int64_t{ 0 });
        P.eq(key + ".frozen_plays", made && other.engine().frozen() ? 1 : 0, 1);
        P.eq(key + ".frozen_same", probe::sameBits(a.l, b.l) && probe::sameBits(a.r, b.r) ? 1 : 0, 1);
        const pg::Patch::Result kept = pg::Patch::compile(pg::singleFile(source), static_cast<float>(kFs), true);
        std::array<float, pg::kMaxControls> plain{};
        for (std::size_t k = 0; k < plain.size(); ++k)
            plain[k] = own.controls()[k].def;
        std::string frozenIr;
        const bool printed = pg::Patch::frozenIr(own.recipe(), plain, frozenIr, why);
        P.eq(key + ".ir_whole", !kept.ir.optimised.empty() && printed ? unreachables(kept.ir.optimised) + unreachables(frozenIr) : -1, 0);
    }

    // ---- REFUSED -------------------------------------------------------------------------------------------------------
    for (const auto& [name, text] : std::vector<std::pair<std::string, std::string>>{ { "divided_by_0", "const int kNone = 7 / 0;\n" },
                                                                                       { "out_of_range", "const int kFar = (int)3e10f;\n" } })
    {
        const pg::Patch::Result r = pg::Patch::compile(program(text), static_cast<float>(kFs));
        P.eq("refused." + name, r.patch == nullptr && r.errors.find("not a compile-time constant") != std::string::npos ? 1 : 0, 1);
    }

    // ---- COST ----------------------------------------------------------------------------------------------------------
    {
        const pg::Patch::Result r = pg::Patch::compile(
            pg::singleFile(program("int twelfth(int a) { return a / 12 + a % 12 + a % -16; }\n\n")), static_cast<float>(kFs), true);
        const std::size_t at = r.ir.lowered.find("@twelfth(");
        const std::string body = at == std::string::npos ? std::string() : r.ir.lowered.substr(at, r.ir.lowered.find("\n}", at) - at);
        P.eq("cost.divided", body.find("sdiv i32") != std::string::npos && body.find("srem i32") != std::string::npos ? 1 : 0, 1);
        P.eq("cost.no_test", !body.empty() && body.find("icmp") == std::string::npos && body.find("select") == std::string::npos ? 1 : 0, 1);
    }
    {
        // `(int)` of a vector of floats, in the form each machine has instructions for (Types.cpp's truncated()).
#if defined(__aarch64__) || defined(_M_ARM64)
        const std::string onVectors = "@llvm.fptosi.sat.v";
#else
        const std::string onVectors = "= fptosi <";
#endif
        const std::string source = program({}, {}, "y = 0; } for (int i = 0; i < n; ++i) { left[i] = (float)(int)(left[i] * 128);");
        const pg::Patch::Result r = pg::Patch::compile(pg::singleFile(source), static_cast<float>(kFs), true);
        std::string frozenIr, why;
        const bool printed = r.patch != nullptr && pg::Patch::frozenIr(r.patch->recipe(), {}, frozenIr, why);
        P.eq("cost.to_int_vectors", r.ir.optimised.find(onVectors) != std::string::npos ? 1 : 0, 1);
        P.eq("cost.to_int_vectors_frozen", printed && frozenIr.find(onVectors) != std::string::npos ? 1 : 0, 1);
    }
    return P.finish();
}
