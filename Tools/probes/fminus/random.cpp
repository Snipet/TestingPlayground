// PROBE name=fminus.random timeout=900
//
// fminus.random: RANDOM's programs (Source/fminus/Random.h) for this plugin's kind, seeds 1 to kSeeds, at 48 kHz:
//   SAME     a seed gives the same program twice, and the same on every machine (a seed's title, and a line of its with
//            two draws); the seeds give different programs
//   FORM     its first line names it with its seed; it #includes the library files it lists, which are the library's
//   COMPILE  each compiles with its library files beside it, with no error and no note (its panel's lines too)
//   PANEL    at most 64 dials (kMaxControls), every one in a titled section
//   PLAYS    an instrument: a chord held a second and released, finite, audible, under 0 dBFS, no alert, every voice
//            ended within five seconds; an effect: noise and a sine through it, finite, audible, under +6 dBFS, no
//            alert, and silence through a fresh one silent
//   BLOCKS   the first kBlockSeeds give the same bits in blocks of 64 and 333
//   PARTS    every part make() can choose is among the seeds' choices
//   LOCALE   in a process whose LC_NUMERIC writes a decimal comma, a seed gives the text it gives in C's
#include "Probe.h"

#include "Audio.h"
#include "CommaLocale.h"
#include "Rig.h"

#include "fminus/Random.h"

#include "Library.h"
#include "Product.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr int kSeeds = 160;
    constexpr int kBlockSeeds = 16;
    constexpr double kFs = 48000.0;

    pg::Sources filesOf(const pg::random::Program& p)
    {
        pg::Sources s{ { pg::kProgramName, p.text } };
        for (const std::string& name : p.library)
            if (const pg::LibraryFile* f = pg::findLibraryFile(name))
                s.push_back({ name, f->source });
        return s;
    }

    bool finite(const probe::Stereo& s)
    {
        for (std::size_t i = 0; i < s.size(); ++i)
            if (!std::isfinite(s.l[i]) || !std::isfinite(s.r[i]))
                return false;
        return true;
    }

    double peakOf(const probe::Stereo& s)
    {
        return std::max(static_cast<double>(probe::peak(s.l)), static_cast<double>(probe::peak(s.r)));
    }

    // The program's output for its test: an instrument's chord, or an effect's noise and sine.
    probe::Stereo play(probe::Rig& rig, int block, std::size_t length)
    {
        if constexpr (kInstrument)
        {
            std::vector<probe::Note> notes;
            for (const int n : { 48, 55, 60, 64 })
                notes.push_back({ 0, pg::EventKind::noteOn, n, 0.8f });
            for (const int n : { 48, 55, 60, 64 })
                notes.push_back({ static_cast<std::size_t>(kFs), pg::EventKind::noteOff, n, 0.0f });
            return rig.run(probe::Stereo(length), block, notes);
        }
        else
        {
            probe::Stereo in = probe::noise(length, 0.2);
            const std::vector<float> sine = probe::sine(220.0, 0.25, kFs, length);
            for (std::size_t i = 0; i < length; ++i)
            {
                in.l[i] += sine[i];
                in.r[i] += sine[i];
            }
            return rig.run(in, block);
        }
    }
}

PROBE(fminus, random)
{
    int same = 0, formed = 0, compiled = 0, panelled = 0, plays = 0, ends = 0, quiet = 0, blocks = 0;
    std::set<std::string> texts, titles, parts;
    const std::size_t length = static_cast<std::size_t>(kFs * (kInstrument ? 6.0 : 2.0));
    for (uint32_t seed = 1; seed <= static_cast<uint32_t>(kSeeds); ++seed)
    {
        const pg::random::Program p = pg::random::make(seed);
        const pg::random::Program again = pg::random::make(seed);
        same += p.text == again.text && p.title == again.title ? 1 : 0;
        texts.insert(p.text);
        titles.insert(p.title);
        parts.insert(p.parts.begin(), p.parts.end());

        // FORM
        bool form = p.text.rfind("// " + p.title + " (random " + std::to_string(seed) + "): ", 0) == 0;
        for (const std::string& f : p.library)
            form = form && pg::findLibraryFile(f) != nullptr && p.text.find("#include \"" + f + "\"") != std::string::npos;
        formed += form ? 1 : 0;

        // COMPILE, PANEL
        probe::Rig rig(kFs, 512);
        std::string messages;
        const bool ok = rig.load(filesOf(p), &messages);
        if (!ok || !messages.empty())
        {
            std::printf("seed %u (%s) does not compile cleanly:\n%s\n----\n%s\n", seed, p.title.c_str(), messages.c_str(),
                        p.text.c_str());
            continue;
        }
        ++compiled;
        int dials = 0, placed = 0;
        for (const pg::Control& c : rig.controls())
            dials += c.used ? 1 : 0;
        bool titled = !rig.panel().sections.empty();
        for (const pg::PanelSection& s : rig.panel().sections)
        {
            titled = titled && !s.title.empty();
            for (const pg::PanelItem& it : s.items)
                placed += it.display ? 0 : 1;
        }
        panelled += titled && placed == dials && dials <= pg::kMaxControls ? 1 : 0;

        // PLAYS
        const probe::Stereo out = play(rig, 256, length);
        const std::size_t held = static_cast<std::size_t>(kFs * 0.5);
        const double heldRms = std::max(probe::rmsDb(out.l, 0, held), probe::rmsDb(out.r, 0, held));
        const double pk = peakOf(out);
        const uint32_t alerts = rig.engine().takeAlerts();
        const bool good = finite(out) && heldRms > -60.0 && pk < (kInstrument ? 1.0 : 2.0) && alerts == 0;
        plays += good ? 1 : 0;
        if (!good)
            std::printf("seed %u (%s): finite %d, RMS %.1f dBFS, peak %.3f, alerts %u\n", seed, p.title.c_str(),
                        finite(out) ? 1 : 0, heldRms, pk, alerts);
        if constexpr (kInstrument)
        {
            const bool ended = rig.engine().activeVoices() == 0;
            ends += ended ? 1 : 0;
            if (!ended)
                std::printf("seed %u (%s): %d voices still sound after 5 s\n", seed, p.title.c_str(), rig.engine().activeVoices());
        }
        else
        {
            probe::Rig fresh(kFs, 512);
            fresh.load(filesOf(p));
            const probe::Stereo silent = fresh.run(probe::Stereo(static_cast<std::size_t>(kFs)), 256);
            const bool still = peakOf(silent) < 1e-4;
            quiet += still ? 1 : 0;
            if (!still)
                std::printf("seed %u (%s): from silence, a peak of %.6f\n", seed, p.title.c_str(), peakOf(silent));
        }

        // BLOCKS
        if (seed <= static_cast<uint32_t>(kBlockSeeds))
        {
            const std::size_t n = static_cast<std::size_t>(kFs * 1.5);
            probe::Rig a(kFs, 512), b(kFs, 512);
            a.load(filesOf(p));
            b.load(filesOf(p));
            const probe::Stereo x = play(a, 64, n), y = play(b, 333, n);
            const bool bits = x.l == y.l && x.r == y.r;
            blocks += bits ? 1 : 0;
            if (!bits)
                std::printf("seed %u (%s): blocks of 64 and 333 differ\n", seed, p.title.c_str());
        }
    }
    std::printf("%zu different programs, %zu titles, %zu parts\n", texts.size(), titles.size(), parts.size());
    std::printf("seed 1:\n%s\n", pg::random::make(1).text.c_str());

    // A seed's program is the same whatever compiler built the plugin: its title and a call's two numbers are draws in
    // turn, never two in an expression whose order C++ leaves open.
    const uint32_t fixed = kInstrument ? 1 : 5;
    const std::vector<std::string> holds = kInstrument
        ? std::vector<std::string>{ "// Quiet Engine (random 1): ", " fenv.set(1, 316, 0.081, 150, rate); " }
        : std::vector<std::string>{ "// Ivory Spring (random 5): ", " follow.set(11, 272, rate);\n", " verb.set(size[0], 0.48, 0.84);\n" };
    const std::string seeded = pg::random::make(fixed).text;
    int held = 0;
    for (const std::string& x : holds)
        held += seeded.find(x) != std::string::npos ? 1 : 0;
    P.eq("same.on_every_machine", held, static_cast<int64_t>(holds.size()));
    P.eq("same.each_seed_twice", same, kSeeds);
    P.eq("same.seeds_differ", static_cast<int64_t>(texts.size()), kSeeds);
    P.ge("same.titles_vary", static_cast<double>(titles.size()), kSeeds * 0.5);
    P.eq("form.first_line_and_includes", formed, kSeeds);
    P.eq("compile.no_message", compiled, kSeeds);
    P.eq("panel.dials_in_titled_sections", panelled, kSeeds);
    P.eq("plays.finite_audible_bounded", plays, kSeeds);
    if constexpr (kInstrument)
        P.eq("plays.voices_end", ends, kSeeds);
    else
        P.eq("plays.silence_stays_silent", quiet, kSeeds);
    P.eq("blocks.same_bits", blocks, kBlockSeeds);
    {
        std::vector<std::string> plain;
        for (uint32_t seed = 1; seed <= 32; ++seed)
            plain.push_back(pg::random::make(seed).text);
        const probe::CommaLocale comma;
        int alike = 0;
        for (uint32_t seed = 1; seed <= 32; ++seed)
            alike += pg::random::make(seed).text == plain[seed - 1] ? 1 : 0;
        if (!comma)
            probe::skip(P, "locale.same_text", probe::CommaLocale::kNone);
        else
            P.eq("locale.same_text", alike, 32);
    }
    int missing = 0;
    for (const std::string& part : pg::random::allParts())
        if (parts.count(part) == 0)
        {
            std::printf("no seed chose %s\n", part.c_str());
            ++missing;
        }
    P.eq("parts.all_chosen", missing, 0);
    P.eq("parts.none_unknown", static_cast<int64_t>(parts.size()), static_cast<int64_t>(pg::random::allParts().size()));
    return P.finish();
}
