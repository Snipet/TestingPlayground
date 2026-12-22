// Source/plugin/FileReplace.cpp: see FileReplace.h.
#include "plugin/FileReplace.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <random>
#include <thread>

#if defined(_WIN32)
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace playground::files
{
    bool replace(const std::filesystem::path& from, const std::filesystem::path& to, std::error_code& ec)
    {
        ec.clear();
#if defined(_WIN32)
        // std::filesystem::path holds the wide string Windows takes.
        const std::wstring f = from.wstring(), t = to.wstring();
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(kWaitMs);
        for (;;)
        {
            if (MoveFileExW(f.c_str(), t.c_str(), MOVEFILE_REPLACE_EXISTING) != 0)
            {
                ec.clear();                              // a try before may have failed: a success says nothing of it
                return true;
            }
            const DWORD e = GetLastError();
            ec = std::error_code(static_cast<int>(e), std::system_category());
            const bool held = e == ERROR_SHARING_VIOLATION || e == ERROR_ACCESS_DENIED || e == ERROR_LOCK_VIOLATION;
            if (!held || std::chrono::steady_clock::now() >= until)
                return false;
            std::this_thread::sleep_for(std::chrono::milliseconds(kRetryMs));
        }
#else
        std::filesystem::rename(from, to, ec);
        return !ec;
#endif
    }

    bool writeWhole(const std::filesystem::path& temp, std::string_view bytes)
    {
        bool written = false;
        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            out.close();
            written = static_cast<bool>(out);
        }
        std::error_code ec;
        const std::uintmax_t size = written ? std::filesystem::file_size(temp, ec) : 0;
        if (written && !ec && size == bytes.size())
            return true;
        std::filesystem::remove(temp, ec);
        return false;
    }

    std::filesystem::path besideFor(const std::filesystem::path& to)
    {
        std::random_device random;
        char tag[24];
        std::snprintf(tag, sizeof tag, ".%08x%08x", static_cast<unsigned>(random()), static_cast<unsigned>(random()));
        const std::string name = utf8Of(to.filename());
        return to.parent_path() / pathOf((name.starts_with('.') ? "" : ".") + name + tag + ".saving");
    }

    bool write(const std::filesystem::path& to, std::string_view bytes)
    {
        const std::filesystem::path temp = besideFor(to);
        if (!writeWhole(temp, bytes))
            return false;
        std::error_code ec;
        if (replace(temp, to, ec))
            return true;
        std::filesystem::remove(temp, ec);
        return false;
    }

    std::optional<std::string> readWhole(const std::filesystem::path& p)
    {
        std::ifstream in(p, std::ios::binary | std::ios::ate);
        if (!in)
            return std::nullopt;
        const std::streamoff size = in.tellg();
        in.seekg(0);
        std::string out;
        char part[1 << 14];
        while (in.read(part, sizeof part), in.gcount() > 0)
            out.append(part, static_cast<std::size_t>(in.gcount()));
        if (static_cast<std::streamoff>(out.size()) != size)   // a read that failed (or a folder of the name)
            return std::nullopt;
        return out;
    }

    bool missing(const std::filesystem::path& p)
    {
        std::error_code ec;
        return std::filesystem::status(p, ec).type() == std::filesystem::file_type::not_found;
    }

    FileLock::FileLock(const std::filesystem::path& file, int waitMs)
    {
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
        for (;;)
        {
#if defined(_WIN32)
            // Shared with every other opener, so that a scanner or a sync client that has the file open is not taken for
            // a holder of the lock; not inherited by a program started meanwhile; hidden, as its dot hides it elsewhere.
            const HANDLE h = CreateFileW(file.wstring().c_str(), GENERIC_READ | GENERIC_WRITE,
                                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS,
                                         FILE_ATTRIBUTE_HIDDEN, nullptr);
            if (h == INVALID_HANDLE_VALUE)
                return;
            OVERLAPPED at{};
            if (LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &at) != 0)
            {
                handle_ = reinterpret_cast<std::intptr_t>(h);
                return;
            }
            const DWORD e = GetLastError();
            CloseHandle(h);
            if (e != ERROR_LOCK_VIOLATION && e != ERROR_IO_PENDING)
                return;
#else
            const int fd = ::open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
            if (fd < 0)
                return;
            if (::flock(fd, LOCK_EX | LOCK_NB) == 0)
            {
                handle_ = fd;
                return;
            }
            const int e = errno;
            ::close(fd);
            if (e != EWOULDBLOCK && e != EINTR)
                return;
#endif
            if (std::chrono::steady_clock::now() >= until)
            {
                busy_ = true;
                return;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(kRetryMs));
        }
    }

    FileLock::~FileLock()
    {
        if (!held())
            return;
#if defined(_WIN32)
        const HANDLE h = reinterpret_cast<HANDLE>(handle_);
        OVERLAPPED at{};
        UnlockFileEx(h, 0, 1, 0, &at);
        CloseHandle(h);
#else
        ::flock(static_cast<int>(handle_), LOCK_UN);     // a child between its fork and its exec holds the open file too
        ::close(static_cast<int>(handle_));
#endif
    }
}
