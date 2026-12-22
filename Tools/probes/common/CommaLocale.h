// Tools/probes/common/CommaLocale.h: the process's LC_NUMERIC in a locale that writes a decimal comma while one lives, as
// a host leaves it that called setlocale(LC_ALL, "") under a German or a French locale: printf writes 0,5 and strtod stops
// at a point, on every thread. A row under it holds what the plugin writes and reads to C's numbers
// (Source/fminus/Numbers.h).
//
//   {
//       const probe::CommaLocale comma;
//       if (!comma)
//           probe::skip(P, "locale.csv", probe::CommaLocale::kNone);
//       else
//           P.eq("locale.csv", ...);
//   }
//
// One the system has is taken (macOS and Windows always have one); on Linux with none, one of our own: glibc reads a
// category's file from $LOCPATH, and LC_NUMERIC's is a few bytes, written here and removed after.
#pragma once

#include "Probe.h"

#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <string>
#if defined(__GLIBC__)
#include <unistd.h>

#include <fstream>
#endif

namespace probe
{
    class CommaLocale
    {
    public:
        static constexpr const char* kNone = "no locale with a decimal comma here";

        CommaLocale() : was_(current())
        {
            for (const char* name : { "de_DE.UTF-8", "de_DE", "de-DE", "fr_FR.UTF-8", "fr_FR" })
                if (take(name))
                    return;
#if defined(__GLIBC__)
            namespace fs = std::filesystem;
            dir_ = outDir() / ("comma-locale-" + std::to_string(getpid()));
            std::error_code ec;
            fs::create_directories(dir_ / kOwn, ec);
            {
                // localedata's format: the magic of the category, its six items, where each is; then "," and "." and the
                // grouping, the first two again as wide characters, and the charset.
                static constexpr unsigned char kBytes[] = {
                    0x14, 0x11, 0x03, 0x20, 6,    0, 0, 0, 0x20, 0, 0, 0, 0x22, 0, 0, 0, 0x24, 0, 0, 0, 0x28, 0, 0, 0,
                    0x2c, 0,    0,    0,    0x30, 0, 0, 0, ',',  0, '.', 0, 3,  0, 0, 0, ',',  0, 0, 0, '.',  0, 0, 0,
                    'U',  'T',  'F',  '-',  '8',  0
                };
                std::ofstream out(dir_ / kOwn / "LC_NUMERIC", std::ios::binary);
                out.write(reinterpret_cast<const char*>(kBytes), sizeof kBytes);
            }
            if (const char* path = std::getenv("LOCPATH"))
                path_ = path;
            setenv("LOCPATH", (dir_.string() + ":/usr/lib/locale").c_str(), 1);
            take(kOwn);
#endif
        }
        ~CommaLocale()
        {
            std::setlocale(LC_NUMERIC, was_.c_str());
#if defined(__GLIBC__)
            if (dir_.empty())
                return;
            if (path_.empty())
                unsetenv("LOCPATH");
            else
                setenv("LOCPATH", path_.c_str(), 1);
            std::error_code ec;
            std::filesystem::remove_all(dir_, ec);
#endif
        }
        CommaLocale(const CommaLocale&) = delete;
        CommaLocale& operator=(const CommaLocale&) = delete;

        explicit operator bool() const noexcept { return !name_.empty(); }
        const std::string& name() const noexcept { return name_; }

        // The process's LC_NUMERIC now.
        static std::string current()
        {
            const char* now = std::setlocale(LC_NUMERIC, nullptr);
            return now != nullptr ? now : "C";
        }

    private:
        bool take(const char* name)
        {
            if (std::setlocale(LC_NUMERIC, name) == nullptr)
                return false;
            char b[8];
            std::snprintf(b, sizeof b, "%.1f", 0.5);
            if (std::string(b) == "0,5")
                name_ = name;
            else
                std::setlocale(LC_NUMERIC, was_.c_str());
            return !name_.empty();
        }

        std::string was_, name_;
#if defined(__GLIBC__)
        static constexpr const char* kOwn = "fp_COMMA";
        std::filesystem::path dir_;
        std::string path_;
#endif
    };
}
