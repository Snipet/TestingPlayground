// Source/fminus/Utf8Path.h: a path made from UTF-8 text and given back as it, and an environment variable read as it.
// Plain C++, here in the lowest layer (as Xdg.h) so that every side can include it: the shaders' build
// (fminus/Shaders.cpp), the plugin (plugin/FileReplace.h includes it), the headless renderer.
//
// The plugin's paths are UTF-8 text (JUCE's toStdString, run::run's arguments and working folder), while
// std::filesystem::path made from a std::string, and its string(), go through the process's ANSI code page on Windows:
// a folder under a name outside it (Zoë, a Cyrillic or CJK account) would be another folder, or throw. So a path is made
// from UTF-8 text by pathOf and given back as UTF-8 text by utf8Of, never fs::path(std::string) nor path::string(). On
// POSIX both are the bytes as they are. std::getenv is in that code page too: a path a variable holds is read by
// envUtf8 ("" when it is unset).
#pragma once

#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

namespace playground::files
{
    inline std::filesystem::path pathOf(std::string_view utf8)
    {
        return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
    }

    inline std::string utf8Of(const std::filesystem::path& p)
    {
        const std::u8string u = p.u8string();
        return std::string(u.begin(), u.end());
    }

    inline std::string envUtf8(const std::string& name)
    {
#if defined(_WIN32)
        const wchar_t* v = _wgetenv(std::wstring(name.begin(), name.end()).c_str());   // our names are ASCII
        return v != nullptr ? utf8Of(std::filesystem::path(v)) : std::string();
#else
        const char* v = std::getenv(name.c_str());
        return v != nullptr ? std::string(v) : std::string();
#endif
    }
}
