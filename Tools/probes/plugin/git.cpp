// PROBE name=plugin.git timeout=300
//
// plugin.git: the user's git run over a folder (plugin/Git.h) and the runner under it (plugin/Run.h). Everything
// happens in the probe's sandbox (<prefix>PREFS_DIR/git): the remotes are bare repositories there, reached as file://
// addresses (GIT_ALLOW_PROTOCOL gains file only because the probe's Context asks), git's own configuration is files of
// the probe's (GIT_CONFIG_GLOBAL, GIT_CONFIG_SYSTEM, HOME and XDG_CONFIG_HOME pointed into the sandbox), and the
// committer is set by environment: the user's configuration, credentials and remotes are never read, and nothing
// reaches a network. git is <prefix>GIT (cmake/Probes.cmake: CMake's GIT_EXECUTABLE); with none, every row is skipped,
// saying so.
//   RUN      (POSIX: /bin/sh as the child) stdout and stderr captured apart and the exit code; the environment's
//            changes and the working folder; stdout cut at its limit (its first bytes) and stderr (its last), the child
//            drained to its end; a timeout and a cancel each kill it and what it started; a descriptor the process left
//            inheritable never reaches the child; an argument holding $(...) reaches it as it is; a program not found
//            said
//   COMMIT   commits in order, each with its message, its date and its trailer; a message's body kept; nothing to
//            commit refused when empty commits are not asked for; no identity: the words that say how to set it
//   PUSH     the first push makes the remote's branch; what is new goes and nothing else (the remote's count);
//            nothing new is fine; a push from behind is refused as `behind` and the remote keeps its commit
//   PULL     fetch with nothing new: counts 0/0, the fast-forward changes nothing; something new: behind 1, the
//            fast-forward brings its file; both sides moved: counted, and the fast-forward refused, HEAD unchanged
//   CLONE    a clone has the remote's commits and files; into a folder holding a file: refused, the file kept; a
//            file:// address without the probe's leave refused before git runs
//   ADDRESS  addressRefusal: https, ssh and user@host:path taken; ext::, a leading dash, a control character, a space,
//            another scheme, a plain path refused; through the helpers nothing is run (no marker, no remote added);
//            git itself, given an ext:: address directly, refuses it (GIT_ALLOW_PROTOCOL, protocol.ext.allow)
//   HOOKS    (POSIX) a repository's own hooks and the global core.hooksPath's do not run for commit or push, where
//            plain git (the control) runs them
//   NOGIT    find() of a path that is not there, of a file that is no git and of a program that is no git: none
//            found, said; with no git the helpers refuse in words and make nothing; find() of the probe's git: its
//            version
// Package 05's projects in git (plugin/ProjectTree.h, GitProjects.h, ProcessorGit.cpp; the store's links), with two store
// folders standing for two machines (projectstore::setDirectoryForTests):
//   TREE     a version's tree read back the same (files, the tab, dials with labels, presets, MIDI, answers, samples,
//            info); README.md and .gitattributes written once; one item a line in project.json; a second write removes
//            what the first listed and the second has not, never a file it did not write nor one the list leaves out;
//            a path that is a link refused, nothing written; a project.json nested 200,000 deep refused
//   LINKS    the links file round-trips; a project renamed on disk keeps its link (by its id)
//   CONNECT  a commit a version, in order, with its note, its date and its trailer; the link; linked twice refused; a
//            remote that is not empty refused and the folder it made gone; a folder there already left as it was (a
//            new one beside it); a remote that cannot be reached and a cancel each leave nothing made; the Git folder
//            a link: refused, nothing made through it
//   PROJECT_PUSH  only the new versions; nothing new is fine; a file in the working folder the plugin did not write left;
//            a remote that moved: behind, nothing forced, the remote's head kept
//   CLONE    Add from Git: a project of its own (its own id) with the remote's files, linked; the other kind's and a
//            repository with no project refused, the folder each made gone; a clone that fails leaves no folder
//   PROJECT_PULL  nothing new; a fast-forward saved as a new version ("Pulled ..."); both sides moved: diverged, nothing
//            changed
//   MERGE    (part 3) two machines on one remote: changes to different files merged clean into a new version
//            ("Merged with ..."), pushed, pulled by the other; the same line changed on both: no merge, the link keeps
//            their commit, the folder, the project and git's state as they were (no merge left under way), a push
//            waits; Compare's side read from memory, nothing written; Keep mine: theirs a version, mine again on top,
//            pushed and pulled by the other; Take theirs: theirs the newest, mine the one before; cut off between Keep
//            mine's saves and its commit, pressing it again finishes, keeping yours, and Take theirs's, its words naming
//            yours; a merge the user left under way in the folder: refused, left as it is; a git older than 2.38 (a
//            stand-in): the pull diverged, saying so, and Keep mine and Take theirs settle it
//   HELD     a colleague's commit (its .gitattributes changing no line end) with CR LF in program.fm, CR LF and a
//            comment outside ASCII in lib.fm and a netlist in Latin-1 (a value's micro sign, one byte): pulled as the
//            editor holds them, the words naming each; a version that changes program.fm alone notes that file alone and
//            pushes, the other two at the remote the colleague's bytes; one that changes lib.fm writes it
//   UTF8     a store folder (and its remote) named in Greek and CJK, outside ASCII and Windows-1252: Connect, Push,
//            the links file written and read back, Add from Git on a second store, Pull; each working folder and file
//            where a UTF-8 path says (project and sample names are ASCII: validFileName, tidyName)
//   JOB      through a Processor: the job connects, links and marks (projectsPolled, gitLink); the listing and the card's
//            link run no git (a git that leaves a marker); a pull opens the new version when the project is open and
//            unedited, and leaves it in the list when it is edited; a chosen git that is no git: the job says so; an
//            exception planted in the job (fminus/Failure.h): failed in its words, and the next press runs
#include "Probe.h"

#include "fminus/Failure.h"

#include "plugin/FactoryStore.h"
#include "plugin/FileReplace.h"
#include "plugin/Git.h"
#include "plugin/GitRecord.h"
#include "plugin/GitProjects.h"
#include "plugin/Processor.h"
#include "plugin/ProjectStore.h"
#include "plugin/ProjectTree.h"
#include "plugin/Run.h"

#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <juce_core/juce_core.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#if !defined(_WIN32)
#include <fcntl.h>
#include <sys/stat.h>
#endif
#include <unistd.h>

namespace pg = playground;
namespace fs = std::filesystem;

namespace
{
    void writeFile(const fs::path& p, const std::string& text)
    {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        std::ofstream f(p, std::ios::binary);
        f << text;
    }

    std::string readFile(const fs::path& p)
    {
        std::ifstream f(p, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }

    bool there(const fs::path& p)
    {
        std::error_code ec;
        return fs::exists(p, ec);
    }
    // ---- Package 05: projects in git -----------------------------------------------------------------------------------
    pg::Sources programOf(const std::string& text)
    {
        return { { "program.fm", text }, { "lib.fm", "// lib.fm: a helper\n" } };
    }

    int childFolders(const fs::path& p)
    {
        std::error_code ec;
        int n = 0;
        if (fs::is_directory(p, ec))
            for (const auto& e : fs::directory_iterator(p, ec))
                n += e.is_directory(ec) ? 1 : 0;
        return n;
    }

    void projectRows(funkgui::test::Probe& P, const fs::path& root, const pg::git::Found& found)
    {
        namespace ps = pg::projectstore;
        namespace gp = pg::gitprojects;
        namespace pt = pg::projecttree;
        std::error_code ec;
        const auto fileUrl = [](const fs::path& p) {
            std::string s = p.generic_string();
            return "file://" + std::string(s.front() == '/' ? "" : "/") + s;
        };
        const auto context = [&](const fs::path& folder) {
            pg::git::Context c;
            c.git = found.path;
            c.folder = folder.string();
            c.allowFile = true;
            return c;
        };
        const auto bareRemote = [&](const std::string& name) {
            const fs::path bare = root / "remotes" / name;
            fs::create_directories(bare, ec);
            pg::git::call(context(bare), { "init", "--bare", "-q" });
            pg::git::call(context(bare), { "symbolic-ref", "HEAD", "refs/heads/main" });
            return bare;
        };
        const auto countOf = [&](const fs::path& repo, const std::string& ref) {
            const pg::git::Outcome o = pg::git::call(context(repo), { "rev-list", "--count", ref });
            return o.ok ? std::atoi(o.out.c_str()) : -1;
        };
        const auto use = [](const fs::path& store) { ps::setDirectoryForTests(juce::File(store.string())); };
        gp::Env env;
        env.git = found.path;
        env.allowFile = true;
        const std::vector<ps::Dial> dials{ { "cutoff", 900.5f, "" }, { "mode", 2.0f, "PITCH" } };

        // ---- TREE --------------------------------------------------------------------------------------------------------
        {
            ps::Project p;
            p.name = "Tree";
            p.info = { "A pad.", "Probe", "Pad", { "warm" }, { "Ambient" } };
            p.presets = { { "Bright", 0, 1, { { "cutoff", 4000.0f, "" } }, "Leads" } };
            ps::Version v;
            v.number = 1;
            v.files = { { "program.fm", "// Tree\nmodule Effect {}\n" }, { "panel.gui", "// panel\n" } };
            v.active = 1;
            v.dials = dials;
            v.midi = { { "cutoff", 1, 74, false } };
            v.circuits = { { "0123456789abcdef", "fminus-circuit-choice 1 probe" } };
            const std::string kick = std::string("RIFF\0\0\0\0WAVEfmt probe bytes \x01\x02\xff", 33);
            v.samples = { { "kick.wav", pg::assets::hashOf(kick) } };
            p.samples = { { pg::assets::hashOf(kick), kick } };
            p.versions = { v };
            const fs::path folder = root / "tree";
            fs::create_directories(folder, ec);
            std::vector<std::string> written, why0;
            std::string why;
            const bool wrote = pt::write(p, v, folder.string(), {}, written, &why);
            const std::optional<pt::Tree> t = pt::read(pt::folderGetter(folder.string()), &why);
            std::printf("tree: wrote %d read %d (%s)\n", wrote ? 1 : 0, t ? 1 : 0, why.c_str());
            const bool same = t && t->version.files == v.files && t->version.active == 1 && t->version.dials == v.dials
                           && t->version.midi == v.midi && t->version.circuits == v.circuits && t->version.samples == v.samples
                           && t->samples.size() == 1 && t->samples[0].bytes == kick && t->presets.size() == 1
                           && t->presets[0].name == "Bright" && t->presets[0].category == "Leads" && t->presets[0].dials == p.presets[0].dials
                           && t->info == p.info && t->name == "Tree";
            P.eq("tree.reads_back", wrote && same ? 1 : 0, 1);
            P.eq("tree.once_files", there(folder / "README.md") && readFile(folder / ".gitattributes").find("samples/* binary") != std::string::npos ? 1 : 0, 1);
            const std::string manifest = readFile(folder / "project.json");
            const bool lineEach = manifest.find("{ \"name\": \"cutoff\", \"value\": 900.5 },\n") != std::string::npos
                               && manifest.find("{ \"name\": \"mode\", \"value\": 2, \"label\": \"PITCH\" }\n") != std::string::npos
                               && manifest.find("\"saved\"") == std::string::npos && manifest.find("\"note\"") == std::string::npos;
            P.eq("tree.one_item_a_line", lineEach ? 1 : 0, 1);
            // The second write: panel.gui gone (the first listed it), notes.txt (the user's) and README.md left.
            writeFile(folder / "notes.txt", "mine\n");
            ps::Version v2 = v;
            v2.files = { v.files[0] };
            v2.active = 0;
            std::vector<std::string> written2;
            pt::write(p, v2, folder.string(), written, written2, &why);
            P.eq("tree.removes_its_own", !there(folder / "panel.gui") && there(folder / "notes.txt") && there(folder / "README.md") ? 1 : 0, 1);
            // A file the last write did not list is left, though the new version has none of that name.
            pt::write(p, v, folder.string(), written2, written, &why);
            pt::write(p, v2, folder.string(), { "project.json", "program.fm" }, written2, &why);
            P.eq("tree.only_listed", there(folder / "panel.gui") ? 1 : 0, 1);
#if !defined(_WIN32)
            const fs::path outside = root / "outside.txt";
            writeFile(outside, "outside\n");
            fs::remove(folder / "program.fm", ec);
            fs::create_symlink(outside, folder / "program.fm", ec);
            std::vector<std::string> w3;
            const bool linked = pt::write(p, v2, folder.string(), written2, w3, &why);
            std::printf("tree: through a link: %d (%s)\n", linked ? 1 : 0, why.c_str());
            P.eq("tree.link_refused", !linked && readFile(outside) == "outside\n" ? 1 : 0, 1);
#else
            probe::skip(P, "tree.link_refused", "a symbolic link needs a privilege on Windows");
#endif
            const auto nested = [](const std::string& path, std::string*) -> std::optional<std::string> {
                return path == pt::kManifest ? "{\"format\": \"funk-playground-git\", \"files\": " + std::string(200000, '[') : std::string("// x\n");
            };
            P.eq("tree.nested_refused", !pt::read(nested, &why) && why.find("damaged") != std::string::npos ? 1 : 0, 1);
        }

        // ---- LINKS -------------------------------------------------------------------------------------------------------
        const fs::path storeA = root / "store-a", storeB = root / "store-b";
        use(storeA);
        {
            ps::saveVersion("Linked One", programOf("// one\n"), 0, dials);
            const std::string id = ps::idOf("Linked One");
            ps::Link l;
            l.id = id;
            l.folder = "Linked One-" + id.substr(0, 8);
            l.remote = "https://example.invalid/me/one.git";
            l.committed = 1;
            l.commit = "0123456789abcdef0123456789abcdef01234567";
            l.ahead = 0;
            l.behind = 2;
            l.written = { "project.json", "program.fm" };
            l.recent = { { "0123456", "Version 1: first save", 1700000000000 } };
            const bool set = ps::setLink(l);
            const std::optional<ps::Link> back = ps::linkOf(id);
            P.eq("links.round_trip", set && back && *back == l && there(storeA / ps::kLinksFile) ? 1 : 0, 1);
            fs::rename(storeA / "Linked One.fmproject", storeA / "Renamed.fmproject", ec);
            std::string seen;
            for (const ps::Entry& e : ps::list())
                if (e.name == "Renamed")
                    seen = e.id;
            P.eq("links.rename_keeps", !seen.empty() && ps::linkOf(seen).has_value() ? 1 : 0, 1);
            ps::removeLink(id);
            P.eq("links.removed", ps::linkOf(id).has_value() ? 0 : 1, 1);
        }

        // ---- CONNECT -----------------------------------------------------------------------------------------------------
        const fs::path glass = bareRemote("glass.git");
        const fs::path gitDir = storeA / ps::kGitFolderName;
        std::string glassFolder;
        {
            for (int k = 1; k <= 3; ++k)
                ps::saveVersion("Glass Bloom", programOf("// glass " + std::to_string(k) + "\n"), 0, dials);
            const std::optional<ps::Project> p = ps::load("Glass Bloom");
            const gp::Outcome o = gp::connect(env, "Glass Bloom", fileUrl(glass), "main");
            std::printf("connect: %d \"%s\"\n", o.ok ? 1 : 0, o.words.c_str());
            P.eq("connect.ok", o.ok && countOf(glass, "main") == 3 ? 1 : 0, 1);
            const pg::git::Outcome lg = pg::git::call(context(glass), { "log", "--reverse", "--format=%at|%s|%(trailers:key=Playground-Version,valueonly)%x1e", "main" });
            bool inOrder = p.has_value() && lg.ok;
            std::size_t from = 0;
            for (int k = 0; inOrder && k < 3; ++k)
            {
                const std::size_t end = lg.out.find('\x1e', from);
                std::string rec = lg.out.substr(from, end - from);
                from = end + 1;
                while (!rec.empty() && (rec.front() == '\n' || rec.front() == ' '))
                    rec.erase(rec.begin());
                const ps::Version& v = p->versions[static_cast<std::size_t>(k)];
                const std::string wanted = std::to_string(v.savedMs / 1000) + "|Version " + std::to_string(v.number) + ": " + v.note + "|"
                                         + std::to_string(v.number);
                std::printf("connect: commit %d \"%s\" (wanted \"%s\")\n", k, rec.c_str(), wanted.c_str());
                inOrder = rec.rfind(wanted, 0) == 0;
            }
            P.eq("connect.commit_a_version", inOrder ? 1 : 0, 1);
            const std::optional<ps::Link> l = p ? ps::linkOf(p->id) : std::nullopt;
            glassFolder = l ? gp::folderOf(*l) : std::string();
            P.eq("connect.linked", l && l->committed == 3 && l->branch == "main" && there(fs::path(glassFolder) / "project.json") ? 1 : 0, 1);
            P.eq("connect.twice_refused", gp::connect(env, "Glass Bloom", fileUrl(glass), "main").ok ? 0 : 1, 1);

            ps::saveVersion("Other", programOf("// other\n"), 0, dials);
            const int before = childFolders(gitDir);
            const gp::Outcome full = gp::connect(env, "Other", fileUrl(glass), "main");
            std::printf("connect: not empty \"%s\"\n", full.words.c_str());
            P.eq("connect.not_empty_refused", !full.ok && full.words.find("not empty") != std::string::npos && childFolders(gitDir) == before ? 1 : 0, 1);

            // A folder of the name Connect would take, there already: left as it was, a new one beside it.
            ps::saveVersion("Third", programOf("// third\n"), 0, dials);
            const std::string thirdId = ps::idOf("Third");
            const fs::path existing = gitDir / ("Third-" + thirdId.substr(0, 8));
            writeFile(existing / "keep.txt", "the user's\n");
            const gp::Outcome third = gp::connect(env, "Third", fileUrl(bareRemote("third.git")), "main");
            const std::optional<ps::Link> tl = ps::linkOf(thirdId);
            P.eq("connect.existing_left", third.ok && tl && tl->folder == existing.filename().string() + "-2"
                                              && readFile(existing / "keep.txt") == "the user's\n" && !there(existing / ".git") ? 1 : 0, 1);

            // A remote that cannot be reached, and a cancel: nothing made stays.
            ps::saveVersion("Fourth", programOf("// fourth\n"), 0, dials);
            const int before4 = childFolders(gitDir);
            const gp::Outcome gone = gp::connect(env, "Fourth", fileUrl(root / "remotes" / "no-such.git"), "main");
            std::printf("connect: unreachable \"%s\"\n", gone.words.c_str());
            P.eq("connect.unreachable_nothing_left", !gone.ok && childFolders(gitDir) == before4 && !ps::linkOf(ps::idOf("Fourth")) ? 1 : 0, 1);
            std::atomic<bool> stop{ true };
            gp::Env stopped = env;
            stopped.cancel = &stop;
            const gp::Outcome cancelled = gp::connect(stopped, "Fourth", fileUrl(bareRemote("fourth.git")), "main");
            P.eq("connect.cancel_nothing_left", !cancelled.ok && cancelled.cancelled && childFolders(gitDir) == before4 ? 1 : 0, 1);
#if !defined(_WIN32)
            // The Git folder a link: refused, nothing made through it.
            const fs::path elsewhere = root / "elsewhere";
            fs::create_directories(elsewhere, ec);
            fs::rename(gitDir, storeA / "Git.real", ec);
            fs::create_directory_symlink(elsewhere, gitDir, ec);
            const gp::Outcome viaLink = gp::connect(env, "Fourth", fileUrl(bareRemote("fourth.git")), "main");
            std::printf("connect: through a link \"%s\"\n", viaLink.words.c_str());
            P.eq("connect.link_refused", !viaLink.ok && childFolders(elsewhere) == 0 ? 1 : 0, 1);
            fs::remove(gitDir, ec);
            fs::rename(storeA / "Git.real", gitDir, ec);
#else
            probe::skip(P, "connect.link_refused", "a symbolic link needs a privilege on Windows");
#endif
        }

        // ---- PUSH --------------------------------------------------------------------------------------------------------
        {
            ps::saveVersion("Glass Bloom", programOf("// glass 4\n"), 0, dials);
            const gp::Outcome o = gp::push(env, "Glass Bloom");
            std::printf("push: \"%s\"\n", o.words.c_str());
            P.eq("project_push.only_new", o.ok && countOf(glass, "main") == 4 ? 1 : 0, 1);
            const gp::Outcome again = gp::push(env, "Glass Bloom");
            P.eq("project_push.nothing_new", again.ok && countOf(glass, "main") == 4 ? 1 : 0, 1);
            writeFile(fs::path(glassFolder) / "mine.txt", "the user's own\n");
            ps::saveVersion("Glass Bloom", programOf("// glass 5\n"), 0, dials);
            const gp::Outcome kept = gp::push(env, "Glass Bloom");
            P.eq("project_push.foreign_left", kept.ok && readFile(fs::path(glassFolder) / "mine.txt") == "the user's own\n" ? 1 : 0, 1);
            // Another machine pushes first: this one is behind, nothing forced.
            const fs::path other = root / "other-glass";
            pg::git::clone(context(root), fileUrl(glass), other.string(), "main");
            writeFile(other / "program.fm", "// from elsewhere\n");
            pg::git::commitAll(context(other), "From elsewhere", 0, {});
            pg::git::push(context(other), "origin", "main");
            std::string theirs;
            pg::git::head(context(other), theirs);
            ps::saveVersion("Glass Bloom", programOf("// glass 6\n"), 0, dials);
            const gp::Outcome behind = gp::push(env, "Glass Bloom");
            std::printf("push: behind \"%s\"\n", behind.words.c_str());
            P.eq("project_push.behind_not_forced", !behind.ok && behind.behind && pg::git::resolve(context(glass), "main") == theirs ? 1 : 0, 1);
        }

        // ---- CLONE and PULL: a second machine ----------------------------------------------------------------------------
        const fs::path padRemote = bareRemote("pad-project.git");
        {
            ps::saveVersion("Pad", programOf("// pad 1\n"), 0, dials);
            ps::saveVersion("Pad", programOf("// pad 2\n"), 0, dials);
            gp::connect(env, "Pad", fileUrl(padRemote), "main");
            const std::string idA = ps::idOf("Pad");
            use(storeB);
            const gp::Outcome added = gp::add(env, fileUrl(padRemote), "");
            std::printf("clone: \"%s\"\n", added.words.c_str());
            const std::optional<ps::Project> b = ps::load(added.project);
            P.eq("clone.own_project", added.ok && b && b->id != idA && b->versions.size() == 1
                                          && b->latest().files == programOf("// pad 2\n") && b->latest().dials == dials && ps::linkOf(b->id) ? 1 : 0, 1);
            const fs::path gitB = storeB / ps::kGitFolderName;
            const int beforeB = childFolders(gitB);
            // The other kind's project, and a repository with no project: refused, the folder each made gone.
            const fs::path otherKind = root / "other-kind";
            pg::git::init(context(otherKind), "main");
            writeFile(otherKind / "project.json", std::string("{ \"format\": \"funk-playground-git\", \"version\": 1, \"kind\": \"")
                                                     + (pg::product::kIsInstrument ? "effect" : "instrument")
                                                     + "\", \"name\": \"X\", \"files\": [ \"program.fm\" ] }\n");
            writeFile(otherKind / "program.fm", "// x\n");
            pg::git::commitAll(context(otherKind), "Another kind's", 0, {});
            const fs::path kindRemote = bareRemote("kind.git");
            pg::git::addRemote(context(otherKind), "origin", fileUrl(kindRemote));
            pg::git::push(context(otherKind), "origin", "main");
            const gp::Outcome kind = gp::add(env, fileUrl(kindRemote), "");
            std::printf("clone: other kind \"%s\"\n", kind.words.c_str());
            P.eq("clone.other_kind_refused", !kind.ok && kind.words.find("playground") != std::string::npos && childFolders(gitB) == beforeB ? 1 : 0, 1);
            const fs::path plain = root / "plain";
            pg::git::init(context(plain), "main");
            writeFile(plain / "README.md", "# not a project\n");
            pg::git::commitAll(context(plain), "Just a readme", 0, {});
            const fs::path plainRemote = bareRemote("plain.git");
            pg::git::addRemote(context(plain), "origin", fileUrl(plainRemote));
            pg::git::push(context(plain), "origin", "main");
            const gp::Outcome none = gp::add(env, fileUrl(plainRemote), "");
            P.eq("clone.no_project_refused", !none.ok && childFolders(gitB) == beforeB ? 1 : 0, 1);
            const gp::Outcome failed = gp::add(env, fileUrl(root / "remotes" / "no-such.git"), "");
            P.eq("clone.failed_no_folder", !failed.ok && childFolders(gitB) == beforeB ? 1 : 0, 1);

            const gp::Outcome nothing = gp::pull(env, added.project);
            P.eq("project_pull.nothing_new", nothing.ok && nothing.version == 0 && nothing.words.find("Nothing new") != std::string::npos ? 1 : 0, 1);
            use(storeA);
            ps::saveVersion("Pad", programOf("// pad 3\n"), 0, dials);
            gp::push(env, "Pad");
            use(storeB);
            const gp::Outcome pulled = gp::pull(env, added.project);
            const std::optional<ps::Project> b2 = ps::load(added.project);
            std::printf("pull: \"%s\" -> v%d \"%s\"\n", pulled.words.c_str(), pulled.version, b2 ? b2->latest().note.c_str() : "");
            P.eq("project_pull.fast_forward", pulled.ok && pulled.version == 2 && b2 && b2->latest().files == programOf("// pad 3\n")
                                          && b2->latest().note.rfind("Pulled ", 0) == 0 ? 1 : 0, 1);
            // Both sides move: diverged, nothing changed here.
            ps::saveVersion(added.project, programOf("// pad 3, here\n"), 0, dials);
            use(storeA);
            ps::saveVersion("Pad", programOf("// pad 4, there\n"), 0, dials);
            gp::push(env, "Pad");
            use(storeB);
            const int versionsBefore = ps::load(added.project) ? ps::load(added.project)->latest().number : -1;
            const gp::Outcome diverged = gp::pull(env, added.project);
            std::printf("pull: diverged \"%s\"\n", diverged.words.c_str());
            P.eq("project_pull.diverged", !diverged.ok && diverged.diverged && ps::load(added.project)->latest().number == versionsBefore ? 1 : 0, 1);
        }

        // ---- MERGE (part 3): both sides moved ----------------------------------------------------------------------------
        {
            // Two machines on one remote: A ("Duo") and B (its clone).
            use(storeA);
            const fs::path duoRemote = bareRemote("duo.git");
            const pg::Sources base{ { "program.fm", "// duo\n// line 2\n// line 3\n" }, { "lib.fm", "// lib\n// lib 2\n" } };
            ps::saveVersion("Duo", base, 0, dials);
            gp::connect(env, "Duo", fileUrl(duoRemote), "main");
            use(storeB);
            const std::string duoB = gp::add(env, fileUrl(duoRemote), "").project;
            const auto linkB = [&] {
                const std::optional<ps::Project> p = ps::load(duoB);
                return p ? ps::linkOf(p->id) : std::nullopt;
            };
            const auto folderB = [&] {
                const std::optional<ps::Link> l = linkB();
                return l ? pg::files::pathOf(gp::folderOf(*l)) : fs::path();
            };
            // A changes program.fm, B lib.fm: different files, the same dials: merged clean.
            use(storeA);
            pg::Sources a1 = base;
            a1[0].text = "// duo, from A\n// line 2\n// line 3\n";
            ps::saveVersion("Duo", a1, 0, dials);
            gp::push(env, "Duo");
            use(storeB);
            pg::Sources b1 = base;
            b1[1].text = "// lib, from B\n// lib 2\n";
            ps::saveVersion(duoB, b1, 0, dials);
            const gp::Outcome merged = gp::pull(env, duoB);
            const std::optional<ps::Project> pm = ps::load(duoB);
            std::printf("merge: clean \"%s\"\n", merged.words.c_str());
            const bool both = pm && pm->latest().files.size() == 2 && pm->latest().files[0].text == a1[0].text
                           && pm->latest().files[1].text == b1[1].text;
            P.eq("merge.clean", merged.ok && both && pm->latest().note.rfind("Merged with ", 0) == 0 && linkB() && linkB()->theirs.empty()
                                    && readFile(folderB() / "program.fm") == a1[0].text ? 1 : 0, 1);
            P.eq("merge.clean_pushes", gp::push(env, duoB).ok ? 1 : 0, 1);
            use(storeA);
            gp::pull(env, "Duo");
            const std::optional<ps::Project> pa = ps::load("Duo");
            P.eq("merge.other_side_pulls", pa && pm && pa->latest().files == pm->latest().files ? 1 : 0, 1);

            // Both change the same line of program.fm: no merge; the folder and the project as they were.
            const auto conflict = [&](const std::string& tag) {
                use(storeA);
                gp::pull(env, "Duo");                    // A takes what B pushed last, so its push goes
                pg::Sources a = ps::load("Duo")->latest().files;
                a[0].text = "// duo, A says " + tag + "\n// line 2\n// line 3\n";
                ps::saveVersion("Duo", a, 0, dials);
                gp::push(env, "Duo");
                use(storeB);
                pg::Sources b = ps::load(duoB)->latest().files;
                b[0].text = "// duo, B says " + tag + "\n// line 2\n// line 3\n";
                ps::saveVersion(duoB, b, 0, dials);
                return std::make_pair(a, b);
            };
            const auto [ta, tb] = conflict("one");
            const int before = ps::load(duoB)->latest().number;
            const gp::Outcome clash = gp::pull(env, duoB);
            std::printf("merge: conflict \"%s\"\n", clash.words.c_str());
            P.eq("merge.conflict_kept_apart", !clash.ok && clash.diverged && clash.words.find("program.fm") != std::string::npos
                                                  && linkB() && !linkB()->theirs.empty() && ps::load(duoB)->latest().number == before
                                                  && readFile(folderB() / "program.fm") == tb[0].text
                                                  && !pg::git::mergeUnderWay(context(folderB())) ? 1 : 0, 1);
            P.eq("merge.push_waits", gp::push(env, duoB).ok ? 0 : 1, 1);
            // Compare: their side from memory, nothing written.
            std::string sha, why;
            const std::optional<pt::Tree> theirs = gp::theirsOf(env, duoB, sha, why);
            P.eq("merge.compare_from_memory", theirs && theirs->version.files[0].text == ta[0].text
                                                  && ps::load(duoB)->latest().number == before
                                                  && readFile(folderB() / "program.fm") == tb[0].text ? 1 : 0, 1);
            // Keep mine: theirs a version, mine again on top, a merge commit; pushed, the other side has it.
            const gp::Outcome kept = gp::keepMine(env, duoB);
            const std::optional<ps::Project> pk = ps::load(duoB);
            std::printf("merge: keep mine \"%s\"\n", kept.words.c_str());
            const std::size_t nk = pk ? pk->versions.size() : 0;
            P.eq("merge.keep_mine", kept.ok && pk && nk >= 2 && pk->latest().number == before + 2 && pk->latest().files[0].text == tb[0].text
                                        && pk->versions[nk - 2].files[0].text == ta[0].text && linkB()->theirs.empty()
                                        && readFile(folderB() / "program.fm") == tb[0].text ? 1 : 0, 1);
            P.eq("merge.keep_mine_pushes", gp::push(env, duoB).ok ? 1 : 0, 1);
            use(storeA);
            gp::pull(env, "Duo");
            P.eq("merge.keep_mine_reaches", ps::load("Duo")->latest().files[0].text == tb[0].text ? 1 : 0, 1);

            // Take theirs: theirs the newest version, mine the one before.
            const auto [ua, ub] = conflict("two");
            gp::pull(env, duoB);
            const int mine = ps::load(duoB)->latest().number;
            const gp::Outcome took = gp::takeTheirs(env, duoB);
            const std::optional<ps::Project> pt2 = ps::load(duoB);
            std::printf("merge: take theirs \"%s\"\n", took.words.c_str());
            P.eq("merge.take_theirs", took.ok && pt2 && pt2->latest().number == mine + 1 && pt2->latest().files[0].text == ua[0].text
                                          && pt2->version(mine) != nullptr && pt2->version(mine)->files[0].text == ub[0].text
                                          && readFile(folderB() / "program.fm") == ua[0].text && linkB()->theirs.empty() ? 1 : 0, 1);
            P.eq("merge.take_theirs_pushes", gp::push(env, duoB).ok ? 1 : 0, 1);

            // Cut off between Keep mine's saves and its commit: the link still says diverged; pressing it again finishes.
            const auto [va, vb] = conflict("three");
            gp::pull(env, duoB);
            {
                ps::Version theirsV = ps::load(duoB)->latest();
                theirsV.files[0].text = va[0].text;
                ps::addVersion(duoB, theirsV, {}, 0, "Theirs, cut off", {}, nullptr);   // as a first try left it
            }
            const gp::Outcome again = gp::keepMine(env, duoB);
            std::printf("merge: again \"%s\"\n", again.words.c_str());
            P.eq("merge.cut_off_finishes", again.ok && linkB()->theirs.empty() && ps::load(duoB)->latest().files[0].text == vb[0].text
                                               && gp::push(env, duoB).ok ? 1 : 0, 1);

            // A merge the user left under way in the folder: refused, left as it is.
            conflict("four");
            pg::git::fetch(context(folderB()), "origin", "main");
            gp::push(env, duoB);                         // commits B's version (the push itself is refused: behind)
            pg::git::call(context(folderB()), { "merge", "--no-commit", "--no-ff", "refs/remotes/origin/main" });
            const bool underWay = pg::git::mergeUnderWay(context(folderB()));
            const gp::Outcome refused = gp::pull(env, duoB);
            std::printf("merge: under way %d \"%s\"\n", underWay ? 1 : 0, refused.words.c_str());
            P.eq("merge.users_merge_left", underWay && !refused.ok && refused.words.find("under way") != std::string::npos
                                               && pg::git::mergeUnderWay(context(folderB())) ? 1 : 0, 1);
            pg::git::call(context(folderB()), { "merge", "--abort" });

            // Take theirs pressed again after a first press cut off once their side was saved: it finishes, and its words
            // name yours (the version last committed), not the side it saved before.
            use(storeB);
            gp::push(env, duoB);                         // B's version from "four" committed; settle it first
            gp::pull(env, duoB);
            gp::keepMine(env, duoB);
            gp::push(env, duoB);
            const auto [xa, xb] = conflict("five");
            gp::pull(env, duoB);
            const int yours = linkB() ? linkB()->committed : -1;
            {
                ps::Version theirsV = ps::load(duoB)->latest();
                theirsV.files[0].text = xa[0].text;
                ps::addVersion(duoB, theirsV, {}, 0, "Took theirs, cut off", {}, nullptr);
            }
            const gp::Outcome tookAgain = gp::takeTheirs(env, duoB);
            std::printf("merge: take theirs again \"%s\" (yours v%d)\n", tookAgain.words.c_str(), yours);
            P.eq("merge.take_theirs_cut_off", tookAgain.ok && linkB()->theirs.empty() && ps::load(duoB)->latest().files[0].text == xa[0].text
                                                  && tookAgain.words.find("yours stays version " + std::to_string(yours) + ".") != std::string::npos
                                                  && gp::push(env, duoB).ok ? 1 : 0, 1);
            (void)xb;
#if !defined(_WIN32)
            // A git older than 2.38 (a stand-in that answers merge-tree --write-tree as one does: its usage, exit 129): no
            // dead end; the pull is diverged, saying so, and Keep mine and Take theirs settle it.
            const fs::path oldGit = root / "old-git";
            writeFile(oldGit, "#!/bin/sh\nfor a in \"$@\"; do [ \"$a\" = \"--write-tree\" ] && { echo 'usage: git merge-tree "
                              "[--write-tree] [<options>] <branch1> <branch2>' >&2; exit 129; }; done\nexec '"
                                  + found.path + "' \"$@\"\n");
            fs::permissions(oldGit, fs::perms::owner_all, ec);
            gp::Env old = env;
            old.git = oldGit.string();
            conflict("six");
            const gp::Outcome oldPull = gp::pull(old, duoB);
            std::printf("merge: old git \"%s\"\n", oldPull.words.c_str());
            P.eq("merge.old_git_diverged", !oldPull.ok && oldPull.diverged && oldPull.words.find("older than 2.38") != std::string::npos
                                               && linkB() && !linkB()->theirs.empty() ? 1 : 0, 1);
            P.eq("merge.old_git_keep_mine", gp::keepMine(old, duoB).ok && gp::push(old, duoB).ok ? 1 : 0, 1);
            conflict("seven");
            const gp::Outcome oldPull2 = gp::pull(old, duoB);
            P.eq("merge.old_git_take_theirs", oldPull2.diverged && gp::takeTheirs(old, duoB).ok && gp::push(old, duoB).ok ? 1 : 0, 1);
#else
            for (const char* r : { "merge.old_git_diverged", "merge.old_git_keep_mine", "merge.old_git_take_theirs" })
                probe::skip(P, r, "the old git's stand-in is a shell script (POSIX)");
#endif
        }

        // ---- HELD: text the editor does not hold, in a commit made elsewhere ---------------------------------------------
        {
            use(storeA);
            const fs::path heldRemote = bareRemote("held.git");
            const pg::Sources first{ { "program.fm", "// held\n" }, { "lib.fm", "// lib\n" }, { "pedal.cir", "* pedal\nC1 in out 1uF\n" } };
            ps::saveVersion("Held", first, 0, dials);
            gp::connect(env, "Held", fileUrl(heldRemote), "main");
            const fs::path colleague = root / "held-colleague";
            pg::git::clone(context(root), fileUrl(heldRemote), colleague.string(), "main");
            const std::string theirs = "// Gr\xC3\xB6\xC3\x9F" "e, by a colleague\r\n// lib 2\r\n";
            const std::string latin = "* pedal, 90\xB0 phase\nC1 in out 10\xB5" "F\n";
            writeFile(colleague / ".gitattributes", "* -text\n");   // else git makes CR LF LF as it commits
            writeFile(colleague / "lib.fm", theirs);
            writeFile(colleague / "pedal.cir", latin);
            writeFile(colleague / "program.fm", "// held\r\n// line 2\r\n");
            pg::git::commitAll(context(colleague), "By a colleague", 0, {});
            pg::git::push(context(colleague), "origin", "main");
            const auto atRemote = [&](const std::string& path) {
                std::string bytes;
                pg::git::show(context(heldRemote), "main", path, bytes);
                return bytes;
            };
            const gp::Outcome pulled = gp::pull(env, "Held");
            std::printf("held: \"%s\"\n", pulled.words.c_str());
            std::optional<ps::Project> p = ps::load("Held");
            P.eq("held.crlf_committed", atRemote("program.fm") == "// held\r\n// line 2\r\n" && atRemote("lib.fm") == theirs ? 1 : 0, 1);
            P.eq("held.pulled", pulled.ok && p && p->latest().number == 2 && p->latest().files.size() == 3
                                    && p->latest().files[0].text == "// held\n// line 2\n"
                                    && p->latest().files[1].text == "// Gr??e, by a colleague\n// lib 2\n" ? 1 : 0, 1);
            P.eq("held.pulled_latin1", p && p->latest().files.size() == 3 && p->latest().files[2].text == "* pedal, 90? phase\nC1 in out 10?F\n" ? 1 : 0, 1);
            P.eq("held.said", pulled.words.find("program.fm: CR LF") != std::string::npos
                                  && pulled.words.find("lib.fm: CR LF line ends read as LF; 2 characters") != std::string::npos ? 1 : 0, 1);
            P.eq("held.said_latin1", pulled.words.find("pedal.cir: 2 characters") != std::string::npos ? 1 : 0, 1);
            pg::Sources mine = p ? p->latest().files : first;
            mine[0].text += "// mine\n";
            ps::saveVersion("Held", mine, 0, dials);
            const bool pushed = gp::push(env, "Held").ok;
            p = ps::load("Held");
            std::printf("held: noted \"%s\"\n", p ? p->latest().note.c_str() : "");
            P.eq("held.not_edited_stays", pushed && p && p->latest().note.find("lib.fm") == std::string::npos && atRemote("lib.fm") == theirs
                                              && atRemote("program.fm") == mine[0].text ? 1 : 0, 1);
            P.eq("held.latin1_stays", pushed && p && p->latest().note.find("pedal.cir") == std::string::npos && atRemote("pedal.cir") == latin ? 1 : 0, 1);
            mine[1].text += "// lib 3\n";
            ps::saveVersion("Held", mine, 0, dials);
            P.eq("held.edited_goes", gp::push(env, "Held").ok && atRemote("lib.fm") == mine[1].text ? 1 : 0, 1);
        }

        // ---- UTF8: a store folder named outside ASCII and outside Windows-1252 (Greek and CJK: as a Documents folder
        // under a Windows account's own name), its remotes there too. Every path here is made from UTF-8 text and given
        // back as UTF-8 (FileReplace.h's pathOf, utf8Of), as the plugin's are: on Windows the old conversions through
        // the ANSI code page made another folder, or threw; on POSIX it holds that git's output is read as it is ------
        {
            const std::string greek = "\xCE\xA0\xCF\x81\xCF\x8C\xCE\xB2\xCE\xB1";       // "Proba" in Greek letters
            const std::string cjk = "\xE6\x97\xA5\xE6\x9C\xAC";                          // two CJK characters
            const fs::path uroot = root / pg::files::pathOf(greek + "-" + cjk);
            const fs::path uA = uroot / pg::files::pathOf("A-" + greek), uB = uroot / pg::files::pathOf("B-" + cjk);
            const auto useU = [](const fs::path& store) {
                ps::setDirectoryForTests(juce::File(juce::String::fromUTF8(pg::files::utf8Of(store).c_str())));
            };
            const auto urlU = [](const fs::path& p) {
                const std::string s = pg::files::utf8Of(p.generic_u8string());
                return "file://" + std::string(s.front() == '/' ? "" : "/") + s;
            };
            const auto contextU = [&](const fs::path& folder) {
                pg::git::Context c;
                c.git = found.path;
                c.folder = pg::files::utf8Of(folder);
                c.allowFile = true;
                return c;
            };
            const fs::path uRemote = uroot / pg::files::pathOf("remote-" + cjk + ".git");
            fs::create_directories(uRemote, ec);
            pg::git::call(contextU(uRemote), { "init", "--bare", "-q" });
            pg::git::call(contextU(uRemote), { "symbolic-ref", "HEAD", "refs/heads/main" });
            const auto countU = [&](const std::string& ref) {
                const pg::git::Outcome o = pg::git::call(contextU(uRemote), { "rev-list", "--count", ref });
                return o.ok ? std::atoi(o.out.c_str()) : -1;
            };
            // Where a UTF-8 path says a project's working folder is.
            const auto workingOf = [&](const fs::path& store, const std::string& project) -> fs::path {
                const std::optional<ps::Link> l = ps::linkOf(ps::idOf(project));
                return l ? store / pg::files::pathOf(ps::kGitFolderName) / pg::files::pathOf(l->folder) : fs::path();
            };

            useU(uA);
            ps::saveVersion("Unicode Pad", programOf("// u 1\n"), 0, dials);
            ps::saveVersion("Unicode Pad", programOf("// u 2\n"), 0, dials);
            const gp::Outcome c = gp::connect(env, "Unicode Pad", urlU(uRemote), "main");
            std::printf("utf8: connect %d \"%s\"\n", c.ok ? 1 : 0, c.words.c_str());
            const fs::path wA = workingOf(uA, "Unicode Pad");
            P.eq("utf8.connect", c.ok && countU("main") == 2 && !wA.empty() && there(wA / ".git")
                                      && readFile(wA / "program.fm") == "// u 2\n" && there(wA / "project.json") ? 1 : 0, 1);
            // Nothing made beside it: the Git folder under the store's own name holds that one working folder.
            P.eq("utf8.connect_one_folder", childFolders(uA / pg::files::pathOf(ps::kGitFolderName)) == 1 ? 1 : 0, 1);

            ps::saveVersion("Unicode Pad", programOf("// u 3\n"), 0, dials);
            const gp::Outcome pushed = gp::push(env, "Unicode Pad");
            P.eq("utf8.push", pushed.ok && countU("main") == 3 && readFile(wA / "program.fm") == "// u 3\n" ? 1 : 0, 1);

            // The links file: written under the store's name, and read back from the file (another store, then this
            // one again, so nothing comes from the cache).
            const std::string uId = ps::idOf("Unicode Pad");
            P.eq("utf8.links_written", there(uA / pg::files::pathOf(ps::kLinksFile)) ? 1 : 0, 1);
            useU(uB);
            useU(uA);
            const std::optional<ps::Link> back = ps::linkOf(uId);
            P.eq("utf8.links_read_back", back && back->remote == urlU(uRemote) && back->committed == 3 ? 1 : 0, 1);

            useU(uB);
            const gp::Outcome added = gp::add(env, urlU(uRemote), "");
            std::printf("utf8: add %d \"%s\"\n", added.ok ? 1 : 0, added.words.c_str());
            const fs::path wB = added.ok ? workingOf(uB, added.project) : fs::path();
            const std::optional<ps::Project> b = added.ok ? ps::load(added.project) : std::nullopt;
            P.eq("utf8.add", added.ok && b && b->latest().files == programOf("// u 3\n") && !wB.empty()
                                  && readFile(wB / "program.fm") == "// u 3\n" ? 1 : 0, 1);

            useU(uA);
            ps::saveVersion("Unicode Pad", programOf("// u 4\n"), 0, dials);
            gp::push(env, "Unicode Pad");
            useU(uB);
            const gp::Outcome pulled = added.ok ? gp::pull(env, added.project) : gp::Outcome{};
            const std::optional<ps::Project> b2 = added.ok ? ps::load(added.project) : std::nullopt;
            P.eq("utf8.pull", pulled.ok && pulled.version == 2 && b2 && b2->latest().files == programOf("// u 4\n")
                                   && readFile(wB / "program.fm") == "// u 4\n" ? 1 : 0, 1);
        }
        ps::setDirectoryForTests({});
    }
    // The JOB rows: through a Processor, as the card starts them.
    void jobRows(funkgui::test::Probe& P, const fs::path& root, const pg::git::Found& found)
    {
        namespace ps = pg::projectstore;
        std::error_code ec;
        const funkgui::HeadlessGuiScope gui;
        const auto context = [&](const fs::path& folder) {
            pg::git::Context c;
            c.git = found.path;
            c.folder = folder.string();
            c.allowFile = true;
            return c;
        };
        const fs::path store = root / "store-job";
        ps::setDirectoryForTests(juce::File(store.string()));
        const fs::path bare = root / "remotes" / "live.git";
        fs::create_directories(bare, ec);
        pg::git::call(context(bare), { "init", "--bare", "-q" });
        pg::git::call(context(bare), { "symbolic-ref", "HEAD", "refs/heads/main" });
        const std::string url = "file://" + std::string(bare.generic_string().front() == '/' ? "" : "/") + bare.generic_string();
        {
            pg::Processor proc;
            pg::EditorPort& port = proc.editorPort();
            proc.setRateAndBufferSizeDetails(48000.0, 256);
            proc.prepareToPlay(48000.0, 256);
            proc.settle();
            const pg::Sources init = port.draft().files;
            ps::saveVersion("Live", init, 0, {});
            std::string why;
            const auto wait = [&] {
                const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                while (port.gitState().busy && std::chrono::steady_clock::now() < until)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                    proc.poll();
                }
                proc.poll();
                proc.settle();
                return port.gitState();
            };
            const bool started = port.startGit({ pg::GitOp::connect, "Live", url, "main" }, why);
            const pg::GitState connected = wait();
            std::printf("job: connect started %d: \"%s\"\n", started ? 1 : 0, connected.words.c_str());
            const pg::GitLink link = port.gitLink("Live");
            bool marked = false;
            for (const pg::ProjectEntry& e : port.projectsPolled())
                marked = marked || (e.name == "Live" && e.git && e.ahead == 0 && e.behind == 0 && e.remote.find("live") != std::string::npos);
            P.eq("job.connect_links", started && connected.ok && link.linked && link.recent.size() == 1 && marked ? 1 : 0, 1);
#if !defined(_WIN32)
            // The listing and the card's link run no git: a git that leaves a marker, chosen, is never started by them.
            const fs::path marker = root / "git-ran";
            const fs::path script = root / "marking-git";
            writeFile(script, "#!/bin/sh\ntouch '" + marker.string() + "'\nexec '" + found.path + "' \"$@\"\n");
            fs::permissions(script, fs::perms::owner_all, ec);
            port.setGitChosen(script.string(), why);
            for (int k = 0; k < 3; ++k)
            {
                (void)port.projectsPolled();
                (void)port.gitLink("Live");
                (void)port.gitPolled();
                proc.poll();
            }
            P.eq("job.listing_runs_no_git", there(marker) ? 0 : 1, 1);
            port.setGitChosen({}, why);
#else
            probe::skip(P, "job.listing_runs_no_git", "the marking git is a shell script (POSIX)");
#endif
            // A pull while the project is open and unedited: the new version opened.
            std::string openWhy;
            port.openProject("Live", 0, openWhy);
            proc.settle();
            const auto commitElsewhere = [&](const std::string& line) {
                const fs::path other = root / "other-live";
                fs::remove_all(other, ec);
                pg::git::clone(context(root), url, other.string(), "main");
                writeFile(other / "program.fm", readFile(other / "program.fm") + line);
                pg::git::commitAll(context(other), "Elsewhere: " + line, 0, {});
                pg::git::push(context(other), "origin", "main");
            };
            commitElsewhere("// a line from elsewhere\n");
            port.startGit({ pg::GitOp::pull, "Live", {}, {} }, why);
            const pg::GitState pulled = wait();
            const pg::ProjectState st = port.project();
            std::printf("job: pull \"%s\", open v%d of %d\n", pulled.words.c_str(), st.version, st.latest);
            P.eq("job.pull_opens_unedited", pulled.ok && st.version == 2 && port.draft().files.front().text.find("from elsewhere") != std::string::npos ? 1 : 0, 1);
            // Edited: the pulled version waits in the list.
            pg::Draft edited = port.draft();
            edited.files.front().text += "// typed here\n";
            port.setDraft(edited);
            commitElsewhere("// a second line\n");
            port.startGit({ pg::GitOp::pull, "Live", {}, {} }, why);
            const pg::GitState pulled2 = wait();
            const pg::ProjectState st2 = port.project();
            const std::optional<ps::Project> live = ps::load("Live");
            std::printf("job: pull edited \"%s\", open v%d, latest %d\n", pulled2.words.c_str(), st2.version, live ? live->latest().number : -1);
            P.eq("job.pull_leaves_edited", pulled2.ok && st2.version == 2 && live && live->latest().number == 3
                                               && port.draft().files.front().text.find("typed here") != std::string::npos ? 1 : 0, 1);
            // A chosen git that is no git: said, nothing else changes.
            const fs::path text = root / "not-git-either.txt";
            writeFile(text, "text\n");
            port.setGitChosen(text.string(), why);
            port.startGit({ pg::GitOp::check, "Live", {}, {} }, why);
            const pg::GitState nogit = wait();
            std::printf("job: no git \"%s\"\n", nogit.words.c_str());
            P.eq("job.nogit_said", !nogit.ok && (nogit.words.find("not git") != std::string::npos || nogit.words.find("could not be run") != std::string::npos) && port.gitLink("Live").linked ? 1 : 0, 1);
            port.setGitChosen({}, why);
            // An exception in the job (fminus/Failure.h's seam): the job fails in its words, the thread ends cleanly and
            // the next press runs as before.
            pg::failure::plant("git", pg::failure::Kind::badAlloc);
            port.startGit({ pg::GitOp::check, "Live", {}, {} }, why);
            const pg::GitState thrown = wait();
            pg::failure::unplant();
            std::printf("job: thrown \"%s\"\n", thrown.words.c_str());
            P.eq("job.thrown_said", !thrown.ok && !thrown.busy && thrown.words.find("The plugin itself failed while checking the remote: out of memory") == 0 ? 1 : 0, 1);
            port.startGit({ pg::GitOp::check, "Live", {}, {} }, why);
            const pg::GitState after = wait();
            P.eq("job.thrown_then_runs", after.ok && port.gitLink("Live").linked ? 1 : 0, 1);
        }
        ps::setDirectoryForTests({});
    }

    // The REMEMBER rows: the git chosen and found kept for this computer, both products (plugin/GitRecord.h), through
    // Processors as a launch makes them. The shared folder (factorystore's, under CTest the probe's sandbox's) is one of
    // this section's own; two projects folders stand for the two products.
    void rememberedRows(funkgui::test::Probe& P, const fs::path& root, const pg::git::Found& found)
    {
        namespace ps = pg::projectstore;
        namespace fst = pg::factorystore;
        using pg::files::pathOf;
        using pg::files::utf8Of;
        std::error_code ec;
        const funkgui::HeadlessGuiScope gui;
        const auto dirOf = [](const fs::path& p) { return juce::File(juce::String::fromUTF8(utf8Of(p).c_str())); };
        const fs::path shared = root / "machine", storeA = root / "remember-a", storeB = root / "remember-b";
        fst::setDirectoryForTests(dirOf(shared));
        ps::setDirectoryForTests(dirOf(storeA));
        const std::string envGit = std::string(pg::product::kEnvPrefix) + "GIT";
        // A look as Settings' Look for git makes it: the job run to its end.
        const auto look = [&](pg::Processor& proc) {
            pg::EditorPort& port = proc.editorPort();
            std::string why;
            port.startGit({ pg::GitOp::find, {}, {}, {} }, why);
            const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
            while (port.gitState().busy && std::chrono::steady_clock::now() < until)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                proc.poll();
            }
            proc.poll();
            return port.gitState();
        };
        const auto linksHasGit = [&](const fs::path& store) {
            return readFile(store / pathOf(ps::kLinksFile)).find("\"git\"") != std::string::npos;
        };

        // A new computer: nothing looked for, nothing chosen.
        {
            pg::Processor proc;
            const pg::GitState st = proc.editorPort().gitState();
            P.eq("remember.never", !st.looked && proc.editorPort().gitChosen().empty() ? 1 : 0, 1);
        }
#if !defined(_WIN32)
        // A git that leaves a marker when it runs, chosen and looked at; then a new launch shows it with nothing run.
        const fs::path marker = root / "remember-ran";
        const fs::path marking = root / "remember-git";
        writeFile(marking, "#!/bin/sh\ntouch '" + utf8Of(marker) + "'\nexec '" + found.path + "' \"$@\"\n");
        fs::permissions(marking, fs::perms::owner_all, ec);
        const std::string chosenGit = utf8Of(marking);
#else
        const std::string chosenGit = found.path;        // no shell script here: the git itself, chosen
#endif
        {
            pg::Processor proc;
            std::string why;
            proc.editorPort().setGitChosen(chosenGit, why);
            const pg::GitState st = look(proc);
            std::printf("remember: looked \"%s\" at \"%s\"\n", st.gitVersion.c_str(), st.gitPath.c_str());
            P.eq("remember.looked", st.looked && st.gitPath == chosenGit && st.gitVersion == found.version ? 1 : 0, 1);
        }
#if !defined(_WIN32)
        fs::remove(marker, ec);
#endif
        {
            pg::Processor proc;                          // a new launch: the same folders
            pg::EditorPort& port = proc.editorPort();
            (void)port.gitPolled();
            const pg::GitState st = port.gitState();
            P.eq("remember.relaunch_shown", st.looked && st.gitPath == chosenGit && st.gitVersion == found.version
                                                && port.gitChosen() == chosenGit ? 1 : 0, 1);
#if !defined(_WIN32)
            P.eq("remember.relaunch_ran_nothing", there(marker) ? 0 : 1, 1);
#else
            probe::skip(P, "remember.relaunch_ran_nothing", "the marking git is a shell script (POSIX)");
#endif
        }
        // The other product: its own projects folder, the same shared folder: the same git, chosen and found.
        ps::setDirectoryForTests(dirOf(storeB));
        {
            pg::Processor proc;
            const pg::GitState st = proc.editorPort().gitState();
            P.eq("remember.other_product", st.gitPath == chosenGit && proc.editorPort().gitChosen() == chosenGit ? 1 : 0, 1);
        }
        P.eq("remember.one_record", there(shared / pathOf(pg::gitrecord::kFile)) && !linksHasGit(storeA) && !linksHasGit(storeB)
                                        ? 1 : 0, 1);
        // Use the one found: the choice forgotten, and what was found under it; the look after finds git itself.
        {
            pg::Processor proc;
            std::string why;
            proc.editorPort().setGitChosen({}, why);
            const pg::GitState forgot = proc.editorPort().gitState();
            P.eq("remember.forget_choice", proc.editorPort().gitChosen().empty() && !forgot.looked ? 1 : 0, 1);
            const pg::GitState st = look(proc);
            P.eq("remember.forget_then_found", st.gitPath == found.path && st.gitWhy.empty() ? 1 : 0, 1);
        }
        // A chosen path that is no git: said, and remembered as said.
        const fs::path text = root / "remember-not-git.txt";
        writeFile(text, "not git\n");
        {
            pg::Processor proc;
            std::string why;
            proc.editorPort().setGitChosen(utf8Of(text), why);
            const pg::GitState st = look(proc);
            std::printf("remember: no git \"%s\"\n", st.gitWhy.c_str());
            P.eq("remember.not_git", st.looked && st.gitPath.empty() && !st.gitWhy.empty() ? 1 : 0, 1);
        }
        {
            pg::Processor proc;
            const pg::GitState st = proc.editorPort().gitState();
            P.eq("remember.not_git_kept", st.looked && st.gitPath.empty() && !st.gitWhy.empty()
                                              && proc.editorPort().gitChosen() == utf8Of(text) ? 1 : 0, 1);
            std::string why;
            proc.editorPort().setGitChosen({}, why);
        }
#if !defined(_WIN32)
        // A git found before (no choice) that is gone: the next job says so, the record follows, a new launch shows it.
        const fs::path wrapper = root / "remember-gone-git";
        writeFile(wrapper, "#!/bin/sh\nexec '" + found.path + "' \"$@\"\n");
        fs::permissions(wrapper, fs::perms::owner_all, ec);
        setenv(envGit.c_str(), utf8Of(wrapper).c_str(), 1);
        {
            pg::Processor proc;
            const pg::GitState st = look(proc);
            P.eq("remember.gone_found_first", st.gitPath == utf8Of(wrapper) ? 1 : 0, 1);
        }
        fs::remove(wrapper, ec);
        {
            pg::Processor proc;
            const pg::GitState before = proc.editorPort().gitState();
            P.eq("remember.gone_shown_until_needed", before.gitPath == utf8Of(wrapper) ? 1 : 0, 1);
            const pg::GitState st = look(proc);
            std::printf("remember: gone \"%s\"\n", st.words.c_str());
            P.eq("remember.gone_said", !st.ok && st.words.find("is no longer there") != std::string::npos
                                           && st.words.find(utf8Of(wrapper)) != std::string::npos ? 1 : 0, 1);
        }
        {
            pg::Processor proc;
            const pg::GitState st = proc.editorPort().gitState();
            P.eq("remember.gone_kept", st.looked && st.gitPath.empty() && st.gitWhy.find("is no longer there") != std::string::npos
                                           ? 1 : 0, 1);
        }
        setenv(envGit.c_str(), found.path.c_str(), 1);
#else
        for (const char* r : { "remember.gone_found_first", "remember.gone_shown_until_needed", "remember.gone_said", "remember.gone_kept" })
            probe::skip(P, r, "the git that goes is a shell script (POSIX)");
#endif

        // The old field: an older build's "git" in a product's links file, taken over once, then dropped.
        const fs::path shared2 = root / "machine-2", storeC = root / "remember-c", storeD = root / "remember-d";
        fst::setDirectoryForTests(dirOf(shared2));
        const auto oldLinks = [&](const fs::path& store, const std::string& git) {
            writeFile(store / pathOf(ps::kLinksFile),
                      "{\"format\": \"funk-playground-git-links\", \"version\": 1, \"git\": \"" + git + "\", \"links\": []}\n");
        };
        oldLinks(storeC, found.path);
        ps::setDirectoryForTests(dirOf(storeC));
        {
            pg::Processor proc;
            P.eq("remember.takeover_read", proc.editorPort().gitChosen() == found.path ? 1 : 0, 1);
            const pg::GitState st = look(proc);
            const std::string rec = readFile(shared2 / pathOf(pg::gitrecord::kFile));
            P.eq("remember.takeover_written", st.gitPath == found.path && rec.find("\"chosen\"") != std::string::npos ? 1 : 0, 1);
            P.eq("remember.takeover_dropped", linksHasGit(storeC) ? 0 : 1, 1);
        }
        oldLinks(storeD, utf8Of(text));
        ps::setDirectoryForTests(dirOf(storeD));
        {
            pg::Processor proc;
            P.eq("remember.takeover_once", proc.editorPort().gitChosen() == found.path && !linksHasGit(storeD) ? 1 : 0, 1);
        }
        ps::setDirectoryForTests({});
        fst::setDirectoryForTests({});
    }
}

PROBE(plugin, git)
{
    const std::string prefix = pg::product::kEnvPrefix;
    const char* sandboxVar = std::getenv((prefix + "PREFS_DIR").c_str());
    if (sandboxVar == nullptr || *sandboxVar == '\0')
    {
        probe::skip(P, "git", "no sandbox (" + prefix + "PREFS_DIR): run the probes through ctest");
        return P.finish();
    }
    const fs::path root = fs::path(sandboxVar) / "git";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);

    // git's configuration: the probe's files alone; the committer by environment.
    const fs::path home = root / "home";
    fs::create_directories(home, ec);
    const fs::path globalHooks = root / "global-hooks";
    const fs::path globalConfig = root / "gitconfig";
    writeFile(globalConfig, "[user]\n\tuseConfigOnly = true\n[core]\n\thooksPath = " + globalHooks.generic_string()
                                + "\n[init]\n\tdefaultBranch = main\n");
    writeFile(root / "gitconfig-system", "");
    setenv("GIT_CONFIG_GLOBAL", globalConfig.string().c_str(), 1);
    setenv("GIT_CONFIG_SYSTEM", (root / "gitconfig-system").string().c_str(), 1);
    setenv("GIT_CONFIG_NOSYSTEM", "1", 1);
    setenv("HOME", home.string().c_str(), 1);
    setenv("XDG_CONFIG_HOME", (home / ".config").string().c_str(), 1);
    const auto identity = [](bool on) {
        for (const char* v : { "GIT_AUTHOR_NAME", "GIT_COMMITTER_NAME" })
            on ? setenv(v, "Probe", 1) : unsetenv(v);
        for (const char* v : { "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_EMAIL" })
            on ? setenv(v, "probe@example.invalid", 1) : unsetenv(v);
    };
    identity(true);

    // ---- RUN -------------------------------------------------------------------------------------------------------------
#if !defined(_WIN32)
    {
        const fs::path runDir = root / "run";
        fs::create_directories(runDir, ec);
        pg::run::Request r;
        r.args = { "/bin/sh", "-c", "printf hello; printf oops >&2; exit 3" };
        pg::run::Result res = pg::run::run(r);
        std::printf("run: ended %d code %d out \"%s\" err \"%s\"\n", static_cast<int>(res.ended), res.code, res.out.c_str(),
                    res.err.c_str());
        P.eq("run.captured", res.ended == pg::run::Ended::exited && res.code == 3 && res.out == "hello" && res.err == "oops" ? 1 : 0, 1);

        setenv("FP_PROBE_RUN_GONE", "here", 1);
        r = {};
        r.args = { "sh", "-c", "printf '%s|%s|%s' \"$FP_PROBE_RUN_SET\" \"${FP_PROBE_RUN_GONE-none}\" \"$(pwd -P)\"" };
        r.env = { { "FP_PROBE_RUN_SET", "set" } };
        r.unset = { "FP_PROBE_RUN_GONE" };
        r.folder = runDir.string();
        res = pg::run::run(r);
        const std::string wanted = "set|none|" + fs::canonical(runDir, ec).string();
        std::printf("run: env and folder \"%s\" (wanted \"%s\")\n", res.out.c_str(), wanted.c_str());
        P.eq("run.env_folder", res.ok() && res.out == wanted ? 1 : 0, 1);

        r = {};
        r.args = { "/bin/sh", "-c", "head -c 200000 /dev/zero; echo done >&2" };
        r.outLimit = 1000;
        res = pg::run::run(r);
        P.eq("run.out_cut", res.ok() && res.out.size() == 1000 && res.outCut && res.err == "done\n" ? 1 : 0, 1);

        r = {};
        r.args = { "/bin/sh", "-c", "i=0; while [ $i -lt 3000 ]; do echo line$i >&2; i=$((i+1)); done; echo last >&2" };
        r.errLimit = 100;
        res = pg::run::run(r);
        std::printf("run: err tail %zu bytes, cut %d, ends \"%s\"\n", res.err.size(), res.errCut ? 1 : 0,
                    res.err.substr(res.err.size() > 12 ? res.err.size() - 12 : 0).c_str());
        P.eq("run.err_tail", res.ok() && res.err.size() == 100 && res.errCut && res.err.size() >= 5
                                 && res.err.compare(res.err.size() - 5, 5, "last\n") == 0 ? 1 : 0, 1);

        // A timeout: the child and what it started (a background job holding the pipes, a marker it would leave).
        const fs::path late = runDir / "late-marker";
        r = {};
        r.args = { "/bin/sh", "-c", "(sleep 1; touch '" + late.string() + "') & sleep 30" };
        r.timeoutMs = 300;
        res = pg::run::run(r);
        std::printf("run: timeout ended %d after %.0f ms\n", static_cast<int>(res.ended), res.ms);
        P.eq("run.timeout", res.ended == pg::run::Ended::timedOut && res.ms < 3000 ? 1 : 0, 1);
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
        P.eq("run.timeout_group", there(late) ? 0 : 1, 1);

        std::atomic<bool> cancel{ false };
        std::thread canceller([&cancel] {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            cancel = true;
        });
        r = {};
        r.args = { "sleep", "30" };
        r.cancel = &cancel;
        res = pg::run::run(r);
        canceller.join();
        std::printf("run: cancel ended %d after %.0f ms\n", static_cast<int>(res.ended), res.ms);
        P.eq("run.cancel", res.ended == pg::run::Ended::cancelled && res.ms < 3000 ? 1 : 0, 1);

        // A descriptor left inheritable (no close-on-exec) at 57: the child holds 1 (the control) and not 57.
        const int opened = ::open(globalConfig.string().c_str(), O_RDONLY);
        const int leaked = opened >= 0 ? ::fcntl(opened, F_DUPFD, 57) : -1;
        r = {};
        r.args = { "/bin/sh", "-c",
                   "for f in 1 " + std::to_string(leaked) + "; do if [ -e /dev/fd/$f ]; then printf open; else printf closed; fi; "
                   "printf ' '; done" };
        res = pg::run::run(r);
        std::printf("run: descriptors 1 and %d in the child: %s\n", leaked, res.out.c_str());
        P.eq("run.no_handle", leaked >= 57 && res.ok() && res.out == "open closed " ? 1 : 0, 1);
        if (leaked >= 0)
            ::close(leaked);
        if (opened >= 0)
            ::close(opened);

        const std::string marker = (runDir / "shell-marker").string();
        const std::string odd = "a $(touch " + marker + ") `touch " + marker + "` ; \"q\" 'r'";
        r = {};
        r.args = { "printf", "%s", odd };
        r.folder = runDir.string();
        res = pg::run::run(r);
        P.eq("run.no_shell", res.ok() && res.out == odd && !there(marker) ? 1 : 0, 1);

        r = {};
        r.args = { prefix + "no-such-program" };
        res = pg::run::run(r);
        std::printf("run: not found says \"%s\"\n", res.why.c_str());
        P.eq("run.not_found", res.ended == pg::run::Ended::notStarted && res.why.find("not found") != std::string::npos ? 1 : 0, 1);
    }
#else
    for (const char* row : { "run.captured", "run.env_folder", "run.out_cut", "run.err_tail", "run.timeout",
                             "run.timeout_group", "run.cancel", "run.no_handle", "run.no_shell", "run.not_found" })
        probe::skip(P, row, "the rows run /bin/sh as their child (POSIX)");
#endif

    // ---- git --------------------------------------------------------------------------------------------------------------
    const pg::git::Found found = pg::git::find();
    std::printf("git: %s %s (%s)\n", found.path.c_str(), found.version.c_str(), found.why.c_str());
    if (!found.found())
    {
        for (const char* section : { "commit", "push", "pull", "clone", "address", "hooks", "nogit", "tree", "links", "connect", "project_push", "project_pull", "job" })
            probe::skip(P, section, "no git on this machine (" + prefix + "GIT): " + found.why);
        return P.finish();
    }
    P.eq("nogit.found_probe_git", !found.version.empty() ? 1 : 0, 1);

    const auto context = [&](const fs::path& folder) {
        pg::git::Context c;
        c.git = found.path;
        c.folder = folder.string();
        c.allowFile = true;
        return c;
    };
    const auto fileUrl = [](const fs::path& p) {
        std::string s = p.generic_string();
        return "file://" + std::string(s.front() == '/' ? "" : "/") + s;
    };
    const auto count = [&](const fs::path& repo, const std::string& ref) {
        const pg::git::Outcome o = pg::git::call(context(repo), { "rev-list", "--count", ref });
        return o.ok ? std::atoi(o.out.c_str()) : -1;
    };
    const auto headOf = [&](const fs::path& repo) {
        std::string sha;
        pg::git::head(context(repo), sha);
        return sha;
    };

    // The remote: a bare repository whose HEAD is main.
    const fs::path bare = root / "remotes" / "pad.git";
    fs::create_directories(bare, ec);
    pg::git::call(context(bare), { "init", "--bare", "-q" });
    pg::git::call(context(bare), { "symbolic-ref", "HEAD", "refs/heads/main" });
    const std::string url = fileUrl(bare);

    // ---- COMMIT ------------------------------------------------------------------------------------------------------------
    const fs::path a = root / "a";
    const std::int64_t day = 86400000, t0 = 1700000000000;
    {
        const pg::git::Context c = context(a);
        const pg::git::Outcome init = pg::git::init(c, "main");
        std::printf("commit: init ok %d (%s)\n", init.ok ? 1 : 0, init.why.c_str());
        bool all = init.ok;
        for (int v = 1; v <= 3; ++v)
        {
            writeFile(a / "program.fm", "// version " + std::to_string(v) + "\n");
            std::string sha;
            const pg::git::Outcome o = pg::git::commitAll(c, "Version " + std::to_string(v), t0 + v * day,
                                                          { { "Playground-Version", std::to_string(v) } }, &sha);
            std::printf("commit: v%d ok %d sha %s (%s)\n", v, o.ok ? 1 : 0, sha.c_str(), o.why.c_str());
            all = all && o.ok && sha.size() == 40;
        }
        P.eq("commit.made", all ? 1 : 0, 1);
        std::vector<pg::git::Commit> log;
        const pg::git::Outcome l = pg::git::log(c, 10, log);
        bool order = l.ok && log.size() == 3;
        for (std::size_t i = 0; order && i < log.size(); ++i)
            order = log[i].subject == "Version " + std::to_string(3 - i) && log[i].timeMs == t0 + static_cast<std::int64_t>(3 - i) * day;
        P.eq("commit.order_and_dates", order ? 1 : 0, 1);
        const pg::git::Outcome body = pg::git::call(c, { "log", "-n", "1", "--format=%B%x00%cd", "--date=raw" });
        std::printf("commit: newest body \"%s\"\n", body.out.c_str());
        P.eq("commit.trailer", body.ok && body.out.find("Version 3\n\nPlayground-Version: 3") == 0 ? 1 : 0, 1);
        P.eq("commit.committer_date",
             body.ok && body.out.find(std::to_string((t0 + 3 * day) / 1000) + " +0000") != std::string::npos ? 1 : 0, 1);

        writeFile(a / "program.fm", "// version 4\n");
        pg::git::commitAll(c, "Brighter\n\nThe filter opens further.", t0 + 4 * day, { { "Playground-Version", "4" } });
        std::vector<pg::git::Commit> newest;
        pg::git::log(c, 1, newest);
        const pg::git::Outcome body4 = pg::git::call(c, { "log", "-n", "1", "--format=%b" });
        P.eq("commit.body_kept", newest.size() == 1 && newest[0].subject == "Brighter"
                                     && body4.out.find("The filter opens further.") != std::string::npos ? 1 : 0, 1);

        const std::string before = headOf(a);
        const pg::git::Outcome empty = pg::git::commitAll(c, "Nothing", 0, {}, nullptr, false);
        P.eq("commit.empty_refused", !empty.ok && headOf(a) == before ? 1 : 0, 1);

        identity(false);
        writeFile(a / "other.fm", "// who?\n");
        const pg::git::Outcome nobody = pg::git::commitAll(c, "No one", 0, {});
        identity(true);
        std::printf("commit: no identity says \"%s\"\n", nobody.why.c_str());
        P.eq("commit.identity_words", !nobody.ok && headOf(a) == before && nobody.why.find("user.email") != std::string::npos ? 1 : 0, 1);
        fs::remove(a / "other.fm", ec);
        pg::git::call(c, { "reset", "-q" });
    }

    // ---- PUSH -------------------------------------------------------------------------------------------------------------
    {
        const pg::git::Context c = context(a);
        P.eq("push.remote_added", pg::git::addRemote(c, "origin", url).ok ? 1 : 0, 1);
        bool has = true;
        const pg::git::Outcome lr = pg::git::remoteHas(c, "origin", "main", has);
        P.eq("push.remote_empty", lr.ok && !has ? 1 : 0, 1);
        const pg::git::Outcome first = pg::git::push(c, "origin", "main", true);
        std::printf("push: first ok %d (%s)\n", first.ok ? 1 : 0, first.why.c_str());
        std::string remoteSha;
        pg::git::remoteHas(c, "origin", "main", has, &remoteSha);
        P.eq("push.first", first.ok && has && remoteSha == headOf(a) && count(bare, "main") == 4 ? 1 : 0, 1);

        writeFile(a / "program.fm", "// version 5\n");
        pg::git::commitAll(c, "Version 5", t0 + 5 * day, { { "Playground-Version", "5" } });
        pg::git::fetch(c, "origin", "main");
        pg::git::Counts n;
        pg::git::counts(c, "origin", "main", n);
        std::printf("push: before, ahead %d behind %d\n", n.ahead, n.behind);
        const pg::git::Outcome second = pg::git::push(c, "origin", "main");
        P.eq("push.only_new", n.ahead == 1 && n.behind == 0 && second.ok && count(bare, "main") == 5 && headOf(bare) == headOf(a)
                                  ? 1 : 0, 1);
        const pg::git::Outcome again = pg::git::push(c, "origin", "main");
        P.eq("push.nothing_new", again.ok && count(bare, "main") == 5 ? 1 : 0, 1);
    }

    // ---- CLONE ------------------------------------------------------------------------------------------------------------
    const fs::path b = root / "b";
    {
        pg::git::Context c = context(root);
        const pg::git::Outcome o = pg::git::clone(c, url, b.string(), "main");
        std::printf("clone: ok %d (%s)\n", o.ok ? 1 : 0, o.why.c_str());
        P.eq("clone.made", o.ok && headOf(b) == headOf(a) && readFile(b / "program.fm") == "// version 5\n" ? 1 : 0, 1);
        std::vector<pg::git::Commit> log;
        pg::git::log(context(b), 10, log);
        P.eq("clone.history", log.size() == 5 && log.back().subject == "Version 1" ? 1 : 0, 1);

        const fs::path taken = root / "taken";
        writeFile(taken / "mine.txt", "mine");
        const pg::git::Outcome over = pg::git::clone(c, url, taken.string());
        std::printf("clone: into a folder with a file says \"%s\"\n", over.why.c_str());
        P.eq("clone.into_taken_refused", !over.ok && readFile(taken / "mine.txt") == "mine" && !there(taken / ".git") ? 1 : 0, 1);

        c.allowFile = false;
        const fs::path plain = root / "plain";
        const pg::git::Outcome noFile = pg::git::clone(c, url, plain.string());
        std::printf("clone: file:// without leave says \"%s\"\n", noFile.why.c_str());
        P.eq("clone.file_refused", !noFile.ok && noFile.ended == pg::run::Ended::notStarted && !there(plain) ? 1 : 0, 1);
    }

    // ---- PULL -------------------------------------------------------------------------------------------------------------
    {
        const pg::git::Context cb = context(b), ca = context(a);
        pg::git::Counts n{ 9, 9 };
        const std::string before = headOf(b);
        const bool fetched = pg::git::fetch(cb, "origin", "main").ok;
        pg::git::counts(cb, "origin", "main", n);
        const pg::git::Outcome ff = pg::git::fastForward(cb, "origin", "main");
        P.eq("pull.nothing_new", fetched && n.ahead == 0 && n.behind == 0 && ff.ok && headOf(b) == before ? 1 : 0, 1);

        writeFile(a / "program.fm", "// version 6\n");
        pg::git::commitAll(ca, "Version 6", t0 + 6 * day, { { "Playground-Version", "6" } });
        pg::git::push(ca, "origin", "main");
        pg::git::fetch(cb, "origin", "main");
        pg::git::counts(cb, "origin", "main", n);
        std::printf("pull: something new, ahead %d behind %d\n", n.ahead, n.behind);
        const pg::git::Outcome ff2 = pg::git::fastForward(cb, "origin", "main");
        P.eq("pull.fast_forward", n.behind == 1 && n.ahead == 0 && ff2.ok && headOf(b) == headOf(a)
                                      && readFile(b / "program.fm") == "// version 6\n" ? 1 : 0, 1);

        // Both sides move: B pushes first; A's push is refused as behind, and nothing is forced.
        writeFile(b / "program.fm", "// B's change\n");
        pg::git::commitAll(cb, "From B", t0 + 7 * day, {});
        const bool bPushed = pg::git::push(cb, "origin", "main").ok;
        writeFile(a / "program.fm", "// A's change\n");
        pg::git::commitAll(ca, "From A", t0 + 7 * day + 1000, {});
        const pg::git::Outcome rejected = pg::git::push(ca, "origin", "main");
        std::printf("push: from behind ok %d behind %d says \"%s\"\n", rejected.ok ? 1 : 0, rejected.behind ? 1 : 0,
                    rejected.why.c_str());
        P.eq("push.rejected_behind", bPushed && !rejected.ok && rejected.behind ? 1 : 0, 1);
        P.eq("push.nothing_forced", headOf(bare) == headOf(b) && count(bare, "main") == 7 ? 1 : 0, 1);

        const std::string aBefore = headOf(a);
        pg::git::fetch(ca, "origin", "main");
        pg::git::counts(ca, "origin", "main", n);
        const pg::git::Outcome noFf = pg::git::fastForward(ca, "origin", "main");
        std::printf("pull: diverged ahead %d behind %d, fast-forward says \"%s\"\n", n.ahead, n.behind, noFf.why.c_str());
        P.eq("pull.diverged_counted", n.ahead == 1 && n.behind == 1 ? 1 : 0, 1);
        P.eq("pull.no_ff_refused", !noFf.ok && headOf(a) == aBefore && readFile(a / "program.fm") == "// A's change\n" ? 1 : 0, 1);
    }

    // ---- ADDRESS ----------------------------------------------------------------------------------------------------------
    {
        const fs::path marker = root / "ext-marker";
        const std::string ext = "ext::sh -c touch% " + marker.generic_string();
        struct Case
        {
            const char* key;
            std::string address;
            bool taken;
        };
        const std::vector<Case> cases{
            { "https", "https://github.com/me/pad.git", true },
            { "ssh", "ssh://git@example.com/me/pad.git", true },
            { "scp", "git@github.com:me/pad.git", true },
            { "ext", ext, false },
            { "transport", "fd::17", false },
            { "dash", "-uhttps://example.com/x", false },
            { "dash_scp", "git@-oProxyCommand=x:y", false },
            { "control", "https://example.com/a\nb", false },
            { "tab", "https://example.com/a\tb", false },
            { "space", "https://example.com/a b", false },
            { "scheme", "ftp://example.com/pad.git", false },
            { "http", "http://example.com/pad.git", false },
            { "path", "/home/me/pad.git", false },
            { "file", "file:///tmp/pad.git", false },
            { "empty", "", false },
        };
        for (const Case& k : cases)
        {
            const std::string why = pg::git::addressRefusal(k.address);
            P.eq(std::string("address.") + k.key, why.empty() == k.taken ? 1 : 0, 1);
        }
        P.eq("address.file_with_leave", pg::git::addressRefusal("file:///tmp/pad.git", true).empty() ? 1 : 0, 1);

        const pg::git::Context c = context(a);
        const pg::git::Outcome add = pg::git::addRemote(c, "evil", ext);
        const pg::git::Outcome remotes = pg::git::call(c, { "remote" });
        const pg::git::Outcome cl = pg::git::clone(context(root), ext, (root / "evil").string());
        P.eq("address.helpers_refuse", !add.ok && !cl.ok && remotes.out.find("evil") == std::string::npos && !there(root / "evil")
                                           ? 1 : 0, 1);
        // Past the check: git itself, given the address directly, refuses to run it.
        const pg::git::Outcome direct = pg::git::call(c, { "ls-remote", "--", ext }, true);
        std::printf("address: git given ext:: directly says \"%s\"\n", direct.why.c_str());
        P.eq("address.git_refuses_ext", !direct.ok && !there(marker) ? 1 : 0, 1);
        P.eq("branch.refusals", pg::git::branchRefusal("main").empty() && pg::git::branchRefusal("feature/x-1").empty()
                                    && !pg::git::branchRefusal("-f").empty() && !pg::git::branchRefusal("a..b").empty()
                                    && !pg::git::branchRefusal("a b").empty() && !pg::git::branchRefusal("x.lock").empty()
                                    ? 1 : 0, 1);
    }

    // ---- HOOKS ------------------------------------------------------------------------------------------------------------
#if !defined(_WIN32)
    {
        const fs::path marker = root / "hook-marker";
        const auto plant = [&](const fs::path& dir) {
            for (const char* name : { "pre-commit", "post-commit", "commit-msg", "pre-push" })
            {
                writeFile(dir / name, "#!/bin/sh\necho " + std::string(name) + " >> '" + marker.string() + "'\nexit 1\n");
                fs::permissions(dir / name, fs::perms::owner_all, fs::perm_options::replace, ec);
            }
        };
        plant(globalHooks);              // the probe's global config's core.hooksPath
        plant(a / ".git" / "hooks");     // the repository's own

        // The control: plain git, in a repository of its own, runs the global hooks (its pre-commit refuses).
        const fs::path control = root / "control";
        fs::create_directories(control, ec);
        pg::run::Request r;
        r.args = { found.path, "-C", control.string(), "init", "-q" };
        pg::run::run(r);
        writeFile(control / "x", "x");
        r.args = { found.path, "-C", control.string(), "add", "-A" };
        pg::run::run(r);
        r.args = { found.path, "-C", control.string(), "commit", "-q", "-m", "control" };
        const pg::run::Result plain = pg::run::run(r);
        P.eq("hooks.control_runs", !plain.ok() && there(marker) ? 1 : 0, 1);
        fs::remove(marker, ec);

        const pg::git::Context c = context(a);
        writeFile(a / "program.fm", "// hooked?\n");
        const pg::git::Outcome made = pg::git::commitAll(c, "With hooks planted", 0, {});
        P.eq("hooks.repo_commit", made.ok && !there(marker) ? 1 : 0, 1);

        // The global hooks alone (the repository's taken away): still none runs.
        fs::remove_all(a / ".git" / "hooks", ec);
        writeFile(a / "program.fm", "// hooked again?\n");
        const pg::git::Outcome made2 = pg::git::commitAll(c, "With global hooks", 0, {});
        P.eq("hooks.global_commit", made2.ok && !there(marker) ? 1 : 0, 1);

        // pre-push: a fresh clone, a commit, a push (its hooks planted too).
        const fs::path d = root / "d";
        pg::git::clone(context(root), url, d.string(), "main");
        plant(d / ".git" / "hooks");
        writeFile(d / "program.fm", "// pushed with hooks\n");
        pg::git::commitAll(context(d), "Pushed with hooks", 0, {});
        const pg::git::Outcome pushed = pg::git::push(context(d), "origin", "main");
        std::printf("hooks: push ok %d (%s)\n", pushed.ok ? 1 : 0, pushed.why.c_str());
        P.eq("hooks.push", pushed.ok && !there(marker) ? 1 : 0, 1);
    }
#else
    for (const char* row : { "hooks.control_runs", "hooks.repo_commit", "hooks.global_commit", "hooks.push" })
        probe::skip(P, row, "the planted hooks are shell scripts (POSIX)");
#endif

    // ---- NOGIT ------------------------------------------------------------------------------------------------------------
    {
        const pg::git::Found missing = pg::git::find((root / "no-such-git").string());
        std::printf("nogit: missing says \"%s\"\n", missing.why.c_str());
        P.eq("nogit.missing", !missing.found() && !missing.why.empty() ? 1 : 0, 1);
        const fs::path text = root / "not-git.txt";
        writeFile(text, "just text\n");
        const pg::git::Found textFound = pg::git::find(text.string());
        P.eq("nogit.text_file", !textFound.found() && !textFound.why.empty() ? 1 : 0, 1);
#if !defined(_WIN32)
        const std::string echo = pg::run::resolve("echo");
        const pg::git::Found echoFound = pg::git::find(echo);
        std::printf("nogit: %s says \"%s\"\n", echo.c_str(), echoFound.why.c_str());
        P.eq("nogit.other_program", !echo.empty() && !echoFound.found() && echoFound.why.find("is not git") != std::string::npos ? 1 : 0, 1);
#else
        probe::skip(P, "nogit.other_program", "echo is no program of its own on Windows");
#endif
        pg::git::Context none;
        none.folder = (root / "never").string();
        const pg::git::Outcome i = pg::git::init(none, "main");
        const pg::git::Outcome cm = pg::git::commitAll(none, "x", 0, {});
        P.eq("nogit.nothing_changed", !i.ok && !cm.ok && i.why == pg::git::notFoundWords() && !there(root / "never") ? 1 : 0, 1);
    }

    // ---- Package 05: TREE, LINKS, CONNECT, PUSH, CLONE, PULL, JOB ---------------------------------------------------------
    projectRows(P, root, found);
    jobRows(P, root, found);
    rememberedRows(P, root, found);
    return P.finish();
}
