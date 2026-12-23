// Source/plugin/Git.cpp: see Git.h. CLAUDE.md, "Git", gives the rules each run keeps.
#include "plugin/Git.h"

#include "plugin/FileReplace.h"

#include "Product.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <random>
#include <sstream>
#include <thread>

namespace playground::git
{
    namespace
    {
        namespace fs = std::filesystem;

        // The variables that would point git at another repository, index or object store than the folder's (a host
        // started from a git hook, a terminal's leftovers), and the dates a commit would otherwise take: never passed on.
        const std::vector<std::string> kUnset{ "GIT_DIR", "GIT_WORK_TREE", "GIT_INDEX_FILE", "GIT_OBJECT_DIRECTORY",
                                               "GIT_ALTERNATE_OBJECT_DIRECTORIES", "GIT_COMMON_DIR", "GIT_NAMESPACE",
                                               "GIT_PREFIX", "GIT_AUTHOR_DATE", "GIT_COMMITTER_DATE", "GIT_EDITOR",
                                               "LANGUAGE", "LANG" };

        bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

        std::string trimmed(std::string s)
        {
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))
                s.pop_back();
            std::size_t from = 0;
            while (from < s.size() && std::isspace(static_cast<unsigned char>(s[from])))
                ++from;
            return s.substr(from);
        }

        // An empty folder of the plugin's that core.hooksPath names, so that no hook runs (the repository's, the user's
        // own core.hooksPath's, a template's): a private one in the temporary folder, made for one run of git and gone with
        // it (but one that something was put in: that is not this code's to remove). path() "" when none could be made.
        class HooksFolder
        {
        public:
            HooksFolder()
            {
                std::error_code ec;
                const fs::path tmp = fs::temp_directory_path(ec);
                if (ec)
                    return;
                std::random_device rd;
                for (int attempt = 0; attempt < 16 && made_.empty(); ++attempt)
                {
                    char name[64];
                    std::snprintf(name, sizeof name, "%sgit-hooks-%08x%08x", product::kEnvPrefix, static_cast<unsigned>(rd()),
                                  static_cast<unsigned>(rd()));
                    if (const fs::path folder = tmp / name; fs::create_directory(folder, ec) && !ec)
                        made_ = folder;
                }
#if !defined(_WIN32)
                if (!made_.empty())
                    fs::permissions(made_, fs::perms::owner_all, fs::perm_options::replace, ec);
#endif
            }
            ~HooksFolder()
            {
                std::error_code ec;
                if (!made_.empty())
                    fs::remove(made_, ec);                       // an empty one alone
            }
            HooksFolder(const HooksFolder&) = delete;
            HooksFolder& operator=(const HooksFolder&) = delete;
            std::string path() const { return made_.empty() ? std::string() : files::utf8Of(made_); }   // run::run reads it as UTF-8

        private:
            fs::path made_;
        };

        // Git's last lines on stderr, the hints left out, as they are: at most four, the first that says what failed
        // among them (advice may follow it: a lock's names the file, five lines before the last).
        std::string lastLines(const std::string& err)
        {
            std::vector<std::string> lines;
            std::istringstream in(err);
            std::string line;
            while (std::getline(in, line))
            {
                line = trimmed(line);
                if (!line.empty() && line.rfind("hint:", 0) != 0)
                    lines.push_back(line);
            }
            std::size_t from = lines.size() > 4 ? lines.size() - 4 : 0;
            std::string out;
            const auto said = std::find_if(lines.begin(), lines.end(), [](const std::string& l) {
                return l.rfind("fatal:", 0) == 0 || l.rfind("error:", 0) == 0;
            });
            if (said != lines.end() && static_cast<std::size_t>(said - lines.begin()) < from)
            {
                out = *said;
                ++from;
            }
            for (std::size_t i = from; i < lines.size(); ++i)
                out += (out.empty() ? "" : "\n") + lines[i];
            return out;
        }

        Outcome outcomeOf(const run::Result& r, const std::string& what, int timeoutMs)
        {
            Outcome o;
            o.ended = r.ended;
            o.code = r.code;
            o.out = r.out;
            o.outCut = r.outCut;
            o.ok = r.ok();
            if (o.ok)
                return o;
            const std::string said = lastLines(r.err);
            if (r.ended == run::Ended::exited && !said.empty())
                o.why = said;
            else
            {
                o.why = "git " + what + " " + run::describe(r, timeoutMs);
                if (!said.empty() && r.ended != run::Ended::notStarted)
                    o.why += ":\n" + said;
            }
            return o;
        }

        Outcome refused(const std::string& why)
        {
            Outcome o;
            o.why = why;
            return o;
        }

        // git with the fixed options and environment, and `env`'s variables over them (commitAll's dates).
        Outcome callWith(const Context& c, const std::vector<std::string>& args, bool network,
                         const std::vector<std::pair<std::string, std::string>>& env)
        {
            if (c.git.empty())
                return refused(notFoundWords());
            const HooksFolder none;
            const std::string hooks = none.path();
            if (hooks.empty())
                return refused("Git was not run: no empty folder for its hooks could be made in the temporary folder.");
            run::Request r;
            r.args = { c.git,
                       "-c", "protocol.ext.allow=never",
                       "-c", "core.hooksPath=" + hooks,
                       "-c", "core.fsmonitor=false",
                       "-c", "gc.auto=0",
                       "-c", "maintenance.auto=false" };
            if (!c.folder.empty())
            {
                r.args.push_back("-C");
                r.args.push_back(c.folder);
            }
            r.args.insert(r.args.end(), args.begin(), args.end());
            r.env = { { "GIT_TERMINAL_PROMPT", "0" },
                      { "GIT_ALLOW_PROTOCOL", c.allowFile ? "https:ssh:file" : "https:ssh" },
                      { "GIT_MERGE_AUTOEDIT", "no" },
                      { "LC_ALL", "C" } };
            // ssh fails at once rather than wait for a passphrase, unless the user's environment chose an ssh.
            const char* sshCommand = std::getenv("GIT_SSH_COMMAND");
            const char* ssh = std::getenv("GIT_SSH");
            if ((sshCommand == nullptr || *sshCommand == '\0') && (ssh == nullptr || *ssh == '\0'))
                r.env.push_back({ "GIT_SSH_COMMAND", "ssh -o BatchMode=yes" });
            r.unset = kUnset;
            for (const auto& kv : env)
            {
                r.unset.erase(std::remove(r.unset.begin(), r.unset.end(), kv.first), r.unset.end());
                r.env.push_back(kv);
            }
            r.timeoutMs = network ? c.networkMs : c.localMs;
            r.cancel = c.cancel;
            r.outLimit = c.outLimit;
            // The index's lock: one this git left behind, ended by force, would fail every later call there. Tried again for a
            // moment while it does not go: on Windows a process that is ending, or a scanner, may still hold it open.
            std::error_code ec;
            const fs::path lock = c.folder.empty() ? fs::path() : files::pathOf(c.folder) / ".git" / "index.lock";
            const bool lockedBefore = !lock.empty() && fs::exists(fs::symlink_status(lock, ec));
            const run::Result res = run::run(r);
            if (res.forced && !lock.empty() && !lockedBefore)
                for (const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(files::kWaitMs);
                     !fs::remove(lock, ec) && ec && std::chrono::steady_clock::now() < until;)
                    std::this_thread::sleep_for(std::chrono::milliseconds(files::kRetryMs));
            return outcomeOf(res, args.empty() ? std::string() : args.front(), r.timeoutMs);
        }

        // A remote's name (origin): as a branch's, with no '/'.
        std::string remoteRefusal(const std::string& remote)
        {
            if (remote.empty() || remote.find('/') != std::string::npos)
                return "The remote's name \"" + remote + "\" cannot be used.";
            return branchRefusal(remote).empty() ? std::string() : "The remote's name \"" + remote + "\" cannot be used.";
        }

        std::string trackingRef(const std::string& remote, const std::string& branch)
        {
            return "refs/remotes/" + remote + "/" + branch;
        }

        // Whether `ref` names a commit here: ok when it does. Git saying that it names none (noSuch: rev-parse's quiet
        // exit 1) is apart from a git that was ended, could not start or found no repository.
        Outcome resolves(const Context& c, const std::string& ref, std::string* sha = nullptr)
        {
            const Outcome o = call(c, { "rev-parse", "--verify", "-q", ref + "^{commit}" });
            if (o.ok && sha != nullptr)
                *sha = trimmed(o.out);
            return o;
        }

        bool noSuch(const Outcome& o) { return o.ended == run::Ended::exited && o.code == 1; }

        // `version`'s first line: "git version 2.43.0" (Windows: "git version 2.43.0.windows.1"). "" when it is none.
        std::string versionOf(const std::string& out)
        {
            const std::string line = out.substr(0, out.find('\n'));
            const std::string lead = "git version ";
            if (line.rfind(lead, 0) != 0)
                return {};
            return trimmed(line.substr(lead.size()));
        }

        Found tryGit(const std::string& path)
        {
            Found f;
            run::Request r;
            r.args = { path, "--version" };
            r.env = { { "LC_ALL", "C" }, { "GIT_TERMINAL_PROMPT", "0" } };
            r.timeoutMs = 10000;
            r.outLimit = 4096;
            const run::Result res = run::run(r);
            if (res.ended == run::Ended::notStarted)
            {
                f.why = path + " could not be run (" + res.why + ").";
                return f;
            }
            const std::string version = res.ok() ? versionOf(res.out) : std::string();
            if (version.empty())
            {
                f.why = path + " is not git (its --version " + (res.ok() ? "says something else" : run::describe(res, r.timeoutMs))
                      + ").";
                return f;
            }
            f.path = res.ended == run::Ended::exited ? run::resolve(path) : path;
            f.version = version;
            return f;
        }

#if defined(__APPLE__)
        // Whether the command line tools are there: /usr/bin/git is only a shim that offers to install them otherwise.
        bool commandLineTools()
        {
            run::Request r;
            r.args = { "/usr/bin/xcode-select", "-p" };
            r.timeoutMs = 10000;
            return run::run(r).ok();
        }
#endif
    }

    std::string notFoundWords()
    {
        return "Git was not found on this computer. Install it (git-scm.com; on a Mac, Apple's command line tools or "
               "Homebrew), or set where it is in Settings.";
    }

    Found find(const std::string& given)
    {
        if (!given.empty())
            return tryGit(given);
        const std::string var = std::string(product::kEnvPrefix) + "GIT";
#if defined(_WIN32)
        // The variable as Windows holds it (wide), given on as UTF-8 (FileReplace.h's pathOf, utf8Of).
        const std::wstring wvar(var.begin(), var.end());
        if (const wchar_t* v = _wgetenv(wvar.c_str()); v != nullptr && *v != L'\0')
            return tryGit(files::utf8Of(fs::path(v)));
#else
        if (const char* v = std::getenv(var.c_str()); v != nullptr && *v != '\0')
            return tryGit(v);
#endif
        std::vector<std::string> places;
#if defined(__APPLE__)
        places = { "/opt/homebrew/bin/git", "/usr/local/bin/git" };
        std::error_code ec;
        for (const std::string& p : places)
            if (fs::is_regular_file(p, ec))
                if (Found f = tryGit(p); f.found())
                    return f;
        if (fs::is_regular_file("/usr/bin/git", ec) && commandLineTools())
            if (Found f = tryGit("/usr/bin/git"); f.found())
                return f;
#elif defined(_WIN32)
        if (const std::string onPath = run::resolve("git.exe"); !onPath.empty())
            if (Found f = tryGit(onPath); f.found())
                return f;
        if (const wchar_t* pf = _wgetenv(L"ProgramFiles"); pf != nullptr && *pf != L'\0')
        {
            // The variable as Windows holds it (wide), the path given on as UTF-8, as run::run reads it.
            const fs::path p = fs::path(pf) / L"Git" / L"cmd" / L"git.exe";
            std::error_code ec;
            if (fs::is_regular_file(p, ec))
                if (Found f = tryGit(files::utf8Of(p)); f.found())
                    return f;
        }
#else
        if (const std::string onPath = run::resolve("git"); !onPath.empty())
            if (Found f = tryGit(onPath); f.found())
                return f;
#endif
        Found none;
        none.why = notFoundWords();
        return none;
    }

    std::string addressRefusal(const std::string& address, bool allowFile)
    {
        if (address.empty())
            return "Give the repository's address.";
        if (address.front() == '-')
            return "A repository's address cannot start with '-'.";
        for (const char ch : address)
        {
            const auto c = static_cast<unsigned char>(ch);
            if (c < 0x20 || c == 0x7f)
                return "A repository's address cannot hold a control character.";
            if (c == ' ')
                return "A repository's address cannot hold a space.";
        }
        // git reads <transport>::<address> as "run that transport's helper" (ext:: runs a command).
        if (has(address, "::"))
            return "That kind of address is not taken: give an https://, ssh:// or user@host:path address.";
        const std::size_t scheme = address.find("://");
        if (scheme != std::string::npos)
        {
            std::string name = address.substr(0, scheme);
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            const std::string rest = address.substr(scheme + 3);
            if (name == "https" || name == "ssh" || (allowFile && name == "file"))
            {
                if (rest.empty() || (name != "file" && (rest.front() == '/' || rest.front() == '-')))
                    return "That address names no host.";
                return {};
            }
            return "Only https:// and ssh:// addresses (or user@host:path) are taken, not " + name + "://.";
        }
        // scp's form: user@host:path, the host before any '/'.
        const std::size_t at = address.find('@');
        const std::size_t colon = address.find(':');
        const std::size_t slash = address.find('/');
        if (at != std::string::npos && at > 0 && colon != std::string::npos && colon > at + 1 && colon + 1 < address.size()
            && (slash == std::string::npos || slash > colon) && address[at + 1] != '-' && address[at + 1] != '[')
            return {};
        return "Give an https://, ssh:// or user@host:path address (a folder on this computer is not taken).";
    }

    std::string branchRefusal(const std::string& b)
    {
        const std::string bad = "The branch's name \"" + b + "\" cannot be used.";
        if (b.empty() || b.front() == '-' || b.front() == '.' || b.front() == '/' || b.back() == '/' || b.back() == '.'
            || has(b, "..") || has(b, "//") || has(b, "/.") || has(b, "@{") || b == "@"
            || (b.size() >= 5 && b.compare(b.size() - 5, 5, ".lock") == 0) || b.size() > 200)
            return bad;
        for (const char ch : b)
        {
            const auto c = static_cast<unsigned char>(ch);
            if (!(std::isalnum(c) || c == '.' || c == '_' || c == '/' || c == '-'))
                return bad;
        }
        return {};
    }

    Outcome call(const Context& c, const std::vector<std::string>& args, bool network)
    {
        return callWith(c, args, network, {});
    }

    Outcome init(const Context& c, const std::string& branch)
    {
        if (const std::string why = branchRefusal(branch); !why.empty())
            return refused(why);
        if (c.git.empty())
            return refused(notFoundWords());   // nothing made
        std::error_code ec;
        fs::create_directories(files::pathOf(c.folder), ec);
        if (Outcome o = call(c, { "init", "-q" }); !o.ok)
            return o;
        ignoreSystemFiles(c);
        // `init -b` needs git 2.28; HEAD pointed at the branch does the same on any.
        return call(c, { "symbolic-ref", "HEAD", "refs/heads/" + branch });
    }

    void ignoreSystemFiles(const Context& c)
    {
        std::error_code ec;
        const fs::path dir = files::pathOf(c.folder) / ".git" / "info", file = dir / "exclude";
        // The folder's own repository alone: a .git that is a link or a file (a worktree's) names one elsewhere.
        if (c.folder.empty() || !fs::is_directory(fs::symlink_status(dir.parent_path(), ec))
            || fs::is_symlink(fs::symlink_status(dir, ec)) || fs::is_symlink(fs::symlink_status(file, ec)))
            return;
        std::string text;
        if (std::ifstream in(file, std::ios::binary); in)
            text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        std::string more;
        for (const char* line : { ".DS_Store", "Thumbs.db", "desktop.ini", "*.????????????????.part" })
        {
            bool named = false;
            std::istringstream lines(text);
            for (std::string l; !named && std::getline(lines, l);)
                named = trimmed(l) == line;
            if (!named)
                more += std::string(line) + "\n";
        }
        if (more.empty())
            return;
        fs::create_directories(dir, ec);
        std::ofstream out(file, std::ios::binary | std::ios::app);
        out << (text.empty() || text.back() == '\n' ? "" : "\n") << more;
    }

    bool systemFile(const std::string& path)
    {
        const std::string name = path.substr(path.find_last_of('/') + 1);
        return name == ".DS_Store" || name == "Thumbs.db" || name == "desktop.ini";
    }

    const std::vector<std::string>& systemFiles()
    {
        static const std::vector<std::string> specs{ ":(glob)**/.DS_Store", ":(glob)**/Thumbs.db", ":(glob)**/desktop.ini" };
        return specs;
    }

    Outcome changed(const Context& c, const std::vector<std::string>& paths, std::vector<std::string>& differ,
                    std::vector<std::string>* ignored)
    {
        differ.clear();
        std::vector<std::string> args{ "status", "--porcelain", "-z", "--untracked-files=all", "--ignored=traditional", "--" };
        args.insert(args.end(), paths.begin(), paths.end());
        Outcome o = call(c, args);
        if (!o.ok || paths.empty())
            return o;
        // "XY path", each ending in NUL; a rename's or a copy's is followed by the path it came from.
        for (std::size_t at = 0; at + 3 < o.out.size();)
        {
            const bool two = o.out.find_first_of("RC", at) < at + 2, hidden = o.out.compare(at, 2, "!!") == 0;
            at += 3;
            for (int k = 0; k < (two ? 2 : 1) && at < o.out.size(); ++k)
            {
                const std::size_t end = std::min(o.out.find('\0', at), o.out.size());
                differ.push_back(o.out.substr(at, end - at));
                if (hidden && ignored != nullptr)
                    ignored->push_back(differ.back());
                at = end + 1;
            }
        }
        return o;
    }

    Outcome changedBetween(const Context& c, const std::string& from, const std::string& to, std::vector<std::string>& paths)
    {
        paths.clear();
        if (from.empty() || to.empty() || from.front() == '-' || to.front() == '-')
            return refused("A comparison needs two commits.");
        Outcome o = call(c, { "diff-tree", "-r", "-z", "--name-only", "--no-renames", from, to, "--" });
        for (std::size_t at = 0; o.ok && at < o.out.size();)
        {
            const std::size_t end = std::min(o.out.find('\0', at), o.out.size());
            paths.push_back(o.out.substr(at, end - at));
            at = end + 1;
        }
        return o;
    }

    Outcome commitAll(const Context& c, const std::string& message, std::int64_t whenMs,
                      const std::vector<std::pair<std::string, std::string>>& trailers, std::string* sha, bool allowEmpty,
                      const std::vector<std::string>& named)
    {
        std::string text = trimmed(message);
        if (text.empty())
            return refused("A commit needs a message.");
        std::string lines;
        for (const auto& [key, value] : trailers)
        {
            const bool keyOk = !key.empty() && std::all_of(key.begin(), key.end(), [](char ch) {
                return std::isalnum(static_cast<unsigned char>(ch)) || ch == '-';
            });
            if (!keyOk || value.empty() || value.find_first_of("\r\n") != std::string::npos)
                return refused("A commit's trailer \"" + key + "\" cannot be used.");
            lines += "\n" + key + ": " + value;
        }
        if (!lines.empty())
            text += "\n" + lines;
        if (Outcome o = call(c, { "add", "-A" }); !o.ok)
            return o;
        if (!named.empty())
        {
            std::vector<std::string> args{ "add", "-f", "--" };
            args.insert(args.end(), named.begin(), named.end());
            if (Outcome o = call(c, args); !o.ok)
                return o;
        }
        std::vector<std::pair<std::string, std::string>> env;
        if (whenMs > 0)
        {
            const std::string date = "@" + std::to_string(whenMs / 1000) + " +0000";
            env = { { "GIT_AUTHOR_DATE", date }, { "GIT_COMMITTER_DATE", date } };
        }
        std::vector<std::string> args{ "commit", "-q", "--no-verify", "--cleanup=whitespace" };
        if (allowEmpty)
            args.push_back("--allow-empty");
        args.push_back("-m");
        args.push_back(text);
        Outcome o = callWith(c, args, false, env);
        if (!o.ok)
        {
            // Git's words for it (their last lines, which `why` holds): "fatal: no email was given and auto-detection
            // is disabled", "fatal: empty ident name ... not allowed", "fatal: unable to auto-detect email address".
            if (has(o.why, "Please tell me who you are") || has(o.why, "empty ident") || has(o.why, "unable to auto-detect")
                || has(o.why, "auto-detection is disabled") || has(o.why, "no name was given") || has(o.why, "no email was given"))
                o.why = "Git does not know who you are, so it cannot commit. Set it once with these two commands:\n"
                        "git config --global user.name \"Your Name\"\n"
                        "git config --global user.email \"you@example.com\"";
            return o;
        }
        if (sha != nullptr)
        {
            Context made = c;
            made.cancel = nullptr;                   // the commit is there: its id is read, whatever is cancelled next
            (void)resolves(made, "HEAD", sha);
        }
        return o;
    }

    Outcome addRemote(const Context& c, const std::string& name, const std::string& address)
    {
        if (const std::string why = remoteRefusal(name); !why.empty())
            return refused(why);
        if (const std::string why = addressRefusal(address, c.allowFile); !why.empty())
            return refused(why);
        return call(c, { "remote", "add", name, "--", address });
    }

    Outcome remoteHas(const Context& c, const std::string& remote, const std::string& branch, bool& hasIt, std::string* sha)
    {
        hasIt = false;
        if (const std::string why = remoteRefusal(remote); !why.empty())
            return refused(why);
        if (const std::string why = branchRefusal(branch); !why.empty())
            return refused(why);
        const std::string ref = "refs/heads/" + branch;
        Outcome o = call(c, { "ls-remote", "--heads", "--", remote, ref }, true);
        if (!o.ok)
            return o;
        std::istringstream in(o.out);
        std::string line;
        while (std::getline(in, line))
        {
            const std::size_t tab = line.find('\t');
            if (tab != std::string::npos && trimmed(line.substr(tab + 1)) == ref)
            {
                hasIt = true;
                if (sha != nullptr)
                    *sha = line.substr(0, tab);
            }
        }
        return o;
    }

    Outcome fetch(const Context& c, const std::string& remote, const std::string& branch)
    {
        if (const std::string why = remoteRefusal(remote); !why.empty())
            return refused(why);
        if (const std::string why = branchRefusal(branch); !why.empty())
            return refused(why);
        return call(c, { "fetch", "-q", "--no-tags", "--", remote, "+refs/heads/" + branch + ":" + trackingRef(remote, branch) },
                    true);
    }

    Outcome push(const Context& c, const std::string& remote, const std::string& branch, bool setUpstream)
    {
        if (const std::string why = remoteRefusal(remote); !why.empty())
            return refused(why);
        if (const std::string why = branchRefusal(branch); !why.empty())
            return refused(why);
        // An explicit refspec with no '+', and no --force of any kind: a remote that moved refuses it.
        std::vector<std::string> args{ "push", "--porcelain" };
        if (setUpstream)
            args.push_back("-u");
        args.push_back("--");
        args.push_back(remote);
        args.push_back("refs/heads/" + branch + ":refs/heads/" + branch);
        Outcome o = call(c, args, true);
        if (!o.ok && (has(o.out, "[rejected]") || has(o.why, "[rejected]"))
            && (has(o.out, "non-fast-forward") || has(o.out, "fetch first") || has(o.why, "non-fast-forward")
                || has(o.why, "fetch first")))
        {
            o.behind = true;
            o.why = "The remote has commits this one does not have: pull first. Nothing was pushed.";
        }
        return o;
    }

    Outcome counts(const Context& c, const std::string& remote, const std::string& branch, Counts& n)
    {
        n = {};
        if (const std::string why = remoteRefusal(remote); !why.empty())
            return refused(why);
        if (const std::string why = branchRefusal(branch); !why.empty())
            return refused(why);
        const std::string theirs = trackingRef(remote, branch);
        const Outcome head = resolves(c, "HEAD");
        if (!head.ok && !noSuch(head))
            return head;
        const Outcome tracked = resolves(c, theirs);
        if (!tracked.ok && !noSuch(tracked))
            return tracked;
        const bool mine = head.ok, remoteHasIt = tracked.ok;
        const auto count = [&](const std::string& range, int& into) {
            Outcome o = call(c, { "rev-list", "--count", range });
            if (o.ok)
                into = std::atoi(trimmed(o.out).c_str());
            return o;
        };
        if (mine && remoteHasIt)
        {
            Outcome o = call(c, { "rev-list", "--left-right", "--count", "HEAD..." + theirs });
            if (o.ok && std::sscanf(o.out.c_str(), "%d %d", &n.ahead, &n.behind) != 2)
            {
                o.ok = false;
                o.why = "git rev-list said \"" + trimmed(o.out) + "\"";
            }
            return o;
        }
        if (mine)
            return count("HEAD", n.ahead);
        if (remoteHasIt)
            return count(theirs, n.behind);
        Outcome none;
        none.ok = true;
        none.ended = run::Ended::exited;
        none.code = 0;
        return none;
    }

    Outcome fastForward(const Context& c, const std::string& remote, const std::string& branch)
    {
        if (const std::string why = remoteRefusal(remote); !why.empty())
            return refused(why);
        if (const std::string why = branchRefusal(branch); !why.empty())
            return refused(why);
        return call(c, { "merge", "-q", "--ff-only", trackingRef(remote, branch) });
    }

    Outcome clone(const Context& c, const std::string& address, const std::string& folder, const std::string& branch)
    {
        if (const std::string why = addressRefusal(address, c.allowFile); !why.empty())
            return refused(why);
        if (!branch.empty())
            if (const std::string why = branchRefusal(branch); !why.empty())
                return refused(why);
        if (folder.empty())
            return refused("A clone needs a folder.");
        Context at = c;
        at.folder.clear();
        std::vector<std::string> args{ "clone", "-q", "--no-tags", "--origin", "origin" };
        if (!branch.empty())
        {
            args.push_back("--branch");
            args.push_back(branch);
        }
        args.push_back("--");
        args.push_back(address);
        args.push_back(folder);
        const Outcome o = call(at, args, true);
        at.folder = folder;
        if (o.ok)
            ignoreSystemFiles(at);
        return o;
    }

    Outcome log(const Context& c, int n, std::vector<Commit>& commits)
    {
        commits.clear();
        if (const Outcome head = resolves(c, "HEAD"); !head.ok)     // a repository with no commit yet: ok, nothing
            return noSuch(head) ? call(c, { "rev-parse", "--git-dir" }) : head;
        return log(c, n, commits, "HEAD");
    }

    Outcome log(const Context& c, int n, std::vector<Commit>& commits, const std::string& range)
    {
        commits.clear();
        if (range.empty() || range.front() == '-')
            return refused("A log needs a range.");
        // --no-show-signature: with log.showSignature on, gpg's lines would come before a signed commit's record.
        Outcome o = call(c, { "log", "-n", std::to_string(std::max(1, n)), "--no-show-signature", "--format=%H%x1f%at%x1f%s%x1e",
                              range, "--" });
        if (!o.ok)
            return o;
        std::size_t from = 0;
        for (;;)
        {
            const std::size_t end = o.out.find('\x1e', from);
            if (end == std::string::npos)
                break;
            const std::string record = trimmed(o.out.substr(from, end - from));
            from = end + 1;
            const std::size_t a = record.find('\x1f');
            const std::size_t b = a == std::string::npos ? a : record.find('\x1f', a + 1);
            if (b == std::string::npos)
                continue;
            Commit commit;
            commit.sha = record.substr(0, a);
            commit.timeMs = std::atoll(record.substr(a + 1, b - a - 1).c_str()) * 1000;
            commit.subject = record.substr(b + 1);
            commits.push_back(std::move(commit));
        }
        return o;
    }

    Outcome show(const Context& c, const std::string& rev, const std::string& path, std::string& bytes)
    {
        bytes.clear();
        // The path is only ever the end of "<rev>:<path>", so one that starts with '-' is no option.
        if (rev.empty() || rev.front() == '-' || path.empty() || path.find(':') != std::string::npos)
            return refused("A file \"" + path + "\" at \"" + rev + "\" cannot be read.");
        Outcome o = call(c, { "cat-file", "blob", rev + ":" + path });
        if (o.ok && o.outCut)
        {
            o.ok = false;
            o.why = path + " is larger than " + std::to_string(c.outLimit >> 20) + " MB.";
            return o;
        }
        if (o.ok)
            bytes = std::move(o.out);
        o.out.clear();
        return o;
    }

    Outcome files(const Context& c, const std::string& rev, std::vector<std::string>& paths)
    {
        paths.clear();
        if (rev.empty() || rev.front() == '-')
            return refused("A tree needs a commit.");
        Outcome o = call(c, { "ls-tree", "-r", "-z", "--name-only", rev, "--" });
        if (!o.ok)
            return o;
        std::size_t from = 0;
        while (from < o.out.size())
        {
            const std::size_t end = o.out.find('\0', from);
            const std::string path = o.out.substr(from, (end == std::string::npos ? o.out.size() : end) - from);
            if (!path.empty())
                paths.push_back(path);
            if (end == std::string::npos)
                break;
            from = end + 1;
        }
        return o;
    }

    Outcome treeFiles(const Context& c, const std::string& rev, std::vector<TreeFile>& out)
    {
        out.clear();
        if (rev.empty() || rev.front() == '-')
            return refused("A tree needs a commit.");
        Outcome o = call(c, { "ls-tree", "-r", "-z", rev, "--" });
        if (o.ok && o.outCut)
        {
            o.ok = false;
            o.why = "The repository has too many files.";
        }
        // "<mode> <type> <id>\t<path>", each ending in NUL.
        for (std::size_t at = 0; o.ok && at < o.out.size();)
        {
            const std::size_t end = std::min(o.out.find('\0', at), o.out.size());
            const std::string line = o.out.substr(at, end - at);
            at = end + 1;
            const std::size_t mode = line.find(' '), type = line.find(' ', mode + 1), tab = line.find('\t');
            if (mode < type && type < tab && tab != std::string::npos)
                out.push_back({ line.substr(0, mode), line.substr(type + 1, tab - type - 1), line.substr(tab + 1) });
        }
        return o;
    }

    Outcome treeWith(const Context& c, const std::string& rev, const std::vector<std::string>& gone, const std::vector<TreeFile>& put,
                     std::string& tree)
    {
        tree.clear();
        if (rev.empty() || rev.front() == '-')
            return refused("A tree needs a commit.");
        const fs::path index = files::besideFor(files::pathOf(c.folder) / ".git" / "playground-index");
        const std::vector<std::pair<std::string, std::string>> env{ { "GIT_INDEX_FILE", files::utf8Of(index) } };
        Outcome o = callWith(c, { "read-tree", rev }, false, env);
        // So many files a run: Windows takes a command line of 32,767 characters at most.
        constexpr std::size_t kAtOnce = 100;
        for (std::size_t at = 0; o.ok && at < gone.size(); at += kAtOnce)
        {
            std::vector<std::string> args{ "update-index", "--force-remove", "--" };
            for (std::size_t i = at; i < std::min(at + kAtOnce, gone.size()); ++i)
                args.push_back(gone[i]);
            o = callWith(c, args, false, env);
        }
        for (std::size_t at = 0; o.ok && at < put.size(); at += kAtOnce)
        {
            std::vector<std::string> args{ "update-index", "--add" };
            for (std::size_t i = at; i < std::min(at + kAtOnce, put.size()); ++i)
            {
                args.push_back("--cacheinfo");
                args.push_back(put[i].mode + "," + put[i].id + "," + put[i].path);
            }
            o = callWith(c, args, false, env);
        }
        if (o.ok)
        {
            o = callWith(c, { "write-tree" }, false, env);
            if (o.ok)
                tree = trimmed(o.out);
        }
        std::error_code ec;
        fs::path lock = index;
        lock += ".lock";                                 // a git ended by force leaves it
        fs::remove(index, ec);
        fs::remove(lock, ec);
        return o;
    }

    std::string resolve(const Context& c, const std::string& rev)
    {
        std::string sha;
        if (rev.empty() || rev.front() == '-' || !resolves(c, rev, &sha).ok)
            return {};
        return sha;
    }

    std::string treeOf(const Context& c, const std::string& rev)
    {
        if (rev.empty() || rev.front() == '-')
            return {};
        const Outcome o = call(c, { "rev-parse", "--verify", "-q", rev + "^{tree}" });
        return o.ok ? trimmed(o.out) : std::string();
    }

    Outcome currentBranch(const Context& c, std::string& branch)
    {
        // Never --short, which says "heads/main" once a tag is named main too.
        Outcome o = call(c, { "symbolic-ref", "-q", "HEAD" });
        branch = o.ok ? trimmed(o.out) : std::string();
        if (const std::string heads = "refs/heads/"; branch.rfind(heads, 0) == 0)
            branch = branch.substr(heads.size());
        o.ok = o.ok || noSuch(o);                    // -q: a detached HEAD is exit 1, saying nothing
        return o;
    }

    std::string currentBranch(const Context& c)
    {
        std::string branch;
        (void)currentBranch(c, branch);
        return branch;
    }

    Outcome head(const Context& c, std::string& sha)
    {
        sha.clear();
        const Outcome o = resolves(c, "HEAD", &sha);
        return noSuch(o) ? call(c, { "rev-parse", "--git-dir" }) : o;
    }

    // ---- Package 05, part 3 ----------------------------------------------------------------------------------------------
    Outcome mergeTree(const Context& c, const std::string& ours, const std::string& theirs, Merged& out)
    {
        out = {};
        if (ours.empty() || theirs.empty() || ours.front() == '-' || theirs.front() == '-')
            return refused("A merge needs two commits.");
        // -z: the tree, then each conflicted file's name as it is (no quoting of a name outside ASCII), each ending in
        // NUL; an empty one ends the list.
        Outcome o = call(c, { "merge-tree", "--write-tree", "-z", "--no-messages", "--name-only", ours, theirs });
        // Exit 0: clean; 1: conflicts (the tree written all the same, with their markers); else git could not.
        if (o.ended == run::Ended::exited && (o.code == 0 || o.code == 1))
        {
            std::size_t at = 0;
            const auto next = [&]() -> std::optional<std::string> {
                if (at >= o.out.size())
                    return std::nullopt;
                const std::size_t end = std::min(o.out.find('\0', at), o.out.size());
                std::string part = o.out.substr(at, end - at);
                at = end + 1;
                return part;
            };
            out.tree = trimmed(next().value_or(std::string()));
            while (const std::optional<std::string> name = next())
            {
                if (name->empty())
                    break;
                if (std::find(out.conflicts.begin(), out.conflicts.end(), *name) == out.conflicts.end())
                    out.conflicts.push_back(*name);
            }
            out.clean = o.code == 0 && !out.tree.empty();
            o.ok = !out.tree.empty();
            if (!o.ok)
                o.why = "git merge-tree said nothing.";
            return o;
        }
        // Exit 129 is git's usage error: a git older than 2.38, which has no --write-tree (it prints its usage).
        if ((o.ended == run::Ended::exited && o.code == 129) || has(o.why, "write-tree") || has(o.why, "usage: git merge-tree")
            || has(o.why, "unknown option"))
        {
            out.unsupported = true;
            o.why = "This git (older than 2.38) cannot merge without touching the folder.";
        }
        return o;
    }

    Outcome commitTree(const Context& c, const std::string& tree, const std::vector<std::string>& parents,
                       const std::string& message, std::int64_t whenMs, std::string& sha)
    {
        sha.clear();
        const std::string text = trimmed(message);
        if (tree.empty() || tree.front() == '-' || text.empty())
            return refused("A commit needs a tree and a message.");
        std::vector<std::string> args{ "commit-tree", tree };
        for (const std::string& p : parents)
        {
            if (p.empty() || p.front() == '-')
                return refused("A commit's parent cannot be \"" + p + "\".");
            args.push_back("-p");
            args.push_back(p);
        }
        args.push_back("-m");
        args.push_back(text);
        std::vector<std::pair<std::string, std::string>> env;
        if (whenMs > 0)
        {
            const std::string date = "@" + std::to_string(whenMs / 1000) + " +0000";
            env = { { "GIT_AUTHOR_DATE", date }, { "GIT_COMMITTER_DATE", date } };
        }
        Outcome o = callWith(c, args, false, env);
        if (o.ok)
            sha = trimmed(o.out);
        else if (has(o.why, "Please tell me who you are") || has(o.why, "empty ident") || has(o.why, "unable to auto-detect")
                 || has(o.why, "auto-detection is disabled") || has(o.why, "no name was given") || has(o.why, "no email was given"))
            o.why = "Git does not know who you are, so it cannot commit. Set it once with these two commands:\n"
                    "git config --global user.name \"Your Name\"\n"
                    "git config --global user.email \"you@example.com\"";
        return o;
    }

    Outcome fastForwardTo(const Context& c, const std::string& commit)
    {
        if (commit.empty() || commit.front() == '-')
            return refused("A fast-forward needs a commit.");
        return call(c, { "merge", "-q", "--ff-only", commit });
    }

    bool mergeUnderWay(const Context& c)
    {
        return resolves(c, "MERGE_HEAD").ok;
    }

    bool isAncestor(const Context& c, const std::string& ancestor, const std::string& of)
    {
        if (ancestor.empty() || of.empty() || ancestor.front() == '-' || of.front() == '-')
            return false;
        return call(c, { "merge-base", "--is-ancestor", ancestor, of }).ok;
    }
}

