// PROBE name=dsp.tune timeout=180
//
// dsp.tune: the numbers the chat's checks and tune_dials read, and view_sound's analysis (Measure.h, Goals.h, Tune.h,
// SoundView.h), on programs whose answers are known. An instrument: a saw through a one-pole low-pass, its level in
// dB, a linear attack and a release that falls 60 dB in its own time; an effect: a gain in dB, a tanh drive and a
// one-pole low-pass, and an int that tune_dials must refuse.
//   METRICS  the named numbers: an instrument's pitch (the fundamental within 1 Hz, within 5 cents), its attack and
//            release as the dials set them, when its voice ends, a brighter low-pass a higher centroid, a high naive
//            saw's aliasing seen (inharmonic_db), the alerts and the CPU there (sixteen voices, measured, at least twice
//            the one note's; the metric's line says the dials were held still); an effect's gain as its dial, its
//            THD+N rising with the drive, a darker tone a lower centroid, the impulse's peak and delay, silence silent.
//            Every metric of metrics() comes, with its unit and its words; valueText says "never" for infinity
//   SESSION  one compile measured again gives the same numbers; a render after another (Engine::restart) the same as a
//            fresh compile's; a report from `want` holds only what it asked for; run()'s report is the Session's
//   GOALS    met and penalty: bounds and targets, a relative tolerance and its floor, infinity ("never") and a value
//            not measured; a goal that cannot be is refused, saying why
//   CHECKS   evaluate: passing and failing checks, a check whose metric needs one note not measured, a program that
//            does not compile measured not at all; a check that passes at the defaults fails with the plugin's level
//            (gain) turned up and names that dial alone (not one at its default, nor one it fixes itself); the same
//            check from its snapshot or the defaults passes, and from a snapshot it fails names the dial moved since; at
//            two rates, a program whose init stops at one of them has the checks there not measured, naming the access
//            that stopped it, and the other's measured, whichever comes first, and with no check but those there still says so
//            (never that it does not compile); a value that misses its bound, or a target's tolerance, by less than the text's
//            usual decimals is said with as many as tell the two apart (tune_dials' outcome and a sweep's column too), and
//            one that meets it as ever; one that no decimals tell apart in the usual ones, and asking none of a column's
//            others; a value just the tolerance from its target meets it, whatever the doubles' difference rounds to (an
//            instrument's release of 0.4 s, 0.1 from 0.3)
//   TUNE     tune_dials finds a level for an RMS, a release for a release time (an instrument), a gain for a gain and
//            a drive for a THD+N (an effect), each goal met within its budget; two dials at once; goals met already
//            take one render; an int, a name the program has not and an empty request are refused; progress can stop
//            it; the same request gives the same dials; an effect's window after its test signals leaves a goal on them
//            out of the search, and with no other goal does not search, saying why (an instrument's two notes the same for
//            a goal that takes one); a goal flat but over the top fifth of a dial (a click there gone) is found within the
//            budget, and one out of reach spends it, saying so; a dial whose range a float cannot hold ends the search
//            (every point of it is one seen); from a silent start (the level dial at 0) a goal its silence leaves
//            unmeasured is searched for; of two targets, met together only where both are a little off, the render that
//            met them is the one kept, though the start, one hit and the other just missed, scores less
//   SWEEP    tune_dials' sweep: the level dial over three values, a row each in their order, its metric 10 dB apart,
//            one render each, nothing set, the same twice; a judged goal marks each cell and names the values that meet
//            every goal, or the nearest; an int's A/B (the synth's saw brighter than its sine); an unknown dial (every
//            dial listed, an int's too), two dials, 33 values, a value outside the range and an int's not whole refused; a bare goal a search refuses; the user's stop; the
//            effect's window after its signals leaves the metric unmeasured at every value, saying why
//   VIEW     view_sound's analysis: a 440 Hz tone (an instrument's note 69; an effect's sine) is the spectrogram's
//            loudest row and the spectrum's loudest column, within a row; the close-up four of its cycles; the waveform
//            and the level as rendered; an effect's sweep rises through the rows; the note-off where it was; analyse()
//            of a render's samples gives the view's own; the tone at 96 and 192 kHz as at 48 (the spectrum's top within
//            0.1 dB, its loudest column and the spectrogram's loudest row the same); with its right channel inverted the
//            same spectrogram and spectrum; silence -120 dB everywhere
//   SCENARIO a scenario's render (Measure.h): an instrument's phrase (a retrigger, fast notes, a 17th note that
//            steals, legato) with the wheels, the pedal and a stop, an effect's host edits: the same bits in blocks of 64
//            and 333, and again; with a dial moving (a float glide, an int step), the same bits again at each block size,
//            and not the still render's; its length and held part as planned; a block above 256; sameRender tells
//            scenarios apart; the click locator names the note-on that clicks (an instrument's voice that starts at
//            full level) or the dial that steps at a block's start (an effect's mute), and the retrigger and the steal
//            in its words; a RenderHooks that cuts every call to 16 samples sees every sample once, on its host
//            blocks, and leaves the bits as they were; one that stops leaves the rest silent; a move after the held
//            part is rendered (and an effect's report says it came after the test signals; the CPU line that the
//            scenario's dials moved); a glide over a recording's dials starts from where the recording has the dial then
//   COMPARE  compare (Compare.h): a program against itself gives identical bits, and a recording of it against it
//            too; a gain dial shows as that gain (no delay, nothing left; every octave band and the level metric
//            moved; the bands the same at 192 kHz), a delay dial as that lag (the gain 1), also of a note still sounding past the correlation's 2^17
//            samples, one that starts after them (3 s of silence first), and of a sound whose channels are opposite; the
//            detail's 32 parts; a recording shorter than the render identical (rendered as long)
//   RATES    compare at two rates (B at 96 kHz): a program that computes from its rate (the synth's sine through its
//            low-pass, its envelope in seconds; the effect at its defaults) the same: no null test, every octave band
//            within 0.2 dB (the synth's to 2 kHz), every metric within its tolerance but those the rate moves by
//            definition, set aside and named, the detail's parts within 0.2 dB, the effect's input the sweep; one that
//            counts in samples (compare's: an envelope a step a sample, a delay of 64 samples) not, the metrics that
//            move named side by side; B at 22050 Hz refused (two rates are 40 kHz or more), both at it compared
//   LONG     a render that returns numbers (Request::longest kMaxLongSeconds): 300 s held, measured, every metric as a
//            1 s render's (an instrument's level, attack and release, its pitch; an effect's gains and its clean THD),
//            in a time printed and bounded; the same request with a picture's cap renders 10 s; its length as
//            renderSeconds says; at 192 kHz its times cut to 145 s (longestAt: kMaxRenderSamples less a whole tail),
//            one within it never re-timed, latestTime naming its last time; an effect's render with its own input as
//            long as its test signals when they are longer. Cancelled halfway (Session::setCancel, from its progress):
//            nothing measured, the report saying how far it got (150 s of the note held's 301.5 s; the effect's sine's
//            300 s) and back within a second (this bound and the long render's time skipped under emulation, where
//            timings are not a machine's: probe::emulated); the cut sticks until the next setCancel, which measures
//            again; a time limit stops it saying so, naming the call's whole limit (its start shared), and when it
//            lands in a short render after a long one, the one that spent it (the report keeping no line of what was
//            measured before the cut); run() says it was cancelled; tune_dials cancelled in its first render tunes
//            nothing, saying how far, and a sweep cut in its second value's render keeps the first row; compare
//            cancelled compares nothing, naming the side; a check cancelled is not measured, saying so, and one after
//            it in a render of its own is not measured either, through the cut
#include "Probe.h"

#include "dsp/Compare.h"
#include "dsp/Controls.h"
#include "dsp/Goals.h"
#include "dsp/Measure.h"
#include "dsp/SoundView.h"
#include "dsp/Tune.h"

#include "Product.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace pg = playground;
namespace ms = playground::measure;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;
    constexpr double kInf = std::numeric_limits<double>::infinity();

    // The instrument: level (dB), cutoff (Hz, a one-pole low-pass), attack (s, linear), release (s, 60 dB).
    const char* kVoice = R"(module Voice
{
    param float level [[fminus::range(-40, 0)]] [[fminus::default(-20)]];
    param float cutoff [[fminus::range(100, 10000)]] [[fminus::default(1000)]];
    param float attack [[fminus::range(0.001, 1)]] [[fminus::default(0.005)]];
    param float release [[fminus::range(0.01, 3)]] [[fminus::default(0.5)]];
    param int wave [[fminus::range(0, 1)]] [[fminus::default(0)]];
    float rate, ph, step, lp, env;
    bool held;
    void init(float r) { rate = r; }
    void start(float note, float v) { step = 440 * expf(0.0577622650f * (note - 69)) / rate; held = true; env = 0; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        const float g = expf(0.115129255f * level[0]);
        const float a = 1 - expf(-6.28318531f * cutoff[0] / rate);
        const float fall = expf(-6.90775528f / (release[0] * rate));
        const float up = 1 / (attack[0] * rate);
        for (int i = 0; i < n; ++i)
        {
            if (held) env = fminf(1, env + up); else env *= fall;
            float x = 2 * ph - 1;
            if (wave[0] == 1) x = sinf(6.28318531f * ph);
            ph += step;
            if (ph >= 1) ph -= 1;
            lp += a * (x - lp);
            const float out = g * env * lp;
            left[i] += out;
            right[i] += out;
        }
        return held || env > 0.00001f;
    }
};
)";

    // The effect: gain (dB), drive (0: clean; tanh, its small-signal gain 1), tone (Hz, a one-pole low-pass), an int.
    const char* kEffect = R"(module Effect
{
    param float gain [[fminus::range(-24, 24)]] [[fminus::default(0)]];
    param float drive [[fminus::range(0, 1)]] [[fminus::default(0)]];
    param float tone [[fminus::range(200, 20000)]] [[fminus::default(20000)]];
    param int mode [[fminus::range(0, 1)]] [[fminus::default(0)]];
    float rate, lpl, lpr;
    void init(float r) { rate = r; }
    void process(float* restrict left, float* restrict right, int n)
    {
        const float g = expf(0.115129255f * gain[0]);
        const float d = 1 + 30 * drive[0];
        const float a = tone[0] >= 19999 ? 1.0f : 1 - expf(-6.28318531f * tone[0] / rate);
        for (int i = 0; i < n; ++i)
        {
            float x = left[i] * g, y = right[i] * g;
            if (drive[0] > 0)
            {
                x = tanhf(d * x) / d;
                y = tanhf(d * y) / d;
            }
            lpl += a * (x - lpl);
            lpr += a * (y - lpr);
            left[i] = lpl;
            right[i] = lpr;
        }
    }
};
)";

    pg::Sources files() { return pg::singleFile(kInstrument ? kVoice : kEffect); }

    // The click locator's programs: an instrument's sine that starts at its peak with no attack (a click at every
    // note-on); an effect that passes its input but for a bool that mutes it at once.
    [[maybe_unused]] const char* kClickVoice = R"(module Voice
{
    param float level [[fminus::range(-40, 0)]] [[fminus::default(-12)]];
    float rate, ph, step, env;
    bool held;
    void init(float r) { rate = r; }
    void start(float note, float v) { step = 440 * expf(0.0577622650f * (note - 69)) / rate; ph = 0.25f; held = true; env = 1; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        const float g = expf(0.115129255f * level[0]);
        for (int i = 0; i < n; ++i)
        {
            if (!held) env = fmaxf(0, env - 1 / (0.05f * rate));
            const float out = g * env * sinf(6.28318531f * ph);
            ph += step;
            if (ph >= 1) ph -= 1;
            left[i] += out;
            right[i] += out;
        }
        return held || env > 0;
    }
};
)";

    [[maybe_unused]] const char* kMuteEffect = R"(module Effect
{
    param bool mute [[fminus::default(0)]];
    float rate;
    void init(float r) { rate = r; }
    void process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            left[i] = mute[0] ? 0.0f : left[i];
            right[i] = mute[0] ? 0.0f : right[i];
        }
    }
};
)";

    // compare's: a gain (dB) and a delay (samples, through a ring) on a sine voice, or on the effect's input.
    const char* kCompareVoice = R"(module Voice
{
    param float gain [[fminus::range(-24, 0)]] [[fminus::default(0)]];
    param int delay [[fminus::range(0, 256)]] [[fminus::default(0)]];
    float rate, ph, step, env;
    float ring[512];
    int w;
    bool held;
    void init(float r) { rate = r; }
    void start(float note, float v) { step = 440 * expf(0.0577622650f * (note - 69)) / rate; held = true; env = 0; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        const float g = expf(0.115129255f * gain[0]);
        const int d = delay[0];
        for (int i = 0; i < n; ++i)
        {
            if (held) env = fminf(1, env + 0.001f); else env *= 0.999f;
            ring[w] = 0.2f * env * sinf(6.28318531f * ph);
            ph += step;
            if (ph >= 1) ph -= 1;
            int r = w - d;
            if (r < 0) r += 512;
            const float out = g * ring[r];
            w = w + 1;
            if (w >= 512) w = 0;
            left[i] += out;
            right[i] += out;
        }
        return held || env > 0.00001f;
    }
};
)";

    const char* kCompareEffect = R"(module Effect
{
    param float gain [[fminus::range(-24, 24)]] [[fminus::default(0)]];
    param int delay [[fminus::range(0, 256)]] [[fminus::default(0)]];
    float rate;
    float ringL[512], ringR[512];
    int w;
    void init(float r) { rate = r; }
    void process(float* restrict left, float* restrict right, int n)
    {
        const int d = delay[0];
        for (int i = 0; i < n; ++i)
        {
            const float g = expf(0.115129255f * gain[i]);
            ringL[w] = left[i];
            ringR[w] = right[i];
            int r = w - d;
            if (r < 0) r += 512;
            left[i] = g * ringL[r];
            right[i] = g * ringR[r];
            w = w + 1;
            if (w >= 512) w = 0;
        }
    }
};
)";

    // A program whose init writes the last of `rate` samples into an array of 48,000: it plays at 48 kHz, not at 192.
    const char* kSizedVoice = R"(module Voice
{
    float line[48000];
    bool held;
    void init(float r) { const int n = (int)r; line[n - 1] = 1; }
    void start(float note, float v) { held = true; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i) { left[i] += 0.1f * line[47999]; right[i] += 0.1f * line[47999]; }
        return held;
    }
};
)";

    const char* kSizedEffect = R"(module Effect
{
    float line[48000];
    void init(float r) { const int n = (int)r; line[n - 1] = 1; }
    void process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i) { left[i] *= line[47999]; right[i] *= line[47999]; }
    }
};
)";

    // Its output is its dial, a constant: the DC and the peaks are the level.
    const char* kLevelVoice = R"(module Voice
{
    param float level [[fminus::range(0, 1)]] [[fminus::default(0.2)]];
    bool held;
    void start(float note, float velocity) { held = true; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            left[i] = level[i];
            right[i] = level[i];
        }
        return held;
    }
};
)";
    const char* kLevelEffect = R"(module Effect
{
    param float level [[fminus::range(0, 1)]] [[fminus::default(0.2)]];
    void process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            left[i] = level[i];
            right[i] = level[i];
        }
    }
};
)";

    // Its voice ends 0.4 s after its note-off at 48 kHz.
    [[maybe_unused]] const char* kEndingVoice = R"(module Voice
{
    int rest;
    bool held;
    void start(float note, float velocity) { held = true; rest = 19200; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            left[i] = 0.1f;
            right[i] = 0.1f;
        }
        if (!held)
            rest -= n;
        return rest > 0;
    }
};
)";

    // tune_dials' hard starts. `clear` over 0.8: the sound steps no more (a step to 0.4 at 0.5 s below it), the same
    // everywhere under it; `level` (0 at its default: silence) a gain; a tremolo of 3 Hz as deep as `depth`.
    const char* kHardVoice = R"(module Voice
{
    param float clear [[fminus::range(0, 1)]] [[fminus::default(0.1)]];
    param float level [[fminus::range(0, 1)]] [[fminus::default(0)]];
    param float depth [[fminus::range(0, 1)]] [[fminus::default(0.2)]];
    float rate, ph, step, t;
    bool held;
    void init(float r) { rate = r; }
    void start(float note, float v) { step = 440 * expf(0.0577622650f * (note - 69)) / rate; held = true; ph = 0; t = 0; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float jump = clear[0] < 0.8f && t >= 0.5f && t < 0.502f ? 0.4f : 0.0f;
            const float x = level[0] * 0.2f * (1 + depth[0] * sinf(18.8495559f * t)) * sinf(6.28318531f * ph) + jump;
            ph += step;
            if (ph >= 1) ph -= 1;
            t += 1 / rate;
            left[i] += x;
            right[i] += x;
        }
        return held;
    }
};
)";

    const char* kHardEffect = R"(module Effect
{
    param float clear [[fminus::range(0, 1)]] [[fminus::default(0.1)]];
    param float level [[fminus::range(0, 1)]] [[fminus::default(0)]];
    param float depth [[fminus::range(0, 1)]] [[fminus::default(0.2)]];
    float rate, t;
    void init(float r) { rate = r; }
    void process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = level[0] * (1 - depth[0] * (0.5f + 0.5f * sinf(18.8495559f * t)));
            const float add = clear[0] < 0.8f ? 8.0f : 0.0f;
            t += 1 / rate;
            left[i] = g * left[i] + add;
            right[i] = g * right[i] + add;
        }
    }
};
)";

    // A sine that both channels play, the right one times -1 (`opposite`) or not, `delay` samples late, `level` 0 silent;
    // and the effect that does the same to its input.
    const char* kSidesVoice = R"(module Voice
{
    param float level [[fminus::range(0, 1)]] [[fminus::default(1)]];
    param bool opposite [[fminus::default(0)]];
    param int delay [[fminus::range(0, 256)]] [[fminus::default(0)]];
    float rate, ph, step, env;
    float ring[512];
    int w;
    bool held;
    void init(float r) { rate = r; }
    void start(float note, float v) { step = 440 * expf(0.0577622650f * (note - 69)) / rate; held = true; env = 0; ph = 0; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (held) env = fminf(1, env + 0.001f); else env *= 0.999f;
            ring[w] = 0.2f * level[0] * env * sinf(6.28318531f * ph);
            ph += step;
            if (ph >= 1) ph -= 1;
            const float x = ring[(w - delay[0] + 512) % 512];
            w = (w + 1) % 512;
            left[i] += x;
            right[i] += opposite[0] ? -x : x;
        }
        return held || env > 0.00001f;
    }
};
)";

    const char* kSidesEffect = R"(module Effect
{
    param float level [[fminus::range(0, 1)]] [[fminus::default(1)]];
    param bool opposite [[fminus::default(0)]];
    param int delay [[fminus::range(0, 256)]] [[fminus::default(0)]];
    float ring[512];
    int w;
    void process(float* restrict left, float* restrict right, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            ring[w] = level[0] * left[i];
            const float x = ring[(w - delay[0] + 512) % 512];
            w = (w + 1) % 512;
            left[i] = x;
            right[i] = opposite[0] ? -x : x;
        }
    }
};
)";

    bool sameBits(const ms::Session::Render& a, const ms::Session::Render& b)
    {
        return a.l.size() == b.l.size() && a.l == b.l && a.r == b.r;
    }

    // A tool's hooks (trace's seam): every call cut to 16 samples; what the calls cover, checked.
    struct Sixteen final : ms::RenderHooks
    {
        std::size_t next = 0, calls = 0, crossings = 0, longest = 0;
        bool inOrder = true;
        int callLength(std::size_t) override { return 16; }
        bool afterCall(const ms::CallInfo& c) override
        {
            inOrder = inOrder && c.at == next;
            next = c.at + static_cast<std::size_t>(c.length);
            longest = std::max(longest, static_cast<std::size_t>(c.length));
            // A call never crosses its host block's end (the dials and the transport come once a block).
            crossings += c.at + static_cast<std::size_t>(c.length) > c.hostBlock + static_cast<std::size_t>(c.timeline.block) ? 1 : 0;
            ++calls;
            return true;
        }
    };

    // Hooks that stop the render at the call that reaches sample 1000.
    struct StopEarly final : ms::RenderHooks
    {
        std::size_t stoppedAt = 0;
        bool afterCall(const ms::CallInfo& c) override
        {
            if (c.at + static_cast<std::size_t>(c.length) < 1000)
                return true;
            stoppedAt = c.at + static_cast<std::size_t>(c.length);
            return false;
        }
    };

    double at(const ms::Metrics& m, const char* k)
    {
        const auto it = m.find(k);
        return it == m.end() ? std::nan("") : it->second;
    }

    ms::Goal target(const char* metric, double t, double tol = 0.0)
    {
        ms::Goal g;
        g.metric = metric;
        g.hasTarget = true;
        g.target = t;
        g.tolerance = tol;
        return g;
    }

    ms::Goal atMost(const char* metric, double v)
    {
        ms::Goal g;
        g.metric = metric;
        g.hasMax = true;
        g.max = v;
        return g;
    }

    ms::Goal atLeast(const char* metric, double v)
    {
        ms::Goal g;
        g.metric = metric;
        g.hasMin = true;
        g.min = v;
        return g;
    }

    // A report without its CPU line and the metrics line's CPU values, which differ between renders.
    std::string withoutCpu(const std::string& r)
    {
        std::string out;
        std::size_t a = 0;
        while (a < r.size())
        {
            std::size_t b = r.find('\n', a);
            if (b == std::string::npos)
                b = r.size();
            const std::string line = r.substr(a, b - a);
            if (line.rfind("Metrics: ", 0) == 0)             // the metrics line: its CPU's values left out too
            {
                std::string kept;
                for (std::size_t p = 9; p < line.size();)
                {
                    std::size_t q = line.find(' ', p);
                    if (q == std::string::npos)
                        q = line.size();
                    if (line.compare(p, 3, "cpu") != 0)
                        kept += line.substr(p, q - p) + " ";
                    p = q + 1;
                }
                out += "Metrics: " + kept + "\n";
            }
            else if (line.rfind("CPU:", 0) != 0)
                out += line + "\n";
            a = b + 1;
        }
        return out;
    }

    bool sameNumbers(const ms::Metrics& a, const ms::Metrics& b)
    {
        if (a.size() != b.size())
            return false;
        for (const auto& [k, v] : a)
        {
            if (k.rfind("cpu", 0) == 0)
                continue;
            const auto it = b.find(k);
            if (it == b.end() || !(it->second == v || (std::isnan(v) && std::isnan(it->second))))
                return false;
        }
        return true;
    }
}

PROBE(dsp, tune)
{
    // ---- METRICS -------------------------------------------------------------------------------------------------------
    ms::Session session(files());
    P.eq("metrics.compiles", session.compiled() ? 1 : 0, 1);
    if (!session.compiled())
        std::printf("%s\n", session.errors().c_str());
    ms::Request base;
    base.holdSeconds = 1.0f;
    base.tailSeconds = 1.5f;
    if constexpr (kInstrument)
    {
        base.notes = { 57 };                                 // A3, 220 Hz
        ms::Request r = base;
        r.dials = { { "attack", 0.2f }, { "release", 0.5f } };
        const ms::Result m = session.measure(r);
        std::printf("%s", m.report.c_str());
        P.near("metrics.fundamental_hz", at(m.values, "fundamental_hz"), 220.0, 1.0);
        P.near("metrics.pitch_cents", at(m.values, "pitch_cents"), 0.0, 5.0);
        // A linear attack of 0.2 s is within 3 dB of its top at 0.2 x 0.708 s.
        P.near("metrics.attack_s", at(m.values, "attack_s"), 0.2 * 0.70794578, 0.01);
        P.near("metrics.release_s", at(m.values, "release_s"), 0.5, 0.03);
        // The voice ends under 1e-5 (100 dB) in release x 100 / 60.
        P.near("metrics.voice_end_s", at(m.values, "voice_end_s"), 0.5 * 100.0 / 60.0, 0.03);
        // From its loudest moment (somewhere on the plateau, 0.2 s to 1 s) to 60 dB down (0.5 s after the note-off).
        P.in("metrics.decay_s", at(m.values, "decay_s"), 0.45, 1.35);
        P.eq("metrics.alerts", static_cast<int64_t>(at(m.values, "alerts")), 0);
        P.ge("metrics.cpu", at(m.values, "cpu_percent"), 0.0);
        // Sixteen voices measured at once cost more than the one note held (about sixteen times; twice is the floor).
        // cpu16_percent is the least of two renders and cpu_percent one reading of the held second: a reading a busy
        // machine disturbed (a hosted runner's read 14 times its size once) is taken again, the least of them compared.
        double one = at(m.values, "cpu_percent");
        ms::Request again = r;
        again.want = { "cpu_percent" };
        for (int k = 0; k < 4 && at(m.values, "cpu16_percent") < 2.0 * one; ++k)
        {
            one = std::min(one, at(session.measure(again).values, "cpu_percent"));
            std::printf("metrics.cpu16_sixteen_voices: cpu_percent read again, the least now %.4f\n", one);
        }
        P.ge("metrics.cpu16_sixteen_voices", at(m.values, "cpu16_percent"), 2.0 * one);
        // The CPU line gives the numbers; what they time (the dials held still, every call flat) is the metric's line.
        P.eq("metrics.cpu_numbers_only", m.report.find("of one core") != std::string::npos && m.report.find("held still") == std::string::npos
                                             && std::string(ms::metricInfo("cpu_percent")->what).find("dials still") != std::string::npos ? 1 : 0, 1);
        ms::Request dark = base, bright = base;
        dark.dials = { { "cutoff", 300.0f } };
        bright.dials = { { "cutoff", 6000.0f } };
        const double cd = at(session.measure(dark).values, "centroid_hz"), cb = at(session.measure(bright).values, "centroid_hz");
        std::printf("centroid: cutoff 300 Hz %.0f Hz, 6000 Hz %.0f Hz\n", cd, cb);
        P.eq("metrics.brighter_higher_centroid", cb > 1.5 * cd ? 1 : 0, 1);
        ms::Request high = base;
        high.notes = { 100 };
        high.dials = { { "cutoff", 10000.0f } };
        const double alias = at(session.measure(high).values, "inharmonic_db");
        std::printf("a naive saw at note 100: inharmonic %.1f dB\n", alias);
        P.ge("metrics.aliasing_seen", alias, -60.0);
        ms::Request chord = base;
        chord.notes = { 57, 64 };
        const ms::Result c = session.measure(chord);
        P.eq("metrics.chord_no_inharmonic", c.values.count("inharmonic_db") == 0 ? 1 : 0, 1);
        ms::Request never = base;
        never.dials = { { "release", 3.0f } };
        never.tailSeconds = 0.5f;
        const ms::Result n = session.measure(never);
        P.eq("metrics.never_is_infinity", std::isinf(at(n.values, "release_s")) && std::isinf(at(n.values, "voice_end_s")) ? 1 : 0, 1);
    }
    else
    {
        ms::Request r = base;
        r.dials = { { "gain", 6.0f } };
        const ms::Result m = session.measure(r);
        std::printf("%s", m.report.c_str());
        P.near("metrics.sine_gain_db", at(m.values, "sine_gain_db"), 6.0, 0.05);
        P.near("metrics.noise_gain_db", at(m.values, "noise_gain_db"), 6.0, 0.1);
        P.near("metrics.impulse_peak_db", at(m.values, "impulse_peak_db"), -6.0206 + 6.0, 0.05);
        P.near("metrics.impulse_delay_ms", at(m.values, "impulse_delay_ms"), 0.0, 0.05);
        P.le("metrics.silence_db", at(m.values, "silence_db"), -200.0);
        P.le("metrics.clean_thd", at(m.values, "thd_db"), -80.0);
        ms::Request driven = base;
        driven.dials = { { "drive", 0.5f } };
        const double thd = at(session.measure(driven).values, "thd_db");
        std::printf("THD+N: clean %.1f dB, drive 0.5 %.1f dB\n", at(m.values, "thd_db"), thd);
        P.ge("metrics.driven_thd", thd, -40.0);
        ms::Request dark = base;
        dark.dials = { { "tone", 500.0f } };
        const ms::Result d = session.measure(dark);
        P.eq("metrics.darker_lower_centroid",
             at(d.values, "centroid_out_hz") < 0.5 * at(d.values, "centroid_in_hz") ? 1 : 0, 1);
        P.eq("metrics.alerts", static_cast<int64_t>(at(m.values, "alerts")), 0);
        P.eq("metrics.cpu_numbers_only", m.report.find("of one core") != std::string::npos && m.report.find("held still") == std::string::npos
                                             && std::string(ms::metricInfo("cpu_percent")->what).find("dials still") != std::string::npos ? 1 : 0, 1);
    }
    {
        const ms::Result all = session.measure(base);
        int missing = 0, worded = 0;
        for (const ms::MetricInfo& mi : ms::metrics())
        {
            missing += all.values.count(mi.name) == 0 ? 1 : 0;
            worded += std::string(mi.what).size() > 10 ? 1 : 0;
            if (all.values.count(mi.name) == 0)
                std::printf("metric not measured: %s\n", mi.name);
        }
        P.eq("metrics.every_one_measured", missing, 0);
        P.eq("metrics.every_one_worded", worded, static_cast<int64_t>(ms::metrics().size()));
        P.eq("metrics.value_text_never", ms::valueText(kInstrument ? "release_s" : "impulse_decay_s", kInf) == "never" ? 1 : 0, 1);
        P.eq("metrics.value_text_unit", ms::valueText(kInstrument ? "centroid_hz" : "centroid_out_hz", 1234.4) == "1234 Hz" ? 1 : 0, 1);
        P.eq("metrics.unknown_info", ms::metricInfo("no_such_metric") == nullptr ? 1 : 0, 1);
    }

    // ---- SESSION -------------------------------------------------------------------------------------------------------
    {
        ms::Request r = base;
        const ms::Result first = session.measure(r);
        const ms::Result again = session.measure(r);
        P.eq("session.same_again", sameNumbers(first.values, again.values) ? 1 : 0, 1);
        ms::Session fresh(files()), used(files());
        ms::Request other = base;
        other.dials = { { kInstrument ? "level" : "gain", -10.0f } };
        used.measure(other);
        const ms::Result a = fresh.measure(r), b = used.measure(r);
        P.eq("session.restart_as_fresh", sameNumbers(a.values, b.values) && withoutCpu(a.report) == withoutCpu(b.report) ? 1 : 0, 1);
        P.eq("session.run_is_session", withoutCpu(ms::run(files(), r)) == withoutCpu(a.report) ? 1 : 0, 1);
        ms::Request few = base;
        few.want = { kInstrument ? "rms_db" : "sine_gain_db" };
        const ms::Result part = session.measure(few);
        P.eq("session.want_measures_it", part.values.count(kInstrument ? "rms_db" : "sine_gain_db") == 1 ? 1 : 0, 1);
        P.eq("session.want_skips_the_rest",
             part.values.count(kInstrument ? "chord_peak_db" : "impulse_peak_db") == 0 && part.values.size() < first.values.size() ? 1 : 0, 1);
    }

    // ---- GOALS ---------------------------------------------------------------------------------------------------------
    {
        const char* hz = kInstrument ? "centroid_hz" : "centroid_out_hz";
        const char* sec = kInstrument ? "release_s" : "impulse_decay_s";
        const ms::Goal t = target(hz, 2000.0);               // 5 % of 2000 Hz: 100 Hz
        P.near("goals.relative_tolerance", ms::toleranceOf(t), 100.0, 1e-9);
        P.eq("goals.target_met", ms::met(t, 2090.0) && !ms::met(t, 2110.0) ? 1 : 0, 1);
        P.near("goals.penalty_target", ms::penalty(t, 2200.0), 4.0, 1e-9);
        const ms::Goal z = target(sec, 0.0);
        P.near("goals.tolerance_floor", ms::toleranceOf(z), 0.002, 1e-12);
        const ms::Goal most = atMost(sec, 2.0), least = atLeast(sec, 2.0);
        P.eq("goals.at_most", ms::met(most, 1.9) && !ms::met(most, kInf) ? 1 : 0, 1);
        P.eq("goals.at_least_never", ms::met(least, kInf) ? 1 : 0, 1);
        P.eq("goals.unmeasured", !ms::met(most, std::nan("")) && ms::penalty(most, std::nan("")) == 1.0e6 ? 1 : 0, 1);
        // Far off, still a slope: 30 tolerances costs more than 25.
        P.eq("goals.far_still_slopes", ms::penalty(t, 2000.0 + 30.0 * 100.0) > ms::penalty(t, 2000.0 + 25.0 * 100.0) ? 1 : 0, 1);
        P.eq("goals.within_bounds_zero", ms::penalty(most, 1.0) == 0.0 ? 1 : 0, 1);
        // Every value from 0.01 to 2.00 against every target there, the tolerance their distance as it is written: met, and
        // not a hundredth of it farther.
        int64_t pairs = 0, wrong = 0;
        for (int v = 1; v <= 200; ++v)
            for (int at = 1; at <= 200; ++at)
                if (v != at)
                {
                    const double value = v / 100.0, tolerance = std::abs(v - at) / 100.0;
                    const ms::Goal g = target(sec, at / 100.0, tolerance);
                    ++pairs;
                    wrong += ms::met(g, value) && !ms::met(g, value + (v > at ? 0.01 : -0.01) * tolerance) ? 0 : 1;
                }
        std::printf("goals: %lld of %lld values just the tolerance from their target judged wrong\n", static_cast<long long>(wrong),
                    static_cast<long long>(pairs));
        P.eq("goals.a_tolerance_away_met", wrong, 0);
        // Past its bound by less than any decimals show: the usual ones, and the others of a column still theirs.
        const double hair = 2.0 + 1e-13;
        const std::vector<double> alone{ hair }, column{ 1.0, hair, 2.004 };
        P.eq("goals.no_decimals_tell", !ms::met(most, hair) ? ms::moreDecimals(most, alone) : -1, 0);
        P.eq("goals.no_decimals_tell_in_column", ms::moreDecimals(most, column), 1);
        ms::Goal bad;
        bad.metric = "loudness";
        bad.hasMax = true;
        P.eq("goals.unknown_refused", ms::invalid(bad).find("no metric 'loudness'") != std::string::npos ? 1 : 0, 1);
        ms::Goal none;
        none.metric = hz;
        P.eq("goals.no_bound_refused", !ms::invalid(none).empty() ? 1 : 0, 1);
        ms::Goal both = t;
        both.hasMax = true;
        P.eq("goals.target_and_bound_refused", !ms::invalid(both).empty() ? 1 : 0, 1);
        std::printf("goals: %s; %s; %s\n", ms::goalText(t).c_str(), ms::goalText(most).c_str(),
                    ms::goalText(atLeast("dc", -0.01)).c_str());
    }

    // ---- CHECKS --------------------------------------------------------------------------------------------------------
    {
        std::vector<ms::Check> checks;
        const auto add = [&](const char* label, ms::Goal g, ms::Request r) {
            checks.push_back({ label, std::move(g), std::move(r), ms::DialsFrom::current, {} });
        };
        if constexpr (kInstrument)
        {
            ms::Goal level;
            level.metric = "rms_db";
            level.hasMin = level.hasMax = true;
            level.min = -40.0;
            level.max = -10.0;
            add("A sensible level", level, base);
            add("Releases within 0.2 s", atMost("release_s", 0.2), base);   // 0.5 s: fails
            ms::Request two = base;
            two.notes = { 57, 64 };
            add("No aliasing", atMost("inharmonic_db", -80.0), two);        // two notes: not measured
            add("In tune", target("pitch_cents", 0.0), base);
        }
        else
        {
            add("Unity gain", target("sine_gain_db", 0.0), base);
            add("Clean", atMost("thd_db", -60.0), base);
            ms::Request loud = base;
            loud.dials = { { "gain", 12.0f } };
            add("Quiet when turned up", atMost("sine_gain_db", 3.0), loud);  // fails
            add("Nothing from silence", atMost("silence_db", -90.0), base);
        }
        const std::vector<ms::CheckResult> res = ms::evaluate(files(), checks, {});
        for (std::size_t i = 0; i < res.size(); ++i)
            std::printf("check %-22s %s %s\n", checks[i].label.c_str(), res[i].measured ? (res[i].pass ? "PASS" : "FAIL") : "----",
                        res[i].text.c_str());
        P.eq("checks.count", static_cast<int64_t>(res.size()), 4);
        if (res.size() == 4)
        {
            P.eq("checks.pass", res[0].measured && res[0].pass ? 1 : 0, 1);
            P.eq("checks.fail", res[kInstrument ? 1 : 2].measured && !res[kInstrument ? 1 : 2].pass ? 1 : 0, 1);
            if constexpr (kInstrument)
                P.eq("checks.one_note_only", !res[2].measured && res[2].text.find("one note") != std::string::npos ? 1 : 0, 1);
            else
                P.eq("checks.clean", res[1].measured && res[1].pass ? 1 : 0, 1);
            P.eq("checks.last", res[3].measured && res[3].pass ? 1 : 0, 1);
            P.eq("checks.text", res[0].text.find(kInstrument ? "dBFS" : "dB") != std::string::npos ? 1 : 0, 1);
        }
        std::string errors;
        const std::vector<ms::CheckResult> broken = ms::evaluate(pg::singleFile("module Nothing {};\n"), checks, {}, &errors);
        P.eq("checks.no_compile", std::none_of(broken.begin(), broken.end(), [](const ms::CheckResult& r) { return r.measured; })
                                      && !errors.empty() ? 1 : 0, 1);

        // The dials a check does not fix: the plugin's now (a level turned up fails it, and the check names that dial,
        // not one at its default), as they were when it was set (its snapshot), or the defaults.
        const char* dial = kInstrument ? "level" : "gain";
        const float up = kInstrument ? 0.0f : 12.0f, fine = kInstrument ? -20.0f : 0.0f;
        const ms::Check quiet{ "Not too loud", atMost(kInstrument ? "rms_db" : "sine_gain_db", kInstrument ? -10.0 : 3.0), base,
                               ms::DialsFrom::current, {} };
        const std::map<std::string, float> moved{ { dial, up }, { kInstrument ? "cutoff" : "tone", kInstrument ? 1000.0f : 20000.0f } };
        const std::vector<ms::CheckResult> atDefaults = ms::evaluate(files(), { quiet }, {});
        const std::vector<ms::CheckResult> now = ms::evaluate(files(), { quiet }, moved);
        P.eq("checks.passes_at_defaults", atDefaults.size() == 1 && atDefaults[0].pass && atDefaults[0].away.empty() ? 1 : 0, 1);
        P.eq("checks.names_the_moved_dial", now.size() == 1 && now[0].measured && !now[0].pass && now[0].away.size() == 1
                                                && now[0].away[0].name == dial && now[0].away[0].now == up
                                                && now[0].away[0].reference == fine ? 1 : 0, 1);
        ms::Check named = quiet;
        named.request.dials = { { dial, up } };
        const std::vector<ms::CheckResult> own = ms::evaluate(files(), { named }, moved);
        P.eq("checks.own_dial_not_named", own.size() == 1 && !own[0].pass && own[0].away.empty() ? 1 : 0, 1);
        ms::Check shot = quiet;
        shot.dialsFrom = ms::DialsFrom::snapshot;
        shot.snapshot = { { dial, fine } };
        ms::Check defaults = quiet;
        defaults.dialsFrom = ms::DialsFrom::defaults;
        const std::vector<ms::CheckResult> kept = ms::evaluate(files(), { shot, defaults }, moved);
        P.eq("checks.snapshot_and_defaults", kept.size() == 2 && kept[0].pass && kept[1].pass ? 1 : 0, 1);
        shot.snapshot = { { dial, up } };
        const std::vector<ms::CheckResult> since = ms::evaluate(files(), { shot }, { { dial, fine } });
        P.eq("checks.snapshot_names_moved_since", since.size() == 1 && !since[0].pass && since[0].away.size() == 1
                                                      && since[0].away[0].now == fine && since[0].away[0].reference == up ? 1 : 0, 1);

        // At two rates, a program that plays at one of them only: the checks at the other not measured, for the access
        // that stopped its init there, those at this one measured, whichever is asked first; no word of a compile. So too
        // with no check but those at the rate it stops at: it may play at the plugin's.
        ms::Check slow{ "At 48 kHz", atMost("alerts", 0.5), base, ms::DialsFrom::current, {} };
        ms::Check fast = slow;
        fast.request.rate = 192000.0;
        for (const bool fastFirst : { false, true })
        {
            std::string why;
            const std::vector<ms::CheckResult> rates =
                ms::evaluate(pg::singleFile(kInstrument ? kSizedVoice : kSizedEffect),
                             fastFirst ? std::vector<ms::Check>{ fast, slow } : std::vector<ms::Check>{ slow, fast }, {}, &why);
            const ms::CheckResult &at48 = rates[fastFirst ? 1 : 0], &at192 = rates[fastFirst ? 0 : 1];
            std::printf("checks at two rates: %s; %s\n", at48.text.c_str(), at192.text.c_str());
            P.eq(std::string("checks.rate_that_stops") + (fastFirst ? "_first" : ""),
                 at48.measured && at48.pass && !at192.measured && why.empty()
                         && at192.text.rfind("not measured: at 192000 Hz the program does not play: ", 0) == 0
                         && at192.text.find("191999") != std::string::npos && at192.text.find("line") != std::string::npos ? 1 : 0, 1);
        }
        std::string whyAlone;
        const std::vector<ms::CheckResult> alone =
            ms::evaluate(pg::singleFile(kInstrument ? kSizedVoice : kSizedEffect), { fast }, {}, &whyAlone);
        std::printf("a check at 192 kHz alone: %s; errors: '%s'\n", alone[0].text.c_str(), whyAlone.c_str());
        P.eq("checks.rate_that_stops_alone", !alone[0].measured && whyAlone.empty()
                                                 && alone[0].text.rfind("not measured: at 192000 Hz the program does not play: ", 0) == 0
                                                 && alone[0].text.find("191999") != std::string::npos ? 1 : 0, 1);
    }

    // ---- CHECKS, TUNE: a value beside its goal, in the decimals that say which side of it it is ------------------------
    {
        const pg::Sources level = pg::singleFile(kInstrument ? kLevelVoice : kLevelEffect);
        const char* peak = kInstrument ? "peak_db" : "sine_peak_db";
        ms::Request brief;
        brief.holdSeconds = 0.1f;
        brief.tailSeconds = 0.0f;
        const auto said = [&](ms::Goal g, float dial) {
            ms::Request r = brief;
            r.dials["level"] = dial;
            const std::vector<ms::CheckResult> got = ms::evaluate(level, { { "Level", std::move(g), r, ms::DialsFrom::defaults, {} } }, {});
            std::printf("a level of %.5f: %s: %s\n", static_cast<double>(dial), got[0].pass ? "pass" : "FAIL", got[0].text.c_str());
            return (got[0].pass ? "pass " : "FAIL ") + got[0].text;
        };
        // 0.5024 is -5.979 dBFS, 0.50003 -6.020 dBFS.
        P.eq("checks.bound_missed_by_little", said(atMost(peak, -6.0), 0.5024f) == "FAIL -5.98 dBFS; at most -6.00 dBFS" ? 1 : 0, 1);
        P.eq("checks.target_missed_by_little", said(target(peak, -5.0, 1.0), 0.50003f) == "FAIL -6.02 dBFS; -5.00 dBFS, within 1.00 dBFS" ? 1 : 0, 1);
        P.eq("checks.missed_by_much_as_ever", said(atMost(peak, -6.1), 0.5024f) == "FAIL -6.0 dBFS; at most -6.1 dBFS" ? 1 : 0, 1);
        P.eq("checks.met_as_ever", said(atMost(peak, -5.97), 0.5024f) == "pass -6.0 dBFS; at most -6.0 dBFS" ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            // Its process returns false 0.4 s after the note-off: 0.1 from 0.3 as it is written, a last bit more as doubles.
            ms::Request r = brief;
            r.tailSeconds = 0.5f;
            const std::vector<ms::CheckResult> got =
                ms::evaluate(pg::singleFile(kEndingVoice), { { "Ends", target("voice_end_s", 0.3, 0.1), r, ms::DialsFrom::defaults, {} } }, {});
            std::printf("a release of 0.4 s: %s: %s (%.17g)\n", got[0].pass ? "pass" : "FAIL", got[0].text.c_str(), got[0].value);
            P.eq("checks.a_tolerance_away_met", got[0].value == 0.4 && got[0].pass && got[0].text == "0.40 s; 0.30 s, within 0.10 s" ? 1 : 0, 1);
        }
        P.eq("checks.silent_as_ever", said(atLeast(peak, -6.0), 0.0f) == "FAIL silent; at least -6.0 dBFS" ? 1 : 0, 1);
        ms::TuneRequest q;
        q.render = brief;
        q.render.dials["level"] = 0.5024f;
        q.dials = { "level" };
        q.goals = { atMost(peak, -6.0) };
        q.budget = 1;
        const ms::TuneResult t = ms::tune(level, q);
        q.sweep = { 0.4f, 0.5024f };
        const ms::TuneResult s = ms::tune(level, q);
        std::printf("tuned: %s%s\nswept: %s%s\n", t.error.c_str(), t.text.c_str(), s.error.c_str(), s.text.c_str());
        P.eq("tune.missed_by_little", t.text.find("- " + std::string(peak) + " -5.98 dBFS (at most -6.00 dBFS): NOT met; it was -5.98 dBFS.")
                                              != std::string::npos ? 1 : 0, 1);
        P.eq("sweep.missed_by_little", s.text.find("level | " + std::string(peak) + " (at most -6.00 dBFS)\n0.4 | -7.96 dBFS, met\n"
                                                   "0.5024 | -5.98 dBFS, NOT met\n") != std::string::npos ? 1 : 0, 1);

        // Two targets on the level: 0.2 within 0.06, and, counted for little, 0.29 within 0.05. The start, 0.2, hits the
        // first and misses the second, and scores less than any level from 0.24 to 0.26, where both are met: 0.25 is the
        // search's third point. That render ends the search and is the one kept.
        ms::TuneRequest both;
        both.render = brief;
        both.dials = { "level" };
        both.goals = { target("dc", 0.2, 0.06), target("dc", 0.29, 0.05) };
        both.goals[1].weight = 0.05;
        const ms::TuneResult b = ms::tune(level, both);
        std::printf("tune two targets met together: %s%s(score %.3f, the start's %.3f)\n", b.error.c_str(), b.text.c_str(), b.bestScore, b.startScore);
        P.eq("tune.every_goal_met_kept", b.error.empty() && b.bestMet.size() == 2 && b.bestMet[0] && b.bestMet[1] && b.improved
                                             && b.text.find("2 of 2 goals met (1 as the dials were)") != std::string::npos ? 1 : 0, 1);
        P.near("tune.every_goal_met_dial", b.best.count("level") != 0 ? static_cast<double>(b.best.at("level")) : 0.0, 0.25, 1e-6);
        P.ge("tune.every_goal_met_scores_more", b.bestScore, b.startScore + 0.1);
        // None met within the budget: the least score, as ever; the start kept is no improvement.
        both.budget = 2;
        const ms::TuneResult less = ms::tune(level, both);
        P.eq("tune.least_score_kept", !less.improved && less.best == less.start && less.renders <= 2 ? 1 : 0, 1);
    }

    // ---- TUNE ----------------------------------------------------------------------------------------------------------
    {
        const auto report = [](const char* what, const ms::TuneResult& t) {
            std::printf("tune %s: %s%s\n", what, t.error.c_str(), t.text.c_str());
        };
        ms::TuneRequest q;
        q.render = base;
        if constexpr (kInstrument)
        {
            q.dials = { "level" };
            q.goals = { target("rms_db", -30.0, 0.25) };
            const ms::TuneResult a = ms::tune(files(), q);
            report("level", a);
            P.eq("tune.level_met", a.error.empty() && a.bestMet.size() == 1 && a.bestMet[0] ? 1 : 0, 1);
            P.le("tune.level_budget", a.renders, q.budget);
            P.near("tune.level_rms", at(a.bestValues, "rms_db"), -30.0, 0.25);
            // The level is a gain in dB: it moves as far as the RMS had to.
            P.near("tune.level_moved", a.best.count("level") != 0 ? static_cast<double>(a.best.at("level")) : 0.0,
                   static_cast<double>(a.start.at("level")) + (-30.0 - at(a.startValues, "rms_db")), 0.3);
            ms::TuneRequest r = q;
            r.dials = { "release" };
            r.goals = { target("release_s", 1.2, 0.04) };
            r.render.tailSeconds = 3.0f;
            const ms::TuneResult b = ms::tune(files(), r);
            report("release", b);
            P.eq("tune.release_met", b.bestMet.size() == 1 && b.bestMet[0] ? 1 : 0, 1);
            P.near("tune.release_dial", b.best.count("release") != 0 ? static_cast<double>(b.best.at("release")) : 0.0, 1.2, 0.06);
            ms::TuneRequest two = q;
            two.dials = { "level", "release" };
            two.goals = { target("rms_db", -26.0, 0.3), target("release_s", 0.8, 0.03) };
            const ms::TuneResult c = ms::tune(files(), two);
            report("two", c);
            P.eq("tune.two_met", c.bestMet.size() == 2 && c.bestMet[0] && c.bestMet[1] ? 1 : 0, 1);
            ms::TuneRequest again = two;
            const ms::TuneResult c2 = ms::tune(files(), again);
            P.eq("tune.deterministic", c2.best == c.best && c2.renders == c.renders ? 1 : 0, 1);
            ms::TuneRequest intDial = q;
            intDial.dials = { "wave" };
            P.eq("tune.int_refused", ms::tune(files(), intDial).error.find("float dials only") != std::string::npos ? 1 : 0, 1);
        }
        else
        {
            q.dials = { "gain" };
            q.goals = { target("sine_gain_db", 6.0, 0.1) };
            const ms::TuneResult a = ms::tune(files(), q);
            report("gain", a);
            P.eq("tune.gain_met", a.error.empty() && a.bestMet.size() == 1 && a.bestMet[0] ? 1 : 0, 1);
            P.le("tune.gain_budget", a.renders, q.budget);
            P.near("tune.gain_dial", a.best.count("gain") != 0 ? static_cast<double>(a.best.at("gain")) : 0.0, 6.0, 0.15);
            ms::TuneRequest r = q;
            r.dials = { "drive" };
            r.goals = { target("thd_db", -30.0, 1.0) };
            const ms::TuneResult b = ms::tune(files(), r);
            report("drive", b);
            P.eq("tune.drive_met", b.bestMet.size() == 1 && b.bestMet[0] ? 1 : 0, 1);
            ms::TuneRequest two = q;
            two.dials = { "gain", "tone" };
            two.goals = { target("sine_gain_db", -3.0, 0.2), target("centroid_out_hz", 7000.0) };
            const ms::TuneResult c = ms::tune(files(), two);
            report("two", c);
            P.eq("tune.two_met", c.bestMet.size() == 2 && c.bestMet[0] && c.bestMet[1] ? 1 : 0, 1);
            const ms::TuneResult c2 = ms::tune(files(), two);
            P.eq("tune.deterministic", c2.best == c.best && c2.renders == c.renders ? 1 : 0, 1);
            ms::TuneRequest intDial = q;
            intDial.dials = { "mode" };
            P.eq("tune.int_refused", ms::tune(files(), intDial).error.find("float dials only") != std::string::npos ? 1 : 0, 1);
            // A window after the sine and the noise (they end at 1 s): no goal on them is measured, whatever the dials, so
            // it does not search, and says why; beside a goal it can measure, that one alone is searched for.
            ms::TuneRequest gone = q;
            gone.render.window = { 1.2, 1.5 };
            const ms::TuneResult g = ms::tune(files(), gone);
            report("window after the signals", g);
            P.eq("tune.window_unmeasured_stops", g.renders == 1 && g.error == "Nothing to tune for: sine_gain_db is not measured in this "
                                                                              "render: the window starts after the sine and the noise end "
                                                                              "(hold_seconds, 1.00 s)."
                                                     ? 1 : 0, 1);
            gone.goals.push_back(atMost("alerts", 0.5));
            const ms::TuneResult h = ms::tune(files(), gone);
            report("window after the signals, and the alerts", h);
            P.eq("tune.window_unmeasured_left_out", h.error.empty() && h.renders == 1 && h.bestMet.size() == 2 && h.bestMet[1]
                                                        && h.searched == 1
                                                        && h.text.find("- sine_gain_db (") != std::string::npos
                                                        && h.text.find("): not measured, the window starts after the sine and the noise end "
                                                                       "(hold_seconds, 1.00 s): left out of the search.") != std::string::npos
                                                        && h.text.find("Not every goal was met") == std::string::npos
                                                        ? 1 : 0, 1);
        }
        ms::TuneRequest already = q;
        already.goals = { atMost("alerts", 0.5) };
        const ms::TuneResult d = ms::tune(files(), already);
        P.eq("tune.met_already_one_render", d.renders == 1 && d.bestMet.size() == 1 && d.bestMet[0] ? 1 : 0, 1);
        P.eq("tune.met_already_said", d.text.find("met already") != std::string::npos ? 1 : 0, 1);
        ms::TuneRequest unknown = q;
        unknown.dials = { "nothing" };
        P.eq("tune.unknown_dial", ms::tune(files(), unknown).error.find("no dial 'nothing'") != std::string::npos ? 1 : 0, 1);
        ms::TuneRequest empty = q;
        empty.goals.clear();
        P.eq("tune.no_goal", !ms::tune(files(), empty).error.empty() ? 1 : 0, 1);
        ms::TuneRequest stop = q;
        stop.goals = { target(kInstrument ? "rms_db" : "sine_gain_db", kInstrument ? -35.0 : 9.0, 0.01) };
        stop.progress = [](int done, int) { return done < 5; };
        const ms::TuneResult s = ms::tune(files(), stop);
        P.eq("tune.progress_stops", s.stopped && s.renders == 5 ? 1 : 0, 1);

        // A score flat but over the top fifth of a dial's range (a step there gone, an effect's offset): the search goes on
        // past the points that say nothing until one tells, and one it cannot reach spends the budget, saying so.
        const pg::Sources hard = pg::singleFile(kInstrument ? kHardVoice : kHardEffect);
        ms::TuneRequest flat;
        flat.render = base;
        flat.render.tailSeconds = 0.1f;
        flat.dials = { "clear" };
        flat.goals = { atMost(kInstrument ? "click" : "alerts", 0.0) };
        const ms::TuneResult f = ms::tune(hard, flat);
        report("a flat score", f);
        P.eq("tune.flat_met", f.bestMet.size() == 1 && f.bestMet[0] && f.renders <= flat.budget ? 1 : 0, 1);
        P.ge("tune.flat_dial", f.best.count("clear") != 0 ? static_cast<double>(f.best.at("clear")) : 0.0, 0.8);
        flat.goals = { atLeast(kInstrument ? "click" : "alerts", 9.0) };
        flat.budget = 40;
        const ms::TuneResult spent = ms::tune(hard, flat);
        report("out of reach", spent);
        P.eq("tune.out_of_reach_spends_budget", spent.renders == 40 && spent.text.find("Not every goal was met within 40 renders") != std::string::npos
                                                    ? 1 : 0, 1);
        // A dial whose range a float cannot hold (its width is infinite) has no place in it: every point is one seen, so the
        // search ends after its first render, with no time limit and nothing to stop it.
        std::string wide = kInstrument ? kHardVoice : kHardEffect;
        const std::string narrow = "param float clear [[fminus::range(0, 1)]] [[fminus::default(0.1)]]";
        wide.replace(wide.find(narrow), narrow.size(), "param float clear [[fminus::range(-2e38, 2e38)]] [[fminus::default(2e38)]]");
        const ms::TuneResult ended = ms::tune(pg::singleFile(wide), flat);
        report("a range past a float", ended);
        P.eq("tune.range_past_a_float_ends", ended.error.empty() && ended.renders == 1 && !ended.stopped && ended.bestMet.size() == 1
                                                 && !ended.bestMet[0] ? 1 : 0, 1);
        // The level at 0: the first render is silent, so its wobble is not measured, which the level changes: searched for,
        // beside a goal it measures too, and with none.
        ms::TuneRequest quietStart;
        quietStart.render = base;
        quietStart.render.tailSeconds = 0.1f;
        quietStart.render.dials = { { "clear", 1.0f }, { "depth", 0.9f } };
        quietStart.dials = { "level" };
        quietStart.goals = { atLeast("level_wobble_db", 0.5) };
        const ms::TuneResult q1 = ms::tune(hard, quietStart);
        report("from silence", q1);
        P.eq("tune.silent_start_searched", q1.error.empty() && q1.renders > 1 && q1.bestMet.size() == 1 && q1.bestMet[0]
                                               && q1.text.find("1 of 1 goals met (0 as the dials were)") != std::string::npos
                                               && q1.text.find("; it was not measured.") != std::string::npos ? 1 : 0, 1);
        quietStart.goals.push_back(atMost(kInstrument ? "rms_db" : "sine_gain_db", 100.0));
        const ms::TuneResult q2 = ms::tune(hard, quietStart);
        P.eq("tune.silent_start_beside_another", q2.error.empty() && q2.bestMet.size() == 2 && q2.bestMet[0] && q2.bestMet[1]
                                                     && q2.text.find("left out") == std::string::npos ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            quietStart.goals = { target("pitch_cents", 0.0) };
            const ms::TuneResult q3 = ms::tune(hard, quietStart);
            P.eq("tune.silent_pitch_searched", q3.error.empty() && q3.bestMet.size() == 1 && q3.bestMet[0] ? 1 : 0, 1);
            // Two notes: what takes one is no dial's, so there is nothing to search for.
            ms::TuneRequest two = q;
            two.render.notes = { 48, 55 };
            two.goals = { atMost("inharmonic_db", -6.0), atMost("chord_peak_db", 0.0) };
            const ms::TuneResult c = ms::tune(files(), two);
            report("two notes", c);
            P.eq("tune.one_note_stops", c.searched == 0 && c.renders == 1 && c.error.rfind("Nothing to tune for: inharmonic_db is not measured in this render: "
                                                                        "it takes one note", 0) == 0 ? 1 : 0, 1);
        }
    }

    // ---- SWEEP ---------------------------------------------------------------------------------------------------------
    {
        const auto report = [](const char* what, const ms::TuneResult& t) {
            std::printf("sweep %s: %s%s\n", what, t.error.c_str(), t.text.c_str());
        };
        const auto has = [](const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; };
        // The level dial (dB) over three values, its level metric alone (a bare goal: reported, not judged): a row a
        // value, in their order, each 10 dB from the last; one render each, nothing set (best empty).
        const std::string dial = kInstrument ? "level" : "gain";
        const char* metric = kInstrument ? "rms_db" : "sine_gain_db";
        ms::TuneRequest q;
        q.render = base;
        q.dials = { dial };
        q.sweep = kInstrument ? std::vector<float>{ -40.0f, -30.0f, -20.0f } : std::vector<float>{ -10.0f, 0.0f, 10.0f };
        ms::Goal bare;
        bare.metric = metric;
        q.goals = { bare };
        const ms::TuneResult a = ms::tune(files(), q);
        report("level", a);
        P.eq("sweep.runs", a.error.empty() && a.sweep.size() == 3 && a.renders == 3 ? 1 : 0, 1);
        P.eq("sweep.sets_nothing", a.best.empty() ? 1 : 0, 1);
        if (a.sweep.size() == 3)
        {
            P.eq("sweep.values_in_order", a.sweep[0].value == q.sweep[0] && a.sweep[2].value == q.sweep[2] ? 1 : 0, 1);
            P.near("sweep.step_one", at(a.sweep[1].values, metric) - at(a.sweep[0].values, metric), 10.0, 0.05);
            P.near("sweep.step_two", at(a.sweep[2].values, metric) - at(a.sweep[1].values, metric), 10.0, 0.05);
            if constexpr (!kInstrument)
                P.near("sweep.gain_read", at(a.sweep[2].values, metric), 10.0, 0.05);
        }
        P.eq("sweep.table", has(a.text, "Swept " + dial + " over 3 values (") && has(a.text, "):\n" + dial + " | " + metric + "\n")
                                && has(a.text, kInstrument ? "\n-30 | " : "\n0 | ") && !has(a.text, "met")
                                ? 1 : 0, 1);
        const ms::TuneResult again = ms::tune(files(), q);
        P.eq("sweep.deterministic", again.sweep.size() == a.sweep.size() && !a.sweep.empty()
                                        && again.sweep.back().values == a.sweep.back().values ? 1 : 0, 1);

        // A judged goal marks each cell and names where every goal is met; with none met, the nearest value.
        if (a.sweep.size() == 3)
        {
            ms::TuneRequest judged = q;
            judged.goals = { bare, atMost(metric, at(a.sweep[1].values, metric) + 1.0) };
            const ms::TuneResult j = ms::tune(files(), judged);
            report("judged", j);
            P.eq("sweep.judged_cells", has(j.text, ", met\n") && has(j.text, ", NOT met\n") ? 1 : 0, 1);
            P.eq("sweep.every_met_at", has(j.text, "Every goal is met at " + dial + (kInstrument ? " -40 and -30." : " -10 and 0."))
                                           ? 1 : 0, 1);
            judged.goals = { atLeast(metric, at(a.sweep[2].values, metric) + 5.0) };
            const ms::TuneResult n = ms::tune(files(), judged);
            report("none met", n);
            P.eq("sweep.nearest", has(n.text, "No value meets every goal; the nearest: " + dial + (kInstrument ? " -20" : " 10")
                                                  + " (0 of 1 met).") ? 1 : 0, 1);
        }

        // An int dial (a sweep takes any type): an A/B of its two values (the instrument's saw against a sine: the sine
        // darker; the effect's mode changes nothing).
        ms::TuneRequest ab = q;
        ab.dials = { kInstrument ? "wave" : "mode" };
        ab.sweep = { 0.0f, 1.0f };
        ms::Goal side;
        side.metric = kInstrument ? "centroid_hz" : "sine_gain_db";
        ab.goals = { side };
        const ms::TuneResult b = ms::tune(files(), ab);
        report("an int", b);
        P.eq("sweep.int_runs", b.error.empty() && b.sweep.size() == 2 ? 1 : 0, 1);
        if (b.sweep.size() == 2)
        {
            if constexpr (kInstrument)
                P.ge("sweep.int_ab", at(b.sweep[0].values, "centroid_hz") - at(b.sweep[1].values, "centroid_hz"), 50.0);
            else
                P.near("sweep.int_ab", at(b.sweep[0].values, "sine_gain_db") - at(b.sweep[1].values, "sine_gain_db"), 0.0, 1e-9);
        }

        // What a sweep refuses: two dials, too many values, a value outside the range, an int's that is not whole.
        ms::TuneRequest unknown = ab;
        unknown.dials = { "nothing" };
        P.eq("sweep.unknown_dial_lists_all", has(ms::tune(files(), unknown).error,
                                                 kInstrument ? "no dial 'nothing'. Its dials: level, cutoff, attack, release, wave."
                                                             : "no dial 'nothing'. Its dials: gain, drive, tone, mode.")
                                                 ? 1 : 0, 1);
        ms::TuneRequest two = q;
        two.dials = { dial, kInstrument ? "cutoff" : "tone" };
        P.eq("sweep.one_dial", ms::tune(files(), two).error == "A sweep takes one dial in tune (it names 2)." ? 1 : 0, 1);
        ms::TuneRequest many = q;
        many.sweep.assign(33, 0.0f);
        P.eq("sweep.too_many", ms::tune(files(), many).error == "A sweep takes 1 to 32 values (it gives 33)." ? 1 : 0, 1);
        ms::TuneRequest outside = q;
        outside.sweep = { 0.0f, 99.0f };
        const std::string outsideWhy = ms::tune(files(), outside).error;
        std::printf("sweep outside: %s\n", outsideWhy.c_str());
        P.eq("sweep.outside_range", outsideWhy == (kInstrument ? "sweep: 99 is outside level's range (-40 to 0)."
                                                               : "sweep: 99 is outside gain's range (-24 to 24).")
                                        ? 1 : 0, 1);
        ms::TuneRequest half = ab;
        half.sweep = { 0.5f };
        P.eq("sweep.int_whole", has(ms::tune(files(), half).error, "is not a whole number, and ") ? 1 : 0, 1);
        // A goal with neither bound nor target: a search refuses it, a sweep makes it a column.
        ms::TuneRequest search = q;
        search.sweep.clear();
        P.eq("sweep.bare_goal_search_refused", has(ms::tune(files(), search).error, "needs min, max or target") ? 1 : 0, 1);
        // The user's stop: the rows so far, and the table says so.
        ms::TuneRequest stopped = q;
        stopped.progress = [](int done, int) { return done < 2; };
        const ms::TuneResult s = ms::tune(files(), stopped);
        P.eq("sweep.progress_stops", s.stopped && s.sweep.size() == 2 && has(s.text, "stopped by the user after 2 of 3") ? 1 : 0, 1);
        if constexpr (!kInstrument)
        {
            // A window after the test signals: the metric is not measured at any value, and the table says why.
            ms::TuneRequest gone = q;
            gone.render.window = { 1.2, 1.5 };
            const ms::TuneResult g = ms::tune(files(), gone);
            report("window after the signals", g);
            P.eq("sweep.unmeasured", g.error.empty() && g.sweep.size() == 3 && has(g.text, "\n-10 | not measured\n")
                                         && has(g.text, "sine_gain_db is not measured at any value (at -10: the window starts after "
                                                        "the sine and the noise end (hold_seconds, 1.00 s)).")
                                         ? 1 : 0, 1);
        }
    }

    // ---- VIEW ----------------------------------------------------------------------------------------------------------
    {
        ms::ViewRequest vr;
        vr.render = base;
        vr.render.holdSeconds = 1.0f;
        vr.render.tailSeconds = 0.5f;
        if constexpr (kInstrument)
        {
            vr.render.notes = { 69 };
            vr.render.dials = { { "wave", 1.0f }, { "cutoff", 10000.0f } };   // a sine
        }
        else
        {
            vr.input = ms::ViewInput::sine;
            vr.frequency = 440.0f;
        }
        const ms::View v = ms::view(files(), vr);
        P.eq("view.compiles", v.compiled ? 1 : 0, 1);
        const int mid = v.columns / 3;                           // in the held part
        int loudRow = 0;
        for (int r = 0; r < v.rows; ++r)
            if (v.cells[static_cast<std::size_t>(r * v.columns + mid)] > v.cells[static_cast<std::size_t>(loudRow * v.columns + mid)])
                loudRow = r;
        std::printf("view: %s; the loudest row %d (%.0f Hz), 440 Hz at row %.1f; close-up %zu samples\n", v.title.c_str(),
                    loudRow, ms::hzOfRow(v, loudRow + 0.5), ms::rowOf(v, 440.0), v.zoomTo - v.zoomFrom);
        P.near("view.spectrogram_row", static_cast<double>(loudRow) + 0.5, ms::rowOf(v, 440.0), 1.5);
        std::size_t loudCol = 0;
        for (std::size_t c = 0; c < v.spectrum.size(); ++c)
            if (v.spectrum[c] > v.spectrum[loudCol])
                loudCol = c;
        const double spectrumAt = static_cast<double>(v.spectrum.size()) * std::log(440.0 / v.loHz) / std::log(v.hiHz / v.loHz);
        P.near("view.spectrum_column", static_cast<double>(loudCol) + 0.5, spectrumAt, 2.0);
        P.near("view.close_up_four_cycles", static_cast<double>(v.zoomTo - v.zoomFrom), 4.0 * 48000.0 / 440.0, 2.0);
        P.eq("view.waveform_columns", v.minL.size() == static_cast<std::size_t>(v.columns) && v.levelDb.size() == v.minL.size() ? 1 : 0, 1);
        float top = 0.0f;
        for (std::size_t c = 0; c < v.maxL.size(); ++c)
            top = std::max(top, v.maxL[c]);
        P.near("view.waveform_peak_db", 20.0 * std::log10(std::max(1e-9, static_cast<double>(top))), v.peakDb, 0.05);
        P.near("view.held_until", v.heldUntil, 1.0, 1e-9);
        P.eq("view.not_stereo", v.stereo ? 0 : 1, 1);
        if constexpr (!kInstrument)
        {
            ms::ViewRequest sw = vr;
            sw.input = ms::ViewInput::sweep;
            const ms::View s = ms::view(files(), sw);
            const auto loudest = [&](int c) {
                int best = 0;
                for (int r = 0; r < s.rows; ++r)
                    if (s.cells[static_cast<std::size_t>(r * s.columns + c)] > s.cells[static_cast<std::size_t>(best * s.columns + c)])
                        best = r;
                return best;
            };
            const int early = loudest(s.columns / 6), late = loudest(s.columns / 2);
            std::printf("view: the sweep's loudest row %d early, %d later\n", early, late);
            P.eq("view.sweep_rises", late > early + 40 ? 1 : 0, 1);
        }
        ms::ViewRequest zoom = vr;
        zoom.from = 0.5f;
        zoom.to = 0.51f;
        const ms::View z = ms::view(files(), zoom);
        P.eq("view.close_up_asked", z.zoomFrom == 24000 && z.zoomTo == 24480 ? 1 : 0, 1);
        // analyse() of a render's samples: the view's own (what a recording gets).
        const ms::Sound sound = ms::renderSound(files(), vr);
        const ms::View again = ms::analyse(sound.l, sound.r, sound.rate, sound.heldUntil, vr, sound.cycleHz, sound.harmonics, sound.fromStart);
        P.eq("view.analyse_is_view", again.cells == v.cells && again.spectrum == v.spectrum && again.levelDb == v.levelDb
                                         && again.zoomFrom == v.zoomFrom && again.harmonics == v.harmonics ? 1 : 0, 1);
        // The frames fixed in seconds (SoundView.h): the same tone at 96 and 192 kHz shows as at 48 (compare's picture
        // at two rates draws both on one scale): the spectrum's top on the 48 kHz frame's scale, its loudest column and
        // the spectrogram's loudest row the same.
        for (const int k : { 96, 192 })
        {
            ms::ViewRequest at = vr;
            at.render.rate = 1000.0 * k;
            const ms::View w = ms::view(files(), at);
            int row = 0;
            for (int r = 0; r < w.rows; ++r)
                if (w.cells[static_cast<std::size_t>(r * w.columns + mid)] > w.cells[static_cast<std::size_t>(row * w.columns + mid)])
                    row = r;
            std::size_t col = 0;
            for (std::size_t c = 0; c < w.spectrum.size(); ++c)
                if (w.spectrum[c] > w.spectrum[col])
                    col = c;
            std::printf("view at %d kHz: the spectrum's top %.2f dB (%.2f at 48), its loudest column %zu (%zu), row %d (%d)\n", k,
                        static_cast<double>(w.spectrumTop), static_cast<double>(v.spectrumTop), col, loudCol, row, loudRow);
            const std::string at48 = "view.rate" + std::to_string(k) + ".";
            P.near(at48 + "spectrum_top_db", static_cast<double>(w.spectrumTop), static_cast<double>(v.spectrumTop), 0.1);
            P.eq(at48 + "spectrum_column", static_cast<int64_t>(col), static_cast<int64_t>(loudCol));
            P.eq(at48 + "spectrogram_row", row, loudRow);
        }
        // Both channels' power: a tone whose right channel is the left inverted shows as one alike in both; and silence
        // is the floor everywhere, not the scale's top.
        const auto sides = [&](std::map<std::string, float> dials) {
            ms::ViewRequest s = vr;
            s.render.dials = std::move(dials);
            return ms::view(pg::singleFile(kInstrument ? kSidesVoice : kSidesEffect), s);
        };
        const ms::View alike = sides({}), opposite = sides({ { "opposite", 1.0f } }), silent = sides({ { "level", 0.0f } });
        double apart = opposite.cells.size() == alike.cells.size() && opposite.spectrum.size() == alike.spectrum.size() ? 0.0 : 1e9;
        for (std::size_t k = 0; k < std::min(alike.cells.size(), opposite.cells.size()); ++k)
            apart = std::max(apart, static_cast<double>(std::fabs(alike.cells[k] - opposite.cells[k])));
        for (std::size_t k = 0; k < std::min(alike.spectrum.size(), opposite.spectrum.size()); ++k)
            apart = std::max(apart, static_cast<double>(std::fabs(alike.spectrum[k] - opposite.spectrum[k])));
        std::printf("view: channels opposite against alike, %.4f dB apart at most; the spectrum's top %.2f and %.2f dB\n", apart,
                    static_cast<double>(opposite.spectrumTop), static_cast<double>(alike.spectrumTop));
        P.eq("view.opposite_is_stereo", opposite.stereo && !alike.stereo ? 1 : 0, 1);
        P.le("view.opposite_as_alike_db", apart, 0.1);
        P.near("view.opposite_top_db", static_cast<double>(opposite.spectrumTop), static_cast<double>(alike.spectrumTop), 0.01);
        const auto atFloor = [](const std::vector<float>& db) {
            return !db.empty() && std::all_of(db.begin(), db.end(), [](float x) { return x == -120.0f; });
        };
        P.eq("view.silence_at_the_floor", atFloor(silent.cells) && atFloor(silent.spectrum) ? 1 : 0, 1);
    }

    // ---- SCENARIO ------------------------------------------------------------------------------------------------------
    {
        ms::Request sc;
        sc.holdSeconds = 1.0f;
        sc.tailSeconds = 0.5f;
        if constexpr (kInstrument)
        {
            // A retrigger (52 again while held), fast notes, legato (60 into 62), seventeen at once (a steal); the
            // wheels and the pedal; the host stops.
            sc.phrase = { { 52, 0.0, 0.4, 0.8f }, { 52, 0.2, 0.3, 0.7f }, { 55, 0.5, 0.05, 0.9f }, { 57, 0.56, 0.05, 0.9f },
                          { 59, 0.62, 0.05, 0.9f }, { 60, 0.7, 0.3, 0.8f }, { 62, 0.95, 0.3, 0.8f } };
            for (int k = 0; k < 17; ++k)
                sc.phrase.push_back({ 36 + 2 * k, 1.1, 0.3, 0.6f });
            sc.wheels = { { ms::Wheel::mod, 0.1, 0.5f }, { ms::Wheel::bend, 0.3, -0.5f }, { ms::Wheel::pressure, 0.4, 0.3f },
                          { ms::Wheel::sustain, 0.6, 1.0f }, { ms::Wheel::sustain, 0.9, 0.0f } };
            sc.hostEdits.stopAt = 1.2;
        }
        else
        {
            sc.hostEdits.stopAt = 0.4;
            sc.hostEdits.jumpAt = 0.6;
            sc.hostEdits.jumpToBeat = 8.0;
        }
        ms::Session played(files());
        std::vector<float> in(static_cast<std::size_t>(3.0 * 48000.0));
        uint32_t seed = 777;
        for (float& x : in)
        {
            seed = seed * 1664525u + 1013904223u;
            x = 0.25f * (static_cast<float>(seed >> 8) / 8388608.0f - 1.0f);
        }
        const auto render = [&](const ms::Request& r, int block, ms::RenderHooks* hooks = nullptr) {
            ms::Request q = r;
            q.block = block;
            return played.render(q, &in, &in, played.lengthOf(q), hooks);
        };
        const ms::Session::Render r64 = render(sc, 64), r333 = render(sc, 333);
        std::printf("scenario: %s; %zu samples, held until %zu\n", ms::scenarioText(sc).c_str(), r64.l.size(), r64.heldUntil);
        P.eq("scenario.blocks_64_333_same_bits", sameBits(r64, r333) ? 1 : 0, 1);
        P.eq("scenario.again_same_bits", sameBits(r64, render(sc, 64)) ? 1 : 0, 1);
        P.eq("scenario.block_above_256", sameBits(r64, render(sc, 1024)) ? 1 : 0, 1);
        P.eq("scenario.audible", ms::largestSteps(r64.l, r64.r, 1, 48000.0).empty() ? 0 : 1, 1);
        ms::Request moving = sc;
        moving.automate = kInstrument ? std::vector<ms::DialMove>{ { "cutoff", 0.2, 6000.0f, 0.5 }, { "wave", 0.8, 1.0f, 0.0 } }
                                      : std::vector<ms::DialMove>{ { "gain", 0.2, -12.0f, 0.5 }, { "mode", 0.8, 1.0f, 0.0 } };
        const ms::Session::Render m64 = render(moving, 64), m333 = render(moving, 333);
        P.eq("scenario.moving_again_64", sameBits(m64, render(moving, 64)) ? 1 : 0, 1);
        P.eq("scenario.moving_again_333", sameBits(m333, render(moving, 333)) ? 1 : 0, 1);
        P.eq("scenario.moving_moves", sameBits(m64, r64) ? 0 : 1, 1);
        P.eq("scenario.length", static_cast<int64_t>(played.lengthOf(sc)), kInstrument ? (67200 + 24000) : (48000 + 24000));
        P.eq("scenario.held_until", static_cast<int64_t>(r64.heldUntil), kInstrument ? 67200 : 48000);
        P.eq("scenario.same_render", sc.sameRender(sc) && !sc.sameRender(ms::Request{}) && !sc.sameRender(moving) ? 1 : 0, 1);
        {
            // A recording that moves a dial at 1 s, and a glide of it from 2 s: from the recorded value, not the first.
            const pg::Controls& dials = played.controls();
            const std::string moved = kInstrument ? "cutoff" : "gain";
            std::size_t slot = 0;
            while (slot + 1 < dials.size() && dials[slot].name != moved)
                ++slot;
            ms::Request over;
            std::array<float, pg::kMaxControls> frame{};
            for (std::size_t k = 0; k < dials.size(); ++k)
                frame[k] = dials[k].used ? pg::normOf(dials[k], dials[k].def) : 0.0f;
            frame[slot] = 0.0f;
            over.frames.push_back({ 0, frame });
            frame[slot] = 0.8f;
            over.frames.push_back({ 48000, frame });
            over.transport = { { 0, {} }, { 144000, {} } };
            over.automate = { { moved, 0.5, pg::plainOf(dials[slot], 0.3f), 0.0 }, { moved, 2.0, pg::plainOf(dials[slot], 0.6f), 1.0 } };
            const ms::Timeline both = played.timeline(over);
            over.automate.erase(over.automate.begin());
            const ms::Timeline glide = played.timeline(over);
            P.near("scenario.glide_from_the_recording", glide.moves.size() == 1 ? pg::normOf(dials[slot], glide.moves[0].from) : -1.0f, 0.8, 1e-4);
            // A move before it has taken the dial from the recording by then.
            P.near("scenario.glide_from_a_move", both.moves.size() == 2 ? pg::normOf(dials[slot], both.moves[1].from) : -1.0f, 0.3, 1e-4);
        }
        P.eq("scenario.text", ms::scenarioText(sc).find(kInstrument ? "a phrase of 24 notes" : "the host stops at") != std::string::npos
                                      ? 1 : 0, 1);
        Sixteen hooks;
        const ms::Session::Render h = render(sc, 333, &hooks);
        std::printf("hooks: %zu calls of 16 samples at most, %zu samples\n", hooks.calls, hooks.next);
        P.eq("scenario.hooks_same_bits", sameBits(h, r333) ? 1 : 0, 1);
        P.eq("scenario.hooks_every_sample", hooks.inOrder && hooks.next == h.l.size() ? 1 : 0, 1);
        P.eq("scenario.hooks_sixteen", static_cast<int64_t>(hooks.longest), 16);
        P.eq("scenario.hooks_host_blocks", static_cast<int64_t>(hooks.crossings), 0);
        StopEarly stop;
        const ms::Session::Render stopped = render(sc, 256, &stop);
        bool silent = stop.stoppedAt > 0 && stop.stoppedAt < stopped.l.size();
        for (std::size_t i = stop.stoppedAt; i < stopped.l.size() && silent; ++i)
            silent = stopped.l[i] == 0.0f && stopped.r[i] == 0.0f;
        P.eq("scenario.hooks_stop_silent", silent ? 1 : 0, 1);
        // A move after the held part: the render goes on until it and the tail (view_sound, compare), and an effect's
        // report says it came after the test signals.
        ms::ViewRequest late;
        late.render.holdSeconds = 0.5f;
        late.render.tailSeconds = 0.5f;
        late.render.automate = { { kInstrument ? "cutoff" : "gain", 3.0, kInstrument ? 6000.0f : -12.0f, 0.0 } };
        P.eq("scenario.late_move_rendered", static_cast<int64_t>(ms::renderSound(files(), late).l.size()), 168000);
        const std::string lateReport = played.measure(late.render).report;
        if constexpr (!kInstrument)
            P.eq("scenario.late_move_noted", lateReport.find("comes after the sine and the noise end") != std::string::npos ? 1 : 0, 1);
        // A dial the scenario moves costs more than one held still: the CPU line says so.
        P.eq("scenario.cpu_says_moving", lateReport.find("(the scenario's dials moving).") != std::string::npos ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            // The click locator: the voice that starts at its peak clicks at its note-on, again when the key comes back.
            ms::Session clicks(pg::singleFile(kClickVoice));
            ms::Request q;
            q.tailSeconds = 0.3f;
            q.phrase = { { 52, 0.3, 0.4, 0.8f }, { 52, 0.5, 0.2, 0.8f } };
            const ms::Result m = clicks.measure(q);
            std::printf("%s", m.report.c_str());
            P.eq("scenario.locator_note_on", m.report.find("0.300 s, at note-on 52") != std::string::npos ? 1 : 0, 1);
            P.eq("scenario.locator_retrigger", m.report.find("the same key again while held") != std::string::npos ? 1 : 0, 1);
            P.eq("scenario.click", static_cast<int64_t>(at(m.values, "click")), 1);
            const ms::Timeline tl = played.timeline(sc);
            bool stolen = false;
            for (const ms::Mark& mk : tl.marks)
                stolen = stolen || mk.what.find("stolen") != std::string::npos;
            P.eq("scenario.locator_steal", stolen ? 1 : 0, 1);
        }
        else
        {
            // The click locator: a mute that steps at a block's start.
            ms::Session mute(pg::singleFile(kMuteEffect));
            ms::Request q;
            q.tailSeconds = 0.2f;
            q.automate = { { "mute", 0.5, 1.0f, 0.0 } };
            std::vector<float> sine(48000);
            for (std::size_t i = 0; i < sine.size(); ++i)
                sine[i] = 0.25f * static_cast<float>(std::sin(2.0 * 3.14159265358979 * 220.0 * static_cast<double>(i) / 48000.0));
            const ms::Session::Render o = mute.render(q, &sine, &sine, mute.lengthOf(q));
            const std::vector<ms::Step> steps = ms::largestSteps(o.l, o.r, 3, 48000.0);
            const std::string near = steps.empty() ? std::string() : ms::nearestMark(mute.timeline(q), steps.front().at, 48000.0);
            std::printf("mute: the largest step at %zu, %s\n", steps.empty() ? 0 : steps.front().at, near.c_str());
            P.eq("scenario.locator_step_at_block", !steps.empty() && steps.front().at % 256 == 0 ? 1 : 0, 1);
            P.eq("scenario.locator_names_dial", near.rfind("at mute steps to 1", 0) == 0
                                                    && near.find("at a block's start") != std::string::npos ? 1 : 0, 1);
        }
    }

    // ---- COMPARE -------------------------------------------------------------------------------------------------------
    {
        const pg::Sources prog = pg::singleFile(kInstrument ? kCompareVoice : kCompareEffect);
        ms::Request r;
        r.holdSeconds = 0.5f;
        r.tailSeconds = 0.5f;
        if constexpr (kInstrument)
            r.notes = { 57 };
        const ms::CompareSide a{ prog, r, nullptr, nullptr, {} };
        const ms::Comparison self = ms::compare(a, a);
        if (!self.error.empty())
            std::printf("%s\n", self.error.c_str());
        P.eq("compare.compiles", self.error.empty() ? 1 : 0, 1);
        P.eq("compare.self_identical", self.identical ? 1 : 0, 1);
        const ms::CompareSide recording{ {}, r, &self.a.l, &self.a.r, {} };
        const ms::Comparison recorded = ms::compare(recording, a);
        P.eq("compare.recording_identical", recorded.identical ? 1 : 0, 1);
        ms::CompareSide quieter = a;
        quieter.request.dials = { { "gain", -6.0f } };
        const ms::Comparison gain = ms::compare(a, quieter);
        for (const std::string& line : gain.lines)
            std::printf("gain: %s\n", line.c_str());
        P.near("compare.gain", gain.gain, std::pow(10.0, -6.0 / 20.0), 0.002);
        P.eq("compare.gain_no_lag", static_cast<int64_t>(gain.lag), 0);
        P.le("compare.gain_nothing_left", gain.residualDb, -60.0);
        int bands = 0;
        for (const double d : gain.bandsDb)
            bands += std::isfinite(d) && std::fabs(d + 6.0206) < 0.5 ? 1 : 0;
        P.ge("compare.gain_bands", static_cast<double>(bands), kInstrument ? 1.0 : 9.0);
        // The bands in frames fixed in seconds: at 192 kHz each reads as at 48 kHz.
        {
            ms::CompareSide a192 = a, quieter192 = quieter;
            a192.request.rate = quieter192.request.rate = 192000.0;
            ms::CompareOptions bare;
            bare.metrics = false;
            const ms::Comparison high = ms::compare(a192, quieter192, bare);
            for (const std::string& line : high.lines)
                std::printf("gain at 192 kHz: %s\n", line.c_str());
            int same = 0, measured = 0;
            for (std::size_t k = 0; k < gain.bandsDb.size(); ++k)
                if (std::isfinite(gain.bandsDb[k]) && std::isfinite(high.bandsDb[k]) && std::fabs(gain.bandsDb[k] + 6.0206) < 0.5)
                {
                    ++measured;
                    same += std::fabs(high.bandsDb[k] - gain.bandsDb[k]) < 0.15 ? 1 : 0;
                }
            P.eq("compare.gain_bands_rates", same, measured);
            P.ge("compare.gain_bands_rates_some", static_cast<double>(measured), 1.0);
        }
        bool level = false;
        for (const ms::Comparison::Differs& m : gain.metrics)
            level = level || m.metric == (kInstrument ? "rms_db" : "sine_rms_db");
        P.eq("compare.gain_level_metric", level ? 1 : 0, 1);
        P.le("compare.lines", static_cast<double>(gain.lines.size()), 7.0);
        ms::CompareSide later = a;
        later.request.dials = { { "delay", 64.0f } };
        const ms::Comparison lag = ms::compare(a, later);
        for (const std::string& line : lag.lines)
            std::printf("delay: %s\n", line.c_str());
        P.eq("compare.lag", static_cast<int64_t>(lag.lag), 64);
        P.near("compare.lag_gain", lag.gain, 1.0, 0.01);
        P.le("compare.lag_little_left", lag.residualDb, -40.0);
        ms::CompareOptions detail;
        detail.detail = true;
        P.eq("compare.detail_parts", static_cast<int64_t>(ms::compare(a, quieter, detail).envelopeDb.size()), 32);
        // A recording shorter than the render: the program renders as long, so the same bits are identical.
        const std::vector<float> shortL(self.a.l.begin(), self.a.l.begin() + 30000), shortR(self.a.r.begin(), self.a.r.begin() + 30000);
        const ms::CompareSide shortRecording{ {}, r, &shortL, &shortR, {} };
        P.eq("compare.recording_length", ms::compare(a, shortRecording).identical ? 1 : 0, 1);
        // A delay of a note still sounding where the correlation's 2^17 samples end: its lag, not a period's alias.
        ms::CompareSide held = a;
        held.request.holdSeconds = 3.0f;
        if constexpr (kInstrument)
            held.request.notes = { 69 };
        ms::CompareSide heldLater = held;
        heldLater.request.dials = { { "delay", 100.0f } };
        ms::CompareOptions quick;
        quick.metrics = false;
        const ms::Comparison longLag = ms::compare(held, heldLater, quick);
        for (const std::string& line : longLag.lines)
            std::printf("long delay: %s\n", line.c_str());
        P.eq("compare.long_lag", static_cast<int64_t>(longLag.lag), 100);
        // A sound that starts after 3 s of silence (more than the 2^17 samples) and one whose channels are opposite: the lag
        // of each, and nothing left after it.
        const pg::Sources wide = pg::singleFile(kInstrument ? kSidesVoice : kSidesEffect);
        const auto delayed = [&](const char* what, const ms::Request& q) {
            ms::CompareSide x{ wide, q, nullptr, nullptr, {} }, y = x;
            y.request.dials["delay"] = 48.0f;
            const ms::Comparison d = ms::compare(x, y, quick);
            for (const std::string& line : d.lines)
                std::printf("%s: %s\n", what, line.c_str());
            P.eq(std::string("compare.") + what + "_lag", static_cast<int64_t>(d.lag), 48);
            P.le(std::string("compare.") + what + "_nothing_left", d.residualDb, -60.0);
        };
        ms::Request late = r;
        if constexpr (kInstrument)
            late.phrase = { { 57, 3.0, 0.4, 0.8f }, { 64, 3.5, 0.3, 0.8f } };
        else
        {
            auto in = std::make_shared<ms::Input>();
            in->l.assign(4 * 48000, 0.0f);
            uint32_t seed = 777;
            for (std::size_t i = 3 * 48000; i < in->l.size() - 4800; ++i)
            {
                seed = seed * 1664525u + 1013904223u;
                in->l[i] = 0.25f * (static_cast<float>(seed >> 8) / 8388608.0f - 1.0f);
            }
            late.input = std::move(in);
        }
        delayed("late", late);
        ms::Request opposite = r;
        opposite.dials["opposite"] = 1.0f;
        delayed("opposite", opposite);
    }

    // ---- RATES: compare at two rates (B at 96 kHz): the levels, the bands and the metrics, not the samples -------------
    {
        const auto has = [](const std::vector<std::string>& lines, const std::string& what) {
            return std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return l.find(what) != std::string::npos; });
        };
        const auto show = [](const char* what, const ms::Comparison& c) {
            for (const std::string& line : c.lines)
                std::printf("%s: %s\n", what, line.c_str());
        };
        // A program that computes from its rate (the instrument's sine through its low-pass, its envelope in seconds; the
        // effect at its defaults, a pass) sounds the same at both: every band within 0.2 dB (the instrument's up to 2 kHz:
        // above them is only the note's edges, its attack's corner, which at 48 kHz folds back from above 24 kHz through a
        // one-pole that passes more near the top there: up to 2.6 dB more in the 16 kHz octave, which the comparison
        // rightly shows), every metric within its tolerance but those the rate moves by definition, set aside and named.
        ms::Request r = base;
        r.holdSeconds = 0.5f;
        r.tailSeconds = kInstrument ? 0.4f : 1.0f;      // the voice still sounds at the end (no part where one has ended)
        if constexpr (kInstrument)
            r.dials = { { "wave", 1.0f } };
        const ms::CompareSide a{ files(), r, nullptr, nullptr, {} };
        ms::CompareSide a96 = a;
        a96.request.rate = 96000.0;
        ms::CompareOptions detail;
        detail.detail = true;
        const ms::Comparison same = ms::compare(a, a96, detail);
        show("rates, the same program", same);
        P.eq("rates.compiles", same.error.empty() ? 1 : 0, 1);
        P.eq("rates.two", same.twoRates() && same.rate == 48000.0 && same.rateB == 96000.0 && !same.identical ? 1 : 0, 1);
        P.eq("rates.first_line", !same.lines.empty()
                                     && same.lines[0].rfind("A renders at 48000 Hz and B at 96000 Hz: compared by what is the same at "
                                                            "every rate (the levels, the octave bands, the metrics), not sample by sample.", 0) == 0
                                     ? 1 : 0, 1);
        P.eq("rates.no_null_test", !has(same.lines, "Best fit") && !has(same.lines, "They differ") && same.lag == 0 ? 1 : 0, 1);
        int bands = 0, near = 0;
        for (std::size_t k = 0; k < same.bandsDb.size(); ++k)
            if (const double d = same.bandsDb[k]; std::isfinite(d) && (!kInstrument || ms::Comparison::kBands[k] <= 2000.0))
            {
                ++bands;
                near += std::fabs(d) < 0.2 ? 1 : 0;
            }
        P.eq("rates.bands_same", near, bands);
        P.ge("rates.bands_some", static_cast<double>(bands), kInstrument ? 7.0 : 10.0);
        for (const ms::Comparison::Differs& m : same.metrics)
            std::printf("rates, the same program, differs: %s %g | %g\n", m.metric.c_str(), m.a, m.b);
        P.eq("rates.metrics_agree", same.metricsMeasured && same.metrics.empty() ? 1 : 0, 1);
        P.eq("rates.aside_named", has(same.lines, kInstrument ? "The metrics agree within their tolerances (step is set aside: the rate moves it by "
                                                                "definition)."
                                                              : "The metrics agree within their tolerances (noise_gain_db, noise_lufs, "
                                                                "impulse_peak_db and step are set aside: the rate moves them by definition).")
                                      ? 1 : 0, 1);
        P.eq("rates.detail", same.envelopeDb.size() == 32 && has(same.lines, "B's level against A's over time (32 parts of ") ? 1 : 0, 1);
        float most = 0.0f;
        for (std::size_t k = 1; k + 1 < same.envelopeDb.size(); ++k)   // the first and the last part hold an edge
            most = std::max(most, std::fabs(same.envelopeDb[k]));
        P.le("rates.detail_level", static_cast<double>(most), 0.2);
        if constexpr (!kInstrument)
            P.eq("rates.effect_sweep", same.a.title.rfind("A sweep from 20 Hz to 20000 Hz", 0) == 0
                                           && same.b.title.rfind("A sweep from 20 Hz to 20000 Hz", 0) == 0 ? 1 : 0, 1);

        // A program that counts in samples (compare's: an envelope a step a sample; a delay of 64 samples) does not: the
        // metrics that move are named, side by side.
        ms::Request rc;
        rc.holdSeconds = 0.5f;
        rc.tailSeconds = 0.5f;
        if constexpr (kInstrument)
            rc.notes = { 57 };
        else
            rc.dials = { { "delay", 64.0f } };
        const ms::CompareSide c48{ pg::singleFile(kInstrument ? kCompareVoice : kCompareEffect), rc, nullptr, nullptr, {} };
        ms::CompareSide c96 = c48;
        c96.request.rate = 96000.0;
        const ms::Comparison differs = ms::compare(c48, c96);
        show("rates, counted in samples", differs);
        const auto find = [&](const char* name) {
            const auto it = std::find_if(differs.metrics.begin(), differs.metrics.end(), [&](const auto& m) { return m.metric == name; });
            return it == differs.metrics.end() ? nullptr : &*it;
        };
        if constexpr (kInstrument)
        {
            const auto* release = find("release_s");
            P.eq("rates.samples_release", release != nullptr ? 1 : 0, 1);
            if (release != nullptr)
                P.near("rates.samples_release_half", release->b / release->a, 0.5, 0.05);
            P.eq("rates.samples_attack", find("attack_s") != nullptr ? 1 : 0, 1);
        }
        else
        {
            const auto* delay = find("impulse_delay_ms");
            P.eq("rates.samples_delay", delay != nullptr ? 1 : 0, 1);
            if (delay != nullptr)
            {
                P.near("rates.samples_delay_a", delay->a, 64.0 / 48.0, 0.01);
                P.near("rates.samples_delay_b", delay->b, 64.0 / 96.0, 0.01);
            }
        }
        P.eq("rates.samples_line", has(differs.lines, "Metrics beyond their tolerance (A | B): ") ? 1 : 0, 1);

        // Under 40 kHz a side lacks 20 Hz to 20 kHz (an effect's sweep would end lower, its centroids' band too, and the
        // picture's axes differ): refused, nothing rendered; one rate under it is the ordinary comparison.
        ms::CompareSide low = a;
        low.request.rate = 22050.0;
        const ms::Comparison under = ms::compare(a, low);
        std::printf("rates, B at 22050 Hz: %s\n", under.error.c_str());
        P.eq("rates.under_40k_refused", under.error == "At two rates both are 40000 Hz or more (20 Hz to 20 kHz on both sides): A is at "
                                                       "48000 Hz and B at 22050 Hz."
                                            && under.a.l.empty() && under.b.l.empty() ? 1 : 0, 1);
        ms::CompareSide lowA = low;
        const ms::Comparison oneLow = ms::compare(lowA, low, ms::CompareOptions{ false, false, {} });
        P.eq("rates.one_rate_under_40k", oneLow.error.empty() && oneLow.identical && !oneLow.twoRates() ? 1 : 0, 1);
    }

    // ---- LONG ----------------------------------------------------------------------------------------------------------
    {
        using Clock = std::chrono::steady_clock;
        const auto since = [](Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); };
        const auto has = [](const std::string& t, const std::string& w) { return t.find(w) != std::string::npos; };
        ms::Request longer = base;
        longer.longest = ms::kMaxLongSeconds;
        longer.holdSeconds = 300.0f;
        longer.dials = kInstrument ? std::map<std::string, float>{ { "release", 0.5f } }   // its attack 5 ms: the same level
                                   : std::map<std::string, float>{ { "gain", 6.0f } };       // held 1 s or 300 s
        ms::Request shorter = longer;
        shorter.holdSeconds = 1.0f;
        const auto t0 = Clock::now();
        const ms::Result m = session.measure(longer);
        const double took = since(t0);
        const ms::Result s = session.measure(shorter);
        std::printf("a render of 300 s held, measured in %.1f s:\n%s", took, m.report.c_str());
        P.eq("long.measured", !m.cancelled && has(m.report, kInstrument ? "held 300.00 s, then released for 1.50 s" : "for 300.00 s")
                                  && !has(m.report, "Cancelled") ? 1 : 0, 1);
        P.eq("long.every_metric", m.values.size() == s.values.size() ? 1 : 0, 1);
        if constexpr (kInstrument)
        {
            P.near("long.rms_as_short", at(m.values, "rms_db"), at(s.values, "rms_db"), 0.05);
            P.near("long.fundamental_hz", at(m.values, "fundamental_hz"), 220.0, 1.0);
            P.near("long.attack_s", at(m.values, "attack_s"), at(s.values, "attack_s"), 1e-3);
            P.near("long.release_s", at(m.values, "release_s"), 0.5, 0.03);
        }
        else
        {
            P.near("long.sine_gain_db", at(m.values, "sine_gain_db"), 6.0, 0.05);
            P.near("long.noise_gain_db", at(m.values, "noise_gain_db"), 6.0, 0.1);
            P.le("long.clean_thd", at(m.values, "thd_db"), -80.0);
        }
        if (const std::string emulated = probe::emulated(); emulated.empty())
            P.le("long.seconds", took, 90.0);
        else
            probe::skip(P, "long.seconds", "a time budget: " + emulated);
        // A picture's cap (the default) renders 10 s of it; the numbers' its 300 s and the tail; 192 kHz holds 155 s.
        ms::Request capped = longer;
        capped.longest = ms::kMaxPlaySeconds;
        P.eq("long.picture_cap", static_cast<int64_t>(session.lengthOf(capped)), static_cast<int64_t>(11.5 * 48000.0));
        P.eq("long.length", static_cast<int64_t>(session.lengthOf(longer)), static_cast<int64_t>(301.5 * 48000.0));
        P.near("long.render_seconds", ms::renderSeconds(longer), 301.5, 1e-9);
        ms::Session high(files(), 192000.0);
        // At 192 kHz its times are cut to what kMaxRenderSamples holds less a whole tail: 145 s, and its tail (the
        // plugin refuses it: ChatScenario.h's fits); one that ends by 145 s is never re-timed.
        P.near("long.longest_at", ms::longestAt(ms::kMaxLongSeconds, 192000.0), 145.0, 1e-9);
        P.near("long.longest_at_96k", ms::longestAt(ms::kMaxLongSeconds, 96000.0), 300.0, 1e-9);
        P.eq("long.samples_cap", static_cast<int64_t>(high.lengthOf(longer)),
             static_cast<int64_t>((ms::kMaxRenderSamples / 192000.0 - ms::kMaxTailSeconds + 1.5) * 192000.0));
        ms::Request within = longer;
        within.holdSeconds = 145.0f;
        P.eq("long.within_not_retimed", static_cast<int64_t>(high.lengthOf(within)), static_cast<int64_t>(146.5 * 192000.0));
        P.near("long.latest_time", ms::latestTime(longer), 300.0, 1e-9);
        if constexpr (!kInstrument)
        {
            // Its own input, shorter than the test signals that still play for hold_seconds: as long as they are.
            auto own = std::make_shared<ms::Input>();
            own->l.assign(static_cast<std::size_t>(2.0 * 48000.0), 0.0f);
            own->r = own->l;
            ms::Request withInput = longer;
            withInput.input = own;
            P.near("long.input_and_hold", ms::renderSeconds(withInput), 301.5, 1e-9);
        }

        // A cancel: asked, a time limit and the progress (its start and its record of what was spent left to setCancel).
        const auto cancelOf = [](std::function<bool()> asked, double seconds, std::function<void(double, double)> progress) {
            ms::Cancel k;
            k.asked = std::move(asked);
            k.seconds = seconds;
            k.progress = std::move(progress);
            return k;
        };
        // Cancelled halfway, from its progress: nothing measured, how far it got, back at once.
        ms::Session cut(files());
        bool stop = false;
        Clock::time_point askedAt = Clock::now();
        cut.setCancel(cancelOf([&] { return stop; }, 0.0, [&](double done, double length) {
            if (!stop && done >= 0.5 * length)
            {
                stop = true;
                askedAt = Clock::now();
            }
        }));
        const ms::Result c = cut.measure(longer);
        const double back = since(askedAt);
        std::printf("cancelled halfway (back %.3f s after):\n%s", back, c.report.c_str());
        P.eq("long.cancelled", c.cancelled && c.values.empty() && cut.cancelled() ? 1 : 0, 1);
        P.eq("long.cancel_words", has(c.report, kInstrument ? "Cancelled 150.87 s into the render of the note held (301.50 s long), "
                                                            : "Cancelled 150.02 s into the sine's render (300.00 s long), ")
                                      && has(c.report, " after it began, about ") && has(c.report, " s of sound a second. Nothing was measured.\n")
                                      && !has(c.report, "Metrics:") ? 1 : 0, 1);
        if (const std::string emulated = probe::emulated(); emulated.empty())
            P.le("long.cancel_at_once", back, 1.0);
        else
            probe::skip(P, "long.cancel_at_once", "a time budget: " + emulated);
        P.eq("long.cancel_sticks", cut.measure(shorter).cancelled ? 1 : 0, 1);
        cut.setCancel({});
        const ms::Result cleared = cut.measure(shorter);
        P.eq("long.cancel_cleared", !cleared.cancelled && cleared.values.size() == s.values.size() ? 1 : 0, 1);
        cut.setCancel(cancelOf(nullptr, 0.02, nullptr));
        const ms::Result late = cut.measure(longer);
        std::printf("a time limit of 0.02 s: %s", late.report.c_str());
        P.eq("long.time_limit", late.cancelled && has(late.report, "Stopped at the time limit (0.02 s): ") && has(late.report, " had reached ")
                                    && has(late.report, "; a shorter render fits. Nothing was measured.\n") ? 1 : 0, 1);
        // The limit lands in a short render after a long one: the words name the call's whole limit, and the render
        // that spent it (its last check sleeps past the limit, so the render after it is cut as it starts).
        {
            bool slept = false, last = false;
            ms::Session spent(files());
            spent.setCancel(cancelOf(
                [&] {
                    if (last && !slept)
                    {
                        slept = true;
                        std::this_thread::sleep_for(std::chrono::milliseconds(700));
                    }
                    return false;
                },
                0.5, [&](double done, double length) { last = length - done <= static_cast<double>(ms::kCancelSamples) / 48000.0; }));
            const ms::Result after = spent.measure(shorter);
            std::printf("a time limit of 0.5 s, spent by the render before: %s", after.report.c_str());
            P.eq("long.time_limit_spent", after.cancelled && has(after.report, "Stopped at the time limit (0.5 s) 0.00 s into ")
                                              && has(after.report, kInstrument ? ": the render before it, the render of the note held (2.50 s long), took "
                                                                               : ": the render before it, the sine's render (1.00 s long), took ")
                                              && has(after.report, "; a shorter render fits. Nothing was measured.\n")
                                              && !has(after.report, kInstrument ? "Held: peak" : "Sine 220 Hz at -12.0 dBFS for 1.00 s: out")
                                              ? 1 : 0, 1);
            // Spent by several renders before it (another Session's, sharing the call's start and record): how many,
            // how long they took, and the longest.
            ms::Cancel many = cancelOf(nullptr, 1.0, nullptr);
            many.start = Clock::now() - std::chrono::seconds(3);
            many.spent = std::make_shared<ms::Cancel::Spent>();
            many.spent->renders = 3;
            many.spent->sound = 7.5;
            many.spent->longest = "the render of the scenario";
            many.spent->longestLength = 2.5;
            many.spent->longestSeconds = 1.2;
            ms::Session third(files());
            third.setCancel(many);
            const ms::Result m3 = third.measure(shorter);
            std::printf("a time limit of 1 s, spent by three renders before: %s", m3.report.c_str());
            P.eq("long.time_limit_renders", m3.cancelled && has(m3.report, "Stopped at the time limit (1 s) 0.00 s into ")
                                                && has(m3.report, ": the 3 renders before it took ")
                                                && has(m3.report, ", the longest the render of the scenario (2.50 s long) taking 1.2 s; "
                                                                  "fewer or shorter renders fit. Nothing was measured.\n") ? 1 : 0, 1);
        }
        bool was = false;
        ms::run(files(), longer, cancelOf([] { return true; }, 0.0, nullptr), &was);
        P.eq("long.run_cancelled", was ? 1 : 0, 1);

        // tune_dials, compare and the checks, cancelled.
        const ms::Goal level = target(kInstrument ? "rms_db" : "sine_gain_db", kInstrument ? -30.0 : 0.0, 0.25);
        ms::TuneRequest tq;
        tq.render = shorter;
        tq.dials = { kInstrument ? "level" : "gain" };
        tq.goals = { level };
        tq.cancelled = [] { return true; };
        const ms::TuneResult tr = ms::tune(files(), tq);
        std::printf("tune cancelled: %s\n", tr.error.c_str());
        P.eq("long.tune_cancelled", tr.renders == 0 && has(tr.error, "Cancelled 0.00 s into the ") && has(tr.error, " Nothing was tuned.") ? 1 : 0, 1);
        bool second = false;
        ms::TuneRequest sq = tq;
        sq.sweep = kInstrument ? std::vector<float>{ -30.0f, -20.0f, -10.0f } : std::vector<float>{ -6.0f, 0.0f, 6.0f };
        sq.cancelled = [&] { return second; };
        sq.progress = [&](int, int) {
            second = true;                               // the next render is cut as it starts
            return true;
        };
        const ms::TuneResult sr = ms::tune(files(), sq);
        P.eq("long.sweep_cut_row_left_out", sr.error.empty() && sr.sweep.size() == 1 && sr.stopped && has(sr.cut, "Cancelled 0.00 s into ")
                                                && has(sr.text, "stopped by the user after 1 of 3") ? 1 : 0, 1);
        ms::CompareSide side;
        side.files = files();
        side.request = shorter;
        ms::CompareOptions co;
        co.cancel.asked = [] { return true; };
        const ms::Comparison cc = ms::compare(side, side, co);
        std::printf("compare cancelled: %s\n", cc.error.c_str());
        P.eq("long.compare_cancelled", has(cc.error, "Cancelled 0.00 s into A's render (") && has(cc.error, " Nothing was compared.") ? 1 : 0, 1);
        // The call's time limit, begun before it (Cancel::start), named whole however little of it is left.
        ms::CompareOptions over;
        over.cancel.seconds = 50.0;
        over.cancel.start = Clock::now() - std::chrono::seconds(100);
        const ms::Comparison co2 = ms::compare(side, side, over);
        P.eq("long.compare_limit_whole", has(co2.error, "Stopped at the time limit (50 s): A's render had reached 0.00 s of its ")
                                             && has(co2.error, " Nothing was compared.") ? 1 : 0, 1);
        ms::Check check;
        check.goal = level;
        check.request = shorter;
        ms::Check other = check;                         // a render of its own, in a Session of its own (its rate): not
        other.request.holdSeconds = 0.5f;                // measured through the first's cut, whose words it shares
        other.request.rate = 96000.0;
        const ms::Cancel always = cancelOf([] { return true; }, 0.0, nullptr);
        const std::vector<ms::CheckResult> ev = ms::evaluate(files(), { check, check, other }, {}, nullptr, &always);
        std::printf("checks cancelled: %s | %s\n", ev.size() == 3 ? ev[0].text.c_str() : "", ev.size() == 3 ? ev[2].text.c_str() : "");
        P.eq("long.check_cancelled", ev.size() == 3 && !ev[0].measured && has(ev[0].text, "not measured: Cancelled 0.00 s into ")
                                         && !ev[1].measured && ev[1].text == ev[0].text && !ev[2].measured && ev[2].text == ev[0].text
                                         ? 1 : 0, 1);
    }
    return P.finish();
}
