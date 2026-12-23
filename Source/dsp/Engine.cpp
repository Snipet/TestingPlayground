// Source/dsp/Engine.cpp: see Engine.h.
#include "dsp/Engine.h"
#include "dsp/Levels.h"

#include "Product.h"

#include "fsdsp/core/Sanitize.h"
#include "fsdsp/core/ScopedFtz.h"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>

namespace playground
{
    namespace
    {
        constexpr bool kInstrument = product::kIsInstrument;
        constexpr float kLimit = 4.0f;                    // +12 dBFS: the output guard's clip

        int samplesOf(float ms, float fs) noexcept
        {
            return std::max(1, static_cast<int>(std::lround(static_cast<double>(ms) * static_cast<double>(fs) / 1000.0)));
        }
    }

    // ---- Glide ----------------------------------------------------------------------------------------------------------
    void Engine::Glide::set(float target, int length) noexcept
    {
        if (target == tgt)
            return;                                  // on its way there already, or there
        tgt = target;
        left = std::max(1, length);
        inc = (tgt - cur) / static_cast<float>(left);
    }

    float Engine::Glide::tick() noexcept
    {
        if (left > 0)
        {
            cur = --left == 0 ? tgt : cur + inc;
        }
        return cur;
    }

    // ---- life ---------------------------------------------------------------------------------------------------------
    Engine::~Engine()
    {
        delete frozen_;
        for (Patch::Frozen* f : frozenHold_)
            delete f;
        for (auto& slot : frozenRetired_)
            delete slot.exchange(nullptr);
        delete frozenPending_.exchange(nullptr);
        delete current_;
        if (old_ != current_)
            delete old_;
        delete hold_;
        delete pending_.exchange(nullptr);
        delete retired_.exchange(nullptr);
    }

    void Engine::prepare(double sampleRate, int maxBlockSize)
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        // The voices that sound go, each with its stop() (Engine.h, "Voices"), unless a waiting program replaces theirs:
        // first, while what that stop() reads is as their last block left it (a gliding dial's stream points into
        // streamBuf_, which the block size below may move).
        if (current_ != nullptr && pending_.load(std::memory_order_acquire) == nullptr)
        {
            const fsdsp::ScopedFtz ftz;
            if constexpr (kInstrument)
                sharedKeysOff(-1);                   // its Shared's notes end first (Engine.h, "Shared on its own")
            for (Voice& v : voices_)
                stopVoice(v);
        }
        sharedKeys_.fill(kKeyOff);
        oldSharedKeys_.fill(kKeyOff);
        // No key or pedal down either: their release may come while the plugin is stopped, and so never (Engine.h, "The
        // host's stop").
        held_.fill(false);
        heldVelocity_.fill(0.0f);
        pressed_.fill(0);
        presses_ = 0;
        host_.sustain = false;
        fs_ = sampleRate > 0.0 ? static_cast<float>(sampleRate) : 48000.0f;
        rate_.store(fs_, std::memory_order_relaxed);
        maxBlock_ = std::max(1, maxBlockSize);
        largestBlock_.store(maxBlock_, std::memory_order_relaxed);
        const auto block = static_cast<std::size_t>(maxBlock_);
        streamBuf_.assign(static_cast<std::size_t>(kMaxControls) * block, 0.0f);
        for (std::vector<float>* v : { &accL_, &accR_, &voiceL_, &voiceR_, &dryL_, &dryR_, &mono_, &inL_, &inR_ })
            v->assign(block, 0.0f);
        stealFade_ = samplesOf(fsdsp::kStealFadeMs, fs_);
        swapFade_ = samplesOf(fsdsp::kFadeMs, fs_);
        xfade_.prepare(fs_);

        // The probes' target is disarmed and forgotten (the audio thread is stopped; the next block arms it again).
        if (current_ != nullptr && probePatch_ == current_ && probeInstance_ >= 0)
            current_->disarmProbes(probeCircuit_, probeElement_, probeInstance_);
        forgetProbes();
        // The audio thread is stopped: a waiting program plays from the first block, without a fade, and the ones it
        // replaces (and what it handed back) go now.
        if (Patch* next = pending_.exchange(nullptr, std::memory_order_acq_rel); next != nullptr)
        {
            pendingProgram_.store(0, std::memory_order_release);   // (offer() waits for prepare's lock)
            if (old_ != current_)
                delete old_;
            delete current_;
            current_ = next;
            old_ = nullptr;
            played_ = false;                         // its instances as init left them
            stopNoted_ = false;
            exitCur_ = {};
        }
        else if (old_ != nullptr)
        {
            delete old_;
            old_ = nullptr;
        }
        exitOld_ = {};                               // no old program now
        revertible_.store(0, std::memory_order_release);   // nothing to go back to
        delete hold_;
        hold_ = nullptr;
        delete retired_.exchange(nullptr, std::memory_order_acquire);
        // The frozen copies go too: the dials count from now.
        if (current_ != nullptr)
            current_->useFrozen(nullptr);
        delete frozen_;
        frozen_ = nullptr;
        for (Patch::Frozen*& f : frozenHold_)
        {
            delete f;
            f = nullptr;
        }
        for (auto& slot : frozenRetired_)
            delete slot.exchange(nullptr);
        delete frozenPending_.exchange(nullptr);
        frozenNow_.store(false, std::memory_order_relaxed);
        samples_ = lastMove_ = 0;
        stillOf_ = nullptr;
        xfading_ = false;
        xfade_.lin.cur = 1.0f;
        xfade_.setTarget(1.0f);
        voices_ = {};                                // (their stop() came first, above)
        clock_ = 0;
        voiceEndedAt_ = kNever;
        // The program starts as new (Engine.h, "The host's stop"): at another rate, or once it has played since its init
        // ran (so a host that prepares again and again between two blocks runs init once). A stopped program stays
        // stopped (Engine.h, "A program that stops"): never made new here.
        if (current_ != nullptr && (played_ || current_->rate() != fs_) && current_->stopped() == Patch::Method::none)
            current_->reset(fs_);
        played_ = false;
        // The circuit dials: a window's ticks at this rate (a switch's ramp, ceil(0.02 rate / kGrid), and one more); no
        // window open, every instance to be called before its first process (its switches where init left them).
        circuitTicks_ = static_cast<int>(std::ceil(0.02 * static_cast<double>(fs_) / kGrid)) + 1;
        circuitUntil_ = switchUntil_ = 0;
        effectCalledAt_ = kNever;
        instanceGen_.fill(0);
        instanceSwitch_.fill(0);
        fedPatch_ = nullptr;                         // the next block snaps the dials
        load_.store(0.0f, std::memory_order_relaxed);
    }

    void Engine::restart()
    {
        prepare(fs_, maxBlock_);                     // the program as new, no key held
        host_ = HostBlock{};                         // the wheels and the song's position at rest, as new
        wheel14_ = { wheelcc::kCentre, 0, 0, 0 };
        beat_ = 0.0;
        bpm_ = 120.0;
        running_ = true;
        const std::lock_guard<std::mutex> lock(mutex_);
        if (current_ != nullptr && current_->stopped() != Patch::Method::none)
            current_->reset(fs_);                    // a stopped one too: a render's program as new
        stopNoted_ = false;
        exitCur_ = {};
    }

    void Engine::offer(std::unique_ptr<Patch> patch, bool revertible)
    {
        if (!patch)
            return;
        const std::lock_guard<std::mutex> lock(mutex_);
        if (patch->rate() != fs_)                    // compiled for another rate than prepare() last set
            patch->reset(fs_);
        revertible_.store(revertible ? patch->program() : 0, std::memory_order_release);
        pendingProgram_.store(patch->program(), std::memory_order_release);
        delete pending_.exchange(patch.release(), std::memory_order_acq_rel);   // one the audio thread never took
        delete retired_.exchange(nullptr, std::memory_order_acquire);
    }

    bool Engine::settle(uint64_t program) noexcept
    {
        // The audio thread claims a revert by an exchange of the same word (revert(): the id with kReverted): whichever
        // comes first has it. Another value (0 after prepare(), another program's) is no revert of this one.
        uint64_t expected = program;
        if (program == 0 || revertible_.compare_exchange_strong(expected, 0, std::memory_order_acq_rel))
            return true;
        return expected != (program | kReverted);
    }

    void Engine::offerFrozen(std::unique_ptr<Patch::Frozen> frozen)
    {
        if (!frozen)
            return;
        const std::lock_guard<std::mutex> lock(mutex_);
        delete frozenPending_.exchange(frozen.release(), std::memory_order_acq_rel);   // one never taken
        for (auto& slot : frozenRetired_)
            delete slot.exchange(nullptr, std::memory_order_acquire);
    }

    void Engine::collect()
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        delete retired_.exchange(nullptr, std::memory_order_acquire);
        for (auto& slot : frozenRetired_)
            delete slot.exchange(nullptr, std::memory_order_acquire);
    }

    int Engine::activeVoices() const noexcept
    {
        int n = 0;
        for (const Voice& v : voices_)
            n += v.patch != nullptr ? 1 : 0;
        return n;
    }

    void Engine::voices(std::vector<VoiceInfo>& out) const
    {
        out.clear();
        for (const Voice& v : voices_)
            if (v.patch != nullptr)
                out.push_back({ v.instance, v.key, v.age, v.released, v.fading, v.ending });
    }

    // ---- the audio thread: programs ------------------------------------------------------------------------------------
    void Engine::retire(Patch*& p) noexcept
    {
        if (p == nullptr)
            return;
        Patch* expected = nullptr;
        if (retired_.compare_exchange_strong(expected, p, std::memory_order_release, std::memory_order_relaxed))
            p = nullptr;                             // collect() destroys it
    }

    void Engine::takePending() noexcept
    {
        retire(hold_);
        if (holdPending_ || hold_ != nullptr || old_ != nullptr || pending_.load(std::memory_order_acquire) == nullptr)
            return;                                  // held, a swap is still under way, or nothing waits
        Patch* next = pending_.exchange(nullptr, std::memory_order_acq_rel);
        if (next == nullptr)
            return;
        uint64_t taken = next->program();            // (unless another was offered since: its own, then)
        pendingProgram_.compare_exchange_strong(taken, 0, std::memory_order_acq_rel, std::memory_order_relaxed);
        old_ = current_;
        current_ = next;
        exitOld_ = exitCur_;                         // its side as it was (an effect's: Engine.h, "A program that stops")
        exitCur_ = {};
        stopNoted_ = false;
        forgetProbes();                              // never a write into the old one (Engine.h, "Probes")
        instanceGen_.fill(0);                        // its instances have no circuit dial's value yet
        instanceSwitch_.fill(0);                     // and their switches where init left them
        circuitUntil_ = switchUntil_ = 0;
        effectCalledAt_ = kNever;
        // The old program holds its dials still while it goes, where they are: its streams end, and a dial on its way
        // stays where its glide had got to (the instances' value is the glide's target, feed). That is what the Engine
        // goes on from should it go back to it after this block's glides (resumeHeld).
        heldFor_ = fedPatch_ == old_ ? old_ : nullptr;
        heldCarryOver_ = carryOver_;
        if (old_ != nullptr)
            for (int c = 0; c < kMaxControls; ++c)
            {
                const Glide& g = glide_[static_cast<std::size_t>(c)];
                heldDials_[static_cast<std::size_t>(c)] = g.cur;
                old_->setStream(c, nullptr);
                if (heldFor_ != nullptr && g.moving() && old_->controls()[static_cast<std::size_t>(c)].used)
                    old_->setValue(c, g.cur);
            }
        if constexpr (kInstrument)
        {
            unstopped_.fill(false);
            // Its Shared's notes as they stand, should the Engine go back to it; the new one's Shared has none yet.
            oldSharedKeys_ = sharedKeys_;
            sharedKeys_.fill(kKeyOff);
            // The old program's voices fade out; the keys still held start again on the new one.
            for (Voice& v : voices_)
                if (v.patch != nullptr && v.patch == old_ && !v.exiting)
                {
                    v.fading = true;
                    v.fall = v.gain / static_cast<float>(swapFade_);
                }
            syncHost(0);                             // Shared's noteOn and start read the Host block at the block's start
            restartHeld();
            stopCheck(0, -1);                        // a start() that ran past its budget
        }
        else
        {
            xfade_.lin.cur = 0.0f;
            xfade_.setTarget(1.0f);
            xfading_ = true;
        }
    }

    // ---- the audio thread: frozen dials ---------------------------------------------------------------------------------
    bool Engine::fits(const Patch::Frozen& f) const noexcept
    {
        if (current_ == nullptr || old_ != nullptr || xfading_ || f.program() != current_->program()
            || current_->stopped() != Patch::Method::none)
            return false;
        const Controls& cs = current_->controls();
        for (int c = 0; c < kMaxControls; ++c)
        {
            const Glide& g = glide_[static_cast<std::size_t>(c)];
            if (cs[static_cast<std::size_t>(c)].used && (g.moving() || g.cur != f.values()[static_cast<std::size_t>(c)]))
                return false;
        }
        return true;
    }

    bool Engine::holdFrozen(Patch::Frozen* f) noexcept
    {
        for (Patch::Frozen*& slot : frozenHold_)
            if (slot == nullptr)
            {
                slot = f;
                return true;
            }
        return false;
    }

    void Engine::retireFrozen() noexcept
    {
        for (Patch::Frozen*& f : frozenHold_)
            for (auto& slot : frozenRetired_)
            {
                if (f == nullptr)
                    break;
                Patch::Frozen* expected = nullptr;
                if (slot.compare_exchange_strong(expected, f, std::memory_order_release, std::memory_order_relaxed))
                    f = nullptr;
            }
    }

    void Engine::updateFrozen() noexcept
    {
        retireFrozen();
        if (current_ != stillOf_)
        {
            stillOf_ = current_;
            lastMove_ = samples_;
        }
        if (moved_)
            lastMove_ = samples_;
        // The copy stops playing the block a dial moves, another program comes or a swap runs, and goes back once a
        // slot is free (until then it is kept, unused).
        const bool own = ownCode_.load(std::memory_order_relaxed);   // setOwnCode: no copy plays
        if (frozen_ != nullptr && (moved_ || own || current_ == nullptr || frozen_->program() != current_->program()
                                   || old_ != nullptr || xfading_ || !current_->frozen()))
        {
            if (current_ != nullptr)
                current_->useFrozen(nullptr);
            if (old_ != nullptr)
                old_->useFrozen(nullptr);
            if (holdFrozen(frozen_))
                frozen_ = nullptr;
        }
        // A copy offered: it plays if it fits, else it goes back.
        if (frozenPending_.load(std::memory_order_acquire) != nullptr
            && std::find(frozenHold_.begin(), frozenHold_.end(), nullptr) != frozenHold_.end())
            if (Patch::Frozen* f = frozenPending_.exchange(nullptr, std::memory_order_acq_rel); f != nullptr)
            {
                if (!own && fits(*f))
                {
                    if (frozen_ != nullptr && !holdFrozen(frozen_))
                        holdFrozen(f);               // no room to let the old one go: this one waits to go instead
                    else
                    {
                        frozen_ = f;
                        current_->useFrozen(f);
                    }
                }
                else
                    holdFrozen(f);
            }
        const bool playing = current_ != nullptr && current_->frozen();
        frozenNow_.store(playing, std::memory_order_relaxed);
        dialState_.program = current_ != nullptr ? current_->program() : 0;
        dialState_.stillSeconds = static_cast<double>(samples_ - lastMove_) / static_cast<double>(fs_);
        dialState_.frozen = playing;
        const Controls* cs = current_ != nullptr ? &current_->controls() : nullptr;
        for (int c = 0; c < kMaxControls; ++c)
            dialState_.plain[static_cast<std::size_t>(c)] =
                cs != nullptr && (*cs)[static_cast<std::size_t>(c)].used ? glide_[static_cast<std::size_t>(c)].cur : 0.0f;
        dials_.publish(dialState_);
    }

    // ---- the audio thread: the dials -------------------------------------------------------------------------------------
    void Engine::setControls(const std::array<float, kMaxControls>& normalised, uint64_t meaning) noexcept
    {
        norm_ = normalised;
        normSet_ = true;
        meaning_ = meaning;
    }

    void Engine::glideControls(int n, int from) noexcept
    {
        if (current_ == nullptr)
            return;
        const Controls& cs = current_->controls();
        const bool snap = fedPatch_ != current_;
        fedPatch_ = current_;
        moved_ = false;
        // The dials' carry (Engine.h): while the host's values are in the controls it was made from.
        const DialCarry& carry = current_->carry();
        if (snap)
            carryOver_ = 0;
        const uint64_t carrying = normSet_ && meaning_ != 0 && meaning_ == carry.from && meaning_ != current_->program()
                                      ? carry.slots & ~carryOver_
                                      : 0u;
        bool streaming = false;
        // The circuit dials (Engine.h): the block's last sample at which a bound value changes (-1: none), and whether
        // a switch did (its ramp's window).
        const uint64_t bound = current_->circuitSlots();
        int lastChange = -1;
        bool switched = false;
        for (int c = 0; c < kMaxControls; ++c)
        {
            const Control& info = cs[static_cast<std::size_t>(c)];
            Glide& g = glide_[static_cast<std::size_t>(c)];
            streaming_[static_cast<std::size_t>(c)] = false;
            if (!info.used)
                continue;
            const bool circuit = (bound & slotBit(c)) != 0;
            const float target = targetOf(c, carrying);
            if ((carrying & slotBit(c)) != 0 && norm_[static_cast<std::size_t>(c)] != carry.fromNorm[static_cast<std::size_t>(c)])
                carryOver_ |= slotBit(c);                // moved since: as the host's value says, from now on
            if (snap || info.type != ControlType::real)
            {
                const bool changed = g.cur != target || g.moving();
                moved_ = moved_ || changed;
                if (changed && circuit && !snap)
                {
                    lastChange = std::max(lastChange, from);
                    switched = switched || info.type != ControlType::real;
                }
                g.cur = g.tgt = target;
                g.left = 0;
                continue;
            }
            g.set(target, swapFade_);
            if (!g.moving())
                continue;
            moved_ = true;
            if (circuit && from < n)                 // it changes at each sample until it lands
                lastChange = std::max(lastChange, from + std::min(g.left, n - from) - 1);
            float* buf = streamBuf_.data() + static_cast<std::size_t>(c) * static_cast<std::size_t>(maxBlock_);
            for (int i = from; i < n; ++i)
                buf[i] = g.tick();
            streaming_[static_cast<std::size_t>(c)] = true;
            streaming = true;
        }
        if (lastChange >= 0)
        {
            // The calls run at every tick through the first at or after the last change; a switch's, the ramp's too.
            // The instances that had the values before have these by the window's calls; the others wait for a first
            // call of their own.
            const uint64_t tick = gridCeil(clock_ + static_cast<uint64_t>(lastChange));
            circuitUntil_ = std::max(circuitUntil_, tick + static_cast<uint64_t>(kGrid) * static_cast<uint64_t>(switched ? circuitTicks_ : 1));
            if (switched)
                switchUntil_ = std::max(switchUntil_, tick + static_cast<uint64_t>(kGrid) * static_cast<uint64_t>(circuitTicks_));
            const uint64_t was = circuitGen_++;
            if constexpr (kInstrument)
            {
                for (const Voice& v : voices_)       // the sounding ones: the free ones miss the calls
                    if (v.patch == current_ && instanceGen_[static_cast<std::size_t>(v.instance)] == was)
                        instanceGen_[static_cast<std::size_t>(v.instance)] = circuitGen_;
            }
            else if (instanceGen_[0] == was)
                instanceGen_[0] = circuitGen_;
        }
        // The bound switches' generation: 0 at their defaults (a fresh instance's), else a new one for new positions.
        if (snap || switched)
        {
            bool home = true;
            for (int c = 0; c < kMaxControls; ++c)
                if ((bound & slotBit(c)) != 0 && cs[static_cast<std::size_t>(c)].used && cs[static_cast<std::size_t>(c)].type != ControlType::real)
                    home = home && glide_[static_cast<std::size_t>(c)].cur == cs[static_cast<std::size_t>(c)].def;
            switchGen_ = home ? 0 : ++switchCount_;
        }
        // What feed() writes changes with a new program, a dial that moved, and a stream that starts, runs or ends
        // (its pointer goes back to null).
        if (snap || moved_ || streaming || streamedLast_)
            ++feedGen_;
        streamingNow_ = streaming;
        streamedLast_ = streaming;
    }

    float Engine::targetOf(int c, uint64_t carrying) const noexcept
    {
        const auto k = static_cast<std::size_t>(c);
        const Control& info = current_->controls()[k];
        const DialCarry& carry = current_->carry();
        if ((carrying & slotBit(c)) != 0 && norm_[k] == carry.fromNorm[k])
            return carry.plain[k];                   // the carry's while the host's value is the one it was made from
        return normSet_ ? plainOf(info, norm_[k]) : info.def;
    }

    const float* Engine::streamAt(int c, int at) const noexcept
    {
        const auto k = static_cast<std::size_t>(c);
        return fedPatch_ == current_ && streaming_[k] && at >= 0 && at < blockN_
                   ? streamBuf_.data() + k * static_cast<std::size_t>(maxBlock_) + static_cast<std::size_t>(at)
                   : nullptr;
    }

    // ---- the audio thread: Shared on its own (Engine.h) ------------------------------------------------------------------
    float Engine::dialAt(int c, int at) const noexcept
    {
        if (fedPatch_ != current_)
        {
            // It came this block and has had no glides yet: the values its first glides snap to (glideControls, its carry
            // whole, as a snap starts it).
            const DialCarry& carry = current_->carry();
            const bool carrying = normSet_ && meaning_ != 0 && meaning_ == carry.from && meaning_ != current_->program();
            return targetOf(c, carrying ? carry.slots : uint64_t{ 0 });
        }
        const float* stream = streamAt(c, at);
        return stream != nullptr ? *stream : glide_[static_cast<std::size_t>(c)].cur;
    }

    void Engine::sharedDialsAt(int at) noexcept
    {
        const uint64_t mask = current_->sharedDials();
        if (mask == 0 || current_->stopped() != Patch::Method::none)
            return;
        for (uint64_t m = mask; m != 0; m &= m - 1)
        {
            const int c = std::countr_zero(m);
            sharedPlain_[static_cast<std::size_t>(c)] = dialAt(c, at);
        }
        current_->setSharedDials(sharedPlain_.data());
    }

    void Engine::sharedNoteOn(int key, float velocity, int at) noexcept
    {
        uint8_t& state = sharedKeys_[static_cast<std::size_t>(key)];
        if (current_->sharedNotes() || current_->sharedDials() != 0)
        {
            sharedDialsAt(at);
            if (state != kKeyOff)
                current_->sharedNoteOff(static_cast<float>(key));   // pressed again while its note is on: that one ends
            current_->sharedNoteOn(static_cast<float>(key), std::clamp(velocity, 0.0f, 1.0f));
        }
        state = kKeyOn;
    }

    void Engine::sharedNoteOff(int key, int at) noexcept
    {
        sharedKeys_[static_cast<std::size_t>(key)] = kKeyOff;
        if (current_ == nullptr || !(current_->sharedNotes() || current_->sharedDials() != 0))
            return;
        sharedDialsAt(at);
        current_->sharedNoteOff(static_cast<float>(key));
    }

    void Engine::sharedKeysOff(int at) noexcept
    {
        for (int k = 0; k < 128; ++k)
            if (sharedKeys_[static_cast<std::size_t>(k)] != kKeyOff)
                sharedNoteOff(k, at);
    }

    void Engine::feed(int at, int instance) noexcept
    {
        const Controls& cs = current_->controls();
        for (int c = 0; c < kMaxControls; ++c)
        {
            if (!cs[static_cast<std::size_t>(c)].used)
                continue;
            const float* stream = streamAt(c, at);
            current_->setStream(c, stream, instance);
            current_->setValue(c, stream != nullptr ? glide_[static_cast<std::size_t>(c)].tgt : dialAt(c, at), instance);
        }
    }

    void Engine::feedEvent(Voice& v) noexcept
    {
        if (v.patch == nullptr || v.patch != current_ || v.released || (v.fed == feedGen_ && !streamingNow_))
            return;
        feed(callAt_, v.instance);
        v.fed = 0;                                   // its next part's own feed, whatever this one wrote
    }

    void Engine::callCircuits(int at, int instance) noexcept
    {
        if (current_ == nullptr)
            return;
        const uint64_t bound = current_->circuitSlots();
        for (int c = 0; c < kMaxControls; ++c)
            if ((bound & slotBit(c)) != 0)
                circuitPlain_[static_cast<std::size_t>(c)] = dialAt(c, at);
        current_->setCircuits(circuitPlain_.data(), instance);
        if (instance >= 0 && instance < Patch::kInstances)
            instanceSwitch_[static_cast<std::size_t>(instance)] = switchGen_;   // its switches there, or ramping there
        ++circuitCalls_;
    }

    void Engine::firstCalls(int at, int instance) noexcept
    {
        // one call; when a bound switch is not where the instance's last calls left it, as many as its ramp takes, so
        // the instance starts at the dial's position (it has played nothing yet: no step is heard)
        const bool ramp = current_ != nullptr && current_->circuitRamps() && instanceSwitch_[static_cast<std::size_t>(instance)] != switchGen_;
        const int calls = ramp ? circuitTicks_ : 1;
        for (int k = 0; k < calls; ++k)
            callCircuits(at, instance);
        instanceGen_[static_cast<std::size_t>(instance)] = circuitGen_;
    }

    void Engine::stopVoice(Voice& v) noexcept
    {
        if (v.patch == nullptr || v.patch != current_ || v.released)
            return;
        current_->stop(v.instance);
        v.released = true;
        v.pedal = false;
    }

    void Engine::freeVoice(Voice& v, uint64_t at) noexcept
    {
        if (v.patch == current_ && v.instance >= 0 && v.instance < Patch::kInstances)
        {
            if (at == kNever || at < circuitUntil_)
                instanceGen_[static_cast<std::size_t>(v.instance)] = 0;   // it missed the window's calls: a first call next
            if (at == kNever || at < switchUntil_)
                instanceSwitch_[static_cast<std::size_t>(v.instance)] = kSwitchesUnknown;   // its ramp cut short
        }
        else if (v.patch != nullptr && v.patch == old_ && !v.released && v.instance >= 0 && v.instance < Patch::kInstances)
            unstopped_[static_cast<std::size_t>(v.instance)] = true;   // its stop() is owed, should the Engine go back
        voiceEndedAt_ = at;
        v = Voice{};
    }

    void Engine::playEffect(float* left, float* right, int n) noexcept
    {
        Patch& p = *current_;
        if (!p.circuits())
        {
            if (streamingNow_ || effectFed_ != feedGen_)   // the dials as they are now, unless the instance has them
            {
                feed(0, -1);
                effectFed_ = feedGen_;
            }
            p.process(left, right, n);
            return;
        }
        // Its instance's first calls (a new program's), at the block's first sample.
        if (instanceGen_[0] != circuitGen_)
        {
            firstCalls(0, 0);
            effectCalledAt_ = clock_;
        }
        const uint64_t until = circuitUntil_;
        for (int a = 0; a < n;)
        {
            const uint64_t t = clock_ + static_cast<uint64_t>(a);
            if (t % kGrid == 0 && t < until && t != effectCalledAt_)
            {
                callCircuits(a, 0);
                effectCalledAt_ = t;
            }
            // to the next tick that calls, else to the block's end
            const uint64_t next = gridCeil(t + 1);
            const int b = next < until ? static_cast<int>(std::min<uint64_t>(static_cast<uint64_t>(n), next - clock_)) : n;
            if (streamingNow_ || effectFed_ != feedGen_)
            {
                feed(a, -1);
                effectFed_ = feedGen_;
            }
            if (a > 0)
                syncHost(a);                         // host->beat at this call's first sample (host.fm), as a voice's part
            p.process(left + a, right + a, b - a);
            a = b;
        }
    }

    // ---- the audio thread: a program that stops (Engine.h) -------------------------------------------------------------
    namespace
    {
        // A held sample: finite and within the guard's limit, else 0.
        float heldSample(float x) noexcept
        {
            return std::isfinite(x) ? std::clamp(x, -kLimit, kLimit) : 0.0f;
        }
    }

    void Engine::runEffect(float* left, float* right, int n) noexcept
    {
        if (current_->stopped() == Patch::Method::none)
        {
            playEffect(left, right, n);
            if (current_->stopped() == Patch::Method::none)
            {
                exitCur_.l = heldSample(left[n - 1]);
                exitCur_.r = heldSample(right[n - 1]);
                return;
            }
        }
        exitEffect(exitCur_, left, right, n);        // what the stopped call wrote is let go
    }

    void Engine::runOldEffect(float* left, float* right, int n) noexcept
    {
        if (old_->stopped() == Patch::Method::none)
        {
            old_->process(left, right, n);
            if (old_->stopped() == Patch::Method::none)
            {
                exitOld_.l = heldSample(left[n - 1]);
                exitOld_.r = heldSample(right[n - 1]);
                return;
            }
            noteStopped(*old_);
        }
        exitEffect(exitOld_, left, right, n);
    }

    void Engine::exitEffect(Exit& e, float* left, float* right, int n) noexcept
    {
        if (!e.on)
        {
            e.on = true;
            e.left = swapFade_;
        }
        const float len = static_cast<float>(std::max(swapFade_, 1));
        for (int i = 0; i < n; ++i)
        {
            const auto s = static_cast<std::size_t>(i);
            if (e.left > 0)
            {
                const float g = fsdsp::smootherstep(static_cast<float>(e.left) / len);   // 1 at the stop, to 0
                --e.left;
                left[i] = inL_[s] + g * (e.l - inL_[s]);
                right[i] = inR_[s] + g * (e.r - inR_[s]);
            }
            else
            {
                left[i] = inL_[s];
                right[i] = inR_[s];
            }
        }
    }

    void Engine::exitVoice(Voice& v, int from, int len, bool onGrid) noexcept
    {
        if (!v.exiting)
        {
            v.exiting = true;
            noteStopped(*v.patch);                   // (a program going out has no noteStop)
            const float fall = v.gain / static_cast<float>(std::max(swapFade_, 1));
            v.fall = v.fading ? std::max(v.fall, fall) : fall;   // a steal's quicker fade keeps its pace
            v.fading = true;
        }
        float* outL = accL_.data() + from;
        float* outR = accR_.data() + from;
        for (int i = 0; i < len; ++i)
        {
            v.gain = std::max(0.0f, v.gain - v.fall);
            outL[i] += v.gain * v.lastL;
            outR[i] += v.gain * v.lastR;
        }
        if (v.gain <= 0.0f && onGrid)
            freeVoice(v, clock_ + static_cast<uint64_t>(from + len));   // no stop(): its program plays no more
    }

    void Engine::noteStopped(const Patch& p) noexcept
    {
        // The audio thread's alone writes: the newest first, the older ones after it.
        if (p.program() == 0 || hasStopped(p.program()))
            return;
        for (std::size_t k = stoppedIds_.size() - 1; k > 0; --k)
            stoppedIds_[k].store(stoppedIds_[k - 1].load(std::memory_order_relaxed), std::memory_order_release);
        stoppedIds_[0].store(p.program(), std::memory_order_release);
    }

    bool Engine::hasStopped(uint64_t program) const noexcept
    {
        // From the newest on, the way they move: one that moves on meanwhile is met at its next place.
        return program != 0 && std::any_of(stoppedIds_.begin(), stoppedIds_.end(), [program](const std::atomic<uint64_t>& id) {
                   return id.load(std::memory_order_acquire) == program;
               });
    }

    void Engine::noteStop(int at, bool reverted) noexcept
    {
        noteStopped(*current_);
        Stopped s;
        s.program = current_->program();
        s.call = current_->stopped();
        s.bounds = current_->bounds();
        s.at = samples_ + static_cast<uint64_t>(std::max(at, 0));
        s.reverted = reverted;
        stopped_.publish(s);
        stops_.fetch_add(1, std::memory_order_acq_rel);
        stopNoted_ = true;
        blockFlags_ |= BlockStat::alert;
    }

    bool Engine::revert(int at, int from) noexcept
    {
        if (old_ == nullptr || old_->stopped() != Patch::Method::none || current_ == nullptr)
            return false;
        uint64_t expected = current_->program();
        if (expected == 0 || !revertible_.compare_exchange_strong(expected, expected | kReverted, std::memory_order_acq_rel))
            return false;                            // not offered so, or the compiler settled it
        noteStop(at, true);
        std::swap(current_, old_);
        stopNoted_ = false;                          // the program gone back to has not stopped
        forgetProbes();
        instanceGen_.fill(0);                        // its instances have their dials' values again from first calls
        instanceSwitch_.fill(kSwitchesUnknown);
        circuitUntil_ = switchUntil_ = 0;
        effectCalledAt_ = kNever;
        if (current_->circuitRamps() && heldFor_ == current_)
        {
            // But those still sounding: a ramp's worth of first calls would step a switch on its way (or flipped since)
            // under the sound, so they get a window of calls, a step of it a tick, as after a switch's change.
            circuitUntil_ = switchUntil_ = gridCeil(clock_ + static_cast<uint64_t>(from))
                                           + static_cast<uint64_t>(kGrid) * static_cast<uint64_t>(circuitTicks_);
            if constexpr (kInstrument)
            {
                for (const Voice& v : voices_)
                    if (v.patch == current_)
                        instanceGen_[static_cast<std::size_t>(v.instance)] = circuitGen_;
            }
            else
                instanceGen_[0] = circuitGen_;
        }
        for (int c = 0; c < kMaxControls; ++c)       // the stopped one holds still (it is called no more)
            old_->setStream(c, nullptr);
        return true;
    }

    void Engine::stopCheck(int at, int resume) noexcept
    {
        if (current_ == nullptr || stopNoted_ || current_->stopped() == Patch::Method::none)
            return;
        if (!revert(at, std::max(resume, 0)))
        {
            noteStop(at, false);
            return;
        }
        if constexpr (kInstrument)
        {
            // The held keys start again on the program gone back to, from `resume`, with its dials; its voices that
            // were fading out go on fading, and the stopped one's exit. Its dials: at the block's start (takePending),
            // the block's glides are still to come and go on from where its last block left them (they were aimed for
            // it); after them, from what its instances hold, gliding to where the dials are now (resumeGlides).
            // Nothing steps, and no glide advances twice in a block.
            if (resume >= 0)
            {
                resumeGlides(resume);
                syncHost(resume);                    // what starts again reads the Host block at its own sample
            }
            callAt_ = resume;                        // -1: a circuit's first call at the dials the last block left
            // Its Shared's notes as the swap left them (Engine.h, "Shared on its own"): those let go since end now (or
            // when the pedal comes up); the held keys' end and begin again as they start again below. (Those let go
            // under the pedal before the swap ended at its going up, if it went up since: controller.)
            sharedKeys_ = oldSharedKeys_;
            oldSharedKeys_.fill(kKeyOff);            // the stopped one's Shared is called no more
            for (int k = 0; k < 128; ++k)
                if (sharedKeys_[static_cast<std::size_t>(k)] == kKeyOn && !held_[static_cast<std::size_t>(k)])
                {
                    if (host_.sustain)
                        sharedKeys_[static_cast<std::size_t>(k)] = kKeyPedal;
                    else
                        sharedNoteOff(k, callAt_);
                }
            // Its voices that ended while it went have the stop() they were not given then: each start() has one.
            for (int i = 0; i < Patch::kInstances; ++i)
                if (unstopped_[static_cast<std::size_t>(i)])
                {
                    unstopped_[static_cast<std::size_t>(i)] = false;
                    feed(callAt_, i);
                    current_->stop(i);
                }
            restartHeld();
            stopCheck(at, resume);                   // one that stops at once: no other to go back to now
        }
    }

    void Engine::resumeHeld() noexcept
    {
        if (current_ == nullptr || heldFor_ != current_)
            return;                                  // the glides were never aimed for it: they snap to its dials
        // Its dials as its instances have held them since the swap: the next glides go from there (no snap: they are its).
        for (int c = 0; c < kMaxControls; ++c)
        {
            Glide& g = glide_[static_cast<std::size_t>(c)];
            g.cur = g.tgt = heldDials_[static_cast<std::size_t>(c)];
            g.inc = 0.0f;
            g.left = 0;
        }
        carryOver_ = heldCarryOver_;
        fedPatch_ = current_;
        switchGen_ = ++switchCount_;                 // not the stopped program's: every instance's switches are unknown
        ++feedGen_;                                  // every instance fed again
    }

    void Engine::resumeGlides(int from) noexcept
    {
        resumeHeld();
        glideControls(blockN_, std::clamp(from, 0, blockN_));   // (else a snap to its dials: they were another's)
        ++feedGen_;                                  // every instance of it fed again: the swap took their streams
    }

    // ---- the audio thread: a block ---------------------------------------------------------------------------------------
    void Engine::process(float* const* channels, int numChannels, int numSamples, std::span<const Event> events) noexcept
    {
        const fsdsp::ScopedFtz ftz;                  // the programs' mode, offline too (Engine.h)
        if (numChannels <= 0 || channels == nullptr)
            return;
        played_ = true;                              // prepare() makes the program as new
        const int n = std::min(numSamples, maxBlock_);
        if (maxBlock_ == 0 || n <= 0)
        {
            if (maxBlock_ == 0)                      // not prepared: an effect's input passes, sanitised
                for (int c = 0; c < numChannels; ++c)
                {
                    if constexpr (kInstrument)
                        std::fill(channels[c], channels[c] + std::max(0, numSamples), 0.0f);
                    else
                        fsdsp::sanitize(channels[c], channels[c], std::max(0, numSamples));
                }
            if constexpr (kInstrument)
                for (const Event& e : events)        // a block of 0 samples still plays its events
                {
                    callAt_ = -1;                    // the dials as the last block left them
                    syncHost(0);
                    heard(e);
                    if (e.kind == EventKind::noteOn)
                        noteOn(e.note, e.velocity);
                    else if (e.kind == EventKind::noteOff)
                        noteOff(e.note);
                    else if (e.kind == EventKind::allNotesOff)
                        allNotesOff();
                    else if (e.kind == EventKind::reset)
                        silence();
                    else
                        controller(e);
                }
            return;
        }
        const auto t0 = std::chrono::steady_clock::now();
        blockStartNs_.store(std::chrono::duration_cast<std::chrono::nanoseconds>(t0.time_since_epoch()).count(),
                            std::memory_order_release);
        blockFlags_ = 0;
        blockN_ = n;
        takePending();
        glideControls(n);
        updateFrozen();
        applyProbes();
        // An effect's input as its program gets it, the meters' too: what is not finite as 0, and within +-1e6, so that no
        // level or scope of a block overflows (an RMS or a spectrum's point at infinity would never fall again).
        if constexpr (!kInstrument)
            for (int c = 0; c < std::min(numChannels, 2); ++c)
                fsdsp::sanitize(channels[c], channels[c], n);
        const bool metering = readers_.load(std::memory_order_relaxed) > 0;
        if (metering && !metering_)                  // a reader came: the levels start again, the scopes from silence
        {
            for (int c = 0; c < 2; ++c)
                frame_.inPeak[c] = frame_.inRms[c] = frame_.outPeak[c] = frame_.outRms[c] = 0.0f;
            for (int i = 0; i < kScopeLength; ++i)
            {
                scopeIn_[static_cast<std::size_t>(i)].store(0.0f, std::memory_order_relaxed);
                scopeOut_[static_cast<std::size_t>(i)].store(0.0f, std::memory_order_relaxed);
            }
        }
        const bool fresh = metering && !metering_;
        metering_ = metering;
        if (metering)
            measureIn(channels, numChannels, n, fresh);
        if constexpr (kInstrument)
            processInstrument(channels, numChannels, n, events);
        else
        {
            processEffect(channels, numChannels, n);
            clock_ += static_cast<uint64_t>(n);      // the grid's (Engine.h, "Circuit dials")
        }
        publish(channels, numChannels, n, metering, fresh);
        if (snapshot_.load(std::memory_order_relaxed) != nullptr)
            serveSnapshot();                         // run_function's copy (Engine.h)
        samples_ += static_cast<uint64_t>(n);
        if (running_)                                // the song's position at the next call's first sample
            beat_ += static_cast<double>(n) * bpm_ / (60.0 * static_cast<double>(fs_));

        const auto t1 = std::chrono::steady_clock::now();
        const double took = std::chrono::duration<double>(t1 - t0).count();
        const float share = static_cast<float>(took * static_cast<double>(fs_) / static_cast<double>(n));
        const float decayed = load_.load(std::memory_order_relaxed) * std::pow(0.5f, static_cast<float>(n) / (0.3f * fs_));
        load_.store(std::max(share, decayed), std::memory_order_relaxed);
        blockDone(share, n);
        // What the compiler waits on (Engine.h, "A program that stops").
        settled_.store(current_ != nullptr && old_ == nullptr && !xfading_ ? current_->program() : 0, std::memory_order_release);
        blockSeconds_.store(static_cast<double>(n) / static_cast<double>(fs_), std::memory_order_relaxed);
        blockNs_.store(std::chrono::duration_cast<std::chrono::nanoseconds>(t1.time_since_epoch()).count(),
                       std::memory_order_release);
    }

    void Engine::serveSnapshot() noexcept
    {
        Snapshot* s = snapshot_.exchange(nullptr, std::memory_order_acq_rel);   // claimed: the asker waits for done
        if (s == nullptr)
            return;
        s->status = Snapshot::Status::noProgram;
        if (current_ != nullptr)
        {
            int instance = -1;
            if constexpr (kInstrument)
            {
                uint64_t newest = 0;                 // the newest sounding voice, as the taps follow it
                for (const Voice& v : voices_)
                    if (v.patch == current_ && !v.fading && !v.ending && !v.exiting && (instance < 0 || v.age >= newest))
                    {
                        newest = v.age;
                        instance = v.instance;
                        s->key = v.key;
                    }
            }
            else
                instance = 0;
            const Patch::Layout l = current_->layout();
            const void* from = current_->instance(instance);
            s->program = current_->program();
            s->layout = l.hash;
            if (l.instance != s->instanceBytes || l.shared != s->sharedBytes || l.host != s->hostBytes
                || l.instance + l.shared + l.host > kMaxSnapshot || s->instance == nullptr
                || (l.shared > 0 && s->shared == nullptr) || (l.host > 0 && s->host == nullptr))
                s->status = Snapshot::Status::otherLayout;
            else
            {
                // Shared and Host whether a voice sounds or not (an instrument's Shared runs on its own between notes);
                // the instance only when one does.
                if (l.shared > 0)
                    std::memcpy(s->shared, current_->sharedInstance(), l.shared);
                if (l.host > 0)
                    std::memcpy(s->host, current_->hostInstance(), l.host);
                if (from != nullptr)
                    std::memcpy(s->instance, from, l.instance);
                s->status = from != nullptr ? Snapshot::Status::copied : Snapshot::Status::noVoice;
            }
        }
        s->done.store(true, std::memory_order_release);
    }

    void Engine::heard(const Event& e) noexcept
    {
        if (e.kind != EventKind::noteOn || e.note > 127)
            return;
        ++frame_.noteOns;
        frame_.lastNote = static_cast<int8_t>(e.note);
        frame_.lastVelocity = std::clamp(e.velocity, 0.0f, 1.0f);
        blockFlags_ |= BlockStat::notes;
    }

    void Engine::blockDone(float share, int n) noexcept
    {
        uint8_t flags = blockFlags_;
        if (old_ != nullptr || xfading_)
            flags |= BlockStat::swapping;
        if (moved_ || streamingNow_)
            flags |= BlockStat::moving;
        if (frozenNow_.load(std::memory_order_relaxed))
            flags |= BlockStat::frozen;
        if (metering_)
            flags |= BlockStat::metering;
        uint32_t bits = 0;
        const float s = std::isfinite(share) ? std::max(0.0f, share) : 0.0f;
        std::memcpy(&bits, &s, sizeof bits);
        const uint64_t packed = static_cast<uint64_t>(bits) | (static_cast<uint64_t>(std::min(n, 65535)) << 32)
                              | (static_cast<uint64_t>(frame_.voices) << 48) | (static_cast<uint64_t>(flags) << 56);
        const uint64_t at = blockAt_.load(std::memory_order_relaxed);
        blockRing_[static_cast<std::size_t>(at % kBlockRing)].store(packed, std::memory_order_relaxed);
        blockAt_.store(at + 1, std::memory_order_release);
    }

    int Engine::blocks(uint64_t from, BlockStat* out, int max, uint64_t& next) const noexcept
    {
        const uint64_t end = blockAt_.load(std::memory_order_acquire);
        uint64_t at = std::max(from, end > static_cast<uint64_t>(kBlockRing) ? end - kBlockRing : 0);
        int count = 0;
        for (; at < end && count < max; ++at, ++count)
        {
            const uint64_t packed = blockRing_[static_cast<std::size_t>(at % kBlockRing)].load(std::memory_order_relaxed);
            const auto bits = static_cast<uint32_t>(packed & 0xffffffffu);
            BlockStat& b = out[count];
            std::memcpy(&b.share, &bits, sizeof bits);
            b.samples = static_cast<uint16_t>((packed >> 32) & 0xffffu);
            b.voices = static_cast<uint8_t>((packed >> 48) & 0xffu);
            b.flags = static_cast<uint8_t>(packed >> 56);
        }
        next = at;
        return count;
    }

    namespace
    {
        // A channel's levels after n more samples (what is not finite counts as 0): its peak, which falls 20 dB a
        // second between louder ones (so that a reader at a lower rate sees every peak), and its RMS, smoothed over
        // 50 ms; `fresh`: the first block measured since no one read them, its own levels.
        void levels(const float* x, int n, float fs, float& peak, float& rms, bool fresh) noexcept
        {
            const BlockLevels b = blockLevels(x, n);    // in lanes (Levels.h)
            const float p = b.peak;
            const double s = b.energy;
            const float seconds = static_cast<float>(n) / std::max(fs, 1.0f);
            peak = std::max(p, peak * std::exp(-2.30258509f * seconds));
            const float keep = std::exp(-seconds / 0.05f);
            const float block = static_cast<float>(s / static_cast<double>(std::max(n, 1)));
            rms = fresh ? std::sqrt(block) : std::sqrt(keep * rms * rms + (1.0f - keep) * block);
            if (peak < 1.0e-9f)
                peak = 0.0f;
            if (rms < 1.0e-9f)
                rms = 0.0f;
        }
    }

    void Engine::measureIn(float* const* channels, int numChannels, int n, bool fresh) noexcept
    {
        if constexpr (kInstrument)                   // no input: its scope's ring stays at 0, as it starts
            frame_.inPeak[0] = frame_.inPeak[1] = frame_.inRms[0] = frame_.inRms[1] = 0.0f;
        else
        {
            const uint32_t at = scopeAt_.load(std::memory_order_relaxed);
            const float* l = channels[0];
            const float* r = numChannels > 1 ? channels[1] : channels[0];
            levels(l, n, fs_, frame_.inPeak[0], frame_.inRms[0], fresh);
            levels(r, n, fs_, frame_.inPeak[1], frame_.inRms[1], fresh);
            for (int i = 0; i < n; ++i)
            {
                const float v = 0.5f * (l[i] + r[i]);
                scopeIn_[(at + static_cast<uint32_t>(i)) & (kScopeLength - 1)].store(std::isfinite(v) ? v : 0.0f,
                                                                                    std::memory_order_relaxed);
            }
        }
    }

    void Engine::publish(float* const* channels, int numChannels, int n, bool metering, bool fresh) noexcept
    {
        if (metering)
        {
            const float* l = channels[0];
            const float* r = numChannels > 1 ? channels[1] : channels[0];
            levels(l, n, fs_, frame_.outPeak[0], frame_.outRms[0], fresh);
            levels(r, n, fs_, frame_.outPeak[1], frame_.outRms[1], fresh);
            const uint32_t at = scopeAt_.load(std::memory_order_relaxed);
            for (int i = 0; i < n; ++i)
                scopeOut_[(at + static_cast<uint32_t>(i)) & (kScopeLength - 1)].store(0.5f * (l[i] + r[i]),
                                                                                     std::memory_order_relaxed);
            scopeAt_.store(at + static_cast<uint32_t>(n), std::memory_order_release);
        }
        else                                         // no one reads them: the levels read 0, the scopes stand still
            for (int c = 0; c < 2; ++c)
                frame_.inPeak[c] = frame_.inRms[c] = frame_.outPeak[c] = frame_.outRms[c] = 0.0f;

        // The program's taps: an effect's instance, an instrument's newest voice that sounds (none: its fields read 0),
        // and Shared's fields from its one Shared, whether a voice sounds or not.
        for (float& t : frame_.taps)
            t = 0.0f;
        frame_.program = current_ != nullptr ? current_->program() : 0;
        frame_.rate = fs_;
        // A panel's edit's taps (setTaps), when they are of the program that plays; else the program's own.
        if (const uint64_t g = tapGenIn_.load(std::memory_order_acquire); g != tapSeen_)
        {
            TapTable t;
            if (tapSet_.read(t))                         // else one is being written: the next block reads it
            {
                tapWant_ = t;
                tapSeen_ = g;
            }
        }
        const bool edited = current_ != nullptr && tapWant_.program != 0 && tapWant_.program == current_->program();
        frame_.tapTable = edited ? tapSeen_ : 0;         // which table the taps are of (Meters::tapTable)
        const int tapCount = current_ == nullptr ? 0
                           : edited              ? static_cast<int>(std::min<uint32_t>(tapWant_.count, kMaxDisplays))
                                                 : std::min(current_->taps(), kMaxDisplays);
        const Patch::Tap* lights = current_ != nullptr ? current_->lightsTap() : nullptr;
        frame_.lights = 0.0f;
        frame_.lightsKind = lights == nullptr                           ? Meters::kNoLights
                          : lights->type == Patch::Tap::Type::integer ? Meters::kLightsMask
                                                                      : Meters::kLightsLevel;
        if (current_ != nullptr && (tapCount > 0 || lights != nullptr))
        {
            int instance = -1;
            if constexpr (kInstrument)
            {
                uint64_t newest = 0;
                for (const Voice& v : voices_)
                    if (v.patch == current_ && !v.fading && !v.ending && (instance < 0 || v.age >= newest))
                    {
                        newest = v.age;
                        instance = v.instance;
                    }
            }
            else
                instance = 0;
            for (int t = 0; t < tapCount; ++t)
                frame_.taps[t] = edited ? current_->tapOf(tapWant_.taps[static_cast<std::size_t>(t)], instance)
                                        : current_->tap(t, instance);
            if (lights != nullptr)
                frame_.lights = current_->tapOf(*lights, instance);   // the wheel's shift lights (Meters::lights)
        }
        // The player and the host (Meters' second part): the transport, the keys held, the voices.
        frame_.samples += static_cast<uint64_t>(n);
        frame_.host = host_;
        frame_.host.bpm = static_cast<float>(bpm_);
        frame_.host.beat = static_cast<float>(beat_);
        frame_.hostKnown = known_;
        if constexpr (kInstrument)
        {
            uint8_t voices = 0, released = 0, pedal = 0, fading = 0, held = 0;
            for (const Voice& v : voices_)
            {
                if (v.patch == nullptr)
                    continue;
                if (v.fading)
                    ++fading;
                else if (!v.ending)
                {
                    ++voices;
                    released += v.released ? 1 : 0;
                    pedal += v.pedal && !v.released ? 1 : 0;
                }
            }
            for (uint32_t& w : frame_.heldKeys)
                w = 0;
            for (std::size_t k = 0; k < held_.size(); ++k)
                if (held_[k])
                {
                    frame_.heldKeys[k / 32] |= 1u << (k % 32);
                    ++held;
                }
            frame_.voices = voices;
            frame_.released = released;
            frame_.pedalHeld = pedal;
            frame_.fading = fading;
            frame_.held = held;
            frame_.mono = monoNow();                     // one voice at a time, at the block's end (Meters::mono)
        }
        publishProbes(n);
        ++frame_.frame;
        meters_.publish(frame_);
        tapsRead_.store(tapSeen_, std::memory_order_release);   // a panel's taps, in the meters now (setTaps)
    }

    // ---- a panel's taps (Engine.h, setTaps) ------------------------------------------------------------------------------
    uint64_t Engine::setTaps(const TapTable& table) noexcept
    {
        tapSet_.publish(table);
        return tapGenIn_.fetch_add(1, std::memory_order_release) + 1;
    }

    // ---- the probes (Engine.h, "Probes") ---------------------------------------------------------------------------------
    void Engine::setProbes(const ProbeSet& set) noexcept
    {
        probeSet_.publish(set);
        probeGenIn_.fetch_add(1, std::memory_order_release);
    }

    int Engine::probe(int slot, float* out, int n) const noexcept
    {
        const int count = std::clamp(n, 0, kScopeLength);
        if (slot < 0 || slot >= 4)
        {
            std::fill(out, out + count, 0.0f);
            return 0;
        }
        const bool armed = ((probeMask_.load(std::memory_order_acquire) >> slot) & 1u) != 0;
        // The end, then where the set's samples begin, loaded after it: never older than the end's, and newer when a
        // re-arm or a call longer than the module's ring came since (then none of these samples are the set's).
        const uint64_t end = probeAt_.load(std::memory_order_acquire);
        const uint64_t from = probeFrom_.load(std::memory_order_relaxed);
        const int valid = armed && end > from ? static_cast<int>(std::min<uint64_t>(end - from, static_cast<uint64_t>(count))) : 0;
        const std::array<std::atomic<float>, kScopeLength>& ring = probeRings_[static_cast<std::size_t>(slot)];
        for (int i = 0; i < count; ++i)
            out[i] = i >= count - valid
                         ? ring[(end - static_cast<uint64_t>(count) + static_cast<uint64_t>(i)) & (kScopeLength - 1)].load(std::memory_order_relaxed)
                         : 0.0f;
        return valid;
    }

    void Engine::forgetProbes() noexcept
    {
        probePatch_ = nullptr;
        probeCircuit_ = -1;
        probeElement_ = 0;
        probeInstance_ = -1;
        probeNodes_ = { -1, -1, -1, -1 };
        probeSlots_ = 0;
        probeMask_.store(0, std::memory_order_release);
        probeTaken_ = 0;
    }

    void Engine::applyProbes() noexcept
    {
        if (probePatch_ != nullptr && probePatch_ != current_)
            forgetProbes();
        const uint64_t g = probeGenIn_.load(std::memory_order_acquire);
        if (g != probeSeen_)
        {
            ProbeSet set;
            if (probeSet_.read(set))                 // else a set is being written: the next block reads it
            {
                probeWant_ = set;
                probeSeen_ = g;
            }
        }
        // The target the set names now: only in current_, and only for its program.
        const ProbeSet& w = probeWant_;
        int circuit = -1, element = 0, instance = -1;
        if (current_ != nullptr && w.armed() && w.program == current_->program() && w.circuit < current_->probeCircuits()
            && w.instance >= 0 && w.instance < current_->probeElements(w.circuit))
        {
            circuit = w.circuit;
            element = w.instance;
            if constexpr (kInstrument)
            {
                uint64_t newest = 0;                 // the newest sounding voice, as the taps follow it
                for (const Voice& v : voices_)
                    if (v.patch == current_ && !v.fading && !v.ending && (instance < 0 || v.age >= newest))
                    {
                        newest = v.age;
                        instance = v.instance;
                    }
            }
            else
                instance = 0;
        }
        if (instance == probeInstance_
            && (instance < 0 || (circuit == probeCircuit_ && element == probeElement_ && w.nodes == probeNodes_)))
            return;                                  // as it is
        if (current_ != nullptr && probePatch_ == current_ && probeInstance_ >= 0
            && (instance != probeInstance_ || circuit != probeCircuit_ || element != probeElement_))
            current_->disarmProbes(probeCircuit_, probeElement_, probeInstance_);   // the one before, in current_
        forgetProbes();
        if (instance < 0)
            return;
        Patch& p = *current_;
        int16_t nodes[4] = { w.nodes[0], w.nodes[1], w.nodes[2], w.nodes[3] };
        probeSlots_ = p.armProbes(circuit, element, instance, nodes);
        p.probeCount(circuit, element, instance, probeLast_);
        float peak[4], sum[4], squares[4];
        p.takeProbeStats(circuit, element, instance, peak, sum, squares);   // what it kept before: not this set's
        probePatch_ = current_;
        probeCircuit_ = circuit;
        probeElement_ = element;
        probeInstance_ = instance;
        probeNodes_ = w.nodes;
        probeFresh_ = true;
        probePeak_.fill(0.0f);
        probeSum_.fill(0.0);
        probeSquares_.fill(0.0);
        probeFinite_.fill(true);
        probeFrom_.store(probeAt_.load(std::memory_order_relaxed), std::memory_order_relaxed);
        probeMask_.store(probeSlots_, std::memory_order_release);
    }

    void Engine::takeProbes() noexcept
    {
        if (probeInstance_ < 0 || probeSlots_ == 0 || current_ == nullptr || probePatch_ != current_)
            return;
        Patch& p = *current_;
        uint32_t prn = 0;
        if (!p.probeCount(probeCircuit_, probeElement_, probeInstance_, prn))
            return;
        constexpr uint32_t kWrap = (1u << 30) - 1u;
        const uint32_t d = (prn - probeLast_) & kWrap;
        probeLast_ = prn;
        if (d == 0)
            return;
        const uint32_t take = std::min<uint32_t>(d, static_cast<uint32_t>(circuits::kProbeRing));
        const uint64_t at = probeAt_.load(std::memory_order_relaxed);
        if (d > take)                                // a call longer than the module's ring: its newest kProbeRing samples,
            probeFrom_.store(at, std::memory_order_relaxed);   // never joined to the call before (probe() says so)
        for (int k = 0; k < 4; ++k)
        {
            if (((probeSlots_ >> k) & 1u) == 0)
                continue;
            const float* ring = p.probeRing(probeCircuit_, probeElement_, probeInstance_, k);
            if (ring == nullptr)
                continue;
            std::array<std::atomic<float>, kScopeLength>& out = probeRings_[static_cast<std::size_t>(k)];
            for (uint32_t j = 0; j < take; ++j)
            {
                const float v = ring[(prn - take + j) & static_cast<uint32_t>(circuits::kProbeRing - 1)];
                out[(at + j) & (kScopeLength - 1)].store(std::isfinite(v) ? v : 0.0f, std::memory_order_relaxed);
            }
        }
        probeAt_.store(at + take, std::memory_order_release);
        float peak[4], sum[4], squares[4];
        if (p.takeProbeStats(probeCircuit_, probeElement_, probeInstance_, peak, sum, squares))
            for (std::size_t k = 0; k < 4; ++k)
            {
                if (((probeSlots_ >> k) & 1u) == 0)
                    continue;
                if (!std::isfinite(peak[k]) || !std::isfinite(sum[k]) || !std::isfinite(squares[k]))
                    probeFinite_[k] = false;
                else
                {
                    probePeak_[k] = std::max(probePeak_[k], peak[k]);
                    probeSum_[k] += static_cast<double>(sum[k]);
                    probeSquares_[k] += static_cast<double>(squares[k]);
                }
            }
        probeTaken_ += d;
    }

    void Engine::publishProbes(int n) noexcept
    {
        frame_.probeGen = probeSeen_;
        frame_.probeSet = probeWant_;
        frame_.probeInstance = static_cast<int16_t>(probeInstance_);
        if (probeInstance_ < 0)
        {
            // nothing armed: the meters say so (their slots cleared once), and nothing is computed
            frame_.probeProgram = 0;
            if (probeMetered_)
            {
                std::fill(std::begin(frame_.probes), std::end(frame_.probes), ProbeMeter{});
                probeMetered_ = false;
            }
            return;
        }
        probeMetered_ = true;
        const bool on = probeSlots_ != 0 && probeTaken_ > 0;
        const float seconds = static_cast<float>(n) / std::max(fs_, 1.0f);
        const float fall = std::exp(-2.30258509f * seconds);      // 20 dB a second, as the levels' peaks
        const float keep = std::exp(-seconds / 0.05f);             // the RMS's power over 50 ms
        const float keepMean = std::exp(-seconds / 0.2f);          // the mean over 200 ms
        const double taken = static_cast<double>(std::max<uint32_t>(probeTaken_, 1u));
        for (std::size_t k = 0; k < 4; ++k)
        {
            ProbeMeter& m = frame_.probes[k];
            const bool armed = ((probeSlots_ >> k) & 1u) != 0;
            if (!armed)
            {
                m = ProbeMeter{};
                continue;
            }
            if (!on || !probeFinite_[k])
            {
                m.valid = false;                     // the numbers the last valid block left
                continue;
            }
            const float peak = probePeak_[k];
            const float power = static_cast<float>(std::max(0.0, probeSquares_[k] / taken));
            const float mean = static_cast<float>(probeSum_[k] / taken);
            if (probeFresh_)
            {
                m.peak = peak;
                m.rms = std::sqrt(power);
                m.mean = mean;
            }
            else
            {
                m.peak = std::max(peak, m.peak * fall);
                m.rms = std::sqrt(keep * m.rms * m.rms + (1.0f - keep) * power);
                m.mean = keepMean * m.mean + (1.0f - keepMean) * mean;
            }
            m.valid = std::isfinite(m.peak) && std::isfinite(m.rms) && std::isfinite(m.mean);
        }
        if (on)
            probeFresh_ = false;
        frame_.probeProgram = current_ != nullptr ? current_->program() : 0;
        probeTaken_ = 0;
        probePeak_.fill(0.0f);
        probeSum_.fill(0.0);
        probeSquares_.fill(0.0);
        probeFinite_.fill(true);
    }

    void Engine::scope(bool input, float* out, int n) const noexcept
    {
        const int count = std::clamp(n, 0, kScopeLength);
        const uint32_t end = scopeAt_.load(std::memory_order_acquire);
        const std::array<std::atomic<float>, kScopeLength>& ring = input ? scopeIn_ : scopeOut_;
        for (int i = 0; i < count; ++i)
            out[i] = ring[(end - static_cast<uint32_t>(count) + static_cast<uint32_t>(i)) & (kScopeLength - 1)]
                         .load(std::memory_order_relaxed);
    }

    void Engine::processEffect(float* const* channels, int numChannels, int n) noexcept
    {
        float* left = channels[0];
        float* right = numChannels > 1 ? channels[1] : mono_.data();
        if (numChannels <= 1)                        // (sanitised: process())
            std::copy(left, left + n, mono_.data());

        if (current_ == nullptr)
            return;                                  // no program yet: the input, as it came
        syncHost(0);
        // The input, kept: a program that stops fades from its last samples to it (Engine.h, "A program that stops").
        std::copy(left, left + n, inL_.data());
        std::copy(right, right + n, inR_.data());
        if (!xfading_)
        {
            runEffect(left, right, n);
            takeProbes();
            if (current_->stopped() != Patch::Method::none && !stopNoted_)
                noteStop(0, false);                  // no program to go back to
        }
        else
        {
            // The old program (or the dry input, before the first) on copies of the input, the new one in place.
            std::copy(left, left + n, dryL_.data());
            std::copy(right, right + n, dryR_.data());
            if (old_ != nullptr)
                runOldEffect(dryL_.data(), dryR_.data(), n);
            runEffect(left, right, n);
            takeProbes();                            // current_'s calls only
            if (current_->stopped() != Patch::Method::none && !stopNoted_)
            {
                if (revert(0, n))
                {
                    resumeHeld();                    // its dials glide on from where it held them, from the next block
                    // The program it replaced plays on: its output (the old side's) the new side's now, the stopped
                    // one's exit the old side's, and the crossfade turned back from where it stands (smootherstep is
                    // symmetric: the weight becomes 1 - w, sample for sample).
                    std::swap_ranges(left, left + n, dryL_.data());
                    std::swap_ranges(right, right + n, dryR_.data());
                    std::swap(exitCur_, exitOld_);
                    xfade_.lin.cur = 1.0f - xfade_.lin.cur;
                    xfade_.setTarget(1.0f);
                }
                else
                    noteStop(0, false);
            }
            guard(dryL_.data(), n);
            guard(dryR_.data(), n);
            guard(left, n);
            guard(right, n);
            for (int i = 0; i < n; ++i)
            {
                const auto s = static_cast<std::size_t>(i);
                const float w = xfade_.tick();
                if (w >= 1.0f)
                    continue;                        // landed: the new program's sample, as it is
                left[i] = dryL_[s] + w * (left[i] - dryL_[s]);
                right[i] = dryR_[s] + w * (right[i] - dryR_[s]);
            }
            if (!xfade_.moving())
            {
                xfading_ = false;
                hold_ = old_;
                old_ = nullptr;
                retire(hold_);
            }
        }
        guard(left, n);
        if (numChannels > 1)
            guard(right, n);
    }

    void Engine::processInstrument(float* const* channels, int numChannels, int n, std::span<const Event> events) noexcept
    {
        std::fill(accL_.begin(), accL_.begin() + n, 0.0f);
        std::fill(accR_.begin(), accR_.begin() + n, 0.0f);
        int done = 0;
        for (const Event& e : events)
        {
            const int at = std::clamp(static_cast<int>(e.offset), done, n);
            if (at > done)
            {
                render(done, at);
                done = at;
            }
            syncHost(at);                            // start and stop read the Host block at the event's sample
            callAt_ = at;                            // a note-on's first circuit call: the dials at that sample
            heard(e);
            if (e.kind == EventKind::noteOn)
                noteOn(e.note, e.velocity);
            else if (e.kind == EventKind::noteOff)
                noteOff(e.note);
            else if (e.kind == EventKind::allNotesOff)
                allNotesOff();
            else if (e.kind == EventKind::reset)
                silence();
            else
                controller(e);
            stopCheck(at, at);                       // a start() or stop() that ran past its budget
        }
        if (done < n)
            render(done, n);
        clock_ += static_cast<uint64_t>(n);

        // The old program goes once its last voice has.
        if (old_ != nullptr)
        {
            bool sounding = false;
            for (const Voice& v : voices_)
                sounding = sounding || v.patch == old_;
            if (!sounding)
            {
                hold_ = old_;
                old_ = nullptr;
                retire(hold_);
            }
        }

        guard(accL_.data(), n);
        guard(accR_.data(), n);
        if (numChannels > 1)
        {
            std::copy(accL_.begin(), accL_.begin() + n, channels[0]);
            std::copy(accR_.begin(), accR_.begin() + n, channels[1]);
            for (int c = 2; c < numChannels; ++c)
                std::fill(channels[c], channels[c] + n, 0.0f);
        }
        else
        {
            for (int i = 0; i < n; ++i)
                channels[0][i] = 0.5f * (accL_[static_cast<std::size_t>(i)] + accR_[static_cast<std::size_t>(i)]);
        }
    }

    // ---- the audio thread: voices ---------------------------------------------------------------------------------------
    int Engine::freeInstance(const Patch& p) const noexcept
    {
        for (int i = 0; i < p.instances(); ++i)
        {
            bool used = false;
            for (const Voice& v : voices_)
                used = used || (v.patch == &p && v.instance == i);
            if (!used)
                return i;
        }
        return -1;
    }

    void Engine::noteOn(int key, float velocity) noexcept
    {
        if (key < 0 || key > 127)
            return;
        held_[static_cast<std::size_t>(key)] = true;
        heldVelocity_[static_cast<std::size_t>(key)] = velocity;
        pressed_[static_cast<std::size_t>(key)] = ++presses_;
        playNote(key, velocity);
    }

    void Engine::playNote(int key, float velocity) noexcept
    {
        if (current_ == nullptr || maxBlock_ == 0 || current_->stopped() != Patch::Method::none)
            return;                                  // (a stopped program starts no note: Engine.h)
        sharedNoteOn(key, velocity, callAt_);        // its Shared first (Engine.h, "Shared on its own")
        if (current_->stopped() != Patch::Method::none)
            return;                                  // that call ran past its budget, or failed a bounds check
        if (monoNow())
        {
            // Mono (Engine.h): the voice that sounds takes the note (legato), else the note starts a voice of its own;
            // either way every other voice of the program fades out as a steal's does.
            Voice* live = current_->legatos() ? monoVoice() : nullptr;
            fadeOthers(live);
            if (live != nullptr)
            {
                live->key = key;
                live->pedal = false;                 // a key holds it now
                feedEvent(*live);
                current_->legato(live->instance, static_cast<float>(key), std::clamp(velocity, 0.0f, 1.0f));
                return;
            }
        }
        startVoice(key, velocity);
    }

    void Engine::startVoice(int key, float velocity) noexcept
    {
        // The key's own voice stops first; then, with every voice taken, the oldest released one (else the oldest)
        // gets its stop() (when it had none) and fades out to make room.
        int sounding = 0;
        Voice* oldest = nullptr;
        Voice* oldestReleased = nullptr;
        for (Voice& v : voices_)
        {
            if (v.patch != current_ || v.fading)
                continue;
            if (v.key == key && !v.released)
            {
                feedEvent(v);
                current_->stop(v.instance);
                v.released = true;
            }
            ++sounding;
            if (oldest == nullptr || v.age < oldest->age)
                oldest = &v;
            if (v.released && (oldestReleased == nullptr || v.age < oldestReleased->age))
                oldestReleased = &v;
        }
        if (sounding >= Patch::kVoices)
            if (Voice* victim = oldestReleased != nullptr ? oldestReleased : oldest; victim != nullptr)
            {
                feedEvent(*victim);
                stopVoice(*victim);                  // at once: a key-up after it finds no voice to stop
                victim->fading = true;
                victim->fall = victim->gain / static_cast<float>(stealFade_);
                ++frame_.steals;
            }
        int instance = freeInstance(*current_);
        if (instance < 0)                            // every instance still fading: take the quietest of them now
        {
            Voice* quietest = nullptr;
            for (Voice& v : voices_)
                if (v.patch == current_ && (quietest == nullptr || v.gain < quietest->gain))
                    quietest = &v;
            if (quietest == nullptr)
                return;
            instance = quietest->instance;
            feedEvent(*quietest);
            stopVoice(*quietest);                    // its stop() before the new note's start, when it had none
            freeVoice(*quietest, kNever);            // cut short: its instance is called afresh
            ++frame_.steals;
        }
        for (Voice& v : voices_)
            if (v.patch == nullptr)
            {
                v = Voice{};
                v.patch = current_;
                v.instance = instance;
                v.key = key;
                v.age = ++noteCount_;
                feed(callAt_, instance);             // (a program that came this block: the dials its glides snap to)
                v.fed = feedGen_;
                // The circuit dials, before its start, when its instance has not had them (Engine.h): unless the
                // program came this block (a held key started again) and the dials are not its yet, which its first
                // part then calls.
                if (current_->circuits() && fedPatch_ == current_ && instanceGen_[static_cast<std::size_t>(instance)] != circuitGen_)
                {
                    firstCalls(callAt_, instance);
                    v.calledAt = callAt_ < 0 ? kNever : clock_ + static_cast<uint64_t>(callAt_);
                }
                current_->start(instance, static_cast<float>(key), std::clamp(velocity, 0.0f, 1.0f));
                return;
            }
    }

    // ---- the audio thread: mono (Engine.h) ------------------------------------------------------------------------------
    bool Engine::monoNow() const noexcept
    {
        if (current_ == nullptr || !current_->mono())
            return false;
        const int c = current_->monoDial();
        return c < 0 || dialAt(c, callAt_) != 0.0f;
    }

    Engine::Voice* Engine::monoVoice() noexcept
    {
        Voice* live = nullptr;
        for (Voice& v : voices_)
            if (v.patch != nullptr && v.patch == current_ && !v.released && !v.fading && !v.ending && !v.exiting
                && (live == nullptr || v.age > live->age))
                live = &v;
        return live;
    }

    int Engine::newestHeld() const noexcept
    {
        int newest = -1;
        for (int k = 0; k < 128; ++k)
            if (held_[static_cast<std::size_t>(k)]
                && (newest < 0 || pressed_[static_cast<std::size_t>(k)] > pressed_[static_cast<std::size_t>(newest)]))
                newest = k;
        return newest;
    }

    void Engine::fadeOthers(const Voice* keep) noexcept
    {
        for (Voice& v : voices_)
            if (&v != keep && v.patch != nullptr && v.patch == current_ && !v.fading && !v.exiting)
            {
                feedEvent(v);
                stopVoice(v);                        // its stop() first, when it had none
                v.fading = true;
                v.fall = v.gain / static_cast<float>(stealFade_);
            }
    }

    void Engine::restartHeld() noexcept
    {
        if (!monoNow())
        {
            for (int k = 0; k < 128; ++k)
                if (held_[static_cast<std::size_t>(k)])
                    playNote(k, heldVelocity_[static_cast<std::size_t>(k)]);
            return;
        }
        // Mono: each held key's note begins again for the program's Shared, in the order the keys were pressed, then one
        // voice sounds the newest.
        if (maxBlock_ == 0 || current_->stopped() != Patch::Method::none)
            return;
        std::array<int, 128> keys{};
        int count = 0;
        for (int k = 0; k < 128; ++k)
            if (held_[static_cast<std::size_t>(k)])
                keys[static_cast<std::size_t>(count++)] = k;
        std::sort(keys.begin(), keys.begin() + count, [this](int a, int b) {
            return pressed_[static_cast<std::size_t>(a)] < pressed_[static_cast<std::size_t>(b)];
        });
        for (int i = 0; i < count; ++i)
        {
            const int k = keys[static_cast<std::size_t>(i)];
            sharedNoteOn(k, heldVelocity_[static_cast<std::size_t>(k)], callAt_);
            if (current_->stopped() != Patch::Method::none)
                return;
        }
        if (count > 0)
        {
            const int k = keys[static_cast<std::size_t>(count - 1)];
            startVoice(k, heldVelocity_[static_cast<std::size_t>(k)]);
        }
    }

    void Engine::noteOff(int key) noexcept
    {
        if (key < 0 || key > 127)
            return;
        held_[static_cast<std::size_t>(key)] = false;
        // Its note's end for the program's Shared, first (Engine.h, "Shared on its own"): now, or when the pedal comes up.
        if (uint8_t& state = sharedKeys_[static_cast<std::size_t>(key)]; current_ != nullptr && state == kKeyOn)
        {
            if (host_.sustain)
                state = kKeyPedal;
            else
                sharedNoteOff(key, callAt_);
        }
        // Mono (Engine.h): the key the voice sounds, let go while others are held, gives the voice back to the newest of
        // them (legato, else a voice of its own), every other voice of the program fading. With none held, it ends as
        // below.
        if (current_ != nullptr && current_->stopped() == Patch::Method::none && monoNow())
            if (Voice* live = monoVoice(); live != nullptr && live->key == key)
                if (const int back = newestHeld(); back >= 0)
                {
                    const float velocity = heldVelocity_[static_cast<std::size_t>(back)];
                    const bool legato = current_->legatos();
                    fadeOthers(legato ? live : nullptr);
                    if (legato)
                    {
                        live->key = back;
                        feedEvent(*live);
                        current_->legato(live->instance, static_cast<float>(back), std::clamp(velocity, 0.0f, 1.0f));
                    }
                    else
                        startVoice(back, velocity);
                }
        for (Voice& v : voices_)
            if (v.patch != nullptr && v.patch == current_ && v.key == key && !v.released)
            {
                if (host_.sustain)
                {
                    v.pedal = true;                  // the pedal holds it; its stop comes when the pedal goes up
                    continue;
                }
                feedEvent(v);
                current_->stop(v.instance);
                v.released = true;
            }
    }

    void Engine::controller(const Event& e) noexcept
    {
        if (e.kind == EventKind::pitchBend)
            host_.pitchbend = std::clamp(e.velocity, -1.0f, 1.0f);
        else if (e.kind == EventKind::pressure)
            host_.aftertouch = std::clamp(e.velocity, 0.0f, 1.0f);
        else if (e.kind == EventKind::controller && e.note == 1)
            host_.modwheel = std::clamp(e.velocity, 0.0f, 1.0f);
        else if (e.kind == EventKind::controller && e.note == 64)
        {
            const bool down = e.velocity >= 0.5f;
            if (host_.sustain && !down)
                for (int k = 0; k < 128; ++k)        // the pedal up: their notes end for the program's Shared first
                {
                    const auto s = static_cast<std::size_t>(k);
                    if (sharedKeys_[s] == kKeyPedal)
                        sharedNoteOff(k, callAt_);
                    // A swap's old program's too, let go under the pedal before the swap: the loop below stops their
                    // voices, a going program's though they are (Engine.h, "Shared on its own").
                    if (old_ != nullptr && oldSharedKeys_[s] == kKeyPedal)
                    {
                        oldSharedKeys_[s] = kKeyOff;
                        old_->sharedNoteOff(static_cast<float>(k));
                    }
                }
            if (host_.sustain && !down)
                for (Voice& v : voices_)             // the pedal up: the keys let go meanwhile stop now
                    if (v.patch != nullptr && v.pedal && !v.released)
                    {
                        feedEvent(v);
                        v.patch->stop(v.instance);
                        v.released = true;
                        v.pedal = false;
                    }
            host_.sustain = down;
        }
        else if (e.kind == EventKind::controller)
            wheel(e.note, std::clamp(static_cast<int>(e.velocity * 127.0f + 0.5f), 0, 127));
    }

    // A racing wheel's control change (wheelcc): a 14-bit axis's MSB (its LSB reset to 0) or LSB, the gear, a part of
    // the buttons' mask. Any other controller changes nothing.
    void Engine::wheel(int cc, int v) noexcept
    {
        using namespace wheelcc;
        const auto axis = [this](int a) {
            const int v14 = wheel14_[static_cast<std::size_t>(a)];
            if (a == 0)
                host_.steering = steeringOf(v14);
            else
            {
                const float p = pedalOf(v14);
                (a == 1 ? host_.throttle : a == 2 ? host_.brake : host_.clutch) = p;
            }
        };
        if (cc >= kSteering && cc < kSteering + kAxes)
        {
            const int a = cc - kSteering;
            wheel14_[static_cast<std::size_t>(a)] = static_cast<uint16_t>(v << 7);
            axis(a);
        }
        else if (cc >= kSteering + kLsb && cc < kSteering + kLsb + kAxes)
        {
            const int a = cc - kSteering - kLsb;
            uint16_t& v14 = wheel14_[static_cast<std::size_t>(a)];
            v14 = static_cast<uint16_t>((v14 & ~0x7F) | v);
            axis(a);
        }
        else if (cc == kGear)
            host_.gear = gearOf(v);
        else if (cc >= kButtons && cc < kButtons + kButtonCcs)
        {
            const int shift = (cc - kButtons) * kButtonBits;
            const uint32_t mask = 0x7Fu << shift;
            const uint32_t bits = (static_cast<uint32_t>(host_.buttons) & ~mask) | (static_cast<uint32_t>(v) << shift);
            host_.buttons = static_cast<int>(bits);
        }
    }

    std::array<uint8_t, wheelcc::kStateCcs> Engine::wheelCcs() const noexcept
    {
        using namespace wheelcc;
        std::array<uint8_t, kStateCcs> out{};
        for (int i = 0; i < kStateCcs; ++i)
        {
            const int cc = stateCc(i);
            int v = 0;
            if (cc >= kSteering && cc < kSteering + kAxes)
                v = wheel14_[static_cast<std::size_t>(cc - kSteering)] >> 7;
            else if (cc >= kSteering + kLsb && cc < kSteering + kLsb + kAxes)
                v = wheel14_[static_cast<std::size_t>(cc - kSteering - kLsb)] & 0x7F;
            else if (cc == kGear)
                v = host_.gear & 0x7F;
            else
                v = static_cast<int>((static_cast<uint32_t>(host_.buttons) >> ((cc - kButtons) * kButtonBits)) & 0x7Fu);
            out[static_cast<std::size_t>(i)] = static_cast<uint8_t>(v);
        }
        return out;
    }

    void Engine::syncHost(int offset) noexcept
    {
        host_.bpm = static_cast<float>(bpm_);
        const double at = running_ ? static_cast<double>(offset) * bpm_ / (60.0 * static_cast<double>(fs_)) : 0.0;
        host_.beat = static_cast<float>(beat_ + at);
        if (current_ != nullptr)
            current_->setHost(host_);
        if (old_ != nullptr)
            old_->setHost(host_);
    }

    void Engine::setTransport(const Transport& t) noexcept
    {
        known_ = t.known;
        if (!t.known)
        {
            running_ = true;                         // no host clock: our own, at 120 BPM, never playing
            bpm_ = 120.0;
            host_.playing = false;
            return;
        }
        bpm_ = t.bpm > 1.0 && t.bpm < 1000.0 ? t.bpm : 120.0;
        beat_ = std::isfinite(t.beat) ? t.beat : 0.0;
        running_ = t.playing;
        host_.playing = t.playing;
        host_.barStart = static_cast<float>(std::isfinite(t.barStart) ? t.barStart : 0.0);
        host_.beatsPerBar = t.beatsPerBar > 0 ? t.beatsPerBar : 4;
        host_.beatUnit = t.beatUnit > 0 ? t.beatUnit : 4;
    }

    void Engine::allNotesOff() noexcept
    {
        held_.fill(false);
        sharedKeysOff(callAt_);                      // every note's end for the program's Shared, first
        for (Voice& v : voices_)
            if (v.patch != nullptr && v.patch == current_ && !v.released)
            {
                feedEvent(v);
                current_->stop(v.instance);
                v.released = true;
                v.pedal = false;
            }
    }

    void Engine::silence() noexcept
    {
        // The pedal up first (the keys it held end), then every key; then what sounds goes as a stolen voice does, a
        // swap's old program's voices too (sooner than their swap's fade, when that has longer to go).
        controller({ 0, EventKind::controller, 64, 0.0f });
        allNotesOff();
        for (Voice& v : voices_)
            if (v.patch != nullptr)
            {
                const float fall = v.gain / static_cast<float>(stealFade_);
                v.fall = v.fading ? std::max(v.fall, fall) : fall;
                v.fading = true;
            }
    }

    void Engine::render(int from, int to) noexcept
    {
        // In parts that end on the absolute grid (or at `to`), so that a voice ends at a multiple of kGrid.
        constexpr auto grid = static_cast<uint64_t>(kGrid);
        for (int a = from; a < to;)
        {
            const auto phase = static_cast<int>((clock_ + static_cast<uint64_t>(a)) % grid);
            const int b = std::min(to, a + (kGrid - phase));
            renderPart(a, b, (clock_ + static_cast<uint64_t>(b)) % grid == 0);
            a = b;
        }
    }

    void Engine::renderPart(int from, int to, bool onGrid) noexcept
    {
        const int len = to - from;
        if (len <= 0)
            return;
        syncHost(from);
        // Shared's tick (Engine.h, "Shared on its own"): at each absolute multiple of kGrid, before the voices' calls.
        if (current_ != nullptr && (clock_ + static_cast<uint64_t>(from)) % kGrid == 0
            && (current_->sharedTicks() || current_->sharedDials() != 0) && current_->stopped() == Patch::Method::none)
        {
            sharedDialsAt(from);
            current_->sharedTick(kGrid);
        }
        for (Voice& v : voices_)
        {
            if (v.patch == nullptr)
                continue;
            if (v.exiting || v.patch->stopped() != Patch::Method::none)
            {
                exitVoice(v, from, len, onGrid);     // its program stopped (Engine.h): called no more
                continue;
            }
            std::fill(voiceL_.begin(), voiceL_.begin() + len, 0.0f);
            std::fill(voiceR_.begin(), voiceR_.begin() + len, 0.0f);
            if (v.patch == current_ && (streamingNow_ || v.fed != feedGen_))   // else it has the dials already
            {
                feed(from, v.instance);
                v.fed = feedGen_;
            }
            if (v.patch == current_ && current_->circuits())   // the circuit dials (Engine.h): a first call, else the grid's
            {
                const uint64_t t = clock_ + static_cast<uint64_t>(from);
                const std::size_t inst = static_cast<std::size_t>(v.instance);
                if (instanceGen_[inst] != circuitGen_)
                {
                    firstCalls(from, v.instance);
                    v.calledAt = t;
                }
                else if (t % kGrid == 0 && t < circuitUntil_ && t != v.calledAt)
                {
                    callCircuits(from, v.instance);
                    v.calledAt = t;
                }
            }
            const bool sounding = v.patch->render(v.instance, voiceL_.data(), voiceR_.data(), len);
            if (v.patch->stopped() != Patch::Method::none)
            {
                exitVoice(v, from, len, onGrid);     // what the stopped call wrote is let go
                continue;
            }
            if (v.patch == current_ && v.instance == probeInstance_)
                takeProbes();                        // the followed voice's part (Engine.h, "Probes")
            bool finite = true;
            for (int i = 0; i < len && finite; ++i)
                finite = std::isfinite(voiceL_[static_cast<std::size_t>(i)]) &&
                         std::isfinite(voiceR_[static_cast<std::size_t>(i)]);
            if (!finite)                             // a voice gone bad is dropped: its program starts it afresh
            {
                alerts_.fetch_or(nonFinite, std::memory_order_relaxed);
                ++frame_.dropped;
                frame_.droppedKey = v.key;
                frame_.droppedAt = frame_.samples + static_cast<uint64_t>(from);
                blockFlags_ |= BlockStat::alert;
                stopVoice(v);                        // its stop(), when it had none: every start one
                freeVoice(v, kNever);                // its instance is called afresh
                continue;
            }
            v.lastL = voiceL_[static_cast<std::size_t>(len - 1)];   // what an exit holds (finite: above)
            v.lastR = voiceR_[static_cast<std::size_t>(len - 1)];
            float* outL = accL_.data() + from;
            float* outR = accR_.data() + from;
            if (!v.fading)
            {
                for (int i = 0; i < len; ++i)
                {
                    outL[i] += voiceL_[static_cast<std::size_t>(i)];
                    outR[i] += voiceR_[static_cast<std::size_t>(i)];
                }
            }
            else
            {
                for (int i = 0; i < len; ++i)
                {
                    v.gain = std::max(0.0f, v.gain - v.fall);
                    outL[i] += v.gain * voiceL_[static_cast<std::size_t>(i)];
                    outR[i] += v.gain * voiceR_[static_cast<std::size_t>(i)];
                }
            }
            // A stolen voice's fade runs its 2 ms whatever its process says after the stop() the steal gave it, so
            // that nothing steps; a swapped-out program's voice (no stop()) ends as its process says.
            const bool stolen = v.fading && v.patch == current_;
            v.ending = v.ending || (!sounding && !stolen) || (v.fading && v.gain <= 0.0f);
            if (v.ending && onGrid)
            {
                stopVoice(v);                        // it ended while held: its stop() now, so every start has one
                freeVoice(v, clock_ + static_cast<uint64_t>(to));
            }
        }
        stopCheck(from, to);                         // a call of this part that ran past its budget (Engine.h)
    }

    void Engine::guard(float* x, int n) noexcept
    {
        uint32_t raised = 0;
        for (int i = 0; i < n; ++i)
        {
            const float s = x[i];
            if (!std::isfinite(s))
            {
                x[i] = 0.0f;
                raised |= nonFinite;
            }
            else if (std::fabs(s) > kLimit)
            {
                x[i] = std::copysign(kLimit, s);
                raised |= clipped;
            }
        }
        if (raised != 0)
        {
            alerts_.fetch_or(raised, std::memory_order_relaxed);
            blockFlags_ |= BlockStat::alert;
            alertTally_.store(alertTally_.load(std::memory_order_relaxed) + ((raised & nonFinite) != 0 ? 1u : 0u)
                                  + ((raised & clipped) != 0 ? uint64_t{ 1 } << 32 : 0u),
                              std::memory_order_relaxed);
        }
    }
}
