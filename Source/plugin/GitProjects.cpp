// Source/plugin/GitProjects.cpp: see GitProjects.h.
#include "plugin/GitProjects.h"

#include "plugin/FileReplace.h"

#include "plugin/ChatAgent.h"
#include "plugin/EditorPort.h"
#include "plugin/ProjectTree.h"
#include "text/JuceText.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <random>
#include <string_view>
#include <system_error>

namespace playground::gitprojects
{
    namespace fs = std::filesystem;

    namespace
    {
        constexpr const char* kRemote = "origin";
        constexpr const char* kTrailer = "Playground-Version";
        // How the notes of the versions that settle two sides begin: this code's alone.
        constexpr const char* kTheirs = "Theirs, ";
        constexpr const char* kTook = "Took theirs, ";
        constexpr const char* kMine = "Mine, kept over ";
        constexpr const char* kThere = "From the working folder, ";

        bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

        bool isLink(const fs::path& p)
        {
            std::error_code ec;
            return fs::is_symlink(fs::symlink_status(p, ec));
        }

        bool present(const fs::path& p)
        {
            std::error_code ec;
            return fs::exists(fs::symlink_status(p, ec));
        }

        std::string plural(int n, const char* one, const char* many)
        {
            return std::to_string(n) + " " + (n == 1 ? one : many);
        }

        std::string sha7(const std::string& sha) { return sha.substr(0, 7); }

        int64_t now() { return juce::Time::currentTimeMillis(); }

        git::Context contextOf(const Env& env, const std::string& folder)
        {
            git::Context c;
            c.git = env.git;
            c.folder = folder;
            c.cancel = env.cancel;
            c.allowFile = env.allowFile;
            c.networkMs = env.networkMs;
            c.localMs = env.localMs;
            c.outLimit = assets::kMaxFileBytes + 1;    // a sample's bytes, read through git show
            return c;
        }

        void say(const Env& env, const std::string& words)
        {
            if (env.doing)
                env.doing(words);
        }

        bool cancelled(const Env& env) { return env.cancel != nullptr && env.cancel->load(); }

        Outcome failed(const std::string& words)
        {
            Outcome o;
            o.words = words;
            return o;
        }

        Outcome stopped()
        {
            Outcome o;
            o.cancelled = true;
            o.words = "Cancelled.";
            return o;
        }

        // A git failure in words: git's own, and what may help.
        Outcome gitFailed(const Env& env, const git::Outcome& g, const std::string& lead = {})
        {
            if (g.ended == run::Ended::cancelled || cancelled(env))
                return stopped();
            Outcome o;
            // Git that did not start (its words begin "git ..."), not a refusal of this code's before any git ran.
            const bool notStarted = g.ended == run::Ended::notStarted && g.why.rfind("git ", 0) == 0;
            o.words = (lead.empty() ? std::string() : lead + "\n") + g.why + advice(g.why, notStarted);
            return o;
        }

        // <projects>/Git, made when missing; refused when it is a link or no folder.
        bool gitRoot(fs::path& root, std::string& why)
        {
            root = files::pathOf(projectstore::gitFolder().getFullPathName().toStdString());
            std::error_code ec;
            if (isLink(root))
            {
                why = files::utf8Of(root) + " is a link: the working folders go only into a real folder there. Nothing was made.";
                return false;
            }
            if (present(root) && !fs::is_directory(root, ec))
            {
                why = files::utf8Of(root) + " is not a folder. Nothing was made.";
                return false;
            }
            fs::create_directories(root, ec);
            if (!fs::is_directory(root, ec))
            {
                why = "cannot make the folder " + files::utf8Of(root);
                return false;
            }
            return true;
        }

        // A folder of `base`'s name under root that was not there, made by this call: "<base>", "<base>-2", ...
        bool freshFolder(const fs::path& root, const std::string& base, fs::path& made)
        {
            for (int k = 1; k < 1000; ++k)
            {
                const fs::path p = root / files::pathOf(k == 1 ? base : base + "-" + std::to_string(k));
                if (present(p))
                    continue;
                std::error_code ec;
                if (fs::create_directory(p, ec) && !ec)
                {
                    made = p;
                    return true;
                }
            }
            return false;
        }

        // A folder this very call made, gone again (never one that was there before, never through a link).
        void removeMade(const fs::path& made)
        {
            std::error_code ec;
            if (made.empty() || isLink(made) || !fs::is_directory(made, ec))
                return;
            fs::remove_all(made, ec);
        }

        std::string folderBase(const std::string& name, const std::string& id)
        {
            std::string base;
            for (const char ch : ownName(name))
                base += (ch == '/' || ch == '\\' || ch == ':' || static_cast<unsigned char>(ch) < 0x20) ? '-' : ch;
            while (!base.empty() && (base.front() == '.' || base.front() == ' '))
                base.erase(base.begin());
            if (base.empty())
                base = "Project";
            return offDevice(base + "-" + id.substr(0, 8));
        }

        // What works when the working folder cannot be made again: every version kept is in the project.
        constexpr const char* kStartAgain = "Your versions are in the project: Disconnect, then Connect to an empty repository. Add from "
                                            "Git makes another project of what the remote has.";

        // The working folder of a project's link, checked: a real folder holding a repository.
        bool workingFolder(const projectstore::Link& link, fs::path& folder, std::string& why)
        {
            const fs::path root = files::pathOf(projectstore::gitFolder().getFullPathName().toStdString());
            folder = root / files::pathOf(link.folder);
            std::error_code ec;
            if (isLink(root) || isLink(folder) || !fs::is_directory(folder, ec) || !present(folder / ".git"))
            {
                why = "The working folder " + files::utf8Of(folder)
                    + " is gone, or is a link, or holds no repository. "
                    + (link.theirs.empty() ? "With nothing of its name there, Pull makes it again from the remote." : kStartAgain);
                return false;
            }
            return true;
        }

        struct Linked
        {
            projectstore::Project project;
            projectstore::Link link;
            fs::path folder;
            bool madeAgain = false;                      // the folder was gone, and this press cloned it again
            // What was committed in the folder, taken in as this press began (takeCommits): its words, the version it is
            // (0: none of its own), and whether two sides apart were settled by it with yours, saved since, on top.
            std::string settled;
            int settledVersion = 0;
            bool mineOnTop = false;
        };

        // The project and its link.
        bool linkOfProject(const std::string& name, Linked& out, std::string& why)
        {
            if (isFactoryName(name))
            {
                why = "A factory project is not linked to git: save your own copy, and link that.";
                return false;
            }
            std::optional<projectstore::Project> p = projectstore::load(name, &why);
            if (!p)
                return false;
            // idOf, never the id as the file has it: a copy made in the file manager has the original's until it is given one
            // of its own (here), and is not the project that is linked.
            const std::string id = projectstore::idOf(*p, &why);
            if (id.empty())
                return false;
            const std::optional<projectstore::Link> l = projectstore::linkOf(id);
            if (!l)
            {
                why = "\"" + ownName(name) + "\" is not linked to a git repository.";
                return false;
            }
            out.project = std::move(*p);
            out.link = *l;
            return true;
        }

        bool linkedProject(const std::string& name, Linked& out, std::string& why)
        {
            return linkOfProject(name, out, why) && workingFolder(out.link, out.folder, why);
        }

        // The working folder of a link that is gone (tidied away) made again: the remote cloned under its name, on the link's
        // branch, at the link's commit, so that the press goes on as if it had never gone. Only when nothing of the name is
        // there, and only when the remote has that commit: one that never reached it went with the folder, and what the
        // link says is committed would be passed over (so it is with two sides apart, which are not looked at). True when
        // there is nothing to do or it is made; false with `out`, and nothing left of what this call made.
        bool folderAgain(const Env& env, Linked& k, Outcome& out)
        {
            fs::path root;
            std::string why;
            const std::string folder = folderOf(k.link), where = shortRemote(k.link.remote);
            const fs::path made = files::pathOf(folder);
            if (k.link.commit.empty() || !k.link.theirs.empty() || present(made))
                return true;                             // workingFolder says what is there
            const std::string gone = "The working folder " + folder + " is gone";
            if (!gitRoot(root, why))
            {
                out = failed(gone + ", and was not made again: " + why);
                return false;
            }
            std::error_code ec;
            if (!fs::create_directory(made, ec) || ec)
                return true;
            const auto undo = [&](Outcome o) {
                removeMade(made);
                out = std::move(o);
                return false;
            };
            say(env, "The working folder is gone: cloning " + where + " again...");
            git::Context c = contextOf(env, folder);
            if (const git::Outcome g = git::clone(c, k.link.remote, folder, k.link.branch); !g.ok)
                return undo(gitFailed(env, g, gone + ", and could not be made again from " + where + ":"));
            const bool has = git::isAncestor(c, k.link.commit, "HEAD");
            git::Outcome back;
            back.ok = true;
            if (has && git::resolve(c, "HEAD") != k.link.commit)
                back = git::call(c, { "reset", "-q", "--hard", k.link.commit });
            if (cancelled(env))
                return undo(stopped());
            if (!has)
                return undo(failed(gone + ", and with it a commit " + where + " has not (" + sha7(k.link.commit)
                                   + "). " + kStartAgain));
            if (!back.ok)
                return undo(gitFailed(env, back, gone + ", and could not be made again from " + where + ":"));
            k.madeAgain = true;
            return true;
        }

        void recentOf(git::Context c, projectstore::Link& link)
        {
            c.cancel = nullptr;                          // what was done is shown, whatever is cancelled next
            std::vector<git::Commit> commits;
            if (git::log(c, static_cast<int>(projectstore::kRecentCommits), commits).ok)
            {
                link.recent.clear();
                for (const git::Commit& k : commits)
                    link.recent.push_back({ k.sha, k.subject, k.timeMs });
            }
        }

        std::string trackingRef(const std::string& branch) { return std::string("refs/remotes/") + kRemote + "/" + branch; }

        projecttree::Getter commitGetter(const git::Context& c, const std::string& rev)
        {
            return [c, rev](const std::string& path, std::string* why) -> std::optional<std::string> {
                std::string bytes;
                const git::Outcome o = git::show(c, rev, path, bytes);
                if (!o.ok)
                {
                    if (why != nullptr)
                        *why = o.why;
                    return std::nullopt;
                }
                return bytes;
            };
        }

        int64_t commitTime(const git::Context& c, const std::string& rev)
        {
            std::vector<git::Commit> one;
            return git::log(c, 1, one, rev).ok && !one.empty() ? one.front().timeMs : 0;
        }

        std::string listed(const std::vector<std::string>& names)
        {
            std::string out;
            for (std::size_t i = 0; i < names.size() && i < 4; ++i)
                out += (i == 0 ? "" : ", ") + names[i];
            if (names.size() > 4)
                out += " and " + std::to_string(names.size() - 4) + " more";
            return out;
        }

        // A version saved to settle two sides, by its note.
        bool settles(const projectstore::Version& v)
        {
            for (const char* lead : { kTheirs, kTook, kMine, kThere })
                if (v.note.rfind(lead, 0) == 0)
                    return true;
            return false;
        }

        // The project's versions still to commit, oldest first: those newer than the link's last commit. While two sides
        // are apart, what a press cut off before its commit saved to settle them is none of yours to commit.
        std::vector<const projectstore::Version*> uncommitted(const projectstore::Project& p, const projectstore::Link& link)
        {
            std::vector<const projectstore::Version*> out;
            for (const projectstore::Version& v : p.versions)
                if (v.number > link.committed && (link.theirs.empty() || !settles(v)))
                    out.push_back(&v);
            return out;
        }

        // Whether `bytes` are what version `v` has as its file `path` (its name case aside).
        bool keepsFile(const projectstore::Project& p, const projectstore::Version& v, const std::string& path, const std::string& bytes)
        {
            std::vector<projecttree::File> files;
            return projecttree::render(p, v, files) && std::any_of(files.begin(), files.end(), [&](const projecttree::File& f) {
                return projectstore::sameName(f.path, path) && f.bytes == bytes;
            });
        }

        // What stands in `folder` where `path` needs a folder ("samples" for samples/kick.wav): a file or a link, or "".
        std::string fileOnWay(const std::string& folder, const std::string& path)
        {
            for (std::size_t slash = path.find('/'); slash != std::string::npos; slash = path.find('/', slash + 1))
            {
                std::error_code ec;
                const fs::file_status there = fs::symlink_status(files::pathOf(folder) / files::pathOf(path.substr(0, slash)), ec);
                if (!fs::is_directory(there))
                    return fs::exists(there) ? path.substr(0, slash) : std::string();    // nothing there: nor below it
            }
            return {};
        }

        // Whether the files these versions would write over or remove in the working folder hold no work of the user's:
        // none changed or made there since its last commit, but for what a version to commit has as it is (the folder may
        // be FolderSync's too), what the plugin wrote for a commit that failed, and, where the user's ignore rules cover it
        // (a build before the adds by name wrote it and no commit took it), what a kept version has. Nor may a file of theirs
        // stand where a version needs a folder. Names are compared case aside with their bytes: a disk that ignores case gives
        // the file of the new spelling for the old one. False with `why`, or git's failure.
        bool folderIsOurs(const git::Context& c, const projectstore::Project& p, const projectstore::Link& link,
                          const std::vector<const projectstore::Version*>& todo, std::string& why, git::Outcome& failure)
        {
            std::vector<std::string> paths = link.written, differ, ignored, edited, foreign;
            for (const projectstore::Version* v : todo)
                for (const std::string& path : projecttree::filesOf(*v))
                {
                    if (std::find(paths.begin(), paths.end(), path) == paths.end())
                        paths.push_back(path);
                    if (const std::string file = fileOnWay(c.folder, path);
                        !file.empty() && std::find(foreign.begin(), foreign.end(), file) == foreign.end())
                        foreign.push_back(file);
                }
            failure = git::changed(c, paths, differ, &ignored);
            if (!failure.ok)
                return false;
            std::sort(differ.begin(), differ.end());     // one out of the index and there still is listed twice
            differ.erase(std::unique(differ.begin(), differ.end()), differ.end());
            const projecttree::Getter there = projecttree::folderGetter(c.folder);
            for (const std::string& path : differ)
            {
                std::error_code ec;
                if (!fs::is_regular_file(fs::symlink_status(files::pathOf(c.folder) / files::pathOf(path), ec)))
                    continue;                            // gone: nothing to lose (a link: the write refuses it)
                const std::optional<std::string> bytes = there(path, nullptr);
                const std::string hash = bytes ? assets::hashOf(*bytes) : std::string();
                const auto noted = [&](const projectstore::LinkFile& f) { return projectstore::sameName(f.path, path); };
                const auto asIn = [&](const projectstore::Version& v) { return keepsFile(p, v, path, *bytes); };
                std::string committed;
                bool ours = bytes && std::any_of(link.uncommitted.begin(), link.uncommitted.end(),
                                                 [&](const projectstore::LinkFile& f) { return noted(f) && f.hash == hash; });
                ours = ours || (bytes && git::show(c, "HEAD", path, committed).ok && committed == *bytes);   // its mode alone
                ours = ours || (bytes && std::any_of(todo.begin(), todo.end(), [&](const projectstore::Version* v) { return asIn(*v); }));
                if (!ours && bytes && std::find(ignored.begin(), ignored.end(), path) != ignored.end())
                    ours = std::any_of(p.versions.rbegin(), p.versions.rend(), asIn);
                if (ours)
                    continue;
                const bool wrote = std::find(link.written.begin(), link.written.end(), path) != link.written.end()
                                || std::any_of(link.uncommitted.begin(), link.uncommitted.end(), noted);
                (wrote ? edited : foreign).push_back(path);
            }
            if (!edited.empty())
                why = listed(edited) + (edited.size() == 1 ? " was" : " were") + " changed in the working folder and not committed: commit or undo "
                    + (edited.size() == 1 ? "it" : "them") + " there first";
            if (!foreign.empty())
                why += (why.empty() ? "" : "; ") + listed(foreign) + (foreign.size() == 1 ? " is" : " are")
                     + " in the working folder already and not this project's: move or rename " + (foreign.size() == 1 ? "it" : "them") + " there first";
            return edited.empty() && foreign.empty();
        }

        // `paths` (or pathspecs) out of the index, the folder's files left.
        git::Outcome unstage(const git::Context& c, const std::vector<std::string>& paths)
        {
            std::vector<std::string> args{ "rm", "-q", "-f", "--cached", "--ignore-unmatch", "--" };
            args.insert(args.end(), paths.begin(), paths.end());
            return git::call(c, args);
        }

        // The project's versions still to commit, written and committed, oldest first; the link brought up to date after
        // each (so a failure later commits none twice). Nothing written when the folder holds work of the user's.
        bool commitNew(const Env& env, const git::Context& c, const projectstore::Project& p, projectstore::Link& link, int& made,
                       std::string& why, git::Outcome& failure)
        {
            made = 0;
            const std::vector<const projectstore::Version*> todo = uncommitted(p, link);
            if (!todo.empty() && !link.commit.empty())   // not in Connect's own new folder
            {
                if (!folderIsOurs(c, p, link, todo, why, failure))
                    return false;
                failure = unstage(c, git::systemFiles());   // one an earlier commit took: Finder's, never the project's
                if (!failure.ok)
                    return false;
            }
            for (std::size_t i = 0; i < todo.size(); ++i)
            {
                const projectstore::Version& v = *todo[i];
                if (cancelled(env))
                {
                    failure.ok = false;
                    failure.ended = run::Ended::cancelled;
                    failure.why = "cancelled";
                    return false;
                }
                say(env, "Committing version " + std::to_string(v.number) + " (" + std::to_string(i + 1) + " of "
                             + std::to_string(todo.size()) + ")...");
                // What this version wrote stays in the folder when its commit fails: noted, so that the next press knows it.
                const auto notCommitted = [&] {
                    std::vector<projecttree::File> files;
                    if (projecttree::render(p, v, files))
                    {
                        link.uncommitted.clear();
                        for (const projecttree::File& f : files)
                            link.uncommitted.push_back({ f.path, assets::hashOf(f.bytes) });
                    }
                    return false;
                };
                std::vector<std::string> written;
                if (!projecttree::write(p, v, c.folder, link.written, written, &why))
                    return notCommitted();
                // A file renamed in case alone: where the disk ignores case git's index would keep the old name, and the
                // commit would hold no file of the name its project.json gives.
                std::vector<std::string> respelled;
                for (const std::string& old : link.written)
                    if (std::any_of(written.begin(), written.end(),
                                    [&](const std::string& w) { return w != old && projectstore::sameName(w, old); }))
                        respelled.push_back(old);
                if (!respelled.empty())
                    failure = unstage(c, respelled);
                if (!failure.ok)
                    return notCommitted();
                std::string sha;
                const std::string message = "Version " + std::to_string(v.number) + (v.note.empty() ? std::string() : ": " + v.note);
                std::vector<std::string> named = written;
                named.insert(named.end(), { projecttree::kReadme, projecttree::kAttributes });
                failure = git::commitAll(c, message, v.savedMs, { { kTrailer, std::to_string(v.number) } }, &sha, true, named);
                if (!failure.ok)
                    return notCommitted();
                link.written = std::move(written);
                link.uncommitted.clear();
                link.committed = v.number;
                link.commit = sha;
                ++made;
            }
            return true;
        }

        // commitNew for a linked project: the link kept as far as it went (what was committed stays committed, whatever
        // comes next). False with `out`, its words after `lead`.
        bool commitPending(const Env& env, const git::Context& c, Linked& k, const std::string& lead, int& made, Outcome& out)
        {
            std::string why;
            git::Outcome g;
            g.ok = true;
            const bool committed = commitNew(env, c, k.project, k.link, made, why, g);
            if (made > 0 || !committed)
                projectstore::updateLink(k.link);
            if (!committed)
                out = !g.ok || cancelled(env) ? gitFailed(env, g, lead) : failed(lead + " " + why + ".");
            return committed;
        }

        std::vector<int> numbersOf(const projectstore::Project& p)
        {
            std::vector<int> out;
            for (const projectstore::Version& v : p.versions)
                out.push_back(v.number);
            return out;
        }

        // The project read again: git took its time, and the user may have saved a version meanwhile.
        bool refresh(Linked& k, std::string& why)
        {
            std::optional<projectstore::Project> p = projectstore::load(k.project.name, &why);
            if (p)
                k.project = std::move(*p);
            return p.has_value();
        }

        // The number to keep as the last committed once a pull or a merge was saved as version `saved`: that one, unless
        // the user saved another meanwhile. That one is in no commit, so it stays to push rather than be passed over.
        int committedAt(const Linked& k, int saved)
        {
            if (saved > k.link.committed + 1)
                if (const std::optional<projectstore::Project> p = projectstore::load(k.project.name))
                    for (const projectstore::Version& v : p->versions)
                        if (v.number > k.link.committed && v.number < saved && !settles(v))
                            return k.link.committed;
            return saved;
        }

        // The working folder, HEAD and the index fast-forwarded to `commit`. Never cut short: ended partway, git leaves the
        // files it had begun to write, and stops at them each time after. It is a local step of seconds, so Cancel and the
        // plugin closing wait for it.
        git::Outcome moveFolder(const git::Context& c, const std::string& commit)
        {
            git::Context whole = c;
            whole.cancel = nullptr;
            whole.localMs = std::max(c.localMs, c.networkMs);
            // A system's file that an earlier commit took (Finder's .DS_Store), changed since: as committed again, or git
            // would not move over it.
            std::vector<std::string> list{ "ls-files", "-z", "-m", "--" };
            list.insert(list.end(), git::systemFiles().begin(), git::systemFiles().end());
            if (const git::Outcome changed = git::call(whole, list); changed.ok && !changed.out.empty())
            {
                std::vector<std::string> back{ "checkout", "-q", "--" };
                for (std::size_t at = 0; at < changed.out.size();)
                {
                    const std::size_t end = std::min(changed.out.find('\0', at), changed.out.size());
                    back.push_back(changed.out.substr(at, end - at));
                    at = end + 1;
                }
                (void)git::call(whole, back);            // failed: the move says what stands in its way
            }
            return git::fastForwardTo(whole, commit);
        }

        // Whether the working folder can be moved from HEAD to `to` (a commit or a tree) with no file of the user's lost, asked
        // before anything is saved: git writes over a file its ignore rules cover with no word, and stops at any other only as
        // it moves. In the way are the files changed or made there and not committed that `to` has otherwise (one of the
        // project's too), one there of a name `to` brings (or below it), and one that has the name of a folder `to` brings.
        // Not a system's file (.DS_Store: git's own rule for it holds), nor an ignored one that is what `to` or a kept version
        // has (a build before the adds by name wrote it and no commit took it). False with `failure`, which names them.
        bool folderMoves(const git::Context& c, const projectstore::Project& p, const std::string& to, git::Outcome& failure)
        {
            std::map<std::string, git::TreeFile> here, next;
            for (auto* into : { &here, &next })
            {
                std::vector<git::TreeFile> list;
                failure = git::treeFiles(c, into == &here ? std::string("HEAD") : to, list);
                if (!failure.ok)
                    return false;
                for (git::TreeFile& f : list)
                    into->emplace(f.path, std::move(f));
            }
            std::vector<std::string> moves, listedThere, inTheWay;
            for (const auto* side : { &here, &next })
                for (const auto& [path, file] : *side)
                {
                    const auto& other = side == &here ? next : here;
                    const auto it = other.find(path);
                    if (!git::systemFile(path) && (it == other.end() || (side == &here && !(it->second == file))))
                        moves.push_back(path);
                }
            const projecttree::Getter there = projecttree::folderGetter(c.folder);
            for (std::size_t from = 0; from < moves.size(); from += 100)      // so many a run, as treeWith's
            {
                std::vector<std::string> some, found, ignored;
                for (std::size_t i = from; i < std::min(from + 100, moves.size()); ++i)
                    some.push_back(":(literal)" + moves[i]);
                failure = git::changed(c, some, found, &ignored);
                if (!failure.ok)
                    return false;
                listedThere.insert(listedThere.end(), found.begin(), found.end());
                for (const std::string& path : found)
                {
                    if (git::systemFile(path) || !present(files::pathOf(c.folder) / files::pathOf(path)))
                        continue;                        // gone: nothing to lose
                    std::string bytes;
                    const std::optional<std::string> mine =
                        std::find(ignored.begin(), ignored.end(), path) != ignored.end() ? there(path, nullptr) : std::nullopt;
                    if (!mine || !((git::show(c, to, path, bytes).ok && bytes == *mine)
                                   || std::any_of(p.versions.rbegin(), p.versions.rend(),
                                                  [&](const projectstore::Version& v) { return keepsFile(p, v, path, *mine); })))
                        inTheWay.push_back(path);
                }
            }
            const auto tracked = [&](const std::string& path) {
                return std::any_of(here.begin(), here.end(), [&](const auto& f) { return projectstore::sameName(f.first, path); });
            };
            for (const auto& [path, file] : next)
            {
                if (here.count(path) != 0 || git::systemFile(path))
                    continue;
                if (const std::string on = fileOnWay(c.folder, path); !on.empty() && !tracked(on))
                    inTheWay.push_back(on);
                // One there under the name in another case, which git did not list: a disk that ignores case has it here.
                std::error_code ec;
                const fs::file_status at = fs::symlink_status(files::pathOf(c.folder) / files::pathOf(path), ec);
                if (fs::exists(at) && !fs::is_directory(at) && !tracked(path)
                    && std::find(listedThere.begin(), listedThere.end(), path) == listedThere.end())
                    inTheWay.push_back(path);
            }
            std::sort(inTheWay.begin(), inTheWay.end());
            inTheWay.erase(std::unique(inTheWay.begin(), inTheWay.end()), inTheWay.end());
            if (inTheWay.empty())
                return true;
            failure.ok = false;
            failure.why = listed(inTheWay) + " in the working folder would be written over, and " + (inTheWay.size() == 1 ? "is" : "are")
                        + " not committed there: commit or move " + (inTheWay.size() == 1 ? "it" : "them") + " first.";
            return false;
        }

        // What of the files it read the editor does not hold (Tree::held), as a sentence after an outcome's, or "".
        std::string heldWords(const projecttree::Tree& tree)
        {
            return tree.held.empty() ? std::string()
                                     : " Here " + tree.held + "; the repository keeps such a file's text until you edit it here.";
        }

        // The presets and the info `rev`'s project.json has (its files and samples not read), or none.
        std::optional<projecttree::Tree> sharedAt(const git::Context& c, const std::string& rev)
        {
            const projecttree::Getter get = commitGetter(c, rev);
            return projecttree::read([&](const std::string& path, std::string* why) -> std::optional<std::string> {
                return path == projecttree::kManifest ? get(path, why) : std::string();
            });
        }

        // What of a tree's presets and info goes into the project. They are the project's, not a version's: one changed here
        // since the last commit is in no commit and no version, and addVersion puts a tree's over it. So each is decided
        // three ways against `base`, what both sides had last (none: both taken to have changed): what they did not change
        // stays as it is here; what only they changed is theirs (not with keepMine); of what both changed yours keeps the
        // name (with takeTheirs theirs does), and the other goes beside it under a free name ("Bright 2"), as `said` says.
        enum class Bring { merge, keepMine, takeTheirs };
        struct Brought
        {
            std::vector<projectstore::Preset> presets;   // addVersion's
            projectstore::Info info;
            std::string said;                            // "" or a sentence, a space before it
        };
        Brought bringIn(const projectstore::Project& mine, const projecttree::Tree& theirs, const std::optional<projecttree::Tree>& base,
                        Bring how)
        {
            using projectstore::Preset;
            const auto same = [](const Preset& a, const Preset& b) {
                return a.category == b.category
                    && std::equal(a.dials.begin(), a.dials.end(), b.dials.begin(), b.dials.end(),
                                  [](const projectstore::Dial& x, const projectstore::Dial& y) { return x.name == y.name && x.value == y.value; });
            };
            const auto find = [](const std::vector<Preset>& in, const std::string& name) -> const Preset* {
                const auto it = std::find_if(in.begin(), in.end(), [&](const Preset& p) { return projectstore::sameName(p.name, name); });
                return it != in.end() ? &*it : nullptr;
            };
            Brought out;
            std::vector<std::string> beside;
            for (const Preset& t : theirs.presets)
            {
                const Preset* m = find(mine.presets, t.name);
                const Preset* b = base ? find(base->presets, t.name) : nullptr;
                if ((m != nullptr && same(*m, t)) || (b != nullptr && same(*b, t)))
                    continue;
                if (m == nullptr || (how != Bring::keepMine && b != nullptr && same(*m, *b)))
                {
                    out.presets.push_back(t);
                    continue;
                }
                if (how == Bring::takeTheirs)
                    out.presets.push_back(t);
                Preset other = how == Bring::takeTheirs ? *m : t;
                for (int n = 2;; ++n)
                {
                    const std::string suffix = " " + std::to_string(n);
                    const std::string name = projectstore::tidyName(t.name.substr(0, projectstore::kMaxName - suffix.size()) + suffix);
                    const Preset* there = find(mine.presets, name);
                    there = there != nullptr ? there : find(theirs.presets, name);
                    there = there != nullptr ? there : find(out.presets, name);
                    if (there != nullptr && !same(*there, other))
                        continue;
                    if (there == nullptr)                // else it is there already (a press cut off)
                    {
                        other.name = name;
                        out.presets.push_back(other);
                    }
                    beside.push_back(name);
                    break;
                }
            }
            if (!beside.empty())
                out.said = " Presets that differ are kept twice, " + std::string(how == Bring::takeTheirs ? "yours" : "theirs")
                         + " as " + listed(beside) + ".";
            const auto field = [&](auto part) {
                const auto &m = mine.info.*part, &t = theirs.info.*part;
                const bool untouched = base && base->info.*part == t, onlyThem = base && base->info.*part == m;
                out.info.*part = !untouched && (onlyThem || how == Bring::takeTheirs) ? t : m;
            };
            field(&projectstore::Info::description);
            field(&projectstore::Info::author);
            field(&projectstore::Info::category);
            field(&projectstore::Info::tags);
            field(&projectstore::Info::genres);
            return out;
        }

        // ---- Part 3: both sides moved ---------------------------------------------------------------------------------------
        // The project's version `v` as a tree's version, its sample files from the project (to save it again).
        std::vector<projectstore::SampleFile> filesOfVersion(const projectstore::Project& p, const projectstore::Version& v)
        {
            std::vector<projectstore::SampleFile> out;
            for (const projectstore::SampleRef& r : v.samples)
                if (const projectstore::SampleFile* f = p.sample(r.hash))
                    out.push_back(*f);
            return out;
        }

        // The tree Keep mine and Take theirs make: `kept`, one side, whole, over the other, `left`; but the files in the
        // repository that are no project's (a licence, the user's notes in the folder) are neither side's to give up, so of
        // those what `left` made, changed or took away since `base` (the commit both came from; "" none) comes too, where
        // `kept` has it as `base` does. `projects`: the paths that are a project's, on either side or in `base`. "" with
        // `failure`.
        std::string sideWhole(const git::Context& c, const std::string& kept, const std::string& left, const std::string& base,
                              const std::vector<std::string>& projects, git::Outcome& failure)
        {
            using Files = std::map<std::string, git::TreeFile>;
            const auto read = [&](const std::string& rev, Files& into) {
                std::vector<git::TreeFile> list;
                failure = git::treeFiles(c, rev, list);
                for (git::TreeFile& f : list)
                    into.emplace(f.path, std::move(f));
                return failure.ok;
            };
            Files k, l, b;
            if (!read(kept, k) || !read(left, l) || (!base.empty() && !read(base, b)))
                return {};
            const auto at = [](const Files& in, const std::string& path) {
                const auto it = in.find(path);
                return it != in.end() ? &it->second : nullptr;
            };
            const auto same = [](const git::TreeFile* x, const git::TreeFile* y) { return x == y || (x != nullptr && y != nullptr && *x == *y); };
            const auto beside = [&](const std::string& path) {
                return !git::systemFile(path)
                    && std::none_of(projects.begin(), projects.end(), [&](const std::string& f) { return projectstore::sameName(f, path); });
            };
            // What only `left` did, by path: its file, or none where it took it away.
            std::map<std::string, const git::TreeFile*> only;
            for (const Files* side : { &l, &b })
                for (const auto& [path, file] : *side)
                {
                    const git::TreeFile *mine = at(k, path), *other = at(l, path);
                    if (!same(mine, other) && same(mine, at(b, path)) && beside(path))
                        only[path] = other;
                }
            std::vector<std::string> gone;
            Files whole = k;
            for (const auto& [path, other] : only)
                if (other == nullptr)
                {
                    gone.push_back(path);
                    whole.erase(path);
                }
            // One whose name `kept` uses otherwise stays out: a folder's for a file's, or the same name in another case, which
            // many disks take for one.
            const auto clashes = [&](const std::string& path) {
                return std::any_of(whole.begin(), whole.end(), [&](const auto& f) {
                    const std::string_view x = f.first, y = path;
                    const std::size_t n = std::min(x.size(), y.size());
                    return x != y && projectstore::sameName(x.substr(0, n), y.substr(0, n)) && (x.size() == y.size() || (x.size() > n ? x : y)[n] == '/');
                });
            };
            std::vector<git::TreeFile> put;
            for (const auto& [path, other] : only)
                if (other != nullptr && !clashes(path))
                {
                    put.push_back(*other);
                    whole[path] = *other;
                }
            if (gone.empty() && put.empty())
            {
                const std::string tree = git::treeOf(c, kept);
                failure.ok = !tree.empty();
                return tree;
            }
            std::string tree;
            failure = git::treeWith(c, kept, gone, put, tree);
            return tree;
        }

        // The commit both sides came from ("" none in common).
        git::Outcome mergeBase(const git::Context& c, const std::string& theirs, std::string& base)
        {
            git::Outcome o = git::call(c, { "merge-base", "HEAD", theirs });
            base = o.ok ? o.out.substr(0, o.out.find_first_of("\r\n")) : std::string();
            o.ok = o.ok || (o.ended == run::Ended::exited && o.code == 1);
            return o;
        }

        // A commit of `tree` over HEAD and `theirs` (a merge commit made in the object store, its trailer the version it
        // is), then HEAD, the index and the folder fast-forwarded to it. "" with `failure` when it could not. The version is
        // saved by then, so Cancel waits for its commit.
        std::string mergeCommit(git::Context c, const std::string& tree, const std::string& theirs, const std::string& message,
                                int version, git::Outcome& failure)
        {
            c.cancel = nullptr;
            const std::string head = git::resolve(c, "HEAD");
            std::string sha;
            failure = git::commitTree(c, tree, { head, theirs },
                                      message + "\n\n" + kTrailer + ": " + std::to_string(version), now(), sha);
            if (!failure.ok)
                return {};
            failure = moveFolder(c, sha);
            return failure.ok ? sha : std::string();
        }

        // The link kept, with its counts and last commits as the folder has them now, whatever is cancelled next.
        void keepLink(git::Context c, projectstore::Link& link)
        {
            c.cancel = nullptr;
            git::Counts n;
            if (git::counts(c, kRemote, link.branch, n).ok)
            {
                link.ahead = n.ahead;
                link.behind = n.behind;
            }
            recentOf(c, link);
            projectstore::updateLink(link);
        }

        // The link once `commit`, the project's version `number`, is made in the folder and holds both sides.
        void settledAt(const git::Context& c, projectstore::Link& link, int number, const std::string& commit)
        {
            link.committed = number;
            link.commit = commit;
            link.uncommitted.clear();
            link.theirs.clear();
            link.syncedMs = now();
            keepLink(c, link);
        }

        // Whether a commit's file, `there`, is a version's file as projecttree::write leaves it: the same bytes, or a program
        // file's text but for what the editor does not hold.
        bool leftAs(const projecttree::File& f, std::string there)
        {
            if (there == f.bytes)
                return true;
            const bool program = f.path != projecttree::kManifest && f.path.rfind("samples/", 0) != 0;
            return program && !asEditorHolds(there).empty() && there == f.bytes;
        }

        // Commits in the folder this project has not: the user's (a merge, an edit, a git pull made there), or a pull's whose
        // saving as a version was cut off. The versions to commit next would undo them with no word, so they are taken in
        // first. When they changed none of the project's files, or a version still to commit has each as they do, the link's
        // commit is HEAD and the press goes on. Else what HEAD has is saved as a version, its presets and info decided three
        // ways against the link's commit; and with versions saved here since, which are built on what was before it, the
        // newest is saved again on top and the press ends there, so that both are looked at before anything is sent. The
        // remote's commit in HEAD's history settles two sides found apart. A folder taken back to an earlier commit brings
        // nothing. The folder is only read, and the link is kept last: a press cut off before that does it again, over what
        // it saved. False with `out` when the press ends.
        bool takeCommits(const Env& env, const git::Context& c, Linked& k, Outcome& out)
        {
            using projectstore::Version;
            const std::string head = git::resolve(c, "HEAD"), since = k.link.commit;
            const bool apart = !k.link.theirs.empty(), met = apart && git::isAncestor(c, k.link.theirs, "HEAD");
            const bool past = head != since && !since.empty() && !git::isAncestor(c, head, since);
            std::vector<std::string> changed;
            if (past && !git::changedBetween(c, since, head, changed).ok)
                changed = k.link.written;                // a commit rewritten and gone: each file looked at
            if (met && since.empty())
                changed = k.link.written;
            const auto among = [&](std::vector<std::string> paths) {    // those of `paths` the commits changed
                paths.erase(std::remove_if(paths.begin(), paths.end(),
                                           [&](const std::string& p) { return std::find(changed.begin(), changed.end(), p) == changed.end(); }),
                            paths.end());
                return paths;
            };
            if (cancelled(env))
            {
                out = stopped();
                return false;
            }
            if (head.empty() || (!met && !past))
                return true;
            // A version to commit, but for what settling these commits or two sides saved itself (a press cut off).
            const auto pending = [&](const Version& v) {
                return v.number > k.link.committed && !(settles(v) && (apart || has(v.note, sha7(head).c_str())));
            };
            const projecttree::Getter there = commitGetter(c, head);
            const bool untouched = among(k.link.written).empty();
            int in = 0;                                  // the version to commit that has every file as the commits do
            for (std::size_t i = k.project.versions.size(); !untouched && in == 0 && i-- > 0;)
            {
                const Version& v = k.project.versions[i];
                std::vector<projecttree::File> files;
                if (!pending(v) || !projecttree::render(k.project, v, files))
                    continue;
                std::vector<std::string> paths = k.link.written;
                for (const projecttree::File& f : files)
                    if (std::find(paths.begin(), paths.end(), f.path) == paths.end())
                        paths.push_back(f.path);
                paths = among(paths);
                if (std::all_of(paths.begin(), paths.end(), [&](const std::string& path) {
                        const auto f = std::find_if(files.begin(), files.end(), [&](const projecttree::File& x) { return x.path == path; });
                        const std::optional<std::string> bytes = there(path, nullptr);
                        return f == files.end() ? !bytes.has_value() : bytes.has_value() && leftAs(*f, *bytes);
                    }))
                    in = v.number;
            }
            if (cancelled(env))                          // a file git was ended at reads as none
            {
                out = stopped();
                return false;
            }
            bool goesOn = true;
            if (untouched || in > 0)
            {
                if (met)
                    k.settled = in > 0 ? "Your merge in the working folder is in version " + std::to_string(in) + "."
                                       : std::string("Your merge in the working folder left the project as it was.");
            }
            else
            {
                std::string why;
                const std::optional<projecttree::Tree> tree = projecttree::read(there, &why);
                const std::optional<projecttree::Tree> base = sharedAt(c, since);
                std::vector<git::Commit> tip;
                git::log(c, 1, tip, head);
                if (cancelled(env))
                {
                    out = stopped();
                    return false;
                }
                if (!tree)
                {
                    out = failed("What is committed in the working folder (" + sha7(head) + ") is not a project to open here: " + why
                                 + ". Mend it and commit it there first.");
                    return false;
                }
                if (!refresh(k, why))
                {
                    out = failed(why + ".");
                    return false;
                }
                std::optional<Version> mine;
                for (const Version& v : k.project.versions)
                    if (pending(v))
                        mine = v;
                std::vector<std::string> paths = k.link.written;
                for (const std::string& f : projecttree::filesOf(tree->version))
                    if (std::find(paths.begin(), paths.end(), f) == paths.end())
                        paths.push_back(f);
                const std::string subject = tip.empty() ? std::string() : tip.front().subject;
                const Brought brought = bringIn(k.project, *tree, base, Bring::merge);
                const std::optional<projectstore::Saved> saved = projectstore::addVersion(
                    k.project.name, tree->version, tree->samples, tip.empty() ? now() : tip.front().timeMs,
                    kThere + sha7(head) + (subject.empty() ? std::string() : ": " + subject), brought.presets, &brought.info, &why);
                const bool onTop = saved && mine && saved->number > mine->number;     // else yours is what they have
                std::optional<projectstore::Saved> again;
                if (onTop)
                    again = projectstore::addVersion(k.project.name, *mine, filesOfVersion(k.project, *mine), now(), kMine + sha7(head), {},
                                                     nullptr, &why);
                if (!saved || (onTop && !again))
                {
                    out = failed("What is committed in the working folder (" + sha7(head) + ") could not be saved as a version: " + why + ".");
                    return false;
                }
                k.settled = "What is committed in the working folder (" + listed(among(paths)) + ", at " + sha7(head) + ") is version "
                          + std::to_string(saved->number) + "." + brought.said + heldWords(*tree);
                k.settledVersion = saved->unchanged || mine ? 0 : saved->number;
                k.link.written = projecttree::filesOf(tree->version);
                if (!mine)
                    k.link.committed = committedAt(k, saved->number);
                if (onTop)
                {
                    goesOn = false;
                    k.mineOnTop = met || !apart;
                    out = failed(k.settled + " Version " + std::to_string(mine->number) + ", saved here, is on top of it as version "
                                 + std::to_string(again->number) + ": look at both, then " + (k.mineOnTop ? "Push." : "choose again."));
                }
                else if (!refresh(k, why))
                {
                    goesOn = false;
                    out = failed(k.settled + " " + why + ".");
                }
            }
            if (past || since.empty())
                k.link.commit = head;
            if (met)
                k.link.theirs.clear();
            keepLink(c, k.link);
            return goesOn;
        }

        // What every press on a linked project begins with: the project and its link, its working folder (one that is gone
        // made again by a press that `reaches` the remote anyway: Push, Pull and Check), the folder's ignore lines (one linked
        // before them has none), the folder on the link's branch (a commit made on another would never be pushed), and what was
        // committed there taken in. False with `out` when the press ends here.
        bool begin(const Env& env, const std::string& project, bool reaches, Linked& k, git::Context& c, Outcome& out)
        {
            std::string why;
            if (!linkOfProject(project, k, why))
            {
                out = failed(why);
                return false;
            }
            if (reaches && !folderAgain(env, k, out))
                return false;
            if (!workingFolder(k.link, k.folder, why))
            {
                out = failed(why);
                return false;
            }
            c = contextOf(env, files::utf8Of(k.folder));
            git::ignoreSystemFiles(c);
            std::string on;
            const git::Outcome b = git::currentBranch(c, on);
            if (!b.ok || cancelled(env))
            {
                out = gitFailed(env, b);
                return false;
            }
            if (on != k.link.branch)
            {
                out = failed("The working folder is on " + (on.empty() ? std::string("no branch") : "the branch " + on) + ", not "
                             + k.link.branch + ": switch back to " + k.link.branch + " there first. Nothing was changed.");
                return false;
            }
            return takeCommits(env, c, k, out);
        }

        // An outcome with what begin() took in said before it.
        Outcome told(const Linked& k, Outcome o)
        {
            if (!k.settled.empty())
                o.words = k.settled + " " + o.words;
            if (k.madeAgain)
                o.words = "The working folder was gone, and is made again from " + shortRemote(k.link.remote) + ". " + o.words;
            if (o.version == 0)
                o.version = k.settledVersion;
            return o;
        }

        // Pull's last case: both sides have commits. The versions not committed yet are committed, then the two merged in
        // git's object store (git merge-tree: the folder untouched): clean, the merge saved as a new version and made a
        // merge commit; else the remote's commit kept in the link (Link::theirs) for the card's three ways.
        Outcome mergeSides(const Env& env, const git::Context& c, Linked& k, const std::string& theirs)
        {
            const std::string where = shortRemote(k.link.remote);
            if (git::mergeUnderWay(c))
                return failed("A merge is under way in " + files::utf8Of(k.folder)
                              + " (made there, not by the plugin): finish it or abort it there first. Nothing was pulled.");
            std::string why;
            int made = 0;
            if (Outcome o; !commitPending(env, c, k, "Not pulled:", made, o))
                return o;
            say(env, "Merging with " + where + "...");
            git::Merged m;
            if (git::Outcome o = git::mergeTree(c, "HEAD", theirs, m); !o.ok && !m.unsupported)
                return gitFailed(env, o, "Not merged:");
            // A system's file (.DS_Store) both sides committed is no part of the project: a merge that conflicts there alone
            // is clean (git wrote the whole tree, with one side's).
            if (!m.conflicts.empty())
            {
                m.conflicts.erase(std::remove_if(m.conflicts.begin(), m.conflicts.end(), git::systemFile), m.conflicts.end());
                m.clean = m.conflicts.empty() && !m.tree.empty();
            }
            // A git older than 2.38 cannot merge in the object store: no dead end, the user chooses (Keep mine and Take
            // theirs need no merge-tree).
            std::optional<projecttree::Tree> tree;
            std::optional<projecttree::Tree> base;
            if (m.clean)
            {
                tree = projecttree::read(commitGetter(c, m.tree), &why);   // a merge that is no project: the user chooses
                base = sharedAt(c, k.link.commit);
                if (!tree)
                    m.conflicts = { "project.json" };
            }
            if (cancelled(env))
                return stopped();
            if (!m.clean || !tree)
            {
                k.link.theirs = theirs;
                git::Counts n;
                if (git::counts(c, kRemote, k.link.branch, n).ok)
                {
                    k.link.ahead = n.ahead;
                    k.link.behind = n.behind;
                }
                recentOf(c, k.link);
                projectstore::updateLink(k.link);
                Outcome o;
                o.diverged = true;
                o.words = m.unsupported
                              ? std::string("Both sides have changed, and this git (older than 2.38) cannot merge them on its own (a "
                                            "newer git merges changes to different places by itself). Choose: Keep mine, Take theirs, "
                                            "or Compare... to see both. Either way both sides stay, as versions.")
                              : "Both sides changed " + (m.conflicts.empty() ? std::string("the same lines") : "the same lines of " + listed(m.conflicts))
                                    + ", so git cannot merge them. Choose: Keep mine, Take theirs, or Compare... to see both. Either way both "
                                      "sides stay, as versions.";
                return o;
            }
            if (git::Outcome f; !folderMoves(c, k.project, m.tree, f))
                return gitFailed(env, f, "Not merged:");
            say(env, "Saving the merge as a version...");
            const std::string lead = "Merged with " + sha7(theirs);
            const Brought in = bringIn(k.project, *tree, base, Bring::merge);
            const std::optional<projectstore::Saved> saved = projectstore::addVersion(
                k.project.name, tree->version, tree->samples, now(), lead, in.presets, &in.info, &why);
            if (!saved)
                return failed("Merged, but not saved as a version: " + why + ". Nothing was changed in the folder.");
            git::Outcome f;
            const std::string sha = mergeCommit(c, m.tree, theirs, lead + " (version " + std::to_string(saved->number) + ")",
                                                saved->number, f);
            if (sha.empty())
                return gitFailed(env, f, "Saved as version " + std::to_string(saved->number) + ", but the merge commit was not made:");
            k.link.written = projecttree::filesOf(tree->version);
            settledAt(c, k.link, committedAt(k, saved->number), sha);
            Outcome o;
            o.ok = true;
            o.version = saved->unchanged ? 0 : saved->number;
            o.words = "Both sides had changed, in different places: merged with " + where + " (" + sha7(theirs) + ") and saved as version "
                    + std::to_string(saved->number) + ". Push to send the merge." + in.said + heldWords(*tree);
            return o;
        }
    }

    std::string shortRemote(const std::string& remote)
    {
        std::string s = remote;
        for (const char* scheme : { "https://", "http://", "ssh://", "file://" })
            if (s.rfind(scheme, 0) == 0)
            {
                s = s.substr(std::string(scheme).size());
                break;
            }
        if (const std::size_t at = s.find('@'); at != std::string::npos && at < s.find('/'))
            s = s.substr(at + 1);
        if (const std::size_t colon = s.find(':'); colon != std::string::npos && colon < s.find('/'))
            s = s.substr(0, colon) + "/" + s.substr(colon + 1);
        if (s.size() > 4 && s.compare(s.size() - 4, 4, ".git") == 0)
            s.resize(s.size() - 4);
        while (!s.empty() && s.back() == '/')
            s.pop_back();
        return s.empty() ? remote : s;
    }

    std::string folderOf(const projectstore::Link& link)
    {
        if (link.folder.empty())
            return {};
        return projectstore::gitFolder().getChildFile(juceText(link.folder)).getFullPathName().toStdString();
    }

    int toPush(const projectstore::Link& link, const std::vector<int>& versions)
    {
        return static_cast<int>(std::count_if(versions.begin(), versions.end(), [&](int n) { return n > link.committed; }));
    }

    std::string advice(const std::string& why, bool notStarted)
    {
        std::string more;
        if (notStarted || has(why, "Operation not permitted") || has(why, "sandbox"))
            more += "\nIf this plugin runs in a host that keeps plugins in a sandbox, git may not run here: the Standalone app can "
                    "push and pull (open the project there).";
        if (has(why, "Permission denied (publickey") || has(why, "Host key verification failed")
            || has(why, "passphrase"))
            more += "\nAdd your SSH key to the agent (ssh-add), or use an https address with a credential helper.";
        if (has(why, "could not read Username") || has(why, "terminal prompts disabled") || has(why, "Authentication failed"))
            more += "\nGit could not sign in: set up a credential helper or an SSH key in the agent (the plugin asks for no "
                    "password).";
        return more;
    }

    Outcome connect(const Env& env, const std::string& project, const std::string& remote, const std::string& wantedBranch)
    {
        if (isFactoryName(project))
            return failed("A factory project is not linked to git: save your own copy, and link that.");
        if (const std::string why = git::addressRefusal(remote, env.allowFile); !why.empty())
            return failed(why);
        const std::string branch = wantedBranch.empty() ? std::string("main") : wantedBranch;
        if (const std::string why = git::branchRefusal(branch); !why.empty())
            return failed(why);
        std::string why;
        std::optional<projectstore::Project> p = projectstore::load(project, &why);
        if (!p)
            return failed("Not linked: " + why + ".");
        const std::string id = projectstore::idOf(*p, &why);     // a copy's own (linkOfProject)
        if (id.empty())
            return failed("Not linked: " + why + ".");
        if (const auto l = projectstore::linkOf(id))
            return failed("\"" + ownName(project) + "\" is linked to " + shortRemote(l->remote) + " already.");
        fs::path root, folder;
        if (!gitRoot(root, why))
            return failed("Not linked: " + why);
        // The remote's branch looked at by its address before any folder is made: a remote that cannot be reached is refused
        // with nothing made. `tip`: the commit the branch has there already, if any.
        say(env, "Looking at " + shortRemote(remote) + "...");
        std::string tip;
        {
            const git::Outcome h = git::call(contextOf(env, files::utf8Of(root)), { "ls-remote", "--heads", "--", remote, "refs/heads/" + branch },
                                             true);
            if (!h.ok)
                return gitFailed(env, h, "Not linked: " + shortRemote(remote) + " could not be reached.");
            // "<id>\t<ref>" a line.
            if (const std::size_t ref = h.out.find("\trefs/heads/" + branch + "\n"); ref != std::string::npos)
            {
                const std::size_t line = h.out.rfind('\n', ref) + 1;     // npos + 1 is the first line's
                tip = h.out.substr(line, ref - line);
            }
        }
        if (!freshFolder(root, folderBase(project, id), folder))
            return failed("Not linked: no folder could be made in " + files::utf8Of(root) + ".");
        // From here, every way out that fails removes the folder this call made.
        const auto undo = [&](Outcome o) {
            removeMade(folder);
            return o;
        };
        const git::Context c = contextOf(env, files::utf8Of(folder));
        say(env, "Making the repository...");
        if (git::Outcome g = git::init(c, branch); !g.ok)
            return undo(gitFailed(env, g, "Not linked:"));
        projectstore::Link link;
        link.id = id;
        link.folder = files::utf8Of(folder.filename());
        link.remote = remote;
        link.branch = branch;
        int made = 0;
        git::Outcome g;
        g.ok = true;
        if (!commitNew(env, c, *p, link, made, why, g))
            return undo(!g.ok ? gitFailed(env, g, "Not linked:") : failed("Not linked: " + why + "."));
        // Commits there are refused, but for this project's own: a Connect that ended once the remote had its push (Cancel, a
        // line that dropped, a links file that could not be written) made these very commits, the dates in them the versions'.
        if (!tip.empty() && !git::isAncestor(c, tip, "HEAD"))
            return undo(cancelled(env) ? stopped()
                                       : failed("This repository is not empty (its branch " + branch
                                                + " has commits). Use Add from Git to make a project of it, or give an empty repository."));
        if (git::Outcome a = git::addRemote(c, kRemote, remote); !a.ok)
            return undo(gitFailed(env, a, "Not linked:"));
        say(env, "Pushing to " + shortRemote(remote) + "...");
        if (git::Outcome s = git::push(c, kRemote, branch, true); !s.ok)
            return undo(gitFailed(env, s, "Not linked: the push to " + shortRemote(remote) + " failed."));
        link.ahead = link.behind = 0;
        link.syncedMs = link.checkedMs = now();
        recentOf(c, link);
        if (!projectstore::setLink(link, &why))
            return undo(failed("Not linked: " + why + "."));
        Outcome o;
        o.ok = true;
        o.words = "Linked to " + shortRemote(remote) + " (" + branch + "): " + plural(made, "version", "versions")
                + (tip.empty() ? " pushed." : " there.");
        return o;
    }

    static Outcome pushLinked(const Env& env, const git::Context& c, Linked& k)
    {
        if (!k.link.theirs.empty())
            return failed("Both sides have changed since they last met: settle that first (Pull).");
        int made = 0;
        if (Outcome o; !commitPending(env, c, k, "Not pushed:", made, o))
            return o;
        const std::string where = shortRemote(k.link.remote);
        git::Counts before;                              // a merge commit to send counts as something pushed
        git::counts(c, kRemote, k.link.branch, before);
        say(env, "Pushing to " + where + "...");
        const git::Outcome s = git::push(c, kRemote, k.link.branch);
        if (!s.ok)
        {
            Outcome o = gitFailed(env, s, "Not pushed:");
            if (s.behind)
            {
                o.behind = true;
                say(env, "Fetching from " + where + "...");
                if (git::fetch(c, kRemote, k.link.branch).ok)
                {
                    git::Counts n;
                    if (git::counts(c, kRemote, k.link.branch, n).ok)
                    {
                        k.link.ahead = n.ahead;
                        k.link.behind = n.behind;
                        k.link.checkedMs = now();
                    }
                }
                if (cancelled(env))
                    return stopped();
                o.words = where + " has " + (k.link.behind > 0 ? plural(k.link.behind, "commit", "commits") : std::string("commits"))
                        + " this project has not: pull first. Nothing was pushed, nothing forced.";
            }
            recentOf(c, k.link);
            projectstore::updateLink(k.link);
            return o;
        }
        k.link.ahead = k.link.behind = 0;
        k.link.syncedMs = k.link.checkedMs = now();
        recentOf(c, k.link);
        projectstore::updateLink(k.link);
        Outcome o;
        o.ok = true;
        o.words = made > 0           ? "Pushed " + plural(made, "version", "versions") + " to " + where + "."
                : before.ahead > 0 ? "Pushed to " + where + ": it has every version now."
                                   : "Nothing new to push: " + where + " has every version.";
        return o;
    }

    Outcome push(const Env& env, const std::string& project)
    {
        Linked k;
        git::Context c;
        Outcome o;
        return begin(env, project, true, k, c, o) ? told(k, pushLinked(env, c, k)) : o;
    }

    static Outcome checkLinked(const Env& env, const git::Context& c, Linked& k)
    {
        const std::string where = shortRemote(k.link.remote);
        say(env, "Fetching from " + where + "...");
        if (git::Outcome f = git::fetch(c, kRemote, k.link.branch); !f.ok)
            return gitFailed(env, f, "Not checked:");
        git::Counts n;
        if (git::Outcome f = git::counts(c, kRemote, k.link.branch, n); !f.ok)
            return gitFailed(env, f, "Not checked:");
        if (cancelled(env))
            return stopped();
        k.link.ahead = n.ahead;
        k.link.behind = n.behind;
        k.link.checkedMs = now();
        recentOf(c, k.link);
        projectstore::updateLink(k.link);
        const int pending = toPush(k.link, numbersOf(k.project)) + n.ahead;
        Outcome o;
        o.ok = true;
        if (n.behind == 0 && pending == 0)
            o.words = "Up to date with " + where + ".";
        else
            o.words = (n.behind > 0 ? plural(n.behind, "commit", "commits") + " to pull" : std::string())
                    + (n.behind > 0 && pending > 0 ? ", " : "") + (pending > 0 ? plural(pending, "version", "versions") + " to push" : "")
                    + " (" + where + ").";
        return o;
    }

    Outcome check(const Env& env, const std::string& project)
    {
        Linked k;
        git::Context c;
        Outcome o;
        return begin(env, project, true, k, c, o) ? told(k, checkLinked(env, c, k)) : o;
    }

    static Outcome pullLinked(const Env& env, const git::Context& c, Linked& k)
    {
        std::string why;
        const std::string where = shortRemote(k.link.remote);
        say(env, "Fetching from " + where + "...");
        if (git::Outcome f = git::fetch(c, kRemote, k.link.branch); !f.ok)
            return gitFailed(env, f, "Not pulled:");
        const std::string theirs = git::resolve(c, trackingRef(k.link.branch));
        const std::string head = git::resolve(c, "HEAD");
        git::Counts n;
        if (git::Outcome f = git::counts(c, kRemote, k.link.branch, n); !f.ok)
            return gitFailed(env, f, "Not pulled:");
        if (cancelled(env))
            return stopped();
        k.link.ahead = n.ahead;
        k.link.behind = n.behind;
        k.link.checkedMs = now();
        if (!refresh(k, why))
            return failed("Not pulled: " + why + ".");
        const int pending = toPush(k.link, numbersOf(k.project));
        // The folder taken back to the remote's commit: HEAD is not what was synced.
        const bool unsaved = n.behind == 0 && !head.empty() && head != k.link.commit && pending == 0 && n.ahead == 0;
        if (n.behind == 0 && !unsaved)
        {
            recentOf(c, k.link);
            projectstore::updateLink(k.link);
            Outcome o;
            o.ok = true;
            o.words = "Nothing new on " + where + "."
                    + (pending + n.ahead > 0 ? " " + plural(pending + n.ahead, "version", "versions") + " to push." : std::string());
            return o;
        }
        if (!unsaved && (n.ahead > 0 || pending > 0))
            return mergeSides(env, c, k, theirs);       // both sides moved (part 3)
        const std::string rev = unsaved ? head : theirs;
        say(env, "Reading what " + where + " brought...");
        const std::optional<projecttree::Tree> tree = projecttree::read(commitGetter(c, rev), &why);
        const std::optional<projecttree::Tree> base = sharedAt(c, k.link.commit);
        const int64_t when = commitTime(c, rev);
        if (cancelled(env))
            return stopped();
        if (!tree)
        {
            recentOf(c, k.link);
            projectstore::updateLink(k.link);
            return failed("Not pulled: what " + where + " has (" + sha7(rev) + ") is not a project to open here: " + why
                          + ". The folder and the project are as they were.");
        }
        std::vector<git::Commit> brought;
        git::log(c, 50, brought, unsaved ? (k.link.commit.empty() ? head : k.link.commit + ".." + head) : "HEAD.." + theirs);
        if (!refresh(k, why))
            return failed("Not pulled: " + why + ".");
        if (!unsaved)
        {
            if (toPush(k.link, numbersOf(k.project)) > 0)
                return mergeSides(env, c, k, theirs);   // a version saved while git read: both sides moved after all
            if (cancelled(env))
                return stopped();
            if (git::Outcome f; !folderMoves(c, k.project, theirs, f))
                return gitFailed(env, f, "Not pulled:");
            say(env, "Moving the folder to " + sha7(theirs) + "...");
            if (git::Outcome f = moveFolder(c, theirs); !f.ok)
                return gitFailed(env, f, "Not pulled:");
        }
        const std::string subject = brought.empty() ? std::string() : brought.front().subject;
        const int more = static_cast<int>(brought.size()) - 1;
        const std::string lead = "Pulled " + sha7(rev) + (subject.empty() ? std::string() : ": " + subject)
                               + (more > 0 ? " and " + plural(more, "more commit", "more commits") : std::string());
        say(env, "Saving it as a version...");
        const Brought in = bringIn(k.project, *tree, base, Bring::merge);
        const std::optional<projectstore::Saved> saved =
            projectstore::addVersion(k.project.name, tree->version, tree->samples, when, lead, in.presets, &in.info, &why);
        if (!saved)
        {
            recentOf(c, k.link);
            projectstore::updateLink(k.link);
            return failed("Pulled into the folder, but not saved as a version: " + why + ". Pull again to save it.");
        }
        k.link.committed = committedAt(k, saved->number);
        k.link.commit = rev;
        k.link.written = projecttree::filesOf(tree->version);
        k.link.uncommitted.clear();
        k.link.theirs.clear();                           // the folder is where the remote is: nothing is apart
        k.link.ahead = k.link.behind = 0;
        k.link.syncedMs = now();
        recentOf(c, k.link);
        projectstore::updateLink(k.link);
        Outcome o;
        o.ok = true;
        o.version = saved->unchanged ? 0 : saved->number;
        const int count = std::max(1, static_cast<int>(brought.size()));
        o.words = saved->unchanged ? "Pulled " + plural(count, "commit", "commits") + " from " + where + ": the program is the same, no version added."
                                   : "Pulled " + plural(count, "commit", "commits") + " from " + where + ": saved as version "
                                         + std::to_string(saved->number) + "." + heldWords(*tree);
        o.words += in.said;
        return o;
    }

    Outcome pull(const Env& env, const std::string& project)
    {
        Linked k;
        git::Context c;
        Outcome o;
        return begin(env, project, true, k, c, o) ? told(k, pullLinked(env, c, k)) : o;
    }

    // Keep mine or Take theirs with nothing apart: the user's merge in the folder settled it as the press began, or nothing
    // was.
    static Outcome settledAlready(const Linked& k)
    {
        if (k.settled.empty())
            return failed("Nothing to settle: Pull first.");
        Outcome o;
        o.ok = true;
        o.words = "The two sides were settled there already. Push to send it.";
        return told(k, o);
    }

    // What Keep mine and Take theirs settle: their side's project, what each side had before it changed, and the tree the
    // merge commit makes of the side kept (`kept` of `left`: HEAD and the remote's commit, or the other way round).
    struct Sides
    {
        std::optional<projecttree::Tree> theirs, base;
        std::string whole;
        std::string why;                                 // no `theirs`: why it is no project to open here
    };
    static bool readSides(const Env& env, const git::Context& c, const Linked& k, bool mine, Sides& out, Outcome& failure)
    {
        const std::string& theirs = k.link.theirs;
        std::string base;
        git::Outcome g = mergeBase(c, theirs, base);
        if (g.ok)
        {
            out.theirs = projecttree::read(commitGetter(c, theirs), &out.why);
            out.base = base.empty() ? std::nullopt : sharedAt(c, base);
            std::vector<std::string> projects = k.link.written;
            const auto add = [&](const std::optional<projecttree::Tree>& side, const std::string& rev) {
                std::vector<std::string> files;
                if (side)
                    files = projecttree::filesOf(side->version);
                else if (g.ok && !rev.empty())
                {
                    // One that reads as no project names none: those that could be a project's, by where and what they are.
                    g = git::files(c, rev, files);
                    files.erase(std::remove_if(files.begin(), files.end(), [](const std::string& f) {
                                    return f.rfind("samples/", 0) != 0
                                        && (f.find('/') != std::string::npos || !isProgramFile(juceText(f).toLowerCase().toStdString()));
                                }), files.end());
                }
                projects.insert(projects.end(), files.begin(), files.end());
            };
            add(out.theirs, theirs);
            add(out.base, base);
            if (g.ok)
                out.whole = sideWhole(c, mine ? "HEAD" : theirs, mine ? theirs : "HEAD", base, projects, g);
        }
        if (cancelled(env))
            failure = stopped();
        else if (!mine && g.ok && !out.theirs)
            failure = failed("Their side is not a project to open here: " + out.why + ". Keep mine keeps yours.");
        else if (out.whole.empty() || !folderMoves(c, k.project, out.whole, g))
            failure = gitFailed(env, g, "Not settled:");
        else
            return true;
        return false;
    }

    Outcome keepMine(const Env& env, const std::string& project)
    {
        Linked k;
        git::Context c;
        std::string why;
        if (Outcome o; !begin(env, project, false, k, c, o))
        {
            o.ok = o.ok || k.mineOnTop;
            return o;
        }
        if (k.link.theirs.empty())
            return settledAlready(k);
        if (git::mergeUnderWay(c))
            return failed("A merge is under way in " + files::utf8Of(k.folder) + " (made there, not by the plugin): finish it or abort it there first.");
        const std::string theirs = k.link.theirs, where = shortRemote(k.link.remote);
        // Yours: the version last committed, once those saved since the pull found the two sides apart are committed too, so
        // a second press after one cut off between its saves keeps yours, not the side it saved before.
        int made = 0;
        if (Outcome o; !commitPending(env, c, k, "Not settled:", made, o))
            return o;
        const projectstore::Version* committed = k.project.version(k.link.committed);
        const projectstore::Version mine = committed != nullptr ? *committed : k.project.latest();
        const std::vector<projectstore::SampleFile> mineFiles = filesOfVersion(k.project, mine);
        say(env, "Reading " + where + "'s side...");
        Sides sides;
        if (Outcome o; !readSides(env, c, k, true, sides, o))
            return o;
        const std::optional<projecttree::Tree>& tree = sides.theirs;
        const int64_t when = commitTime(c, theirs);
        int theirsNumber = 0;
        Brought in;
        if (tree)
        {
            in = bringIn(k.project, *tree, sides.base, Bring::keepMine);
            const std::optional<projectstore::Saved> t = projectstore::addVersion(project, tree->version, tree->samples, when,
                                                                                  kTheirs + sha7(theirs), in.presets, nullptr, &why);
            if (!t)
                return failed("Not settled: their side could not be saved as a version: " + why + ".");
            theirsNumber = t->unchanged ? 0 : t->number;
        }
        const std::optional<projectstore::Saved> m = projectstore::addVersion(project, mine, mineFiles, now(), kMine + sha7(theirs),
                                                                              {}, nullptr, &why);
        if (!m)
            return failed("Not settled: yours could not be saved again: " + why + ".");
        say(env, "Making the merge commit...");
        git::Outcome f;
        const std::string sha = mergeCommit(c, sides.whole, theirs, "Kept mine over " + sha7(theirs), m->number, f);
        if (sha.empty())
            return gitFailed(env, f, "Saved, but the merge commit was not made (Keep mine again to make it):");
        settledAt(c, k.link, committedAt(k, m->number), sha);
        Outcome o;
        o.ok = true;
        o.words = "Kept yours: " + (theirsNumber > 0 ? where + "'s side saved as version " + std::to_string(theirsNumber) + ", y"
                                                     : std::string("y"))
                + "ours again as version " + std::to_string(m->number) + ". Push to send it." + in.said;
        return o;
    }

    Outcome takeTheirs(const Env& env, const std::string& project)
    {
        Linked k;
        git::Context c;
        std::string why;
        if (Outcome o; !begin(env, project, false, k, c, o))
            return o;
        if (k.link.theirs.empty())
            return settledAlready(k);
        if (git::mergeUnderWay(c))
            return failed("A merge is under way in " + files::utf8Of(k.folder) + " (made there, not by the plugin): finish it or abort it there first.");
        const std::string theirs = k.link.theirs, where = shortRemote(k.link.remote);
        int made = 0;
        if (Outcome o; !commitPending(env, c, k, "Not settled:", made, o))
            return o;
        // Yours: the version last committed (a second press after one cut off would find theirs the latest).
        const int mine = k.project.version(k.link.committed) != nullptr ? k.link.committed : k.project.latest().number;
        say(env, "Reading " + where + "'s side...");
        Sides sides;
        if (Outcome o; !readSides(env, c, k, false, sides, o))
            return o;
        const std::optional<projecttree::Tree>& tree = sides.theirs;
        const int64_t when = commitTime(c, theirs);
        const Brought in = bringIn(k.project, *tree, sides.base, Bring::takeTheirs);
        const std::optional<projectstore::Saved> t = projectstore::addVersion(project, tree->version, tree->samples, when,
                                                                              kTook + sha7(theirs), in.presets, &in.info, &why);
        if (!t)
            return failed("Not settled: their side could not be saved as a version: " + why + ".");
        say(env, "Making the merge commit...");
        git::Outcome f;
        const std::string sha = mergeCommit(c, sides.whole, theirs, "Took theirs, " + sha7(theirs), t->number, f);
        if (sha.empty())
            return gitFailed(env, f, "Saved, but the merge commit was not made (Take theirs again to make it):");
        k.link.written = projecttree::filesOf(tree->version);
        settledAt(c, k.link, committedAt(k, t->number), sha);
        Outcome o;
        o.ok = true;
        o.version = t->unchanged ? 0 : t->number;
        o.words = "Took " + where + "'s side: saved as version " + std::to_string(t->number) + "; yours stays version "
                + std::to_string(mine) + ". Push to send the merge." + in.said + heldWords(*tree);
        return o;
    }

    int64_t commitTimeOf(const Env& env, const std::string& project, const std::string& sha)
    {
        Linked k;
        std::string why;
        return linkedProject(project, k, why) ? commitTime(contextOf(env, files::utf8Of(k.folder)), sha) : 0;
    }

    std::optional<projecttree::Tree> theirsOf(const Env& env, const std::string& project, std::string& sha, std::string& why)
    {
        Linked k;
        if (!linkedProject(project, k, why))
            return std::nullopt;
        if (k.link.theirs.empty())
        {
            why = "Nothing to compare: the two sides have not moved apart.";
            return std::nullopt;
        }
        sha = k.link.theirs;
        say(env, "Reading " + shortRemote(k.link.remote) + "'s side...");
        return projecttree::read(commitGetter(contextOf(env, files::utf8Of(k.folder)), sha), &why);
    }

    Outcome add(const Env& env, const std::string& remote, const std::string& branch)
    {
        if (const std::string why = git::addressRefusal(remote, env.allowFile); !why.empty())
            return failed(why);
        if (!branch.empty())
            if (const std::string why = git::branchRefusal(branch); !why.empty())
                return failed(why);
        fs::path root, folder;
        std::string why;
        if (!gitRoot(root, why))
            return failed("Not added: " + why);
        static thread_local std::mt19937 rng{ std::random_device{}() };
        char tag[16];
        std::snprintf(tag, sizeof tag, "%08x", static_cast<unsigned>(rng()));
        if (!freshFolder(root, std::string("added-") + tag, folder))
            return failed("Not added: no folder could be made in " + files::utf8Of(root) + ".");
        const auto undo = [&](Outcome o) {
            removeMade(folder);
            return o;
        };
        const std::string where = shortRemote(remote);
        git::Context c = contextOf(env, files::utf8Of(folder));
        say(env, "Cloning " + where + "...");
        if (git::Outcome g = git::clone(c, remote, files::utf8Of(folder), branch); !g.ok)
            return undo(gitFailed(env, g, "Not added:"));
        const std::string head = git::resolve(c, "HEAD");
        const std::string branchNow = branch.empty() ? git::currentBranch(c) : branch;
        if (cancelled(env))
            return undo(stopped());
        if (head.empty() || branchNow.empty())
            return undo(failed("Not added: " + where + " is empty. Connect a project to it instead."));
        say(env, "Reading the project...");
        const std::optional<projecttree::Tree> tree = projecttree::read(commitGetter(c, "HEAD"), &why);
        if (cancelled(env))
            return undo(stopped());
        if (!tree)
            return undo(failed("Not added: " + where + " is not a project to open here: " + why + "."));
        std::vector<git::Commit> tip;
        git::log(c, 1, tip, "HEAD");
        projectstore::Project np;
        np.name = tree->name.empty() ? std::string("From git") : tree->name;
        np.info = tree->info;
        np.presets = tree->presets;
        for (projectstore::Preset& pr : np.presets)
            pr.savedMs = now();
        projectstore::Version v = tree->version;
        v.number = 1;
        v.savedMs = tip.empty() ? now() : tip.front().timeMs;
        v.note = "Added from " + where + " at " + sha7(head) + (tip.empty() ? std::string() : ": " + tip.front().subject);
        np.versions.push_back(std::move(v));
        np.samples = tree->samples;
        np.createdMs = now();
        const std::optional<std::string> name = projectstore::add(std::move(np), &why);
        if (!name)
            return undo(failed("Not added: " + why + "."));
        const std::string id = projectstore::idOf(*name, &why);
        if (id.empty())
            return failed("Added as \"" + *name + "\", but not linked: " + why + ".");
        // The folder named after the project now that it has one (left at its first name when it cannot be).
        fs::path named;
        for (int k = 1; k < 100 && named.empty(); ++k)
        {
            const fs::path p = root / files::pathOf(k == 1 ? folderBase(*name, id) : folderBase(*name, id) + "-" + std::to_string(k));
            if (present(p))
                continue;
            std::error_code ec;
            fs::rename(folder, p, ec);
            if (!ec)
                named = p;
            else
                break;
        }
        if (!named.empty())
            folder = named;
        c.folder = files::utf8Of(folder);
        projectstore::Link link;
        link.id = id;
        link.folder = files::utf8Of(folder.filename());
        link.remote = remote;
        link.branch = branchNow;
        link.committed = 1;
        link.commit = head;
        link.written = projecttree::filesOf(tree->version);
        link.ahead = link.behind = 0;
        link.syncedMs = link.checkedMs = now();
        recentOf(c, link);
        if (!projectstore::setLink(link, &why))
            return failed("Added as \"" + *name + "\", but not linked: " + why + ".");
        Outcome o;
        o.ok = true;
        o.project = *name;
        o.version = 1;
        o.words = "Added \"" + *name + "\" from " + where + ": version 1 is its newest commit (" + sha7(head) + ")."
                + heldWords(*tree);
        return o;
    }

    Outcome disconnect(const std::string& project)
    {
        std::string why;
        std::optional<projectstore::Project> p = projectstore::load(project, &why);
        if (!p)
            return failed("Not disconnected: " + why + ".");
        const std::string id = projectstore::idOf(*p, &why);     // a copy's own (linkOfProject)
        if (id.empty())
            return failed("Not disconnected: " + why + ".");
        const std::optional<projectstore::Link> l = projectstore::linkOf(id);
        if (!l)
            return failed("\"" + ownName(project) + "\" is not linked to a git repository.");
        if (!projectstore::removeLink(l->id, &why))
            return failed("Not disconnected: " + why + ".");
        Outcome o;
        o.ok = true;
        o.words = "Disconnected from " + shortRemote(l->remote) + ". The project stays, and so does its folder: " + folderOf(*l) + ".";
        return o;
    }
}
