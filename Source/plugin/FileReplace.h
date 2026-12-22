// Source/plugin/FileReplace.h: a file written beside its place renamed over it in one step, on every platform, the
// way every store of the plugin's that another process reads keeps its file (ProjectStore.cpp's projects and view,
// ProjectLinks.cpp's links, Usage.cpp's usage.json, FactoryStore.cpp's factory.json and its set, UpdateCheck.cpp's
// app.json, ChatStore.cpp's key and chats), written whole or not at all (writeWhole, write), read so that a file held
// by another program is not taken for a missing one (readWhole, missing), a lock between processes (FileLock), and the
// pair that makes a path of UTF-8 text and back (pathOf, utf8Of: the git code's). JUCE-free, so any of their sides may
// take it.
//
// POSIX: rename(2), which lands whatever reads the old file (a reader keeps the file it opened). Windows: MoveFileExW
// with MOVEFILE_REPLACE_EXISTING, which fails while another handle holds the old file without sharing its deletion, as
// every std::ifstream (the C runtime's _SH_DENYNO) and JUCE's FileInputStream do: the other product's process reading
// the same file at that moment. So it is tried again, every kRetryMs for up to kWaitMs, while the error is one a reader
// causes (ERROR_SHARING_VIOLATION, ERROR_ACCESS_DENIED, ERROR_LOCK_VIOLATION), and fails at once on any other. On a
// failure nothing moved: `from` is where it was (its caller removes it) and `to` is as it was. mcp/McpProtocol.h's
// replacePath is the same rule for the MCP server, which takes no plugin code.
#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace playground::files
{
    inline constexpr int kRetryMs = 5;
    inline constexpr int kWaitMs = 500;                  // how long a reader may hold `to` before the rename fails

    // `from` renamed over `to`; false with `ec` set when it did not move.
    bool replace(const std::filesystem::path& from, const std::filesystem::path& to, std::error_code& ec);

#if defined(_WIN32)
    // replace()'s move and its tries, with MoveFileExW's `flags` as they are: 0 refuses a file at `to` (at once, `ec`
    // ERROR_ALREADY_EXISTS), for ProjectExport.h's place.
    bool moveFile(const std::filesystem::path& from, const std::filesystem::path& to, unsigned long flags, std::error_code& ec);
#endif

    // `bytes` (none: an empty file) written to `temp`, made or emptied first, and known to be there: by each call's word,
    // the last of them the disk's own (fsync; Windows' _commit), so that a rename which reaches the disk first, before a
    // power cut, never leaves an empty file under the name; and by the file's size once it is closed, since a full disk
    // or a quota may cut a write short without an error (JUCE's replaceWithText and replaceWithData say nothing of
    // either). On a failure `temp` is removed.
    bool writeWhole(const std::filesystem::path& temp, std::string_view bytes);
    // A name beside `to` for one write of it: hidden (a leading dot) and its own (a random tag), so that two processes
    // which write one file at once never write into one temporary.
    std::filesystem::path besideFor(const std::filesystem::path& to);
    // Whether `name` is one of besideFor's for a file whose name ends in `ending`: what a process that ended in the
    // middle of a write leaves, which nothing else removes. Only its caller knows that no such write is under way.
    bool isBeside(std::string_view name, std::string_view ending);
    // Both, and replace: `bytes` written whole beside `to`, then renamed over it. On a failure nothing is left beside it
    // and `to` is as it was. Its folder must be there.
    bool write(const std::filesystem::path& to, std::string_view bytes);

    // What `p` holds; none when it is missing, does not open or cannot be read to its end.
    std::optional<std::string> readWhole(const std::filesystem::path& p);
    // Whether there is nothing of the name `p`: what a store asks when a read of its file gave nothing, before it writes
    // it afresh. A file that is there and does not open (held by a scanner or a backup without sharing it, on Windows;
    // another user's) is not a missing one: written over, all it holds would be lost.
    bool missing(const std::filesystem::path& p);

    // A lock between processes (and between two copies of the plugin's code in one: an AU and a VST3 in one host), on a
    // small file of its own that is made when it is first taken and never deleted: flock on its own open file, on Windows
    // LockFileEx. Tried every few milliseconds while another holds it, for `waitMs` at most. `busy`: another holds it
    // still. Neither held nor busy: the lock cannot be had here at all (a folder that is not there or may not be written,
    // a volume without locks), and the caller goes on as if it were alone.
    class FileLock
    {
    public:
        FileLock(const std::filesystem::path& file, int waitMs);
        ~FileLock();
        FileLock(const FileLock&) = delete;
        FileLock& operator=(const FileLock&) = delete;
        bool held() const noexcept { return handle_ != -1; }
        bool busy() const noexcept { return busy_; }

    private:
        std::intptr_t handle_ = -1;                      // the descriptor; Windows' HANDLE
        bool busy_ = false;
    };

    // The plugin's paths are UTF-8 text (JUCE's toStdString, run::run's arguments and working folder), while
    // std::filesystem::path made from a std::string, and its string(), go through the process's ANSI code page on
    // Windows: a folder under a name outside it (Zoë, a Cyrillic or CJK account) would be another folder, or throw.
    // So a path is made from UTF-8 text by pathOf and given back as UTF-8 text by utf8Of, never fs::path(std::string)
    // nor path::string(). On POSIX both are the bytes as they are.
    inline std::filesystem::path pathOf(std::string_view utf8)
    {
        return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
    }
    inline std::string utf8Of(const std::filesystem::path& p)
    {
        const std::u8string u = p.u8string();
        return std::string(u.begin(), u.end());
    }
}
