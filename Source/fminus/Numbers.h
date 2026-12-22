// Source/fminus/Numbers.h: numbers written and read as C's locale has them, whatever the process's locale. A host (or a
// toolkit in it, or JUCE's own key handling on Linux) may have called setlocale(LC_ALL, "") under a language that writes
// a decimal comma: printf then writes 0,5 and strtod stops at the point of "0.5", on every thread. What the plugin
// stores, compiles, exports, sends or reads back never follows it:
//
//   numbers::format(buf, sizeof buf, "%.9g", v)   std::snprintf, and numbers::vformat std::vsnprintf
//   numbers::parse(text, &end)                    std::strtod
//   const numbers::InC c;                         the calling thread's own locale is C's while it lives: round a call
//                                                 into code that calls printf or strtod itself (FMinus reads an
//                                                 attribute's number, [[fminus::range(0.5, 8)]], with strtod)
//
// None of them touches the process's locale, so a host never sees one. What is only drawn goes through them too, so that
// one panel never writes 0.5 beside 0,5. Whole numbers (%d, %.0f, std::to_string) are the same in every locale and need
// none; nor does JUCE's String, whose numbers are always C's. Plain C++ and the C runtime, here in the lowest layer so that
// every side includes it. Never on the audio thread: nothing there writes or reads a number's text.
//
//   POSIX    uselocale over one C locale_t, made once and never freed (a plugin may be unloaded while a thread formats)
//   Windows  the C runtime's _l functions over one _locale_t; InC gives the thread a locale of its own
//            (_configthreadlocale) and puts back what it had
#pragma once

#include <locale.h>
#if defined(__APPLE__)
#include <xlocale.h>
#endif

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace playground::numbers
{
#if defined(_WIN32)
    class InC
    {
    public:
        InC() : had_(_configthreadlocale(_ENABLE_PER_THREAD_LOCALE))
        {
            if (had_ == -1)
                return;
            if (const char* was = setlocale(LC_NUMERIC, nullptr))
                was_ = was;
            setlocale(LC_NUMERIC, "C");
        }
        ~InC()
        {
            if (had_ == -1)
                return;
            if (!was_.empty())
                setlocale(LC_NUMERIC, was_.c_str());
            _configthreadlocale(had_);
        }
        InC(const InC&) = delete;
        InC& operator=(const InC&) = delete;

    private:
        int had_;                                        // whether the thread had a locale of its own; -1: it cannot
        std::string was_;
    };

    inline _locale_t cLocale() noexcept
    {
        static const _locale_t c = _create_locale(LC_ALL, "C");
        return c;
    }

    inline double parse(const char* text, char** end) noexcept { return _strtod_l(text, end, cLocale()); }

    // snprintf's rules from the runtime's: _vsnprintf_s_l with _TRUNCATE always ends the text and says -1 when it was
    // cut, and _vscprintf_l gives the length it would have had.
    inline int vformat(char* out, std::size_t n, const char* f, va_list args) noexcept
    {
        va_list again;
        va_copy(again, args);
        int length = out != nullptr && n > 0 ? _vsnprintf_s_l(out, n, _TRUNCATE, f, cLocale(), args) : -1;
        if (length < 0)
            length = _vscprintf_l(f, cLocale(), again);
        va_end(again);
        return length;
    }
#else
    class InC
    {
    public:
        InC() noexcept : was_(uselocale(cLocale())) {}   // (no locale made: uselocale(0) changes nothing)
        ~InC() { uselocale(was_); }
        InC(const InC&) = delete;
        InC& operator=(const InC&) = delete;

    private:
        static locale_t cLocale() noexcept
        {
            static const locale_t c = newlocale(LC_ALL_MASK, "C", static_cast<locale_t>(nullptr));
            return c;
        }
        locale_t was_;
    };

    inline double parse(const char* text, char** end) noexcept
    {
        const InC c;
        return std::strtod(text, end);
    }

    inline int vformat(char* out, std::size_t n, const char* f, va_list args) noexcept
    {
        const InC c;
        return std::vsnprintf(out, n, f, args);
    }
#endif

    __attribute__((format(printf, 3, 4))) inline int format(char* out, std::size_t n, const char* f, ...) noexcept
    {
        va_list args;
        va_start(args, f);
        const int length = vformat(out, n, f, args);
        va_end(args);
        return length;
    }
}
