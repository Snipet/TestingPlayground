// Tools/probes/common/EnvPath.h: an environment variable that holds a path (UTF-8 text, as fminus/Utf8Path.h's), set for
// a row and put back as it was when it goes. win/unistd.h's setenv gives Windows' C runtime the ANSI code page's text,
// which has no form for every path; this gives it the wide one, which the process's own environment then holds too.
#pragma once

#include "fminus/Utf8Path.h"

#include <cstdlib>
#include <string>

namespace probe
{
    class EnvPath
    {
    public:
        EnvPath(const char* name, const std::string& value) : name_(name), was_(playground::files::envUtf8(name)) { set(value); }
        ~EnvPath() { set(was_); }
        EnvPath(const EnvPath&) = delete;
        EnvPath& operator=(const EnvPath&) = delete;

        const std::string& was() const noexcept { return was_; }

    private:
        void set(const std::string& value)           // "" : unset
        {
#if defined(_WIN32)
            _wputenv_s(playground::files::pathOf(name_).c_str(), playground::files::pathOf(value).c_str());
#else
            if (value.empty())
                ::unsetenv(name_.c_str());
            else
                ::setenv(name_.c_str(), value.c_str(), 1);
#endif
        }

        std::string name_, was_;
    };
}
