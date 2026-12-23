// PROBE name=plugin.git timeout=420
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
//            drained to its end; a timeout and a cancel each end it and what it started, told to first (what it does on
//            SIGTERM done), by force when it takes no notice; a descriptor the process left inheritable never reaches the
//            child; an argument holding $(...) reaches it as it is; a program not found said; (every platform) a program
//            in a PATH folder named in Greek and CJK found, its path UTF-8
//   COMMIT   commits in order, each with its message, its date and its trailer; a message's body kept; nothing to
//            commit refused when empty commits are not asked for; no identity: the words that say how to set it; files
//            named to it committed whatever the user's ignore rules say, a system's (.DS_Store) left out; a signed commit's
//            id with log.showSignature on; (POSIX) a git ended by force leaves no lock on the index, and one that was there
//            before stays, its file named in the words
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
//            plain git (the control) runs them; no run leaves the empty folder it had for them in the temporary folder
//   NOGIT    find() of a path that is not there, of a file that is no git and of a program that is no git: none
//            found, said; with no git the helpers refuse in words and make nothing; find() of the probe's git: its
//            version
// Package 05's projects in git (plugin/ProjectTree.h, GitProjects.h, ProcessorGit.cpp; the store's links), with two store
// folders standing for two machines (projectstore::setDirectoryForTests):
//   TREE     a version's tree read back the same (files, the tab, dials with labels, presets, MIDI, answers, samples,
//            info); a file renamed in case alone there under its new name, and two whose names differ only in case refused,
//            nothing written; README.md and .gitattributes written once; one item a line in project.json, the same bytes in
//            a process whose LC_NUMERIC writes a decimal comma; a second write removes
//            what the first listed and the second has not, never a file it did not write nor one the list leaves out;
//            a path that is a link refused, nothing written; a project.json nested 200,000 deep refused, and so are one with
//            bytes that are no UTF-8 (an overlong NUL, 200 KB after it) and one of more presets than a project can have; one
//            with a file of a name Windows keeps for a device (an older build's) refused, saying what works; a dial of
//            1e39 (past a float) read as 0
//   LINKS    the links file round-trips; a project renamed on disk keeps its link (by its id); on a full disk (DiskFaults.h)
//            a link is refused in words and the file as it was; one that is there and does not open is not written over:
//            the links read stand, and another's is there afterwards; another process's write of the same size is seen, and
//            kept by the next write here, though it came within the second, or (POSIX) shows the very same time; another
//            process in the middle of a change (its lock, a FileLock of the probe's) is waited for, both changes there,
//            past the wait refused in words; what one that ended mid-write left beside the file goes with the next write;
//            a project's file copied in the file manager has no link, and is no way to the original's; a link disconnected,
//            or made anew, while a push or a check runs stays so
//   CONNECT  a commit a version, in order, with its note, its date and its trailer; the link; linked twice refused; a
//            remote that is not empty refused and the folder it made gone; a folder there already left as it was (a
//            new one beside it); a remote that cannot be reached and a cancel each leave nothing made; the Git folder
//            a link: refused, nothing made through it; the user's ignore rules (*.wav, *.fm) leave no file out; ended
//            once the remote has taken the push (cancelled, with a stand-in for git that then goes on; a line that drops
//            then; the links file held): nothing left, and Connect again links it and sends the version saved since; a
//            commit of another's that came first: refused, then and pressed again, nothing left
//   PROJECT_PUSH  only the new versions; nothing new is fine; a file in the working folder the plugin did not write left;
//            a remote that moved: behind, nothing forced, the remote's head kept; the version saved after the newest was
//            deleted goes; a file renamed in case alone is in the commit under its new name; another branch checked out in
//            the folder, or none: refused, nothing changed; an edit made there and not committed kept, and named, while
//            what a failed commit left there is not taken for one, nor a file renamed in case alone by it; that edit
//            committed there: a version of its own, named, under the one saved since; a commit there that changed no file
//            of the project's, or only as a version to push has them, adds none; a file the user's ignore rules cover
//            kept and named, what an earlier build wrote there and no commit took let go; a tag of the branch's name; the
//            version saved after an earlier build deleted the last one pushed; cancelled while git takes large samples in:
//            the next press goes; the working folder gone: made again from the remote by a push, and by a pull with the
//            remote ahead, which brings that as a version; the remote not reached, or without a commit that went with the
//            folder: nothing made, and what the words say works; by Keep mine and Take theirs it is not made again;
//            another folder of its name left as it is
//   CLONE    Add from Git: a project of its own (its own id) with the remote's files, linked; the other kind's and a
//            repository with no project refused, the folder each made gone; a clone that fails leaves no folder; the
//            user's clone.defaultRemoteName changes nothing; a file "-lead.fm" comes through
//   PROJECT_CHECK  cancelled as the fetch ends: said, the link as it was
//   PROJECT_PULL  nothing new; a fast-forward saved as a new version ("Pulled ..."); both sides moved: diverged, nothing
//            changed; a version saved while it fetches is merged and reaches the remote; a preset and the info changed
//            here with no version since stay, what only the other side changed comes, and of a preset both changed yours
//            keeps the name, theirs beside it; Cancel while the folder moves waits for it; a .DS_Store in both folders
//            stops no pull and no merge, and is committed by none; a git pull --rebase the user made in the folder is taken
//            in as a version, and reaches the remote; a file of the user's in the folder that has the name of one the remote
//            brings, ignored by git or not, or of a folder it brings, and one of the project's changed there: refused,
//            naming it, no version saved, the file left, a .DS_Store beside it no matter; one that is what the remote
//            brings stops nothing
//   MERGE    (part 3) two machines on one remote: changes to different files merged clean into a new version
//            ("Merged with ..."), pushed, pulled by the other; the same line changed on both: no merge, the link keeps
//            their commit, the folder, the project and git's state as they were (no merge left under way), a push
//            waits; Compare's side read from memory, nothing written; Keep mine: theirs a version, mine again on top,
//            pushed and pulled by the other; Take theirs: theirs the newest, mine the one before; cut off between Keep
//            mine's saves and its commit, pressing it again finishes, keeping yours, and Take theirs's, its words naming
//            yours; a merge the user left under way in the folder: refused, left as it is; a git older than 2.38 (a
//            stand-in): the pull diverged, saying so, and Keep mine and Take theirs settle it; a version saved after the
//            pull found the sides apart is yours to both; a preset both changed kept twice; a merge the user made and
//            committed in the folder taken as a version by the next press (the pull before it found the sides apart, or
//            was refused as that merge was under way), and under a version saved since, the presets it brought kept;
//            Cancel once the merge is saved as a version: its commit made and counted; the files beside the project (a licence,
//            a README edited, one taken away there; notes and a guide edited here): both sides' changes in what each way
//            makes, at the remote and in the folder, the kept side's of one both made, none of the other side's project
//            files; one in the folder that is not committed in the way, a file named as one of their folders too, ignored by git
//            or not: refused, nothing saved, the file left; over a side that reads as no project, none of its program
//            files; one of the user's there, ignored by git, that has the name of a file of the project's a clean merge or
//            Take theirs brings, and a file of the project's changed there: the same
//   HELD     a colleague's commit (its .gitattributes changing no line end) with CR LF in program.fm, CR LF and a
//            comment outside ASCII in lib.fm and a netlist in Latin-1 (a value's micro sign, one byte): pulled as the
//            editor holds them, the words naming each; a version that changes program.fm alone notes that file alone and
//            pushes, the other two at the remote the colleague's bytes; one that changes lib.fm writes it; a pull whose
//            link was not kept (the links file as it was before it): the version saved over what it brought is known by
//            its texts as the editor holds the commit's, and pushes with none added
//   UTF8     a store folder (and its remote) named in Greek and CJK, outside ASCII and Windows-1252: Connect, Push,
//            the links file written and read back, Add from Git on a second store, Pull; each working folder and file
//            where a UTF-8 path says (project and sample names are ASCII: validFileName, tidyName)
//   JOB      through a Processor: the job connects, links and marks (projectsPolled, gitLink); the listing and the card's
//            link run no git (a git that leaves a marker); a pull opens the new version when the project is open and
//            unedited, and leaves it in the list when it is edited; a chosen git that is no git: the job says so; an
//            exception planted in the job (fminus/Failure.h): failed in its words, and the next press runs
//   REMEMBER the git chosen and found kept for this computer, both products (plugin/GitRecord.h): a new launch and the
//            other product show it with nothing run; a record that is there and does not open, or a full disk
//            (DiskFaults.h): a choice refused in words, the record as it was; a choice forgotten; one that is no git, and
//            a git found before that is gone, said and remembered as said; an older build's choice taken over once
#include "CommaLocale.h"
#include "DiskFaults.h"
#include "EnvPath.h"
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

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <utility>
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

    // What a press keeps, whatever else moves meanwhile (rows of CONNECT, PROJECT_PUSH, CLONE, PROJECT_CHECK, PROJECT_PULL
    // and MERGE): two machines, C and D, a remote and a project of its own for each case.
    void keptRows(funkgui::test::Probe& P, const fs::path& root, const pg::git::Found& found)
    {
        namespace ps = pg::projectstore;
        namespace gp = pg::gitprojects;
        std::error_code ec;
        const fs::path storeC = root / "store-c", storeD = root / "store-d", globalConfig = root / "gitconfig";
        const auto use = [](const fs::path& store) { ps::setDirectoryForTests(juce::File(store.string())); };
        const auto context = [&](const fs::path& folder) {
            pg::git::Context c;
            c.git = found.path;
            c.folder = folder.string();
            c.allowFile = true;
            c.outLimit = pg::assets::kMaxFileBytes + 1;
            return c;
        };
        gp::Env env;
        env.git = found.path;
        env.allowFile = true;
        const std::vector<ps::Dial> dials{ { "cutoff", 900.5f, "" } };
        const auto bright = [](float v) { return std::vector<ps::Dial>{ { "cutoff", v, "" } }; };
        const auto bare = [&](const std::string& name) { return root / "remotes" / (name + ".git"); };
        const auto urlOf = [&](const std::string& name) {
            const std::string s = bare(name).generic_string();
            fs::create_directories(bare(name), ec);
            pg::git::call(context(bare(name)), { "init", "--bare", "-q" });
            pg::git::call(context(bare(name)), { "symbolic-ref", "HEAD", "refs/heads/main" });
            return "file://" + std::string(s.front() == '/' ? "" : "/") + s;
        };
        const auto linkOf = [](const std::string& project) { return ps::linkOf(ps::idOf(project)).value_or(ps::Link{}); };
        const auto folderOf = [&](const std::string& project) { return pg::files::pathOf(gp::folderOf(linkOf(project))); };
        const auto textOf = [&](const fs::path& repo, const std::string& rev, const std::string& path) {
            std::string bytes;
            return pg::git::show(context(repo), rev, path, bytes).ok ? bytes : std::string("(none)");
        };
        const auto latest = [](const std::string& project) {
            const std::optional<ps::Project> p = ps::load(project);
            ps::Version v = p ? p->latest() : ps::Version{};
            v.files.resize(std::max<std::size_t>(v.files.size(), 2));          // a row reads its two files, there or not
            return v;
        };
        const auto presetOf = [](const std::string& project, const char* name) {
            const std::optional<ps::Project> p = ps::load(project);
            const ps::Preset* pr = p ? p->preset(name) : nullptr;
            return pr != nullptr && !pr->dials.empty() ? pr->dials[0].value : -1.0f;
        };
        const auto save = [&](const std::string& project, const std::string& program, const std::string& lib = "// lib\n") {
            const auto r = ps::saveVersion(project, { { "program.fm", program }, { "lib.fm", lib } }, 0, dials);
            return r ? r->number : -1;
        };
        // C's project of the name, one version, with a preset and a description, connected; D's from git: its name.
        const auto pair = [&](const std::string& name) {
            const std::string url = urlOf(name);
            use(storeC);
            save(name, "// one\n// two\n// three\n");
            ps::savePreset(name, "Bright", bright(1000.0f), 1);
            ps::setInfo(name, { "A pad.", "", "", {}, {} });
            gp::connect(env, name, url, "main");
            use(storeD);
            return gp::add(env, url, "").project;
        };
        // `act` with git not knowing who commits.
        const auto withNoIdentity = [](const auto& act) {
            for (const char* v : { "GIT_AUTHOR_NAME", "GIT_COMMITTER_NAME", "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_EMAIL" })
                unsetenv(v);
            const auto out = act();
            for (const char* v : { "GIT_AUTHOR_NAME", "GIT_COMMITTER_NAME" })
                setenv(v, "Probe", 1);
            for (const char* v : { "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_EMAIL" })
                setenv(v, "probe@example.invalid", 1);
            return out;
        };
        // Both change the same line and D's pull finds them apart.
        const auto apart = [&](const std::string& name, const std::string& d) {
            use(storeC);
            save(name, "// C says\n// two\n// three\n");
            gp::push(env, name);
            use(storeD);
            save(d, "// D says\n// two\n// three\n");
            const gp::Outcome o = gp::pull(env, d);
            return o.diverged;
        };

        // CONNECT: the user's own ignore rules leave no file of the project out. PROJECT_PUSH: cancelled as git takes large
        // samples in, the next press goes. PROJECT_PULL: Cancel as the folder moves waits for it.
        {
            const std::string config = readFile(globalConfig);
            writeFile(root / "ignore-audio", "*.wav\n*.fm\n");
            writeFile(globalConfig, config + "[core]\n\texcludesFile = " + (root / "ignore-audio").generic_string() + "\n");
            use(storeC);
            const auto sampleOf = [](const std::string& name, std::size_t bytes, unsigned seed) {
                std::string s(bytes, '\0');
                std::mt19937 rng(seed);
                for (char& ch : s)
                    ch = static_cast<char>(rng());
                return std::pair<ps::SampleRef, ps::SampleFile>{ { name, pg::assets::hashOf(s) }, { pg::assets::hashOf(s), s } };
            };
            const auto addSamples = [&](const std::string& text, std::size_t bytes, unsigned seed) {
                ps::Version v;
                v.files = { { "program.fm", text }, { "-lead.fm", "// a name that starts with a dash\n" } };
                v.dials = dials;
                std::vector<ps::SampleFile> files;
                for (unsigned k = 0; k < 3; ++k)
                {
                    auto [ref, file] = sampleOf("s" + std::to_string(k) + ".wav", bytes, seed + k);
                    v.samples.push_back(ref);
                    files.push_back(std::move(file));
                }
                return ps::addVersion("Drums", v, files, 0, "", {}, nullptr).has_value();
            };
            save("Drums", "// drums\n");
            addSamples("// drums 2\n", 100, 1);
            const std::string url = urlOf("Drums");
            const gp::Outcome linked = gp::connect(env, "Drums", url, "main");
            std::vector<std::string> in;
            pg::git::files(context(bare("Drums")), "main", in);
            const std::vector<std::string> written = linkOf("Drums").written;
            const bool all = std::all_of(written.begin(), written.end(),
                                         [&](const std::string& f) { return std::find(in.begin(), in.end(), f) != in.end(); });
            use(storeD);
            const gp::Outcome added = gp::add(env, url, "");
            std::printf("kept: ignored files, %zu in the commit; \"%s\"\n", in.size(), added.words.c_str());
            P.eq("connect.ignore_rules", linked.ok && linkOf(added.project).committed == 1 && all && in.size() == 8 ? 1 : 0, 1);
            P.eq("clone.dash_name", added.ok && latest(added.project).files[1].name == "-lead.fm" ? 1 : 0, 1);

            // PROJECT_PUSH: a sample of the user's own there, which those rules hide from git; then one an earlier build
            // wrote and committed without (HEAD and the link as that build left them).
            {
                use(storeC);
                save("Hidden", "// hidden\n");
                gp::connect(env, "Hidden", urlOf("Hidden"), "main");
                const auto withKick = [&](const std::string& text, unsigned seed) {
                    auto [ref, file] = sampleOf("kick.wav", 100, seed);
                    ps::Version v;
                    v.files = { { "program.fm", text } };
                    v.dials = dials;
                    v.samples = { ref };
                    ps::addVersion("Hidden", v, { file }, 0, "", {}, nullptr);
                    return file.bytes;
                };
                const fs::path kick = folderOf("Hidden") / "samples" / "kick.wav";
                writeFile(kick, "the user's own");
                const std::string first = withKick("// hidden 2\n", 20);
                const gp::Outcome mine = gp::push(env, "Hidden");
                const bool stays = readFile(kick) == "the user's own";
                fs::remove(kick, ec);
                const bool goes = gp::push(env, "Hidden").ok && readFile(kick) == first;
                const pg::git::Context h = context(folderOf("Hidden"));
                pg::git::call(h, { "rm", "-q", "--cached", "samples/kick.wav" });
                pg::git::call(h, { "commit", "-q", "--amend", "-m", "Version 2" });
                ps::Link earlier = linkOf("Hidden");
                earlier.commit = pg::git::resolve(h, "HEAD");
                ps::setLink(earlier);
                const std::string second = withKick("// hidden 3\n", 21);
                const gp::Outcome over = gp::check(env, "Hidden"), wrote = gp::push(env, "Hidden");
                std::printf("kept: hidden from git \"%s\"; an earlier build's \"%s\"\n", mine.words.c_str(), wrote.words.c_str());
                P.eq("project_push.ignored_kept", !mine.ok && stays && mine.words.find("samples/kick.wav is in the working folder already") != std::string::npos ? 1 : 0, 1);
                P.eq("project_push.ignored_earlier", goes && over.ok && readFile(kick) == second && wrote.words.find("in the working folder") == std::string::npos ? 1 : 0, 1);
            }
            writeFile(globalConfig, config);

            use(storeC);
            addSamples("// drums 3\n", std::size_t{ 6 } << 20, 10);
            std::atomic<bool> stop{ false }, over{ false };
            gp::Env stopped = env;
            stopped.cancel = &stop;
            const fs::path lock = folderOf("Drums") / ".git" / "index.lock";
            std::thread watcher([&] {
                while (!there(lock) && !over)
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                stop = true;
            });
            const gp::Outcome cut = gp::push(stopped, "Drums");
            over = true;
            watcher.join();
            const bool left = there(lock);
            const gp::Outcome again = gp::push(env, "Drums");
            std::printf("kept: a push cut off \"%s\", its lock left %d; again \"%s\"\n", cut.words.c_str(), left ? 1 : 0, again.words.c_str());
            P.eq("project_push.cancel_then_goes", cut.cancelled && !left && again.ok && textOf(bare("Drums"), "main", "program.fm") == "// drums 3\n" ? 1 : 0, 1);

            use(storeD);
            stop = false;
            stopped.doing = [&](const std::string& words) { stop = stop || words.rfind("Moving the folder", 0) == 0; };
            const gp::Outcome moved = gp::pull(stopped, added.project);
            const gp::Outcome nothing = gp::pull(env, added.project);
            std::printf("kept: Cancel as the folder moves \"%s\"; again \"%s\"\n", moved.words.c_str(), nothing.words.c_str());
            P.eq("project_pull.moves_whole", stop && moved.ok && latest(added.project).samples.size() == 3
                                                 && readFile(folderOf(added.project) / "program.fm") == "// drums 3\n" && nothing.ok
                                                 && nothing.version == 0 ? 1 : 0, 1);
        }

        // PROJECT_PUSH: the newest version deleted, the next one goes; a rename in case alone.
        {
            const std::string d = pair("Numbers");
            use(storeC);
            save("Numbers", "// two\n");
            gp::push(env, "Numbers");
            ps::removeVersion("Numbers", 2);
            const int next = save("Numbers", "// three, new work\n");
            const gp::Outcome o = gp::push(env, "Numbers");
            std::printf("kept: after v2 went the next is v%d; \"%s\"\n", next, o.words.c_str());
            P.eq("project_push.after_a_delete", o.ok && next == 3 && textOf(bare("Numbers"), "main", "program.fm") == "// three, new work\n" ? 1 : 0, 1);
            // The same deletion by a build before the file kept the number: only the link knows that it was given.
            ps::removeVersion("Numbers", 3);
            const fs::path file = storeC / "Numbers.fmproject";
            const std::string kept = readFile(file);
            std::string before = kept;
            if (const std::size_t at = before.find("\"lastNumber\""); at != std::string::npos)
                before.erase(at, before.find('\n', at) + 1 - at);
            writeFile(file, before);
            const std::optional<ps::Project> old = ps::load("Numbers");
            const int after = save("Numbers", "// four, new work\n");
            const bool sent = gp::push(env, "Numbers").ok;
            std::printf("kept: after an earlier build took v3 away the next is v%d\n", after);
            P.eq("project_push.after_an_old_delete", before != kept && old && old->lastNumber == 0 && old->latest().number == 1 && after == 4 && sent
                                                         && textOf(bare("Numbers"), "main", "program.fm") == "// four, new work\n" ? 1 : 0, 1);
            ps::saveVersion("Numbers", { { "program.fm", "// x\n" }, { "Lib.fm", "// lib\n" } }, 0, dials);
            gp::push(env, "Numbers");
            ps::saveVersion("Numbers", { { "program.fm", "// x\n" }, { "lib.fm", "// lib, renamed\n" } }, 0, dials);
            gp::push(env, "Numbers");
            use(storeD);
            const gp::Outcome read = gp::pull(env, d);
            P.eq("project_push.case_rename", textOf(bare("Numbers"), "main", "lib.fm") == "// lib, renamed\n"
                                                 && textOf(bare("Numbers"), "main", "Lib.fm") == "(none)" && read.ok
                                                 && latest(d).files[1].name == "lib.fm" ? 1 : 0, 1);
            // The other way round, its commit failed once: a disk that ignores case shows the new file under the old name
            // too, and here a hard link of that name does.
            use(storeC);
            ps::saveVersion("Numbers", { { "program.fm", "// x\n" }, { "Lib.fm", "// lib, renamed back\n" } }, 0, dials);
            const gp::Outcome nobody = withNoIdentity([&] { return gp::push(env, "Numbers"); });
            fs::create_hard_link(folderOf("Numbers") / "Lib.fm", folderOf("Numbers") / "lib.fm", ec);
            const gp::Outcome again = gp::push(env, "Numbers");
            std::printf("kept: renamed by a commit that failed \"%s\"\n", again.words.c_str());
            P.eq("project_push.case_rename_failed_once", !nobody.ok && again.ok && textOf(bare("Numbers"), "main", "Lib.fm") == "// lib, renamed back\n"
                                                             && textOf(bare("Numbers"), "main", "lib.fm") == "(none)" ? 1 : 0, 1);
        }

        // PROJECT_PUSH: another branch in the folder, and none; an edit made there; a commit that failed.
        {
            pair("Branches");
            use(storeC);
            const pg::git::Context c = context(folderOf("Branches"));
            save("Branches", "// two\n");
            pg::git::call(c, { "checkout", "-q", "-b", "experiment" });
            const gp::Outcome other = gp::push(env, "Branches"), otherPull = gp::pull(env, "Branches");
            pg::git::call(c, { "checkout", "-q", "--detach" });
            const gp::Outcome none = gp::push(env, "Branches");
            std::printf("kept: \"%s\" / \"%s\"\n", other.words.c_str(), none.words.c_str());
            P.eq("project_push.other_branch", !other.ok && !otherPull.ok && !none.ok && other.words.find("experiment") != std::string::npos
                                                  && none.words.find("no branch") != std::string::npos && linkOf("Branches").committed == 1
                                                  && readFile(folderOf("Branches") / "program.fm") == "// one\n// two\n// three\n" ? 1 : 0, 1);
            pg::git::call(c, { "checkout", "-q", "main" });

            writeFile(folderOf("Branches") / "program.fm", "// typed in the folder\n");
            const gp::Outcome edited = gp::push(env, "Branches");
            std::printf("kept: \"%s\"\n", edited.words.c_str());
            P.eq("project_push.edit_kept", !edited.ok && edited.words.find("program.fm") != std::string::npos
                                               && readFile(folderOf("Branches") / "program.fm") == "// typed in the folder\n"
                                               && linkOf("Branches").committed == 1 ? 1 : 0, 1);
            pg::git::call(c, { "checkout", "-q", "--", "program.fm" });
            // No identity: what the plugin wrote stays there uncommitted, and is no edit, though a preset changes since.
            const gp::Outcome nobody = withNoIdentity([&] { return gp::push(env, "Branches"); });
            const bool wrote = readFile(folderOf("Branches") / "program.fm") == "// two\n";
            ps::savePreset("Branches", "Bright", bright(1500.0f), 2);
            const gp::Outcome goes = gp::push(env, "Branches");
            std::printf("kept: no identity \"%s\", then \"%s\"\n", nobody.words.c_str(), goes.words.c_str());
            P.eq("project_push.after_failed_commit", !nobody.ok && wrote && goes.ok && linkOf("Branches").uncommitted.empty()
                                                         && textOf(bare("Branches"), "main", "program.fm") == "// two\n" ? 1 : 0, 1);
            pg::git::call(c, { "tag", "main" });
            const gp::Outcome tagged = gp::check(env, "Branches");
            P.eq("project_push.tag_of_its_name", tagged.ok && pg::git::currentBranch(c) == "main" ? 1 : 0, 1);
        }

        // PROJECT_PUSH: committed in the folder: the edit a press was refused for, with a version saved since; a file of
        // the user's own; what a version to push holds. PROJECT_PULL: a git pull --rebase there.
        {
            const std::string d = pair("Commits");
            use(storeC);
            const pg::git::Context c = context(folderOf("Commits"));
            const std::string one = "// one\n// two\n// three\n", typed = "// typed there\n// two\n// three\n";
            writeFile(folderOf("Commits") / "program.fm", typed);
            save("Commits", one, "// lib, more\n");
            const gp::Outcome refused = gp::push(env, "Commits");
            pg::git::commitAll(c, "Typed there", 0, {});
            const gp::Outcome taken = gp::push(env, "Commits");
            const std::optional<ps::Project> p = ps::load("Commits");
            const bool sent = gp::push(env, "Commits").ok;
            std::printf("kept: \"%s\", committed there \"%s\"\n", refused.words.c_str(), taken.words.c_str());
            P.eq("project_push.edit_committed_there", !refused.ok && !taken.ok && taken.words.find("(program.fm, at ") != std::string::npos
                                                          && taken.words.find("Version 2, saved here") != std::string::npos && p && p->latest().number == 4
                                                          && p->version(3)->files[0].text == typed && p->latest().files[0].text == one
                                                          && p->latest().files[1].text == "// lib, more\n" && sent
                                                          && textOf(bare("Commits"), "main", "lib.fm") == "// lib, more\n" ? 1 : 0, 1);

            writeFile(folderOf("Commits") / "notes.txt", "the user's own\n");
            pg::git::commitAll(c, "Notes", 0, {});
            const bool notes = gp::push(env, "Commits").ok && latest("Commits").number == 4 && textOf(bare("Commits"), "main", "notes.txt") != "(none)";
            const int five = save("Commits", "// five\n");
            withNoIdentity([&] { return gp::push(env, "Commits"); });          // written, its commit left to the user
            pg::git::commitAll(c, "Version 5, by hand", 0, {});
            const gp::Outcome held = gp::push(env, "Commits");
            std::printf("kept: nothing new there: %d, \"%s\"\n", notes ? 1 : 0, held.words.c_str());
            P.eq("project_push.commits_with_nothing_new", notes && held.ok && five == 5 && latest("Commits").number == 5
                                                              && textOf(bare("Commits"), "main", "program.fm") == "// five\n" ? 1 : 0, 1);

            use(storeD);
            gp::pull(env, d);
            save(d, "// five\n", "// lib, by D\n");
            use(storeC);
            save("Commits", "// six\n");
            gp::push(env, "Commits");
            use(storeD);
            const bool behind = gp::push(env, d).behind;
            pg::git::call(context(folderOf(d)), { "pull", "-q", "--rebase", "origin", "main" });
            const gp::Outcome rebased = gp::pull(env, d);
            gp::push(env, d);
            std::printf("kept: rebased there \"%s\"\n", rebased.words.c_str());
            P.eq("project_pull.rebased_there", behind && rebased.ok && rebased.version == latest(d).number && latest(d).files[0].text == "// six\n"
                                                   && latest(d).files[1].text == "// lib, by D\n"
                                                   && textOf(bare("Commits"), "main", "program.fm") == "// six\n"
                                                   && textOf(bare("Commits"), "main", "lib.fm") == "// lib, by D\n" ? 1 : 0, 1);
        }

        // CLONE: clone.defaultRemoteName. PROJECT_CHECK: cancelled as the fetch ends.
        {
            const std::string config = readFile(globalConfig);
            writeFile(globalConfig, config + "[clone]\n\tdefaultRemoteName = upstream\n");
            const std::string d = pair("Origin");
            const gp::Outcome checked = gp::check(env, d);
            writeFile(globalConfig, config);
            P.eq("clone.remote_name", !d.empty() && checked.ok ? 1 : 0, 1);
#if !defined(_WIN32)
            use(storeC);
            save("Origin", "// two\n");
            gp::push(env, "Origin");
            use(storeD);
            // A git whose rev-parse (what follows the fetch) takes its time: cancelled in it.
            const fs::path slow = root / "slow-git", marker = root / "slow-ran";
            writeFile(slow, "#!/bin/sh\nfor a in \"$@\"; do [ \"$a\" = rev-parse ] && { touch '" + marker.string() + "'; exec sleep 20; }; done\nexec '"
                                + found.path + "' \"$@\"\n");
            fs::permissions(slow, fs::perms::owner_all, ec);
            const ps::Link before = linkOf(d);
            std::atomic<bool> stop{ false }, over{ false };
            gp::Env cut = env;
            cut.git = slow.string();
            cut.cancel = &stop;
            std::thread watcher([&] {
                while (!there(marker) && !over)
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                stop = true;
            });
            const gp::Outcome o = gp::check(cut, d);
            over = true;
            watcher.join();
            std::printf("kept: a check cut off \"%s\"\n", o.words.c_str());
            P.eq("project_check.cancelled", o.cancelled && !o.ok && linkOf(d) == before && gp::check(env, d).words.find("1 commit to pull") == 0 ? 1 : 0, 1);
#else
            probe::skip(P, "project_check.cancelled", "the slow git is a shell script (POSIX)");
#endif
        }

        // PROJECT_PULL: a version saved while it fetches.
        {
            const std::string d = pair("During");
            use(storeC);
            save("During", "// C says\n// two\n// three\n");
            gp::push(env, "During");
            use(storeD);
            gp::Env during = env;
            bool once = false;
            during.doing = [&](const std::string& words) {
                if (!once && words.rfind("Fetching", 0) == 0)
                {
                    once = true;
                    save(d, "// one\n// two\n// three\n", "// lib, by D\n");
                }
            };
            const gp::Outcome o = gp::pull(during, d);
            const ps::Version now = latest(d);
            gp::push(env, d);
            std::printf("kept: saved while it fetched \"%s\"\n", o.words.c_str());
            P.eq("project_pull.saved_meanwhile", once && o.ok && now.files.size() == 2 && now.files[0].text == "// C says\n// two\n// three\n"
                                                     && now.files[1].text == "// lib, by D\n"
                                                     && textOf(bare("During"), "main", "lib.fm") == "// lib, by D\n" ? 1 : 0, 1);
        }

        // PROJECT_PULL: the presets and the info, three ways.
        {
            const std::string d = pair("Shared");
            ps::savePreset(d, "Bright", bright(222.0f), 1);                    // here, with no version
            ps::setInfo(d, { "Mine now.", "", "", {}, {} });
            use(storeC);
            ps::savePreset("Shared", "Dark", bright(100.0f), 1);
            ps::setInfo("Shared", { "A pad.", "C", "", {}, {} });
            save("Shared", "// two\n");
            gp::push(env, "Shared");
            use(storeD);
            const gp::Outcome o = gp::pull(env, d);
            const std::optional<ps::Project> p = ps::load(d);
            std::printf("kept: Bright %g, Dark %g, \"%s\" by \"%s\"\n", static_cast<double>(presetOf(d, "Bright")),
                        static_cast<double>(presetOf(d, "Dark")), p ? p->info.description.c_str() : "", p ? p->info.author.c_str() : "");
            P.eq("project_pull.presets_kept", o.ok && presetOf(d, "Bright") == 222.0f && presetOf(d, "Dark") == 100.0f && p->presets.size() == 2
                                                  && p->info.description == "Mine now." && p->info.author == "C" ? 1 : 0, 1);
            use(storeC);
            ps::savePreset("Shared", "Bright", bright(5000.0f), 2);
            save("Shared", "// three\n");
            gp::push(env, "Shared");
            use(storeD);
            const gp::Outcome both = gp::pull(env, d);
            std::printf("kept: \"%s\"\n", both.words.c_str());
            P.eq("project_pull.preset_both", both.ok && presetOf(d, "Bright") == 222.0f && presetOf(d, "Bright 2") == 5000.0f
                                                 && both.words.find("Bright 2") != std::string::npos ? 1 : 0, 1);
        }

        // PROJECT_PULL and MERGE: what Finder leaves, untracked in both folders, then committed by an earlier build on both.
        {
            const std::string d = pair("Finder");
            writeFile(folderOf(d) / ".DS_Store", "D's\n");
            use(storeC);
            writeFile(folderOf("Finder") / ".DS_Store", "C's\n");
            save("Finder", "// two\n");
            gp::push(env, "Finder");
            const bool left = textOf(bare("Finder"), "main", ".DS_Store") == "(none)";
            use(storeD);
            const bool pulled = gp::pull(env, d).ok;
            const auto take = [&](const std::string& project) {                // as a build before the ignore lines did
                pg::git::call(context(folderOf(project)), { "add", "-f", ".DS_Store" });
                pg::git::call(context(folderOf(project)), { "commit", "-q", "-m", "Taken" });
            };
            use(storeC);
            take("Finder");
            pg::git::push(context(folderOf("Finder")), "origin", "main");
            writeFile(folderOf("Finder") / ".DS_Store", "C's, moved on\n");
            use(storeD);
            take(d);
            writeFile(folderOf(d) / ".DS_Store", "D's, moved on\n");
            const gp::Outcome merged = gp::pull(env, d);
            save(d, "// three\n");
            const bool pushed = gp::push(env, d).ok;
            const bool gone = textOf(bare("Finder"), "main", ".DS_Store") == "(none)";
            use(storeC);
            const gp::Outcome back = gp::pull(env, "Finder");
            std::printf("kept: Finder's file: left out %d, pulled %d, merged \"%s\", gone %d, back \"%s\"\n", left ? 1 : 0, pulled ? 1 : 0,
                        merged.words.c_str(), gone ? 1 : 0, back.words.c_str());
            P.eq("project_pull.system_files", left && pulled && merged.ok && pushed && gone && back.ok && latest("Finder").files[0].text == "// three\n" ? 1 : 0, 1);
        }

        // PROJECT_PULL, PROJECT_PUSH and MERGE: a file of the user's in the folder is in the way of what a press writes there,
        // whatever git's ignore rules say of it: named, nothing saved, the file left. A .DS_Store there is not.
        {
            const std::string d = pair("InTheWay");
            const auto withSamples = [&](const std::string& project, const std::string& lib, const std::vector<std::string>& names) {
                ps::Version v;
                v.files = { { "program.fm", "// one\n// two\n// three\n" }, { "lib.fm", lib } };
                v.dials = dials;
                std::vector<ps::SampleFile> files;
                for (const std::string& n : names)
                {
                    const std::string bytes = "the sound of " + n;
                    v.samples.push_back({ n, pg::assets::hashOf(bytes) });
                    files.push_back({ pg::assets::hashOf(bytes), bytes });
                }
                return ps::addVersion(project, v, files, 0, "", {}, nullptr).has_value();
            };
            use(storeC);
            const fs::path c = folderOf("InTheWay");
            use(storeD);
            const fs::path folder = folderOf(d), samples = folder / "samples", rules = folder / ".git" / "info" / "exclude";
            writeFile(rules, readFile(rules) + "*.wav\nsamples\n");
            // `act` refused for `file`, whose text is `text`, with no version saved.
            const auto kept = [&](const char* what, const fs::path& at, const std::string& text, const std::string& file, const auto& act) {
                writeFile(at, text);
                const int was = latest(d).number;
                const gp::Outcome o = act();
                const bool ok = !o.ok && !o.diverged && o.words.find(file + " in the working folder") != std::string::npos
                             && latest(d).number == was && readFile(at) == text;
                std::printf("in the way: %s: \"%s\"\n", what, o.words.c_str());
                fs::remove(at, ec);
                return ok;
            };
            const auto pull = [&] { return gp::pull(env, d); };
            use(storeC);
            withSamples("InTheWay", "// lib 2\n", { "kick.wav", "snare.wav" });
            writeFile(c / "samples" / ".DS_Store", "C's\n");
            writeFile(c / "notes.txt", "C's\n");
            gp::push(env, "InTheWay");
            pg::git::call(context(c), { "add", "-f", "samples/.DS_Store" });
            pg::git::call(context(c), { "commit", "-q", "-m", "Taken" });
            pg::git::push(context(c), "origin", "main");
            use(storeD);
            const bool folderKept = kept("a file named as a folder", samples, "D's own", "samples", pull);
            writeFile(samples / ".DS_Store", "D's\n");
            const bool ignored = kept("ignored", samples / "kick.wav", "D's own", "samples/kick.wav", pull);
            const bool untracked = kept("not ignored", folder / "notes.txt", "D's own", "notes.txt", pull);
            const std::string lib = readFile(folder / "lib.fm");
            const bool edited = kept("the project's, changed", folder / "lib.fm", "// D's edit\n", "lib.fm", pull);
            writeFile(folder / "lib.fm", lib);
            writeFile(samples / "kick.wav", "the sound of kick.wav");         // what the remote brings
            const gp::Outcome pulled = pull();
            std::printf("in the way: then \"%s\"\n", pulled.words.c_str());
            P.eq("project_pull.in_the_way_kept", folderKept && ignored && untracked && edited ? 1 : 0, 1);
            P.eq("project_pull.system_files_not_in_the_way", pulled.ok && latest(d).samples.size() == 2 && readFile(folder / "notes.txt") == "C's\n" ? 1 : 0, 1);

            // A clean merge, then Take theirs, a sample more each time.
            use(storeC);
            withSamples("InTheWay", "// lib 2\n", { "kick.wav", "snare.wav", "hat.wav" });
            gp::push(env, "InTheWay");
            use(storeD);
            withSamples(d, "// lib 2\n// D's line\n", { "kick.wav", "snare.wav" });
            const bool merge = kept("a merge's", samples / "hat.wav", "D's own", "samples/hat.wav", pull);
            const gp::Outcome merged = pull();
            const bool sent = gp::push(env, d).ok;
            std::printf("in the way: then \"%s\"\n", merged.words.c_str());
            P.eq("merge.clean_in_the_way", merge && merged.ok && merged.version > 0 && sent ? 1 : 0, 1);
            use(storeC);
            gp::pull(env, "InTheWay");
            withSamples("InTheWay", "// C's lib\n", { "kick.wav", "snare.wav", "hat.wav", "clap.wav" });
            gp::push(env, "InTheWay");
            use(storeD);
            withSamples(d, "// D's lib\n", { "kick.wav", "snare.wav", "hat.wav" });
            const bool diverged = pull().diverged;
            const auto take = [&] { return gp::takeTheirs(env, d); };
            const bool theirs = kept("Take theirs's", samples / "clap.wav", "D's own", "samples/clap.wav", take);
            const std::string mine = readFile(folder / "lib.fm");
            const bool theirEdited = kept("Take theirs's, changed", folder / "lib.fm", "// D's edit\n", "lib.fm", take);
            writeFile(folder / "lib.fm", mine);
            const gp::Outcome took = take();
            std::printf("in the way: then \"%s\"\n", took.words.c_str());
            P.eq("merge.take_theirs_in_the_way", diverged && theirs && theirEdited && took.ok && latest(d).files[1].text == "// C's lib\n"
                                                     && readFile(samples / "clap.wav") == "the sound of clap.wav" ? 1 : 0, 1);

            // Push, a file where the version needs a folder.
            use(storeC);
            save("NoFolder", "// one\n");
            gp::connect(env, "NoFolder", urlOf("NoFolder"), "main");
            withSamples("NoFolder", "// lib 2\n", { "kick.wav" });
            const fs::path there = folderOf("NoFolder") / "samples";
            writeFile(there, "the user's own");
            const gp::Outcome refused = gp::push(env, "NoFolder");
            const bool stays = readFile(there) == "the user's own" && readFile(there.parent_path() / "lib.fm") == "// lib\n";
            fs::remove(there, ec);
            std::printf("in the way: Push \"%s\"\n", refused.words.c_str());
            P.eq("project_push.folder_in_the_way", !refused.ok && refused.words.find("samples is in the working folder already") != std::string::npos && stays
                                                       && gp::push(env, "NoFolder").ok ? 1 : 0, 1);
        }

        // MERGE: a version saved once the two sides were found apart, and a preset both changed, with each way.
        for (const bool mine : { true, false })
        {
            const std::string name = mine ? "LateMine" : "LateTheirs";
            const std::string d = pair(name);
            ps::savePreset(d, "Bright", bright(222.0f), 1);
            use(storeC);
            ps::savePreset(name, "Bright", bright(5000.0f), 1);
            const bool diverged = apart(name, d);
            const int late = save(d, "// D says more\n// two\n// three\n");
            const gp::Outcome o = mine ? gp::keepMine(env, d) : gp::takeTheirs(env, d);
            const ps::Version now = latest(d);
            const bool sent = gp::push(env, d).ok;
            const pg::git::Outcome held = pg::git::call(context(bare(name)), { "log", "--format=%s", "main" });
            std::printf("kept: saved late as v%d: \"%s\"\n", late, o.words.c_str());
            const std::string tip = textOf(bare(name), "main", "program.fm");
            const bool inHistory = held.out.find("Version " + std::to_string(late)) != std::string::npos;
            const bool newest = now.files[0].text == (mine ? "// D says more\n// two\n// three\n" : "// C says\n// two\n// three\n");
            P.eq(mine ? "merge.late_version_kept" : "merge.late_version_under_theirs",
                 diverged && o.ok && sent && inHistory && newest && tip == now.files[0].text
                         && (mine || o.words.find("yours stays version " + std::to_string(late) + ".") != std::string::npos) ? 1 : 0, 1);
            P.eq(mine ? "merge.keep_mine_presets" : "merge.take_theirs_presets",
                 presetOf(d, "Bright") == (mine ? 222.0f : 5000.0f) && presetOf(d, "Bright 2") == (mine ? 5000.0f : 222.0f) ? 1 : 0, 1);
        }

        // MERGE: the files beside the project (a licence, notes): what either side did to them is in what each way makes, the
        // kept side's where both did, and none of the other side's project files; one in the folder that is not committed is not
        // written over.
        for (const bool mine : { true, false })
        {
            const std::string name = mine ? "BesideMine" : "BesideTheirs";
            const std::string d = pair(name);
            const auto put = [&](const std::string& project, const std::string& file, const std::string& text) {
                writeFile(folderOf(project) / file, text);
            };
            use(storeC);
            put(name, "guide.txt", "a guide\n");
            put(name, "old.txt", "old\n");
            save(name, "// one\n// two\n// three\n", "// lib 2\n");
            gp::push(env, name);
            use(storeD);
            gp::pull(env, d);
            use(storeC);
            put(name, "LICENSE", "MIT\n");
            put(name, "README.md", "# By C\n");
            put(name, "docs/a, b.txt", "C's docs\n");
            put(name, "both.txt", "C's\n");
            put(name, "thing/inside.txt", "C's folder\n");
            if (mine)
                put(name, "Plan.txt", "C's\n");
            fs::remove(folderOf(name) / "old.txt", ec);
            ps::saveVersion(name, { { "program.fm", "// C says\n// two\n// three\n" }, { "lib.fm", "// lib 2\n" }, { "c.fm", "// c\n" } }, 0, dials);
            gp::push(env, name);
            use(storeD);
            put(d, "notes.txt", "D's own\n");
            put(d, "guide.txt", "D's guide\n");
            put(d, "both.txt", "D's\n");
            put(d, "thing", "D's file\n");                 // a folder's name there, and (mine) a file's in another case
            if (mine)
                put(d, "plan.txt", "D's\n");
            ps::saveVersion(d, { { "program.fm", "// D says\n// two\n// three\n" }, { "lib.fm", "// lib 2\n" }, { "d.fm", "// d\n" } }, 0, dials);
            const bool diverged = gp::pull(env, d).diverged;
            if (mine)
            {
                put(d, "LICENSE", "D's, not committed\n");
                const int was = latest(d).number;
                const gp::Outcome refused = gp::keepMine(env, d);
                std::printf("kept: not committed there \"%s\"\n", refused.words.c_str());
                P.eq("merge.keep_mine_uncommitted", diverged && !refused.ok && refused.words.find("LICENSE") != std::string::npos && latest(d).number == was
                                                        && readFile(folderOf(d) / "LICENSE") == "D's, not committed\n" && !linkOf(d).theirs.empty() ? 1 : 0, 1);
                fs::remove(folderOf(d) / "LICENSE", ec);
            }
            // One that has the name of a folder C made: ignored by git, which would write over it with no word, then not,
            // where it would stop with both sides saved.
            {
                const fs::path docs = folderOf(d) / "docs", rules = folderOf(d) / ".git" / "info" / "exclude";
                const std::string had = readFile(rules);
                const int was = latest(d).number;
                bool held = diverged;
                for (const char* rule : { "docs\n", "" })
                {
                    writeFile(rules, had + rule);
                    writeFile(docs, "D's, not committed\n");
                    const gp::Outcome refused = mine ? gp::keepMine(env, d) : gp::takeTheirs(env, d);
                    std::printf("kept: a file named as a folder of theirs \"%s\"\n", refused.words.c_str());
                    held = held && !refused.ok && refused.words.find("docs in the working folder") != std::string::npos && latest(d).number == was
                        && readFile(docs) == "D's, not committed\n" && !linkOf(d).theirs.empty();
                }
                P.eq(mine ? "merge.keep_mine_folder_in_the_way" : "merge.take_theirs_folder_in_the_way", held ? 1 : 0, 1);
                fs::remove(docs, ec);
            }
            const gp::Outcome o = mine ? gp::keepMine(env, d) : gp::takeTheirs(env, d);
            const bool sent = gp::push(env, d).ok;
            const auto at = [&](const std::string& path) { return textOf(bare(name), "main", path); };
            const bool theirsThere = at("LICENSE") == "MIT\n" && at("README.md") == "# By C\n" && at("docs/a, b.txt") == "C's docs\n" && at("old.txt") == "(none)";
            const bool oursThere = at("notes.txt") == "D's own\n" && at("guide.txt") == "D's guide\n";
            const bool named = at("thing/inside.txt") == (mine ? "(none)" : "C's folder\n") && (!mine || (at("thing") == "D's file\n" && at("Plan.txt") == "(none)"));
            const bool project = named && at("both.txt") == (mine ? "D's\n" : "C's\n") && at("c.fm") == (mine ? "(none)" : "// c\n")
                              && at("d.fm") == (mine ? "// d\n" : "(none)") && at("program.fm") == latest(d).files[0].text;
            const fs::path folder = folderOf(d);
            const bool inFolder = readFile(folder / "LICENSE") == "MIT\n" && readFile(folder / "notes.txt") == "D's own\n" && !there(folder / "old.txt");
            int index = 0;
            for (const auto& e : fs::directory_iterator(folder / ".git", ec))
                index += e.path().filename().string().find("playground") != std::string::npos ? 1 : 0;
            std::printf("kept: beside the project \"%s\": theirs %d, ours %d, the project's %d, the folder's %d, %d left in .git\n", o.words.c_str(),
                        theirsThere ? 1 : 0, oursThere ? 1 : 0, project ? 1 : 0, inFolder ? 1 : 0, index);
            P.eq(mine ? "merge.keep_mine_beside" : "merge.take_theirs_beside",
                 diverged && o.ok && sent && theirsThere && oursThere && inFolder && index == 0 ? 1 : 0, 1);
            P.eq(mine ? "merge.keep_mine_whole" : "merge.take_theirs_whole", project ? 1 : 0, 1);
        }

        // MERGE: their side reads as no project (a damaged project.json): its program files and samples stay out of yours, its
        // licence does not.
        {
            const std::string d = pair("Damaged");
            use(storeC);
            const fs::path f = folderOf("Damaged");
            writeFile(f / "project.json", "{ damaged");
            writeFile(f / "program.fm", "// theirs\n");
            writeFile(f / "new.fm", "// theirs\n");
            writeFile(f / "samples" / "theirs.wav", "theirs");
            writeFile(f / "LICENSE", "MIT\n");
            pg::git::commitAll(context(f), "By hand", 0, {});
            pg::git::push(context(f), "origin", "main");
            use(storeD);
            save(d, "// D says\n");
            const bool diverged = gp::pull(env, d).diverged;
            const gp::Outcome refused = gp::takeTheirs(env, d), o = gp::keepMine(env, d);
            const bool sent = gp::push(env, d).ok;
            const auto at = [&](const char* path) { return textOf(bare("Damaged"), "main", path); };
            std::printf("kept: their side no project \"%s\", then \"%s\"\n", refused.words.c_str(), o.words.c_str());
            P.eq("merge.keep_mine_over_no_project", diverged && !refused.ok && o.ok && sent && at("new.fm") == "(none)" && at("samples/theirs.wav") == "(none)"
                                                        && at("LICENSE") == "MIT\n" && at("program.fm") == "// D says\n" && at("project.json").size() > 20 ? 1 : 0, 1);
        }

        // CONNECT: ended once the remote had the push (cancelled; a line that drops then; the links file held by another
        // process), nothing is linked, and Connect pressed again links it, with a version saved since; another's push that came
        // first.
        {
            use(storeC);
            const auto again = [&](const std::string& name, gp::Env first) {
                save(name, "// first\n");
                const std::string url = urlOf(name);
                const int folders = childFolders(storeC / ps::kGitFolderName);
                const gp::Outcome ended = gp::connect(first, name, url, "main");
                fs::rename(root / "remotes" / "dropped.git", bare(name), ec);      // the line back
                const bool nothing = !ended.ok && !ps::linkOf(ps::idOf(name)) && childFolders(storeC / ps::kGitFolderName) == folders
                                  && textOf(bare(name), "main", "program.fm") == "// first\n";
                save(name, "// second\n");
                const gp::Outcome o = gp::connect(env, name, url, "main");
                const gp::Outcome checked = gp::check(env, name);
                std::printf("kept: Connect ended \"%s\", then \"%s\"\n", ended.words.c_str(), o.words.c_str());
                return nothing && o.ok && checked.words.rfind("Up to date", 0) == 0 && textOf(bare(name), "main", "program.fm") == "// second\n"
                    && pg::git::call(context(bare(name)), { "rev-list", "--count", "main" }).out == "2\n";
            };
#if !defined(_WIN32)
            // A git whose push, once the remote took it, goes on for a while, or fails with the remote out of reach.
            const fs::path marker = root / "late-pushed";
            const auto pushing = [&](const char* file, const std::string& then) {
                writeFile(root / file, "#!/bin/sh\nfor a in \"$@\"; do [ \"$a\" = push ] && { '" + found.path + "' \"$@\"; " + then + "; }; done\nexec '"
                                           + found.path + "' \"$@\"\n");
                fs::permissions(root / file, fs::perms::owner_all, ec);
                return (root / file).string();
            };
            std::atomic<bool> stop{ false }, over{ false };
            gp::Env cut = env;
            cut.git = pushing("late-git", "touch '" + marker.string() + "'; exec sleep 20");
            cut.cancel = &stop;
            std::thread watcher([&] {
                while (!there(marker) && !over)
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                stop = true;
            });
            const bool cancelled = again("Late", cut);
            over = true;
            watcher.join();
            P.eq("connect.again_after_a_cancel", cancelled && there(marker) ? 1 : 0, 1);
            gp::Env drops = env;
            drops.git = pushing("dropping-git", "mv '" + bare("Dropped").string() + "' '" + (root / "remotes" / "dropped.git").string()
                                                    + "'; echo 'fatal: the remote end hung up unexpectedly' >&2; exit 128");
            P.eq("connect.again_after_a_drop", again("Dropped", drops) ? 1 : 0, 1);
#else
            probe::skip(P, "connect.again_after_a_cancel", "the slow git is a shell script (POSIX)");
            probe::skip(P, "connect.again_after_a_drop", "the failing git is a shell script (POSIX)");
#endif
            {
                std::unique_ptr<pg::files::FileLock> theirs;
                gp::Env held = env;
                held.doing = [&](const std::string& words) {
                    if (words.rfind("Pushing", 0) == 0)
                        theirs = std::make_unique<pg::files::FileLock>(storeC / ps::kLinksLockFile, 0);
                };
                env.doing = [&](const std::string&) { theirs.reset(); };
                P.eq("connect.again_after_a_held_file", again("Held", held) ? 1 : 0, 1);
                env.doing = nullptr;
            }
            save("Second", "// second\n");
            const std::string url = urlOf("Second");
            const fs::path elsewhere = root / "second-elsewhere";
            pg::git::init(context(elsewhere), "main");
            writeFile(elsewhere / "README.md", "# another's\n");
            pg::git::commitAll(context(elsewhere), "First", 0, {});
            pg::git::addRemote(context(elsewhere), "origin", url);
            gp::Env during = env;
            during.doing = [&](const std::string& words) {
                if (words.rfind("Pushing", 0) == 0)
                    pg::git::push(context(elsewhere), "origin", "main");
            };
            const int folders = childFolders(storeC / ps::kGitFolderName);
            const gp::Outcome second = gp::connect(during, "Second", url, "main"), later = gp::connect(env, "Second", url, "main");
            P.eq("connect.anothers_push_first", !second.ok && !later.ok && later.words.find("not empty") != std::string::npos
                                                    && !ps::linkOf(ps::idOf("Second")) && childFolders(storeC / ps::kGitFolderName) == folders
                                                    && textOf(bare("Second"), "main", "README.md") == "# another's\n" ? 1 : 0, 1);
        }

        // LINKS: a project's file copied in the file manager is a project of its own from its first press, never the original's
        // link; a link removed, or made anew, while a press runs stays so.
        {
            const std::string d = pair("Copied");
            use(storeC);
            save("Copied", "// C says\n");
            gp::push(env, "Copied");
            use(storeD);
            const ps::Link before = linkOf(d);
            const auto copyTo = [&](const char* name) { fs::copy_file(storeD / (d + ps::kExtension), storeD / (std::string(name) + ps::kExtension), ec); };
            copyTo("Copy A");
            const gp::Outcome onCopy = gp::pull(env, "Copy A");
            const bool stands = linkOf(d) == before;
            const gp::Outcome onIt = gp::pull(env, d);
            copyTo("Copy B");
            const gp::Outcome off = gp::disconnect("Copy B");
            copyTo("Copy C");
            const gp::Outcome own = gp::connect(env, "Copy C", urlOf("CopyC"), "main");
            std::printf("kept: on a copy \"%s\", then on the project \"%s\"\n", onCopy.words.c_str(), onIt.words.c_str());
            P.eq("links.copy_has_its_own", !onCopy.ok && onCopy.words.find("not linked") != std::string::npos && stands && onIt.ok
                                               && latest(d).files[0].text == "// C says\n" && !off.ok && own.ok
                                               && linkOf(d).remote == before.remote && linkOf("Copy C").remote != before.remote ? 1 : 0, 1);

            save(d, "// D says\n");
            gp::Env during = env;
            during.doing = [&](const std::string& words) {
                if (words.rfind("Pushing", 0) == 0)
                    gp::disconnect(d);
            };
            const ps::Link was = linkOf(d);
            const gp::Outcome pushed = gp::push(during, d);
            const bool gone = !ps::linkOf(ps::idOf(d));
            ps::setLink(was);
            ps::Link anew = was;
            anew.remote = "https://example.invalid/me/else.git";
            during.doing = [&](const std::string& words) {
                if (words.rfind("Fetching", 0) == 0)
                {
                    ps::removeLink(was.id);
                    ps::setLink(anew);
                }
            };
            const gp::Outcome checked = gp::check(during, d);
            std::printf("kept: disconnected as it pushed \"%s\", linked again %d\n", pushed.words.c_str(), gone ? 0 : 1);
            P.eq("links.disconnect_stands", pushed.ok && gone && checked.ok && linkOf(d) == anew ? 1 : 0, 1);
        }

        // PROJECT_PUSH and PROJECT_PULL: the working folder gone (tidied away): made again from the remote, where it has what
        // was committed there; else nothing is made, and what the words say works.
        {
            const std::string d = pair("Tidied");
            const fs::path folder = folderOf(d), gitD = storeD / ps::kGitFolderName;
            fs::remove_all(folder, ec);
            save(d, "// two\n");
            const gp::Outcome pushed = gp::push(env, d);
            const bool made = pushed.ok && folderOf(d) == folder && readFile(folder / "program.fm") == "// two\n"
                           && textOf(bare("Tidied"), "main", "program.fm") == "// two\n" && pushed.words.find("made again") != std::string::npos;
            use(storeC);
            gp::pull(env, "Tidied");
            save("Tidied", "// three\n");
            gp::push(env, "Tidied");
            use(storeD);
            fs::remove_all(folder, ec);
            const gp::Outcome pulled = gp::pull(env, d);
            std::printf("kept: the folder gone \"%s\" / \"%s\"\n", pushed.words.c_str(), pulled.words.c_str());
            P.eq("project_push.folder_gone", made && pulled.ok && pulled.version == latest(d).number && latest(d).files[0].text == "// three\n"
                                                 && latest(d).note.rfind("Pulled ", 0) == 0 && linkOf(d).behind == 0 ? 1 : 0, 1);
            // The remote not to be reached: nothing left.
            fs::remove_all(folder, ec);
            const int folders = childFolders(gitD);
            fs::rename(bare("Tidied"), root / "remotes" / "away.git", ec);
            const gp::Outcome away = gp::check(env, d);
            fs::rename(root / "remotes" / "away.git", bare("Tidied"), ec);
            const bool none = !away.ok && childFolders(gitD) == folders && !there(folder) && gp::check(env, d).ok;
            // Keep mine and Take theirs, which send the user to a Pull here: they reach no remote, and make none.
            fs::remove_all(folder, ec);
            const gp::Outcome keep = gp::keepMine(env, d), take = gp::takeTheirs(env, d);
            std::printf("kept: gone, Keep mine \"%s\"\n", keep.words.c_str());
            P.eq("project_push.folder_gone_to_settle", !keep.ok && !take.ok && !there(folder) && keep.words.find("Pull makes it again") != std::string::npos
                                                           && take.words == keep.words ? 1 : 0, 1);
            // A commit of its own that never reached the remote.
            use(storeC);
            save("Tidied", "// four\n");
            gp::push(env, "Tidied");
            use(storeD);
            save(d, "// mine\n");
            const bool behind = gp::push(env, d).behind;
            const ps::Link before = linkOf(d);
            fs::remove_all(folder, ec);
            const gp::Outcome lost = gp::pull(env, d);
            const bool nothing = !lost.ok && childFolders(gitD) == folders && linkOf(d) == before;
            const bool works = lost.words.find("Disconnect, then Connect to an empty") != std::string::npos && gp::disconnect(d).ok
                            && gp::connect(env, d, urlOf("Tidied2"), "main").ok && textOf(bare("Tidied2"), "main", "program.fm") == "// mine\n";
            // The same with the two sides found apart, where the card has no Pull.
            const std::string e = pair("Apart");
            const bool divergedToo = apart("Apart", e);
            fs::remove_all(folderOf(e), ec);
            const gp::Outcome kept = gp::keepMine(env, e);
            const bool said = divergedToo && !kept.ok && !there(folderOf(e)) && kept.words.find("Disconnect, then Connect to an empty") != std::string::npos;
            // Something else in its place is never followed or cloned over.
            fs::remove_all(folderOf(d), ec);
            writeFile(folderOf(d) / "keep.txt", "the user's\n");
            const gp::Outcome taken = gp::check(env, d);
            const bool left = readFile(folderOf(d) / "keep.txt") == "the user's\n" && !there(folderOf(d) / ".git");
            fs::remove_all(folderOf(d), ec);
            std::printf("kept: gone with a commit \"%s\"; another folder there \"%s\"\n", lost.words.c_str(), taken.words.c_str());
            P.eq("project_push.folder_gone_unreached", none ? 1 : 0, 1);
            P.eq("project_push.folder_gone_with_commits", behind && nothing && works && said ? 1 : 0, 1);
            P.eq("project_push.folder_not_ours", !taken.ok && left && taken.words.find("With nothing of its name there") != std::string::npos
                                                      && gp::pull(env, d).ok ? 1 : 0, 1);
        }

        // MERGE: merged by hand in the folder and committed there: after a pull that found the sides apart, with nothing saved
        // since and with a version since (and a preset C changed); then begun there before any pull, which is refused.
        for (const int how : { 0, 1, 2 })
        {
            const bool since = how == 1, before = how == 2;
            const std::string name = since ? "HandSince" : before ? "HandFirst" : "ByHand";
            const std::string d = pair(name);
            if (since)
            {
                use(storeC);
                ps::savePreset(name, "Bright", bright(5000.0f), 1);
            }
            bool diverged = false;
            if (before)
            {
                use(storeC);
                save(name, "// C says\n// two\n// three\n");
                gp::push(env, name);
                use(storeD);
                save(d, "// D says\n// two\n// three\n");
                diverged = gp::push(env, d).behind;
            }
            else
                diverged = apart(name, d);
            const pg::git::Context c = context(folderOf(d));
            pg::git::call(c, { "merge", "-q", "refs/remotes/origin/main" });   // stops at the conflict
            if (before)
                diverged = diverged && !gp::pull(env, d).ok && linkOf(d).theirs.empty();
            const std::string text = "// C and D say\n// two\n// three\n";
            writeFile(folderOf(d) / "program.fm", text);
            pg::git::commitAll(c, "Merged by hand", 0, {});
            const int late = since ? save(d, "// D goes on\n// two\n// three\n") : 0;
            const gp::Outcome o = before ? gp::pull(env, d) : gp::push(env, d);
            const std::optional<ps::Project> p = ps::load(d);
            std::printf("kept: by hand \"%s\"\n", o.words.c_str());
            const auto holds = [&](const std::string& t) {
                return p && std::any_of(p->versions.begin(), p->versions.end(), [&](const ps::Version& v) { return v.files[0].text == t; });
            };
            if (before)
            {
                const bool version = p && o.version == p->latest().number && p->latest().files[0].text == text;
                save(d, text, "// lib, after it\n");
                const bool sent = gp::push(env, d).ok;
                use(storeC);
                const gp::Outcome back = gp::pull(env, name);
                P.eq("merge.by_hand_begun_first", diverged && o.ok && version && sent && textOf(bare(name), "main", "program.fm") == text && back.ok
                                                      && latest(name).files[0].text == text && latest(name).files[1].text == "// lib, after it\n" ? 1 : 0, 1);
            }
            else if (!since)
                P.eq("merge.by_hand", diverged && o.ok && o.version == p->latest().number && p->latest().files[0].text == text
                                          && linkOf(d).theirs.empty() && textOf(bare(name), "main", "program.fm") == text ? 1 : 0, 1);
            else
                P.eq("merge.by_hand_then_saved", diverged && !o.ok && o.words.find("Version " + std::to_string(late)) != std::string::npos
                                                     && holds(text) && p->latest().files[0].text == "// D goes on\n// two\n// three\n"
                                                     && linkOf(d).theirs.empty() && gp::push(env, d).ok
                                                     && textOf(bare(name), "main", "program.fm") == p->latest().files[0].text ? 1 : 0, 1);
            if (since)
            {
                const float here = presetOf(d, "Bright");
                use(storeC);
                const bool back = gp::pull(env, name).ok;
                std::printf("kept: the preset C changed: D has %g, C %g after D's push\n", static_cast<double>(here),
                            static_cast<double>(presetOf(name, "Bright")));
                P.eq("merge.by_hand_presets", back && here == 5000.0f && presetOf(name, "Bright") == 5000.0f ? 1 : 0, 1);
            }
        }

        // MERGE: Cancel as the merge is saved as a version, and as Keep mine's is.
        for (const bool clean : { true, false })
        {
            const std::string name = clean ? "CutClean" : "CutKeep";
            const std::string d = pair(name);
            std::atomic<bool> stop{ false };
            gp::Env cut = env;
            cut.cancel = &stop;
            cut.doing = [&](const std::string& words) {
                stop = stop || words.rfind("Saving the merge", 0) == 0 || words.rfind("Making the merge commit", 0) == 0;
            };
            if (clean)
            {
                use(storeC);
                save(name, "// one\n// two\n// three\n", "// lib, by C\n");
                gp::push(env, name);
                use(storeD);
                save(d, "// D says\n// two\n// three\n");
            }
            else
                apart(name, d);
            const gp::Outcome o = clean ? gp::pull(cut, d) : gp::keepMine(cut, d);
            const ps::Link l = linkOf(d);
            std::printf("kept: Cancel as it is saved \"%s\", ahead %d, behind %d\n", o.words.c_str(), l.ahead, l.behind);
            P.eq(clean ? "merge.cancel_late_clean" : "merge.cancel_late_keep_mine",
                 stop && o.ok && l.behind == 0 && l.ahead == 2 && l.committed == latest(d).number && l.theirs.empty() ? 1 : 0, 1);
        }
        ps::setDirectoryForTests({});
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
            const std::string kick = std::string("RIFF\0\0\0\0WAVEfmt probe bytes \x01\x02\xff", 31);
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
            {
                // In a process whose LC_NUMERIC writes a decimal comma: the same bytes, a project still.
                const probe::CommaLocale comma;
                const fs::path other = root / "tree-comma";
                fs::create_directories(other, ec);
                std::vector<std::string> list;
                const bool ok = pt::write(p, v, other.string(), {}, list, &why);
                const std::optional<pt::Tree> back = pt::read(pt::folderGetter(other.string()), &why);
                if (!comma)
                    probe::skip(P, "tree.any_locale", probe::CommaLocale::kNone);
                else
                    P.eq("tree.any_locale", ok && back && back->version.dials == v.dials && readFile(other / "project.json") == manifest ? 1 : 0, 1);
            }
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
            // A file and a sample renamed in case alone: each there under its new name (one file where the disk ignores case).
            const auto namesIn = [&](const fs::path& at) {
                std::vector<std::string> names;
                for (const auto& f : fs::directory_iterator(at, ec))
                    names.push_back(f.path().filename().string());
                return names;
            };
            const auto named = [](const std::vector<std::string>& names, const char* wanted) {
                return std::find(names.begin(), names.end(), wanted) != names.end();
            };
            const fs::path cased = root / "tree-case";
            fs::create_directories(cased, ec);
            ps::Version upper = v, lower = v;
            upper.files = { v.files[0], { "Lib.fm", "// 1\n" } };
            upper.samples = { { "Kick.wav", pg::assets::hashOf(kick) } };
            lower.files = { v.files[0], { "lib.fm", "// 2\n" } };
            std::vector<std::string> wu, wl;
            const bool renamed = pt::write(p, upper, cased.string(), {}, wu, &why) && pt::write(p, lower, cased.string(), wu, wl, &why);
            const std::vector<std::string> top = namesIn(cased), below = namesIn(cased / "samples");
            P.eq("tree.case_rename", renamed && named(top, "lib.fm") && !named(top, "Lib.fm") && readFile(cased / "lib.fm") == "// 2\n"
                                         && below == std::vector<std::string>{ "kick.wav" } ? 1 : 0, 1);
            // Two files whose names differ only in case: refused, nothing written.
            ps::Version twins = v;
            twins.files = { v.files[0], { "Lib.fm", "// 1\n" }, { "lib.fm", "// 2\n" } };
            const fs::path twinned = root / "tree-twins";
            fs::create_directories(twinned, ec);
            const bool both = pt::write(p, twins, twinned.string(), {}, wu, &why);
            std::printf("tree: two names in one: %d (%s)\n", both ? 1 : 0, why.c_str());
            P.eq("tree.case_twins_refused", !both && why.find("Lib.fm and lib.fm") != std::string::npos && fs::is_empty(twinned, ec) ? 1 : 0, 1);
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
            const auto treeWith = [&](const std::string& more) {
                const std::string kind = pg::product::kIsInstrument ? "instrument" : "effect";
                return [json = "{\"format\": \"funk-playground-git\", \"version\": 1, \"kind\": \"" + kind + "\", \"name\": \"Far\", \"files\": "
                               "[\"program.fm\"], " + more + "}"](const std::string& path, std::string*) -> std::optional<std::string> {
                    return path == pt::kManifest ? json : std::string("// x\n");
                };
            };
            const bool bytes = pt::read(treeWith("\"info\": {\"description\": \"\xC0\x80" + std::string(200000, 'A') + "\"}"), &why).has_value();
            std::printf("tree: bytes that are no text: %d (%s)\n", bytes ? 1 : 0, why.c_str());
            P.eq("tree.bytes_refused", !bytes && why.find("damaged") != std::string::npos ? 1 : 0, 1);
            std::string presets;
            for (int k = 0; k <= ps::kMaxPresetsTaken; ++k)
                presets += (k > 0 ? ",{\"name\":\"p" : "{\"name\":\"p") + std::to_string(k) + "\"}";
            const bool many = pt::read(treeWith("\"presets\": [" + presets + "]"), &why).has_value();
            P.eq("tree.presets_refused", !many && why.find("more presets") != std::string::npos ? 1 : 0, 1);
            const bool device = pt::read(treeWith("\"files\": [\"program.fm\", \"aux.fm\"]"), &why).has_value();
            std::printf("tree: a file named aux.fm: %d (%s)\n", device ? 1 : 0, why.c_str());
            P.eq("tree.device_refused", !device && why.find("\"aux.fm\" cannot be one (Windows keeps that name for a device") != std::string::npos
                                            && why.find("change something in it") != std::string::npos ? 1 : 0, 1);
            const std::optional<pt::Tree> far = pt::read(treeWith("\"dials\": [{\"name\": \"a\", \"value\": 1e39}]"), &why);
            P.eq("tree.dial_finite", far && far->version.dials.size() == 1 && far->version.dials[0].value == 0.0f ? 1 : 0, 1);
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
            l.uncommitted = { { "program.fm", pg::assets::hashOf("// one\n") } };
            const bool set = ps::setLink(l);
            use(storeB);                                 // read back from the file: another store's is held meanwhile
            (void)ps::links();
            use(storeA);
            const std::optional<ps::Link> back = ps::linkOf(id);
            P.eq("links.round_trip", set && back && *back == l && there(storeA / ps::kLinksFile) ? 1 : 0, 1);
            fs::rename(storeA / "Linked One.fmproject", storeA / "Renamed.fmproject", ec);
            std::string seen;
            for (const ps::Entry& e : ps::list())
                if (e.name == "Renamed")
                    seen = e.id;
            P.eq("links.rename_keeps", !seen.empty() && ps::linkOf(seen).has_value() ? 1 : 0, 1);
            const fs::path linksFile = storeA / ps::kLinksFile;
            ps::Link other = l;
            other.id = "8c1f4e2a-0b3c-4d5e-8f90-123456789abc";
            other.folder = "Other-8c1f4e2a";
            const std::string was = readFile(linksFile);
            if (const std::string no = probe::noFullDisk(); no.empty())
            {
                std::string fullWhy;
                bool written = true;
                {
                    const probe::FullDisk full(100);
                    written = ps::setLink(other, &fullWhy);
                }
                std::printf("links: on a full disk: %s\n", fullWhy.c_str());
                P.eq("links.full_disk_kept", !written && !fullWhy.empty() && readFile(linksFile) == was && was.find('\r') == std::string::npos
                                                 && ps::linkOf(id).has_value() && !ps::linkOf(other.id).has_value() ? 1 : 0, 1);
            }
            else
                probe::skip(P, "links.full_disk_kept", no);
            if (const std::string no = probe::noUnreadable(); no.empty())
            {
                // Another process links a third, and a scanner holds the file as this one looks.
                std::string text = was;
                const std::string third = "9d2f4e2a-0b3c-4d5e-8f90-123456789abc";
                const std::size_t at = text.find("\"links\": [");
                text.insert(at + 10, "{\"id\": \"" + third + "\", \"folder\": \"Third\", \"branch\": \"main\"}, ");
                writeFile(linksFile, text);
                std::string unreadWhy;
                bool written = true, stands = false;
                {
                    const probe::Unreadable held(linksFile);
                    stands = ps::linkOf(id).has_value();
                    written = ps::setLink(other, &unreadWhy);
                }
                std::printf("links: not to be read: %s\n", unreadWhy.c_str());
                P.eq("links.unreadable_not_replaced", at != std::string::npos && stands && !written && !unreadWhy.empty()
                                                          && ps::linkOf(third).has_value() && ps::linkOf(id).has_value() ? 1 : 0, 1);
                ps::removeLink(third);
            }
            else
                probe::skip(P, "links.unreadable_not_replaced", no);
            // Another process writes the file with this one's size: within the second of the time this one read it at, then
            // (POSIX, by its identity) at the very same time. Each is seen, and not written back over by the next write here.
            {
                const auto theyWrite = [&](int committed, fs::file_time_type at) {
                    std::string text = readFile(linksFile);
                    const std::size_t from = text.find("\"committed\": ") + 13;
                    text.replace(from, 1, std::to_string(committed));
                    const fs::path temp = storeA / "theirs.tmp";
                    writeFile(temp, text);
                    fs::last_write_time(temp, at, ec);
                    fs::rename(temp, linksFile, ec);
                };
                const auto committed = [&] { return ps::linkOf(id) ? ps::linkOf(id)->committed : -1; };
                const auto second = std::chrono::time_point_cast<std::chrono::seconds>(fs::file_time_type::clock::now() - std::chrono::seconds(10));
                theyWrite(1, second);
                const int first = committed();
                theyWrite(2, second + std::chrono::milliseconds(1));
                const int within = committed();
#if !defined(_WIN32)
                theyWrite(3, second + std::chrono::milliseconds(1));
                const int same = committed(), wanted = 3;
#else
                const int same = within, wanted = 2;     // no identity there: a time of 100 ns
#endif
                const bool kept = ps::setLink(other);
                std::printf("links: another process's %d, %d and %d read, and after a write here %d\n", first, within, same, committed());
                P.eq("links.others_write_seen", first == 1 && within == 2 && same == wanted ? 1 : 0, 1);
                P.eq("links.others_write_kept", kept && committed() == wanted && ps::linkOf(other.id) ? 1 : 0, 1);
                ps::removeLink(other.id);
            }
            // Another process in the middle of a change as this one keeps a link: this one waits, and both changes are there.
            {
                const std::string third = "9d2f4e2a-0b3c-4d5e-8f90-123456789abc";
                bool both = false;
                for (int go = 0; go < 8 && !both; ++go)
                {
                    bool mine = false;
                    auto theirs = std::make_unique<pg::files::FileLock>(storeA / ps::kLinksLockFile, 0);
                    std::string text = readFile(linksFile);
                    const auto t0 = std::chrono::steady_clock::now();
                    std::thread keeper([&] { mine = ps::setLink(other); });
                    std::this_thread::sleep_for(std::chrono::milliseconds(60));
                    text.insert(text.find("\"links\": [") + 10, "{\"id\": \"" + third + "\", \"folder\": \"Third\", \"branch\": \"main\"}, ");
                    const bool wrote = theirs->held() && pg::files::write(linksFile, text);
                    theirs.reset();
                    const auto held = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
                    keeper.join();
                    both = wrote && mine && ps::linkOf(id) && ps::linkOf(other.id) && ps::linkOf(third);
                    std::printf("links: held %lld ms, kept %d\n", static_cast<long long>(held), mine ? 1 : 0);
                    // Refused, rightly, only when this thread was put aside while it held the lock: that try says nothing.
                    if (mine || held < 1000)
                        break;
                }
                P.eq("links.two_processes", both ? 1 : 0, 1);
                std::string heldWhy;
                bool removed = true;
                {
                    const pg::files::FileLock theirs(storeA / ps::kLinksLockFile, 0);
                    removed = ps::removeLink(third, &heldWhy);
                }
                std::printf("links: held \"%s\"\n", heldWhy.c_str());
                P.eq("links.held_refused", !removed && heldWhy.find("another copy of the plugin") != std::string::npos && ps::linkOf(third) ? 1 : 0, 1);
                // What a process that ended in the middle of a write left beside it goes with the next write; nothing else does.
                const fs::path left = storeA / ".git-links.json.0123456789abcdef.saving", notes = storeA / ".git-links.json.notes.saving";
                writeFile(left, "half of it");
                writeFile(notes, "the user's");
                ps::removeLink(third);
                ps::removeLink(other.id);
                P.eq("links.left_beside", !there(left) && there(notes) && !ps::linkOf(third) && ps::linkOf(id) ? 1 : 0, 1);
                fs::remove(notes, ec);
            }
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

            // A pull whose link was not kept (the process ended there, or the links file could not be written just then).
            const fs::path cutRemote = bareRemote("held-cut.git");
            ps::saveVersion("Held Cut", { { "program.fm", "// cut\n" }, { "lib.fm", "// lib\n" } }, 0, dials);
            gp::connect(env, "Held Cut", fileUrl(cutRemote), "main");
            const fs::path cutColleague = root / "held-cut-colleague";
            pg::git::clone(context(root), fileUrl(cutRemote), cutColleague.string(), "main");
            const std::string micro = "// 10 \xC2\xB5" "F\n";
            writeFile(cutColleague / "lib.fm", micro);
            pg::git::commitAll(context(cutColleague), "By a colleague", 0, {});
            pg::git::push(context(cutColleague), "origin", "main");
            const std::string linksBefore = readFile(storeA / ps::kLinksFile);
            const bool came = gp::pull(env, "Held Cut").ok;
            writeFile(storeA / ps::kLinksFile, linksBefore);
            use(storeB);                                     // read back from the file: another store's is held meanwhile
            (void)ps::links();
            use(storeA);
            const pg::Sources over{ { "program.fm", "// cut\n// mine\n" }, { "lib.fm", "// 10 ?F\n" } };
            ps::saveVersion("Held Cut", over, 0, dials);
            const gp::Outcome cut = gp::push(env, "Held Cut");
            p = ps::load("Held Cut");
            std::printf("held: over a pull cut off: \"%s\", version %d\n", cut.words.c_str(), p ? p->latest().number : 0);
            std::string libThere, programThere;
            pg::git::show(context(cutRemote), "main", "lib.fm", libThere);
            pg::git::show(context(cutRemote), "main", "program.fm", programThere);
            P.eq("held.cut_off_none_added", came && cut.ok && p && p->latest().number == 3 && p->latest().files == over ? 1 : 0, 1);
            P.eq("held.cut_off_pushed", libThere == micro && programThere == over[0].text ? 1 : 0, 1);
        }

        keptRows(P, root, found);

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
        // The record there and not to be read (a scanner's hold): a choice is refused in words, the record as it was.
        if (const std::string no = probe::noUnreadable(); no.empty())
        {
            const fs::path record = shared / pathOf(pg::gitrecord::kFile);
            const std::string was = readFile(record);
            std::string why;
            bool written = true;
            {
                const probe::Unreadable held(record);
                written = pg::gitrecord::setChosen("/somewhere/else/git", &why);
            }
            P.eq("remember.unreadable_not_replaced", !written && !why.empty() && !was.empty() && readFile(record) == was ? 1 : 0, 1);
        }
        else
            probe::skip(P, "remember.unreadable_not_replaced", no);
        // ... and on a full disk, with nothing left beside it.
        if (const std::string no = probe::noFullDisk(); no.empty())
        {
            const fs::path record = shared / pathOf(pg::gitrecord::kFile);
            const std::string was = readFile(record);
            std::string why;
            bool written = true;
            {
                const probe::FullDisk full(10);
                written = pg::gitrecord::setChosen("/somewhere/else/git", &why);
            }
            bool temp = false;
            for (const auto& e : fs::directory_iterator(shared, ec))
                temp = temp || e.path().extension() == ".tmp";
            P.eq("remember.full_disk_kept", !written && !why.empty() && !was.empty() && readFile(record) == was && !temp ? 1 : 0, 1);
        }
        else
            probe::skip(P, "remember.full_disk_kept", no);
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
    // The temporary folder is the probe's own (the last row of HOOKS looks at what is left in it).
    const fs::path temporary = root / "tmp";
    fs::create_directories(temporary, ec);
    const probe::EnvPath tmpdir("TMPDIR", pg::files::utf8Of(temporary)), tmp("TMP", pg::files::utf8Of(temporary));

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

        // Told to end first: what a program does on SIGTERM (git: its locks) is done; one that takes no notice is made to.
        const auto cancelledOnce = [&](const std::string& script, const fs::path& ready) {
            std::atomic<bool> stop{ false };
            std::thread watcher([&] {
                const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
                while (!there(ready) && std::chrono::steady_clock::now() < until)
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                stop = true;
            });
            pg::run::Request q;
            q.args = { "/bin/sh", "-c", script };
            q.cancel = &stop;
            const pg::run::Result out = pg::run::run(q);
            watcher.join();
            return out;
        };
        const fs::path held = runDir / "held.lock", deaf = runDir / "deaf";
        res = cancelledOnce("trap 'rm -f \"" + held.string() + "\"; exit 1' TERM; touch '" + held.string() + "'; while :; do sleep 0.05; done", held);
        P.eq("run.told_to_end", res.ended == pg::run::Ended::cancelled && !res.forced && !there(held) ? 1 : 0, 1);
        res = cancelledOnce("trap '' TERM; touch '" + deaf.string() + "'; while :; do sleep 0.05; done", deaf);
        std::printf("run: deaf to SIGTERM, ended %d by force %d after %.0f ms\n", static_cast<int>(res.ended), res.forced ? 1 : 0, res.ms);
        P.eq("run.made_to_end", res.ended == pg::run::Ended::cancelled && res.forced ? 1 : 0, 1);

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
                             "run.timeout_group", "run.cancel", "run.told_to_end", "run.made_to_end", "run.no_handle", "run.no_shell",
                             "run.not_found" })
        probe::skip(P, row, "the rows run /bin/sh as their child (POSIX)");
#endif
    {
        // PATH read as UTF-8, as every path here is (Windows' ANSI code page has no form for this folder's name).
        const fs::path dir = root / pg::files::pathOf("path-\xCE\xA0\xCF\x81-\xE6\x97\xA5\xE6\x9C\xAC");
#if defined(_WIN32)
        const fs::path tool = dir / "fp-probe-tool.exe";
#else
        const fs::path tool = dir / "fp-probe-tool";
#endif
        writeFile(tool, "not run\n");
        fs::permissions(tool, fs::perms::owner_all, fs::perm_options::add, ec);
        const probe::EnvPath path("PATH", pg::files::utf8Of(dir));
        const std::string at = pg::run::resolve("fp-probe-tool");
        std::printf("run: on PATH \"%s\"\n", at.c_str());
        P.eq("run.path_outside_ascii", !at.empty() && fs::equivalent(pg::files::pathOf(at), tool, ec) ? 1 : 0, 1);
    }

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

        // The user's ignore rules leave a named file out of no commit; what a file manager left is in none.
        const fs::path e = root / "excluded";
        const pg::git::Context ce = context(e);
        pg::git::init(ce, "main");
        writeFile(root / "ignore-most", "*.fm\n*.txt\n");
        pg::git::call(ce, { "config", "core.excludesFile", (root / "ignore-most").string() });
        writeFile(e / "program.fm", "// ignored by rule\n");
        writeFile(e / "mine.txt", "ignored, and not named\n");
        writeFile(e / ".DS_Store", "Finder's\n");
        writeFile(e / "samples" / ".DS_Store", "Finder's\n");
        const pg::git::Outcome ignored = pg::git::commitAll(ce, "Named", 0, {}, nullptr, true, { "program.fm" });
        std::vector<std::string> in;
        pg::git::files(ce, "HEAD", in);
        P.eq("commit.named_despite_ignore", ignored.ok && in == std::vector<std::string>{ "program.fm" } ? 1 : 0, 1);

#if !defined(_WIN32)
        // A signed commit with log.showSignature on, gpg a stand-in that signs and verifies as gpg's words go.
        const fs::path gpg = root / "gpg";
        writeFile(gpg, "#!/bin/sh\ncase \"$*\" in\n*--verify*) echo 'gpg: Signature made today' >&2; echo '[GNUPG:] GOODSIG 0 Probe' ;;\n"
                       "*) cat > /dev/null; printf '\\n[GNUPG:] SIG_CREATED D\\n' >&2; printf -- "
                       "'-----BEGIN PGP SIGNATURE-----\\n\\nprobe\\n-----END PGP SIGNATURE-----\\n' ;;\nesac\n");
        fs::permissions(gpg, fs::perms::owner_all, ec);
        pg::git::call(ce, { "config", "gpg.program", gpg.string() });
        pg::git::call(ce, { "config", "commit.gpgSign", "true" });
        pg::git::call(ce, { "config", "log.showSignature", "true" });
        writeFile(e / "program.fm", "// signed\n");
        std::string signedSha;
        const pg::git::Outcome sealed = pg::git::commitAll(ce, "Signed", 0, {}, &signedSha, true, { "program.fm" });
        std::vector<pg::git::Commit> one;
        pg::git::log(ce, 1, one);
        const pg::git::Outcome raw = pg::git::call(ce, { "log", "-n", "1", "--format=%H" });
        std::printf("commit: signed ok %d (%s), git's own log says \"%s\", the id read \"%s\"\n", sealed.ok ? 1 : 0, sealed.why.c_str(),
                    raw.out.c_str(), one.empty() ? "" : one[0].sha.c_str());
        P.eq("commit.signed_id", sealed.ok && raw.out.find("gpg:") == 0 && one.size() == 1 && one[0].sha == signedSha
                                     && signedSha.size() == 40 ? 1 : 0, 1);

        // A git that had to be ended by force while it held the index: the lock it left is taken away, so the next commit
        // goes; a lock that was there before is another git's.
        const fs::path lock = a / ".git" / "index.lock", stubborn = root / "stubborn-git";
        writeFile(stubborn, "#!/bin/sh\ntrap '' TERM\ntouch '" + lock.string() + "'\nwhile :; do sleep 0.05; done\n");
        fs::permissions(stubborn, fs::perms::owner_all, ec);
        std::atomic<bool> stop{ false };
        pg::git::Context cs = c;
        cs.git = stubborn.string();
        cs.cancel = &stop;
        std::thread watcher([&] {
            const auto until = std::chrono::steady_clock::now() + probe::kWorkWait;
            while (!there(lock) && std::chrono::steady_clock::now() < until)
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            stop = true;
        });
        const pg::git::Outcome forced = pg::git::call(cs, { "add", "-A" });
        watcher.join();
        P.eq("commit.no_lock_left", forced.ended == pg::run::Ended::cancelled && !there(lock) ? 1 : 0, 1);
        writeFile(lock, "");
        pg::git::call(cs, { "add", "-A" });
        const pg::git::Outcome locked = pg::git::commitAll(c, "Locked", 0, {});
        std::printf("commit: locked says \"%s\"\n", locked.why.c_str());
        P.eq("commit.others_lock_kept", there(lock) && !locked.ok && locked.why.find("index.lock") != std::string::npos ? 1 : 0, 1);
        fs::remove(lock, ec);
#else
        for (const char* r : { "commit.signed_id", "commit.no_lock_left", "commit.others_lock_kept" })
            probe::skip(P, r, "the stand-ins for gpg and git are shell scripts (POSIX)");
#endif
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

    // HOOKS: every run above had an empty folder for its hooks, and none is left.
    int left = 0;
    for (const auto& e : fs::directory_iterator(temporary, ec))
        left += pg::files::utf8Of(e.path().filename()).find("git-hooks-") != std::string::npos ? 1 : 0;
    P.eq("hooks.no_folder_left", left, 0);
    return P.finish();
}
