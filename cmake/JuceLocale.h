// cmake/JuceLocale.h: included ahead of JUCE's juce_core.cpp on Linux (cmake/Deps.cmake: -include), so that asking for
// the user's language (SystemStats::getDisplayLanguage, which each text JUCE or FunkGui's font lays out does) leaves the
// process's locale alone. JUCE 8.0.4 calls setlocale(LC_ALL, ""), reads nl_langinfo and calls setlocale with what the
// first call returned, which is the new locale's name: the process, the host included, would stay in the user's locale,
// and a decimal comma would reach every printf and strtod in it. Here that pair of calls gives the calling thread the
// user's locale (uselocale, which nl_langinfo reads) and takes it back; the process's never changes.
//
// It holds for a JUCE that asks for the old name first too: a name of nullptr is setlocale's own question.
#pragma once

#include <clocale>
#include <locale.h>

inline char* playgroundSetLocale(int category, const char* name) noexcept
{
    static thread_local locale_t user = nullptr, before = nullptr;
    static char ours[] = "C";                                // what JUCE hands back to end it
    if (name == nullptr)
        return ::setlocale(category, nullptr);
    if (user != nullptr)
    {
        uselocale(before);
        freelocale(user);
        user = nullptr;
    }
    if (*name == '\0' && (user = newlocale(LC_ALL_MASK, "", static_cast<locale_t>(nullptr))) != nullptr)
        before = uselocale(user);
    return ours;                                             // (no such locale here: the language is the process's)
}

#define setlocale playgroundSetLocale
