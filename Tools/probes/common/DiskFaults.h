// Tools/probes/common/DiskFaults.h: a disk that fails, for the rows that ask what a store does then:
//
//   { const probe::FullDisk full(1000);   ... a write past 1,000 bytes of a file is cut short, and the next refused ... }
//   { const probe::Unreadable held(file); ... `file` is there, and does not open ... }
//
// FullDisk lowers the process's file size limit (RLIMIT_FSIZE, SIGXFSZ ignored) while it lives, which is what a full disk
// or a quota does to a write: the bytes that fit are written and the rest are not. Unreadable takes the file's
// permissions away, as a scanner that holds it without sharing it does on Windows. Both put back what they found. Where a
// machine has neither (Windows; root, who reads every file), noFullDisk() and noUnreadable() say why, for probe::skip.
#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

#if !defined(_WIN32)
#include <csignal>
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace probe
{
    inline std::string noFullDisk()
    {
#if defined(_WIN32)
        return "POSIX only: a write cut short through the file size limit (setrlimit)";
#else
        return {};
#endif
    }

    inline std::string noUnreadable()
    {
#if defined(_WIN32)
        return "POSIX only: a file made unreadable through its permissions";
#else
        return ::geteuid() == 0 ? "run as root, who reads a file whatever its permissions" : std::string();
#endif
    }

    class FullDisk
    {
    public:
#if defined(_WIN32)
        explicit FullDisk(std::size_t) {}
#else
        explicit FullDisk(std::size_t bytes)
        {
            ::getrlimit(RLIMIT_FSIZE, &old_);
            was_ = std::signal(SIGXFSZ, SIG_IGN);
            const rlimit some{ static_cast<rlim_t>(bytes), old_.rlim_max };
            ::setrlimit(RLIMIT_FSIZE, &some);
        }
        ~FullDisk()
        {
            ::setrlimit(RLIMIT_FSIZE, &old_);
            std::signal(SIGXFSZ, was_);
        }
#endif
        FullDisk(const FullDisk&) = delete;
        FullDisk& operator=(const FullDisk&) = delete;

    private:
#if !defined(_WIN32)
        rlimit old_{};
        void (*was_)(int) = SIG_DFL;
#endif
    };

    class Unreadable
    {
    public:
        explicit Unreadable(std::filesystem::path file) : file_(std::move(file))
        {
            std::error_code ec;
            was_ = std::filesystem::status(file_, ec).permissions();
            std::filesystem::permissions(file_, std::filesystem::perms::none, std::filesystem::perm_options::replace, ec);
        }
        ~Unreadable()
        {
            std::error_code ec;
            std::filesystem::permissions(file_, was_, std::filesystem::perm_options::replace, ec);
        }
        Unreadable(const Unreadable&) = delete;
        Unreadable& operator=(const Unreadable&) = delete;

    private:
        std::filesystem::path file_;
        std::filesystem::perms was_{};
    };
}
