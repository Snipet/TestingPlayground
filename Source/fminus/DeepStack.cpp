// Source/fminus/DeepStack.cpp: see DeepStack.h.
#include "fminus/DeepStack.h"

#include <cstdint>
#include <exception>

#if defined(_WIN32)
#include <windows.h>

#include <process.h>                                 // _beginthreadex
#else
#include <locale.h>
#include <pthread.h>
#include <time.h>
#if defined(__APPLE__)
#include <pthread/qos.h>
#include <xlocale.h>
#endif
#endif
#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace playground::deepstack
{
    namespace
    {
        thread_local bool deep = false;              // this thread is one of run()'s (or runs its work for want of one)

        // The thread's floating-point control register, whole (ScopedFtz.h sets a bit of it).
        uint64_t fpMode() noexcept
        {
#if defined(__aarch64__)
            uint64_t fpcr = 0;
            __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr) : : "memory");
            return fpcr;
#else
            return _mm_getcsr();
#endif
        }

        void setFpMode(uint64_t mode) noexcept
        {
#if defined(__aarch64__)
            __asm__ volatile("msr fpcr, %0" : : "r"(mode) : "memory");
#else
            _mm_setcsr(static_cast<unsigned int>(mode));
#endif
        }

        // The calling thread's CPU time so far, ms.
        double cpuMs() noexcept
        {
#if defined(_WIN32)
            FILETIME made, ended, kernel, user;
            if (!GetThreadTimes(GetCurrentThread(), &made, &ended, &kernel, &user))
                return 0.0;
            const auto ms = [](const FILETIME& f) {
                return static_cast<double>((static_cast<uint64_t>(f.dwHighDateTime) << 32) | f.dwLowDateTime) * 1e-4;
            };
            return ms(kernel) + ms(user);
#else
            timespec ts{};
            clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
            return static_cast<double>(ts.tv_sec) * 1e3 + static_cast<double>(ts.tv_nsec) * 1e-6;
#endif
        }

        struct Job
        {
            const std::function<void()>* work = nullptr;
            uint64_t mode = 0;
#if !defined(_WIN32)
            locale_t locale = static_cast<locale_t>(nullptr);
#endif
            double ms = 0.0;
            std::exception_ptr error;
        };

        void body(Job& job) noexcept
        {
            deep = true;
#if !defined(_WIN32)
            uselocale(job.locale);
#endif
            setFpMode(job.mode);
            try
            {
                (*job.work)();
            }
            catch (...)
            {
                job.error = std::current_exception();
            }
            job.ms = cpuMs();
        }

        // `job` on a thread of its own, waited for; false when there is none to be had (nothing has run).
        bool onThread(Job& job) noexcept
        {
#if defined(_WIN32)
            const auto start = [](void* p) -> unsigned {
                body(*static_cast<Job*>(p));
                return 0;
            };
            // The size is the stack's reservation: its pages are committed as they are touched.
            const std::uintptr_t made = _beginthreadex(nullptr, static_cast<unsigned>(kBytes), start, &job,
                                                       STACK_SIZE_PARAM_IS_A_RESERVATION | CREATE_SUSPENDED, nullptr);
            if (made == 0)
                return false;
            const HANDLE thread = reinterpret_cast<HANDLE>(made);
            if (const int priority = GetThreadPriority(GetCurrentThread()); priority != THREAD_PRIORITY_ERROR_RETURN)
                SetThreadPriority(thread, priority);
            ResumeThread(thread);
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
            return true;
#else
            pthread_attr_t how;
            if (pthread_attr_init(&how) != 0)
                return false;
            bool made = pthread_attr_setstacksize(&how, kBytes) == 0;
#if defined(__APPLE__)
            qos_class_t quality = QOS_CLASS_UNSPECIFIED;
            int relative = 0;
            if (pthread_get_qos_class_np(pthread_self(), &quality, &relative) == 0 && quality != QOS_CLASS_UNSPECIFIED)
                pthread_attr_set_qos_class_np(&how, quality, relative);
#endif
            const auto start = [](void* p) -> void* {
                body(*static_cast<Job*>(p));
                return nullptr;
            };
            pthread_t thread{};
            made = made && pthread_create(&thread, &how, start, &job) == 0;
            pthread_attr_destroy(&how);
            if (made)
                pthread_join(thread, nullptr);
            return made;
#endif
        }
    }

    bool here() noexcept { return deep; }

    void run(const std::function<void()>& work)
    {
        if (deep)
        {
            work();
            return;
        }
        Job job;
        job.work = &work;
        job.mode = fpMode();
#if !defined(_WIN32)
        job.locale = uselocale(static_cast<locale_t>(nullptr));
#endif
        if (!onThread(job))
        {
            struct OnTheCaller
            {
                OnTheCaller() { deep = true; }
                ~OnTheCaller() { deep = false; }
            } const caller;
            work();
            return;
        }
        detail::lent += job.ms;
        if (job.error)
            std::rethrow_exception(job.error);
    }
}
