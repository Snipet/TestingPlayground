// Source/fminus/DeepStack.h: the stack a compile runs on, and a program's init and end (plain C++, the lowest layer; the
// platform's threads are in DeepStack.cpp). FMinus and LLVM walk a program by recursion, some C++ frames for each
// level its text nests: a sum of a thousand terms, a chain of ?: or of else ifs, loops in loops, as a program that a
// program wrote may have them. The thread that asks for the compile has whatever stack its maker gave it (512 KB for a
// thread the plugin starts on macOS, 1 MB for a Windows host's main thread), and a walk past its end is a signal,
// which ends the host: no exception that a catch would turn into words (Failure.h). So what runs FMinus (Patch.h's
// compile(), check(), freeze(), ir() and frozenIr(); the circuits' self-test, dsp/SelfTester.h) runs on a thread made
// for it, whose stack is kBytes, whoever asks: about eight times the levels that Linux's 8 MB holds, and address space
// alone until it is used. So do a program's inits and ends and run_function's call (Patch.h, "Threads"): a local array
// or a recursion of theirs has the same room wherever the program is made new. The Engine's calls into a program
// (process, start, stop, the hooks) do not: they run on the thread that calls the Engine, with that thread's stack.
//
// What it costs: about 0.1 ms for the thread, and the memory the work touches, given back as it ends. On Linux that
// holds in a process that locks its memory too (mlockall with MCL_FUTURE, as real-time audio hosts call it), where a
// stack made the usual way would be read in and locked whole each time: this one is mapped apart, outside the lock.
//
//   run(work)    `work` on such a thread, and returns once it has: an exception it throws is thrown again here. Asked
//                from inside one's work (here()), it calls `work` where it is. With no thread to be had it calls `work`
//                on the caller's, as deep as that one goes.
//   call(f)      run(), giving back what f() returned
//   lentCpu()    the CPU time of the calling thread's run()s so far: what a probe that times the calling thread adds
//                (Probe.h's threadMs), since a compile's work is none of that thread's own. In ms; on Windows in the
//                thread's cycles, which its reader divides by the time-stamp counter's rate with its own (GetThreadTimes'
//                ms there are whole scheduler ticks of about 15.6)
//
// The thread takes from the caller what a thread has of its own and a compile could tell: its floating-point mode
// (rounding, flush to zero: constants are folded in it), its locale (POSIX; FMinus's numbers are read under Numbers.h's
// InC everywhere), and its quality of service (macOS) or priority (Windows; Linux's threads inherit theirs). The caller
// waits, so `work` may use its locals and hold what it holds, but must not take a lock that the caller has. Never on the
// audio thread.
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <utility>

namespace playground::deepstack
{
    inline constexpr std::size_t kBytes = std::size_t{ 64 } << 20;

    namespace detail
    {
        inline thread_local double lent = 0.0;
    }

    bool here() noexcept;
    void run(const std::function<void()>& work);
    inline double lentCpu() noexcept { return detail::lent; }

    template <typename F>
    auto call(F&& f)
    {
        std::optional<decltype(f())> out;
        run([&] { out.emplace(f()); });
        return std::move(*out);
    }
}
