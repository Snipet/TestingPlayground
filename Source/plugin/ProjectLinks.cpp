// Source/plugin/ProjectLinks.cpp: ProjectStore.h's links to git remotes (package 05): the folder's .git-links.json.
#include "plugin/ProjectStore.h"

#include "plugin/FileReplace.h"
#include "plugin/Json.h"
#include "text/JuceText.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <atomic>
#include <mutex>
#include <optional>

namespace playground::projectstore
{
    namespace
    {
        constexpr const char* kLinksFormat = "funk-playground-git-links";

        struct LinksFile
        {
            std::string git;
            std::vector<Link> links;
        };

        // The file as last read or written (its path and its look), so links() reads it only when it changed; one writer at
        // a time in this process.
        std::mutex linksMutex;
        std::string cachedPath;
        files::Look cachedLook;
        LinksFile cached;
        std::atomic<uint64_t> revision{ 1 };

        juce::String str(const std::string& s) { return juceText(s); }

        void fail(std::string* why, const std::string& text)
        {
            if (why != nullptr)
                *why = text;
        }

        juce::File linksFile() { return directory().getChildFile(kLinksFile); }

        std::string unreadWords() { return "cannot read " + linksFile().getFullPathName().toStdString() + " now: try again"; }

        // One writer among the processes that share the folder too: the file is read, changed and written under this lock,
        // taken before linksMutex, so that the message thread's reads never wait for another process. Waited for `waitMs` at
        // most; a folder that has none is written as if this process were alone.
        class Writing
        {
        public:
            explicit Writing(int waitMs) : lock_(files::pathOf(directory().getChildFile(kLinksLockFile).getFullPathName().toStdString()), waitMs) {}
            bool busy(std::string* why) const
            {
                if (lock_.busy())
                    fail(why, "another copy of the plugin is writing in the projects' folder: try again");
                return lock_.busy();
            }
            bool held() const noexcept { return lock_.held(); }

        private:
            files::FileLock lock_;
        };
        constexpr int kPressWaitMs = 2000;               // what a press did is worth waiting for: on git's thread

        // A working folder's name: one part, no link out of the Git folder.
        bool validFolder(const std::string& f)
        {
            return !f.empty() && f.size() <= 120 && f.front() != '.' && f.find_first_of("/\\:") == std::string::npos;
        }

        juce::var stringsVar(const std::vector<std::string>& v)
        {
            juce::Array<juce::var> a;
            for (const std::string& s : v)
                a.add(str(s));
            return a;
        }

        LinksFile parse(const juce::var& root)
        {
            LinksFile out;
            if (!root.isObject() || root["format"].toString() != kLinksFormat)
                return out;
            out.git = root["git"].toString().toStdString();
            if (const juce::Array<juce::var>* a = root["links"].getArray())
                for (const juce::var& v : *a)
                {
                    Link l;
                    l.id = v["id"].toString().toStdString();
                    l.folder = v["folder"].toString().toStdString();
                    l.remote = v["remote"].toString().toStdString();
                    l.branch = v["branch"].toString().toStdString();
                    l.committed = static_cast<int>(v["committed"]);
                    l.commit = v["commit"].toString().toStdString();
                    l.syncedMs = static_cast<juce::int64>(v["syncedMs"]);
                    l.ahead = v.hasProperty("ahead") ? static_cast<int>(v["ahead"]) : -1;
                    l.behind = v.hasProperty("behind") ? static_cast<int>(v["behind"]) : -1;
                    l.checkedMs = static_cast<juce::int64>(v["checkedMs"]);
                    if (const juce::Array<juce::var>* w = v["written"].getArray())
                        for (const juce::var& s : *w)
                            l.written.push_back(s.toString().toStdString());
                    if (const juce::Array<juce::var>* r = v["recent"].getArray())
                        for (const juce::var& c : *r)
                            if (l.recent.size() < kRecentCommits)
                                l.recent.push_back({ c["sha"].toString().toStdString(), c["subject"].toString().toStdString(),
                                                     static_cast<juce::int64>(c["ms"]) });
                    l.theirs = v["theirs"].toString().toStdString();
                    if (const juce::Array<juce::var>* u = v["uncommitted"].getArray())
                        for (const juce::var& f : *u)
                            l.uncommitted.push_back({ f["path"].toString().toStdString(), f["hash"].toString().toStdString() });
                    if (!validProjectId(l.id) || !validFolder(l.folder) || l.branch.empty()
                        || std::any_of(out.links.begin(), out.links.end(), [&](const Link& o) { return o.id == l.id; }))
                        continue;
                    out.links.push_back(std::move(l));
                }
            return out;
        }

        juce::var varOf(const LinksFile& f)
        {
            auto* root = new juce::DynamicObject();
            root->setProperty("format", kLinksFormat);
            root->setProperty("version", 1);
            if (!f.git.empty())
                root->setProperty("git", str(f.git));
            juce::Array<juce::var> links;
            for (const Link& l : f.links)
            {
                auto* o = new juce::DynamicObject();
                o->setProperty("id", str(l.id));
                o->setProperty("folder", str(l.folder));
                o->setProperty("remote", str(l.remote));
                o->setProperty("branch", str(l.branch));
                o->setProperty("committed", l.committed);
                o->setProperty("commit", str(l.commit));
                o->setProperty("syncedMs", static_cast<juce::int64>(l.syncedMs));
                o->setProperty("ahead", l.ahead);
                o->setProperty("behind", l.behind);
                o->setProperty("checkedMs", static_cast<juce::int64>(l.checkedMs));
                o->setProperty("written", stringsVar(l.written));
                juce::Array<juce::var> recent;
                for (const LinkCommit& c : l.recent)
                {
                    auto* r = new juce::DynamicObject();
                    r->setProperty("sha", str(c.sha));
                    r->setProperty("subject", str(c.subject));
                    r->setProperty("ms", static_cast<juce::int64>(c.ms));
                    recent.add(juce::var(r));
                }
                o->setProperty("recent", recent);
                if (!l.theirs.empty())
                    o->setProperty("theirs", str(l.theirs));
                if (!l.uncommitted.empty())
                {
                    juce::Array<juce::var> files;
                    for (const LinkFile& w : l.uncommitted)
                    {
                        auto* u = new juce::DynamicObject();
                        u->setProperty("path", str(w.path));
                        u->setProperty("hash", str(w.hash));
                        files.add(juce::var(u));
                    }
                    o->setProperty("uncommitted", files);
                }
                links.add(juce::var(o));
            }
            root->setProperty("links", links);
            return juce::var(root);
        }

        // The file as it is now (the caller holds linksMutex). `unread` set when it is there and cannot be read now
        // (FileReplace.h's missing()): what was last read stands, the file is read again at the next call, and nothing
        // may be written over it (every link is in it).
        LinksFile readLocked(bool* unread = nullptr)
        {
            const std::string path = linksFile().getFullPathName().toStdString();
            const files::Look look = files::lookAt(files::pathOf(path));
            if (cachedPath == path && cachedLook == look)
                return cached;
            LinksFile read;
            if (look.there && look.size < 4 * 1024 * 1024)
            {
                const std::optional<std::string> text = files::readWhole(files::pathOf(path));
                if (!text && !files::missing(files::pathOf(path)))
                {
                    if (unread != nullptr)
                        *unread = true;
                    return cachedPath == path ? cached : LinksFile();
                }
                read = parse(json::parse(str(text.value_or(std::string()))));
            }
            cachedPath = path;
            cachedLook = look;
            cached = read;
            revision.fetch_add(1, std::memory_order_acq_rel);
            return read;
        }

        bool writeLocked(LinksFile f, const Writing& writing, std::string* why)
        {
            for (Link& l : f.links)
                if (l.recent.size() > kRecentCommits)
                    l.recent.resize(kRecentCommits);
            const juce::File target = linksFile();
            if (writing.held())
                files::removeLeft(files::pathOf(directory().getFullPathName().toStdString()), kLinksFile);
            std::string json = juce::JSON::toString(varOf(f)).toStdString();
            std::erase(json, '\r');                      // JUCE's line ends: LF alone
            // FileReplace.h: written whole or not at all, a reader on Windows (another instance's look) waited out.
            if (!files::write(files::pathOf(target.getFullPathName().toStdString()), json))
            {
                fail(why, "cannot write " + target.getFullPathName().toStdString());
                return false;
            }
            cachedPath = target.getFullPathName().toStdString();
            cachedLook = files::lookAt(files::pathOf(cachedPath));
            cached = std::move(f);
            revision.fetch_add(1, std::memory_order_acq_rel);
            return true;
        }

        // The links as the file has them now, changed by `change` (false: nothing to write) and written again, whole.
        template <typename Change>
        bool update(int waitMs, std::string* why, Change&& change)
        {
            const Writing writing(waitMs);
            if (writing.busy(why))
                return false;
            const std::lock_guard<std::mutex> lock(linksMutex);
            bool unread = false;
            LinksFile f = readLocked(&unread);
            if (unread)
            {
                fail(why, unreadWords());
                return false;
            }
            return !change(f) || writeLocked(std::move(f), writing, why);
        }

        std::vector<Link>::iterator find(LinksFile& f, std::string_view id)
        {
            return std::find_if(f.links.begin(), f.links.end(), [&](const Link& l) { return l.id == id; });
        }
    }

    juce::File gitFolder() { return directory().getChildFile(kGitFolderName); }

    std::vector<Link> links()
    {
        const std::lock_guard<std::mutex> lock(linksMutex);
        return readLocked().links;
    }

    std::optional<Link> linkOf(std::string_view id)
    {
        if (id.empty())
            return std::nullopt;
        const std::lock_guard<std::mutex> lock(linksMutex);
        for (const Link& l : readLocked().links)
            if (l.id == id)
                return l;
        return std::nullopt;
    }

    bool setLink(const Link& link, std::string* why)
    {
        if (!validProjectId(link.id) || !validFolder(link.folder) || link.branch.empty())
        {
            fail(why, "a link needs a project's id, a folder and a branch");
            return false;
        }
        const juce::File dir = directory();
        if (!dir.isDirectory() && !dir.createDirectory())
        {
            fail(why, "cannot make the folder " + dir.getFullPathName().toStdString());
            return false;
        }
        return update(kPressWaitMs, why, [&](LinksFile& f) {
            const auto it = find(f, link.id);
            if (it == f.links.end())
                f.links.push_back(link);
            else if (*it == link)
                return false;
            else
                *it = link;
            return true;
        });
    }

    bool updateLink(const Link& link, std::string* why)
    {
        return update(kPressWaitMs, why, [&](LinksFile& f) {
            const auto it = find(f, link.id);
            if (it == f.links.end() || it->folder != link.folder || it->remote != link.remote || it->branch != link.branch || *it == link)
                return false;
            *it = link;
            return true;
        });
    }

    bool removeLink(std::string_view id, std::string* why)
    {
        return update(files::kWaitMs, why, [&](LinksFile& f) {
            const auto it = find(f, id);
            if (it == f.links.end())
                return false;
            f.links.erase(it);
            return true;
        });
    }

    uint64_t linksRevision()
    {
        const std::lock_guard<std::mutex> lock(linksMutex);
        readLocked();
        return revision.load(std::memory_order_acquire);
    }

    std::string legacyGitPath()
    {
        const std::lock_guard<std::mutex> lock(linksMutex);
        return readLocked().git;
    }

    void dropLegacyGitPath()
    {
        if (legacyGitPath().empty())
            return;
        (void)update(0, nullptr, [](LinksFile& f) {      // held by another process now: at the next look
            const bool there = !f.git.empty();
            f.git.clear();                               // taken over by plugin/GitRecord.h: one truth
            return there;
        });
    }
}
