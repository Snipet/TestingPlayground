// Source/plugin/FolderSync.cpp: see FolderSync.h.
#include "plugin/FolderSync.h"

#include "plugin/FolderWatch.h"

#include "dsp/Sources.h"
#include "fminus/LibraryIncludes.h"
#include "fminus/Patch.h"

#include "Product.h"

#include <funkgui/widgets/TextEditor.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace playground
{
    namespace fs = std::filesystem;

    namespace
    {
        // Paths from UTF-8 and back, on every platform (a folder's name may be the project's).
        fs::path pathOf(std::string_view utf8) { return fs::path(std::u8string(utf8.begin(), utf8.end())); }
        std::string utf8Of(const fs::path& p)
        {
            const std::u8string s = p.u8string();
            return std::string(s.begin(), s.end());
        }

        std::string lower(std::string s)
        {
            for (char& c : s)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }

        // The kinds the editor knows (dsp/Sources.h's isProgramFile, any case): a new file of one in the folder is the
        // program's.
        bool knownExtension(const std::string& name) { return isProgramFile(lower(name)); }

        // A text as the editor holds it (TextEditor::sanitise), only when it is not so already.
        bool plain(std::string_view text) noexcept
        {
            for (const char c : text)
            {
                const auto u = static_cast<unsigned char>(c);
                if (!((u >= 32 && u <= 126) || u == '\t' || u == '\n'))
                    return false;
            }
            return true;
        }
        // ... after a UTF-8 byte order mark, which some editors on Windows write first: no character of the program's.
        std::string_view withoutMark(std::string_view text) noexcept
        {
            return text.substr(0, 3) == "\xEF\xBB\xBF" ? text.substr(3) : text;
        }
        std::string editorText(std::string_view raw)
        {
            const std::string_view text = withoutMark(raw);
            return plain(text) ? std::string(text) : funkgui::TextEditor::sanitise(text);
        }
        uint64_t editorHash(std::string_view raw)
        {
            const std::string_view text = withoutMark(raw);
            return plain(text) ? FolderSync::hashOf(text) : FolderSync::hashOf(funkgui::TextEditor::sanitise(text));
        }
        // A file that holds a NUL is no text the editor can take (UTF-16, say): its sanitise would read it to the first.
        bool holdsNul(std::string_view raw) noexcept { return raw.find('\0') != std::string_view::npos; }
        constexpr const char* kNotText = "not a text file (UTF-16?)";

        std::string hex(uint64_t h)
        {
            char buf[17];
            std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(h));
            return buf;
        }

        // A file's identity for Stat::id: its inode (a link followed, as file_size does); 0 on Windows or when it cannot
        // be read.
        uint64_t fileId([[maybe_unused]] const fs::path& p)
        {
#if defined(_WIN32)
            return 0;
#else
            struct stat st{};
            return ::stat(p.c_str(), &st) == 0 ? static_cast<uint64_t>(st.st_ino) : 0;
#endif
        }

        bool readAll(const fs::path& p, std::string& out, std::size_t limit, bool& large)
        {
            large = false;
            std::error_code ec;
            const auto size = fs::file_size(p, ec);
            if (ec)
                return false;
            if (size > limit)
            {
                large = true;
                return false;
            }
            std::ifstream in(p, std::ios::binary);
            if (!in)
                return false;
            out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
            return !in.bad();
        }

        void writable(const fs::path& p)
        {
            std::error_code ec;
            fs::permissions(p, fs::perms::owner_write, fs::perm_options::add, ec);
        }

        std::string joined(const std::vector<std::string>& names)
        {
            std::string s;
            for (const std::string& n : names)
                s += (s.empty() ? "" : ", ") + n;
            return s;
        }
    }

    uint64_t FolderSync::hashOf(std::string_view text) noexcept
    {
        uint64_t h = 1469598103934665603ull;
        for (const char c : text)
        {
            h ^= static_cast<unsigned char>(c);
            h *= 1099511628211ull;
        }
        return h;
    }

    std::string FolderSync::tidyFolderName(const std::string& name)
    {
        std::string s;
        for (const char c : name)
        {
            const auto u = static_cast<unsigned char>(c);
            const bool bad = u < 32 || u == 127 || c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"'
                          || c == '<' || c == '>' || c == '|';
            s += bad ? '-' : c;
        }
        const auto trim = [](char c) { return c == ' ' || c == '.' || c == '-'; };
        while (!s.empty() && trim(s.front()))
            s.erase(s.begin());
        while (!s.empty() && trim(s.back()))
            s.pop_back();
        constexpr std::size_t kMax = 60;
        if (s.size() > kMax)
        {
            std::size_t cut = kMax;
            while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80)   // never inside a UTF-8 sequence
                --cut;
            s.resize(cut);
            while (!s.empty() && trim(s.back()))
                s.pop_back();
        }
        return s;
    }

    FolderSync::FolderSync(Plugin plugin) : plugin_(std::move(plugin)) {}

    FolderSync::~FolderSync() { stop(); }

    bool FolderSync::watching() const noexcept { return watch_ != nullptr && watch_->watching(); }

    // ---- the folder and its lock ------------------------------------------------------------------------------------

    FolderSync::Lock FolderSync::lock(const fs::path& dir, std::string& why)
    {
        const fs::path p = dir / kLock;
        const auto failed = [&why](int error) {
            why = std::generic_category().message(error);
            return Lock::failed;
        };
#if defined(_WIN32)
        int fd = -1;
        if (const int error = _wsopen_s(&fd, p.c_str(), _O_RDWR | _O_CREAT | _O_BINARY, _SH_DENYRW, _S_IREAD | _S_IWRITE);
            error != 0 || fd < 0)
        {
            // EACCES says both "in use" and "not allowed": the system's own error tells them apart.
            unsigned long cause = 0;
            _get_doserrno(&cause);
            constexpr unsigned long kSharingViolation = 32;     // ERROR_SHARING_VIOLATION: another instance has it open
            return cause == kSharingViolation ? Lock::held : failed(error);
        }
#else
        const int fd = ::open(p.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
        if (fd < 0)
            return failed(errno);
        if (::flock(fd, LOCK_EX | LOCK_NB) != 0)
        {
            const int error = errno;
            ::close(fd);
            return error == EWOULDBLOCK ? Lock::held : failed(error);   // held: another instance's (this process's too)
        }
#endif
        lockFd_ = fd;
        return Lock::mine;
    }

    void FolderSync::unlock()
    {
        if (lockFd_ < 0)
            return;
#if defined(_WIN32)
        _close(lockFd_);
#else
        ::flock(lockFd_, LOCK_UN);
        ::close(lockFd_);
#endif
        lockFd_ = -1;
    }

    FolderSync::Lock FolderSync::relock(std::string& why)
    {
#if !defined(_WIN32)
        // The lock is on the file, not on its name: one removed (the folder deleted, or its dot files cleaned away) is no
        // longer what another instance finds there. (Windows removes no file that is open.)
        if (lockFd_ >= 0)
        {
            struct stat held{}, there{};
            const bool none = ::stat((folder_ / kLock).c_str(), &there) != 0;
            if (none ? errno == ENOENT || errno == ENOTDIR
                     : ::fstat(lockFd_, &held) == 0 && (held.st_ino != there.st_ino || held.st_dev != there.st_dev))
                unlock();
        }
#endif
        if (lockFd_ >= 0)
            return Lock::mine;
        std::string ignored;
        const Lock got = lock(folder_, ignored);
        if (got != Lock::mine)
        {
            why = got == Lock::held ? "another instance is using the folder" : "the folder could not be read";
            return got;
        }
        // As start() begins: what the folder holds was agreed on before it went, or by the instance that had it
        // meanwhile. A conflict that still is one is found again at the next look.
        seen_.clear();
        if (!conflicts_.empty())
            bump();
        conflicts_.clear();
        loadManifest();
        writeExtras();
        return got;
    }

    bool FolderSync::start(const fs::path& root, const std::string& name, double now, std::string& why)
    {
        stop(false);
        const std::string tidy = tidyFolderName(name);
        if (tidy.empty())
        {
            why = "no name for a folder";
            error_ = why;
            bump();
            return false;
        }
        std::error_code ec;
        fs::create_directories(root, ec);
        for (int n = 1; n <= 99; ++n)
        {
            const std::string candidate = n == 1 ? tidy : tidy + " " + std::to_string(n);
            const fs::path dir = root / pathOf(candidate);
            const bool made = fs::create_directories(dir, ec);
            if (!fs::is_directory(dir, ec))
            {
                why = "could not make the folder \"" + candidate + "\"";
                error_ = why;
                bump();
                return false;
            }
            std::string reason;
            const Lock got = lock(dir, reason);
            if (got == Lock::held)
                continue;                                // another instance syncs with it
            if (got == Lock::failed)
            {
                // No other name would do better: said, and the folder this call made taken away again.
                if (made)
                {
                    fs::remove(dir / kLock, ec);
                    fs::remove(dir, ec);
                }
                why = "could not lock the folder \"" + candidate + "\": " + reason;
                error_ = why;
                bump();
                return false;
            }
            name_ = candidate;
            folder_ = dir;
            on_ = true;
            seen_.clear();
            listing_.clear();
            conflicts_.clear();
            conditions_.clear();
            events_.clear();
            lookedOnce_ = false;
            listedAt_ = -1.0e9;
            nextLook_ = now;
            draftKey_ = 0;
            draftAt_ = -1.0e9;                           // what the draft holds now is written at once
            pendingSince_ = -1.0;
            loadManifest();
            writeExtras();
            watch_ = std::make_unique<FolderWatch>();
            if (!watch_->start(utf8Of(dir)))
                watch_.reset();
            error_.clear();
            bump();
            pass(now, true);
            return true;
        }
        why = "every folder named \"" + tidy + "\" is in use by another instance";
        error_ = why;
        bump();
        return false;
    }

    void FolderSync::stop(bool flush)
    {
        if (!on_)
            return;
        // Only under the lock: a folder that went with its disk and is back, not looked at since, is locked again to be
        // written to; one another instance took meanwhile is left as that one has it, its manifest too.
        std::string ignored;
        const bool mine = flush ? relock(ignored) == Lock::mine : lockFd_ >= 0;
        // The plugin's changes the folder has not had: written now, whatever the draft's rest (the folder's own
        // changes not taken by now stay in the folder, which is what it holds).
        if (flush && mine && plugin_.draft)
        {
            const Draft d = plugin_.draft();
            std::map<std::string, Stat> l;
            if (list(d, l))
            {
                listing_ = std::move(l);
                listedAt_ = -1.0e9;
                decide(0.0, d, true, true);
            }
        }
        if (mine)
            saveManifest();
        if (watch_)
            watch_->stop();
        watch_.reset();
        unlock();
        on_ = false;
        conflicts_.clear();
        conditions_.clear();
        events_.clear();
        bump();
    }

    void FolderSync::setRunOnSave(bool on)
    {
        if (runOnSave_ != on)
            bump();
        runOnSave_ = on;
    }

    // ---- the manifest, the note, VS Code's settings ------------------------------------------------------------------

    void FolderSync::loadManifest()
    {
        base_.clear();
        unmet_.clear();
        copies_.clear();
        std::ifstream in(folder_ / kManifest, std::ios::binary);
        std::string line;
        if (!in || !std::getline(in, line) || line.rfind("fmsync 1", 0) != 0)
            return;
        while (std::getline(in, line))
        {
            // "base <16 hex> <name>" or "copy <16 hex> <name>"
            if (line.size() < 23 || line[4] != ' ' || line[21] != ' ')
                continue;
            const std::string kind = line.substr(0, 4), name = line.substr(22);
            uint64_t h = 0;
            if (std::sscanf(line.c_str() + 5, "%16llx", reinterpret_cast<unsigned long long*>(&h)) != 1 || name.empty())
                continue;
            if (kind == "base")
            {
                base_[name] = h;
                unmet_.insert(name);
            }
            else if (kind == "copy")
                copies_[name] = h;
        }
    }

    void FolderSync::saveManifest()
    {
        if (!manifestDirty_ || folder_.empty())
            return;
        std::string text = "fmsync 1\n";
        for (const auto& [name, h] : base_)
            text += "base " + hex(h) + " " + name + "\n";
        for (const auto& [name, h] : copies_)
            text += "copy " + hex(h) + " " + name + "\n";
        const fs::path temp = folder_ / ".fmsync.tmp";
        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out << text;
            out.close();                                 // a full disk is only told as the buffer goes
            if (!out)
            {
                std::error_code ec;
                fs::remove(temp, ec);
                return;
            }
        }
        std::error_code ec;
        fs::rename(temp, folder_ / kManifest, ec);
        if (!ec)
            manifestDirty_ = false;
    }

    void FolderSync::setBase(const std::string& name, uint64_t hash)
    {
        base_[name] = hash;
        unmet_.erase(name);
        manifestDirty_ = true;
    }

    void FolderSync::dropBase(const std::string& name)
    {
        unmet_.erase(name);
        if (base_.erase(name) > 0)
            manifestDirty_ = true;
    }

    void FolderSync::writeExtras()
    {
        std::error_code ec;
        const fs::path note = folder_ / kNote;
        if (!fs::exists(note, ec))
        {
            std::ofstream out(note, std::ios::binary);
            out << "# " << product::kName << ": " << name_ << "\n\n"
                << "This folder holds the program's files of one " << product::kName << " instance, synced both ways.\n\n"
                << "- A file saved here changes it in the plugin (one undo step there), and an edit in the plugin is written here.\n"
                << "- A new file here (.fm, .gui, .cir, .sc, .sh) becomes one of the program's files; a file renamed or deleted here is\n"
                << "  renamed or deleted there. The program, the first file, deleted here is written back: delete it in the plugin.\n"
                << "- When a file changed on both sides, neither is written: the plugin asks which to keep, and the other is kept\n"
                << "  in `.conflicts/`; so is a file of an earlier session's work that the session opened here replaces.\n"
                << "- `host.fm` is the plugin's own file, here read only so that `#include \"host.fm\"` resolves; so is a library\n"
                << "  file an `#include` names that the program does not have (LIBRARY in the plugin adds it, to compile and to edit).\n"
                << "- The plugin's editor holds printable ASCII and tabs: other characters become `?`.\n"
                << "- FMinus's VS Code extension (`editors/vscode` in FMinus's repository) highlights `.fm` files.\n\n"
                << "Files whose names start with a dot are the sync's own.\n";
        }
        const fs::path vscode = folder_ / ".vscode";
        const fs::path settings = vscode / "settings.json";
        if (!fs::exists(settings, ec))
        {
            fs::create_directories(vscode, ec);
            std::ofstream out(settings, std::ios::binary);
            out << "{\n"
                   "    \"files.readonlyFromPermissions\": true,\n"
                   "    \"files.exclude\": { \".fmsync*\": true }\n"
                   "}\n";
        }
    }

    // ---- the folder's files ------------------------------------------------------------------------------------------

    bool FolderSync::ours(const std::string& name, const Draft& d) const
    {
        if (name.empty() || name.front() == '.')
            return false;                                // the sync's own, an editor's swap file, .vscode
        return findFile(d.files, name) != nullptr || base_.count(name) > 0 || copies_.count(name) > 0
            || knownExtension(name);
    }

    bool FolderSync::list(const Draft& d, std::map<std::string, Stat>& out) const
    {
        out.clear();
        std::error_code ec;
        for (fs::directory_iterator it(folder_, ec), end; !ec && it != end; it.increment(ec))
        {
            std::error_code e2;
            if (!it->is_regular_file(e2))
                continue;
            const std::string name = utf8Of(it->path().filename());
            if (!ours(name, d))
                continue;
            Stat s;
            s.size = static_cast<int64_t>(it->file_size(e2));
            s.time = static_cast<int64_t>(it->last_write_time(e2).time_since_epoch().count());
            s.id = fileId(it->path());
            out[name] = s;
        }
        return !ec;
    }

    std::string FolderSync::twinOf(const std::string& name) const
    {
        if (listing_.count(name) > 0)
            return {};                                   // the disk tells them apart, or there is but this one
        const std::string l = lower(name);
        for (const auto& [n, s] : listing_)
            if (lower(n) == l)
                return n;
        return {};
    }

    bool FolderSync::look(double now, const Draft& d)
    {
        std::error_code ec;
        const fs::file_status st = fs::status(folder_, ec);
        if (st.type() == fs::file_type::not_found || (fs::exists(st) && !fs::is_directory(st)))
        {
            // The folder went (deleted, moved): made again, with every file the plugin's.
            fs::create_directories(folder_, ec);
            unlock();                                    // the lock went with it: taken again below
            manifestDirty_ = true;
            if (fs::is_directory(folder_, ec))           // else away with the disk it is on: said below
                note("the folder was gone: made again", now);
        }
        // Left alone until a later look, with why.
        const auto rest = [&](const std::string& words) {
            std::vector<std::string> said{ words };
            if (conditions_ != said)
            {
                conditions_ = std::move(said);
                bump();
            }
            lookedOnce_ = false;
            nextLook_ = now + kPollSeconds;
            return false;
        };
        // Never without the lock: a folder still away, one another instance took meanwhile, one that cannot be locked.
        if (std::string why; relock(why) != Lock::mine)
            return rest(why);
        std::map<std::string, Stat> l;
        // No descriptor left, a disk away for a moment: never an empty folder. Its files are what they were until it is
        // read again, and has held still again.
        if (!list(d, l))
            return rest("the folder could not be read");
        if (!lookedOnce_ || l != listing_)
        {
            listing_ = std::move(l);
            listedAt_ = now;
            lookedOnce_ = true;
            nextLook_ = now + kSettleSeconds;
            return false;
        }
        if (now - listedAt_ < kSettleSeconds)
        {
            nextLook_ = listedAt_ + kSettleSeconds;
            return false;
        }
        nextLook_ = now + (watching() ? kWatchedSeconds : kPollSeconds);
        return true;
    }

    bool FolderSync::readText(const std::string& name, std::string& text)
    {
        bool large = false;
        std::string raw;
        if (!readAll(folder_ / pathOf(name), raw, kMaxBytes, large) || holdsNul(raw))
            return false;
        text = editorText(raw);
        return true;
    }

    const FolderSync::Seen* FolderSync::seenOf(const std::string& name)
    {
        const auto l = listing_.find(name);
        if (l == listing_.end())
            return nullptr;
        if (const auto s = seen_.find(name); s != seen_.end() && s->second.stat == l->second)
            return &s->second;
        Seen s;
        s.stat = l->second;
        std::string raw;
        if (!readAll(folder_ / pathOf(name), raw, kMaxBytes, s.large))
        {
            if (!s.large)
                return nullptr;
        }
        else if (holdsNul(raw))
            s.binary = true;
        else
            s.hash = editorHash(raw);
        return &(seen_[name] = s);
    }

    bool FolderSync::writeFile(const std::string& name, const std::string& text, bool readOnly)
    {
        const fs::path target = folder_ / pathOf(name);
        const fs::path temp = folder_ / pathOf(".fmsync-" + name + ".tmp");
        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out.write(text.data(), static_cast<std::streamsize>(text.size()));
            out.close();                                 // a full disk is only told as the buffer goes
            if (!out)
            {
                std::error_code ec;
                fs::remove(temp, ec);
                return false;
            }
        }
        std::error_code ec;
        fs::permissions(temp,
                        readOnly ? fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read
                                 : fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read | fs::perms::others_read,
                        ec);
        if (fs::exists(target, ec))
            writable(target);                            // Windows replaces no read-only file
        fs::rename(temp, target, ec);                    // whole or not at all
        if (ec)
        {
            fs::remove(temp, ec);
            return false;
        }
        Stat s;
        s.size = static_cast<int64_t>(fs::file_size(target, ec));
        s.time = static_cast<int64_t>(fs::last_write_time(target, ec).time_since_epoch().count());
        s.id = fileId(target);
        listing_[name] = s;                              // its own write: nothing to read back
        seen_[name] = Seen{ s, editorHash(text) };
        return true;
    }

    bool FolderSync::removeFile(const std::string& name)
    {
        const fs::path target = folder_ / pathOf(name);
        std::error_code ec;
        writable(target);
        fs::remove(target, ec);
        if (ec)
            return false;                                // there still: listed, and tried again
        listing_.erase(name);
        seen_.erase(name);
        return true;
    }

    // The side not kept, in .conflicts/: "program.folder-20261106-140211.fm", a name not taken yet.
    fs::path FolderSync::asideFor(const std::string& name, const char* side)
    {
        std::error_code ec;
        const fs::path dir = folder_ / kConflicts;
        fs::create_directories(dir, ec);
        const std::time_t t = std::time(nullptr);
        std::tm tm{};
#if defined(_WIN32)
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        char stamp[32];
        std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tm);
        const std::size_t dot = name.rfind('.');
        const std::string stem = offDevice(dot == std::string::npos || dot == 0 ? name : name.substr(0, dot));
        const std::string ext = dot == std::string::npos || dot == 0 ? std::string() : name.substr(dot);
        std::string file = stem + "." + side + "-" + stamp + ext;
        for (int n = 2; fs::exists(dir / pathOf(file), ec) && n < 100; ++n)
            file = stem + "." + side + "-" + stamp + "-" + std::to_string(n) + ext;
        return dir / pathOf(file);
    }

    bool FolderSync::keepAside(const std::string& name, const std::string& text, const char* side)
    {
        const fs::path aside = asideFor(name, side);
        std::ofstream out(aside, std::ios::binary);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.close();
        if (out)
            return true;
        std::error_code ec;
        fs::remove(aside, ec);
        return false;
    }

    // The folder's file as it is, whatever its size: copied whole.
    bool FolderSync::keepFolderFileAside(const std::string& name)
    {
        const fs::path aside = asideFor(name, "folder");
        std::error_code ec;
        if (fs::copy_file(folder_ / pathOf(name), aside, ec) && !ec)
        {
            if (const auto s = seen_.find(name); s != seen_.end())
                s->second.kept = true;                   // until it changes: read again, it is another (seenOf)
            return true;
        }
        if (ec != std::errc::file_exists)                // a part of it (a full disk) is no copy
            fs::remove(aside, ec);
        return false;
    }

    void FolderSync::note(const std::string& text, double now)
    {
        events_.erase(std::remove_if(events_.begin(), events_.end(), [&](const Event& e) { return e.text == text; }),
                      events_.end());
        events_.insert(events_.begin(), Event{ text, now });
        if (events_.size() > 4)
            events_.resize(4);
        bump();
    }

    // ---- a pass ------------------------------------------------------------------------------------------------------

    namespace
    {
        uint64_t draftKeyOf(const Draft& d)
        {
            uint64_t h = 1469598103934665603ull;
            const auto mix = [&h](std::string_view s) {
                for (const char c : s)
                {
                    h ^= static_cast<unsigned char>(c);
                    h *= 1099511628211ull;
                }
                h ^= 0xFFu;
                h *= 1099511628211ull;
            };
            for (const SourceFile& f : d.files)
            {
                mix(f.name);
                mix(f.text);
            }
            return h;
        }
    }

    void FolderSync::pass(double now, bool force)
    {
        if (!on_)
            return;
        const std::size_t events = events_.size();
        events_.erase(std::remove_if(events_.begin(), events_.end(), [&](const Event& e) { return now - e.at > kEventSeconds; }),
                      events_.end());
        if (events_.size() != events)
            bump();
        const Draft d = plugin_.draft();
        const uint64_t key = draftKeyOf(d);
        if (key != draftKey_)
        {
            draftKey_ = key;
            draftAt_ = now;
        }
        // kMaxWaitSeconds runs from the draft's first move away from what was last decided, not from the next look
        // (kWatchedSeconds off while watched): decide() lets it go once nothing waits.
        if (key != decidedKey_ && pendingSince_ < 0.0)
            pendingSince_ = now;
        const bool told = watch_ != nullptr && watch_->takeChanged();
        const bool rested = now - draftAt_ >= kRestSeconds
                         || (pendingSince_ >= 0.0 && now - pendingSince_ >= kMaxWaitSeconds);
        // A write of the plugin's that is due looks at the folder first: a save not yet taken is never written over. A
        // folder that could not be read is not asked at every pass for it (a disk away may take its time to say so).
        const bool due = (key != decidedKey_ || pendingSince_ >= 0.0) && rested && (lookedOnce_ || now >= nextLook_);
        if (!(force || told || due || now >= nextLook_))
            return;
        if (!look(now, d))
            return;                                      // not still yet: looked at again in kSettleSeconds
        if (decide(now, d, rested, false))
            decidedKey_ = key;
        saveManifest();
    }

    bool FolderSync::decide(double now, const Draft& d, bool rested, bool writeOnly)
    {
        // What the folder holds for the #includes, read only: host.fm (unless the program has its own) and each
        // library file an #include names that the program does not have, with what those include in turn.
        std::map<std::string, std::string> provided;
        if (findFile(d.files, "host.fm") == nullptr)
            provided["host.fm"] = std::string(Patch::hostSource());
        {
            const Sources all = withLibraryIncludes(d.files);
            for (std::size_t i = d.files.size(); i < all.size(); ++i)
                provided[all[i].name] = all[i].text;
        }

        std::vector<std::string> conditions;
        // None whose name is a draft file's but for case (a tab named Host.fm, an own Svf.fm with "svf.fm" included):
        // on the Mac's and Windows' disks the two are one file, and it is the program's.
        for (auto p = provided.begin(); p != provided.end();)
        {
            const std::string l = lower(p->first);
            const auto own = std::find_if(d.files.begin(), d.files.end(), [&](const SourceFile& f) { return lower(f.name) == l; });
            if (own == d.files.end())
            {
                ++p;
                continue;
            }
            conditions.push_back(p->first + ": the program has " + own->name + " (same name but for case)");
            p = provided.erase(p);
        }
        // A draft file whose name differs from an earlier one's by case alone: the Mac's disks tell them apart no more
        // than its project names (ProjectStore.h), so only the first is the folder's.
        std::set<std::string> skipped;
        {
            std::set<std::string> lowered;
            for (const SourceFile& f : d.files)
                if (!lowered.insert(lower(f.name)).second)
                {
                    skipped.insert(f.name);
                    conditions.push_back(f.name + ": same name but for case");
                }
        }
        std::set<std::string> names;
        for (const SourceFile& f : d.files)
            names.insert(f.name);
        for (const auto& [n, s] : listing_)
            names.insert(n);
        for (const auto& [n, h] : base_)
            names.insert(n);

        struct Adopt
        {
            std::string name;
            bool present = false;                        // in the folder (else deleted there)
            std::string text;
            uint64_t hash = 0;
        };
        std::vector<Adopt> adopt;
        std::vector<std::string> writes, removes;
        bool waiting = false;
        const auto same = [](bool ah, uint64_t a, bool bh, uint64_t b) { return ah == bh && (!ah || a == b); };

        for (const std::string& n : names)
        {
            const SourceFile* df = findFile(d.files, n);
            if (df == nullptr && (provided.count(n) > 0 || copies_.count(n) > 0))
            {
                // A read-only copy's (syncCopies), no longer a file of the draft. A provided one keeps its base until
                // syncCopies has looked: the folder's file as both last agreed on is the plugin's to write over.
                if (provided.count(n) == 0)
                    dropBase(n);
                continue;
            }
            if (skipped.count(n) > 0)
                continue;                                // a name the disk cannot hold beside another
            const bool dh = df != nullptr;
            const uint64_t dx = dh ? editorHash(df->text) : 0;
            const bool fh = listing_.count(n) > 0;
            const Seen* s = fh ? seenOf(n) : nullptr;
            if (fh && s == nullptr)
                continue;                                // unreadable just now: next time
            if (s != nullptr && !s->taken())
            {
                conditions.push_back(n + ": " + (s->large ? "over 1 MB" : kNotText) + ", not taken");
                continue;
            }
            const uint64_t fx = s != nullptr ? s->hash : 0;
            const auto b = base_.find(n);
            bool bh = b != base_.end();
            uint64_t bx = bh ? b->second : 0;
            // A read-only copy the folder holds as written, and a file of the draft's by its name now (a project with
            // its own host.fm or library file opened, LIBRARY's file typed in before a look): the copy is what both
            // last agreed on, so the draft's text is the plugin's change, written over it (writable), never a
            // conflict. The base is kept: syncCopies forgets the copy this very pass.
            if (dh && !bh && fh)
                if (const auto c = copies_.find(n); c != copies_.end() && c->second == fx)
                {
                    setBase(n, fx);
                    bh = true;
                    bx = fx;
                }
            if (same(dh, dx, fh, fx))
            {
                unmet_.erase(n);
                if (dh && (!bh || bx != dx))
                    setBase(n, dx);
                else if (!dh && bh)
                    dropBase(n);
                if (conflicts_.erase(n) > 0)
                    bump();
                if (dh && copies_.erase(n) > 0)          // a read-only copy the program now has (LIBRARY): its own
                {
                    writable(folder_ / pathOf(n));
                    manifestDirty_ = true;
                }
                continue;
            }
            if (conflicts_.count(n) > 0)
                continue;                                // held until the user chooses
            if (same(fh, fx, bh, bx))
            {
                if (!rested)
                    waiting = true;                      // the plugin's change, once the draft rests
                else
                    (dh ? writes : removes).push_back(n);
            }
            else if (same(dh, dx, bh, bx))
            {
                if (writeOnly)
                    continue;
                Adopt a;
                a.name = n;
                a.present = fh;
                if (fh)
                {
                    if (!dh && !validFileName(n))
                    {
                        conditions.push_back(n + ": not a valid name");
                        continue;
                    }
                    if (!readText(n, a.text))
                        continue;
                    a.hash = hashOf(a.text);
                }
                adopt.push_back(std::move(a));
            }
            else if (!writeOnly)
            {
                conflicts_.insert(n);           // listed as a conflict (FolderState::conflicts), not as a note
                bump();
            }
        }

        // The folder's changes, one version-guarded write of the draft.
        if (!adopt.empty())
        {
            Draft next = d;
            std::vector<bool> paired(adopt.size(), false);
            std::vector<std::string> landed;
            const auto indexOf = [&next](const std::string& name) {
                for (std::size_t i = 0; i < next.files.size(); ++i)
                    if (next.files[i].name == name)
                        return static_cast<int>(i);
                return -1;
            };
            // The tab shown stays the file it was, by its name (or its new one, below).
            std::string shown = d.active >= 0 && d.active < static_cast<int>(d.files.size())
                                    ? d.files[static_cast<std::size_t>(d.active)].name
                                    : std::string();
            for (Adopt& a : adopt)
                if (a.present && indexOf(a.name) >= 0)
                {
                    next.files[static_cast<std::size_t>(indexOf(a.name))].text = a.text;
                    landed.push_back(a.name);
                }
            for (std::size_t g = 0; g < adopt.size(); ++g)
            {
                const Adopt& gone = adopt[g];
                if (gone.present)
                    continue;
                const int at = indexOf(gone.name);
                if (at < 0)
                    continue;
                // A file deleted and one added with its text: renamed, in its place (its tab).
                const uint64_t was = editorHash(next.files[static_cast<std::size_t>(at)].text);
                bool renamed = false;
                for (std::size_t k = 0; k < adopt.size() && !renamed; ++k)
                    if (!paired[k] && adopt[k].present && indexOf(adopt[k].name) < 0 && adopt[k].hash == was)
                    {
                        next.files[static_cast<std::size_t>(at)].name = adopt[k].name;
                        if (gone.name == shown)
                            shown = adopt[k].name;
                        paired[k] = paired[g] = true;
                        landed.push_back(gone.name + " -> " + adopt[k].name);
                        renamed = true;
                    }
                if (renamed)
                    continue;
                if (at == 0)
                {
                    writes.push_back(gone.name);         // the program stays: written back
                    paired[g] = true;
                    if (twinOf(gone.name).empty())       // else not written (below)
                        note(gone.name + ": the program, written back", now);
                    continue;
                }
                next.files.erase(next.files.begin() + at);
                paired[g] = true;
                landed.push_back(gone.name + " deleted");
            }
            for (std::size_t k = 0; k < adopt.size(); ++k)
            {
                Adopt& a = adopt[k];
                if (paired[k] || !a.present || indexOf(a.name) >= 0)
                    continue;
                if (next.files.size() >= kMaxFiles)
                {
                    conditions.push_back(a.name + ": no room (" + std::to_string(kMaxFiles) + " files)");
                    a.name.clear();                      // not taken
                    continue;
                }
                next.files.push_back({ a.name, a.text });
                landed.push_back(a.name + " new");
            }
            next.active = 0;
            for (std::size_t i = 0; i < next.files.size(); ++i)
                if (next.files[i].name == shown)
                    next.active = static_cast<int>(i);
            if (next.files != d.files)
            {
                if (!plugin_.setDraftIf(d, next))
                    return false;                        // the draft moved meanwhile: decided again next pass
                for (const Adopt& a : adopt)
                {
                    if (a.name.empty())
                        continue;
                    if (a.present && findFile(next.files, a.name) != nullptr)
                        setBase(a.name, a.hash);
                    else if (!a.present && findFile(next.files, a.name) == nullptr)
                        dropBase(a.name);
                }
                manifestDirty_ = true;
                landed_ = joined(landed);
                ++landedCount_;
                bump();
                if (runOnSave_ && plugin_.run)
                    plugin_.run(next.files);
            }
        }

        // The plugin's changes: deletions first, the copies' too (a name that differs by case alone would take the new
        // file with it). A file whose base is only the manifest's is an earlier instance's work, which this draft may be
        // older than (a session opened again after a crash) or know nothing of: the folder's is kept aside before it goes.
        std::vector<std::string> kept;
        const auto keep = [&](const std::string& n) {
            if (unmet_.count(n) == 0 || listing_.count(n) == 0)
                return true;
            if (!keepFolderFileAside(n))
            {
                conditions.push_back(n + ": could not be kept in " + kConflicts + ", not written");
                return false;
            }
            unmet_.erase(n);
            kept.push_back(n);
            return true;
        };
        dropCopies(provided, d, conditions, kept);
        for (const std::string& n : removes)
        {
            if (!keep(n))
                continue;
            if (removeFile(n))
                dropBase(n);
            else
                conditions.push_back(n + ": could not be removed");   // its base kept: tried again at the next look
        }
        for (const std::string& n : writes)
            if (const SourceFile* f = findFile(d.files, n))
            {
                if (const std::string twin = twinOf(n); !twin.empty())
                {
                    conditions.push_back(n + ": the folder has " + twin + " (same name but for case), not written");
                    continue;
                }
                if (!keep(n))
                    continue;
                if (copies_.erase(n) > 0)
                    manifestDirty_ = true;               // a read-only copy the program now has: its own, writable
                if (writeFile(n, f->text, false))
                    setBase(n, editorHash(f->text));
                else
                    conditions.push_back(n + ": could not be written");
            }
        if (!kept.empty())
            note((kept.size() <= 3 ? joined(kept) : std::to_string(kept.size()) + " files") + ": the folder's kept in " + kConflicts, now);
        if (waiting && pendingSince_ < 0.0)
            pendingSince_ = now;
        else if (!waiting)
            pendingSince_ = -1.0;

        syncCopies(provided, now, conditions);
        std::sort(conditions.begin(), conditions.end());
        if (conditions != conditions_)
        {
            conditions_ = std::move(conditions);
            bump();
        }
        return true;
    }

    // Copies no #include reads any more: removed, unless changed (then the folder's own file, taken as one, or, when its
    // name is a draft file's but for case, which the disk may hold no two of, kept aside and removed).
    void FolderSync::dropCopies(const std::map<std::string, std::string>& provided, const Draft& d,
                                std::vector<std::string>& conditions, std::vector<std::string>& kept)
    {
        for (auto c = copies_.begin(); c != copies_.end();)
        {
            const std::string& n = c->first;
            if (provided.count(n) > 0)
            {
                ++c;
                continue;
            }
            if (findFile(d.files, n) == nullptr && listing_.count(n) > 0)
            {
                const Seen* s = seenOf(n);
                if (s == nullptr)
                {
                    ++c;                                 // unreadable just now: next time
                    continue;
                }
                bool goes = s->taken() && s->hash == c->second;
                if (!goes && std::any_of(d.files.begin(), d.files.end(), [&](const SourceFile& f) { return lower(f.name) == lower(n); }))
                {
                    if (!s->kept)
                    {
                        if (!keepFolderFileAside(n))
                        {
                            conditions.push_back(n + ": could not be kept in " + kConflicts + ", not removed");
                            ++c;
                            continue;
                        }
                        kept.push_back(n);
                    }
                    goes = true;
                }
                if (goes && !removeFile(n))
                {
                    conditions.push_back(n + ": could not be removed");
                    ++c;                                 // still a copy: never taken as the program's
                    continue;
                }
            }
            c = copies_.erase(c);
            manifestDirty_ = true;
        }
    }

    void FolderSync::syncCopies(const std::map<std::string, std::string>& provided, double now,
                                std::vector<std::string>& conditions)
    {
        for (const auto& [n, text] : provided)
        {
            const uint64_t h = editorHash(text);
            const bool listed = listing_.count(n) > 0;
            if (!listed && !twinOf(n).empty())
                continue;                                // the user's file, its name this one's but for case
            const Seen* s = listed ? seenOf(n) : nullptr;
            if (listed && s == nullptr)
                continue;                                // unreadable just now: next time
            if (s != nullptr && s->taken() && s->hash == h)
            {
                if (const auto c = copies_.find(n); c == copies_.end() || c->second != h)
                {
                    std::error_code ec;                  // a file of the program's that is now a copy: read only
                    fs::permissions(folder_ / pathOf(n), fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                                    fs::perm_options::remove, ec);
                    copies_[n] = h;
                    manifestDirty_ = true;
                }
                dropBase(n);
                continue;
            }
            // A file of the draft's until now (decide() kept its base for this), the folder's as both last agreed on
            // here (not a base of the manifest's alone): the plugin's to write over, quietly, as a file the plugin
            // deletes is removed.
            const auto b = base_.find(n);
            const bool agreed = b != base_.end() && unmet_.count(n) == 0 && s != nullptr && s->taken() && s->hash == b->second;
            if (s != nullptr && !agreed && !s->kept)
            {
                // A copy changed in the folder (made writable and saved), a file of the plugin's name the user put
                // there, or a save of a draft file's not taken before it became a copy: kept aside whole, and the copy
                // written again; never written over unkept.
                if (!keepFolderFileAside(n))
                {
                    conditions.push_back(n + ": could not be kept in " + kConflicts + ", not written");
                    continue;
                }
                note(n + (n == "host.fm" ? ": read only, written again" : ": library copy, written again"), now);
            }
            if (writeFile(n, text, true))
            {
                copies_[n] = h;
                dropBase(n);
                manifestDirty_ = true;
            }
            else
                conditions.push_back(n + ": could not be written");
        }
    }

    // ---- a conflict settled ------------------------------------------------------------------------------------------

    bool FolderSync::resolve(const std::string& file, bool keepPlugin, double now, std::string& why)
    {
        if (!on_ || conflicts_.count(file) == 0)
        {
            why = file + " is in no conflict";
            return false;
        }
        const bool away = lockFd_ < 0;
        if (relock(why) != Lock::mine)                   // away with its disk, or another instance's by now
            return false;
        if (away)                                        // what it holds now, nobody has looked at
        {
            why = "the folder has just come back: choose again";
            return false;
        }
        const Draft d = plugin_.draft();
        const SourceFile* df = findFile(d.files, file);
        const fs::path path = folder_ / pathOf(file);
        std::string raw;
        bool large = false;
        const bool fh = readAll(path, raw, kMaxBytes, large);
        // A file there that cannot be read (over 1 MB, unreadable) is no deletion: never taken, never written over unkept.
        std::error_code ec;
        const bool there = fh || fs::exists(path, ec) || ec;
        if (keepPlugin)
        {
            if (there && !keepFolderFileAside(file))
            {
                why = "could not keep the folder's " + file + " in " + kConflicts;
                return false;
            }
            if (df != nullptr)
            {
                if (!writeFile(file, df->text, false))
                {
                    why = "could not write " + file;
                    return false;
                }
                setBase(file, editorHash(df->text));
            }
            else
            {
                if (!removeFile(file))
                {
                    why = "could not remove " + file;
                    return false;
                }
                dropBase(file);
            }
            note(file + ": kept the plugin's", now);
        }
        else
        {
            if (there && (!fh || holdsNul(raw)))
            {
                why = file + " in the folder "
                    + (fh ? std::string("is ") + kNotText : large ? "is over 1 MB: too large to take" : "could not be read");
                return false;
            }
            Draft next = d;
            const auto at = std::find_if(next.files.begin(), next.files.end(), [&](const SourceFile& f) { return f.name == file; });
            if (fh)
            {
                const std::string text = editorText(raw);
                if (at != next.files.end())
                    at->text = text;
                else if (next.files.size() >= kMaxFiles)
                {
                    why = "no room for " + file + " (" + std::to_string(kMaxFiles) + " files at most)";
                    return false;
                }
                else
                    next.files.push_back({ file, text });
            }
            else if (at != next.files.end())
            {
                if (at == next.files.begin())
                {
                    why = file + " is the program: rename or delete it in the plugin";
                    return false;
                }
                next.files.erase(at);
                next.active = std::clamp(next.active, 0, static_cast<int>(next.files.size()) - 1);
            }
            if (df != nullptr && !keepAside(file, df->text, "plugin"))
            {
                why = "could not keep the plugin's " + file + " in " + kConflicts;
                return false;
            }
            if (!plugin_.setDraftIf(d, next))
            {
                why = "the files changed meanwhile: try again";
                return false;
            }
            if (fh)
                setBase(file, editorHash(raw));
            else
                dropBase(file);
            landed_ = file;
            ++landedCount_;
            if (runOnSave_ && plugin_.run)
                plugin_.run(next.files);
            note(file + ": kept the folder's", now);
        }
        conflicts_.erase(file);
        manifestDirty_ = true;
        saveManifest();
        bump();
        return true;
    }

    FolderState FolderSync::state(const std::string& shownPath) const
    {
        FolderState s;
        s.on = on_;
        s.name = name_;
        s.path = shownPath;
        s.runOnSave = runOnSave_;
        s.watching = watching();
        s.conflicts.assign(conflicts_.begin(), conflicts_.end());
        for (const Event& e : events_)
            s.notes.push_back(e.text);
        for (const std::string& c : conditions_)
            s.notes.push_back(c);
        s.landed = landed_;
        s.landedCount = landedCount_;
        s.error = error_;
        return s;
    }
}
