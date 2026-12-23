// Source/plugin/GitProjects.h: a project (ProjectStore.h) kept in a git repository of its own (package 05): the
// operations the git card's buttons start, over the store, the links file (ProjectStore.h's Link) and the user's own git
// (Git.h). Each blocks for as long as git runs, so it runs on the processor's git job (plugin/ProcessorGit.cpp), never on
// the audio or the message thread; git reaches the remote only here, only when the user pressed the button (Connect,
// Push, Pull, Check, Add from Git). Nothing is thrown: an outcome holds what happened in words, git's own when it
// failed.
//
// The working folder is <projects folder>/Git/<tidy name>-<8 hex of the project's id>/ (a number after it when a folder
// of that name is there already: never one that was there), a normal repository the user may also open elsewhere; its
// tree is ProjectTree.h's. Nothing is deleted that this call did not make: Connect and Add from Git remove their folder
// only when this very call made it and then failed (a refused remote, a clone that is no project); the Git folder that
// is a link, or a working folder that is one, is refused, never followed. One that is gone (tidied away) is made again by
// the next Push, Pull or Check, a clone of the remote at the link's commit; when the remote has not that commit nothing is
// made, and the words say what works. A write of the tree removes only what the
// plugin's own last write of that project listed (Link::written), and nothing is written over a file of the project's that
// was changed or made in the folder and not committed there: it is named, and the press refused (Link::uncommitted keeps
// what the plugin wrote for a commit that failed, which is no such change). Every operation of a linked project's begins
// with the folder on the link's branch, else it is refused with nothing changed; and with the commits made there since
// the link's (an edit, a merge, a git pull): what they hold of the project that no version to commit has is saved as a
// version ("From the working folder, <sha7>: <subject>"), two sides found apart settled when the remote's commit is among
// them, and of the versions saved here since the newest is saved again on top, the press then ending so that both are
// looked at before a push.
//
// The project is read again after what takes git its time, and a version the user saved meanwhile is committed, merged or
// left to push, never passed over. Its presets and info are no version's, so what a tree brings of them is decided three
// ways against the commit both sides had last: a preset or an info field changed here alone stays, one changed there alone
// comes, and of a preset changed on both sides one goes beside the other under a free name ("Bright 2"), the words saying
// which (Take theirs gives theirs the name, everything else yours). Cancel ends git, but for the moment the folder moves
// to another commit and, once a merge is saved as a version, for its commit: those are waited for, so that the folder is
// never left half-moved.
//
//   connect  a commit a kept version, oldest first (its note the message, its save the date, a Playground-Version
//            trailer), the remote added, its branch looked at (one with commits that are none of these is refused: not
//            empty), then pushed. The commits of a project as it was are the same again, so a Connect that ended once the
//            remote had its push (Cancel, a line that dropped) is pressed again
//   push     a commit a version newer than the one last committed, then the push (never forced: a remote that moved
//            is "behind: pull first", its counts fetched)
//   pull     fetch, then nothing new, or a fast-forward: the remote's tree read from the fetched commit (nothing in the
//            folder changed when it reads as no project), the folder moved to it, and it saved as a new version (its
//            note "Pulled <sha7>: <subject>"); both sides moved: the versions not committed committed, then the two merged
//            in git's object store (git merge-tree, the folder untouched): clean, saved as a version ("Merged with
//            <sha7>") and made a merge commit; else diverged, the remote's commit kept for Keep mine, Take theirs and
//            Compare (below)
//   check    fetch, and the counts
//   add      a clone into a new folder, its tree added as a new project (a number after a name taken), linked
//   disconnect  the link removed; the folder stays
//
// A press belongs to the project it was given: a copy of its file made in the file manager has the same id until it gets
// one of its own (ProjectStore.h's idOf, asked first), and is not linked. A press that ends writes its link only over the
// one it began with (ProjectStore.h's updateLink), so a Disconnect in another window meanwhile stands.
#pragma once

#include "plugin/Git.h"
#include "plugin/ProjectStore.h"
#include "plugin/ProjectTree.h"

#include <atomic>
#include <functional>
#include <string>

namespace playground::gitprojects
{
    struct Env
    {
        std::string git;                                  // git::Found::path
        const std::atomic<bool>* cancel = nullptr;
        bool allowFile = false;                           // file:// remotes (the probes')
        std::function<void(const std::string&)> doing;    // what it does now, in words ("Pushing to github.com/me/pad...")
        int networkMs = git::kNetworkMs, localMs = git::kLocalMs;
    };

    struct Outcome
    {
        bool ok = false;
        bool cancelled = false;
        std::string words;                                // what happened ("Pushed 3 versions to github.com/me/pad."),
                                                          // or why not (git's own last lines, with advice)
        std::string project;                              // add: the new project's name
        int version = 0;                                  // the version brought in from git to open (0: none)
        bool behind = false;                              // push: refused, the remote moved
        bool diverged = false;                            // pull: both sides have commits
    };

    // The remote's address as the card shows it: "github.com/me/pad" for https://github.com/me/pad.git and
    // git@github.com:me/pad.git.
    std::string shortRemote(const std::string& remote);

    // The working folder of a link (none: "").
    std::string folderOf(const projectstore::Link& link);

    // Versions of the project newer than the link's last commit (what Push would commit), from the store's cache when
    // `versions` (oldest first) are given.
    int toPush(const projectstore::Link& link, const std::vector<int>& versions);

    Outcome connect(const Env& env, const std::string& project, const std::string& remote, const std::string& branch);
    Outcome push(const Env& env, const std::string& project);
    Outcome pull(const Env& env, const std::string& project);
    Outcome check(const Env& env, const std::string& project);
    Outcome add(const Env& env, const std::string& remote, const std::string& branch);

    // ---- Part 3: a diverged project (Link::theirs set by a pull that could not merge) ----------------------------------
    // Each first commits the versions saved since the two sides were found apart, so yours is the newest of them.
    // keepMine: their side saved as a version ("Theirs, <sha7>"), yours saved on top again ("Mine, kept over <sha7>"), and
    // a merge commit of your tree over both. takeTheirs: their side saved as the newest version ("Took theirs, <sha7>"),
    // yours staying the version before, and a merge commit of their tree. The tree is a side's for the project's files
    // alone: of the others in the repository (a licence, notes) each side's changes are in it, the kept side's where both
    // changed one, and one of the user's in the folder that it would write over (or that has the name of a folder it
    // brings) and that is not committed there is named, the press refused with nothing saved. Each saves first, then makes the commit in the
    // object store and fast-forwards the folder to it: cut off between, the versions are saved and the link still says
    // diverged, so pressing it again finishes it (the folder, never left half-merged, needs nothing cleared). theirsOf:
    // their side read from the fetched commit, in memory, for COMPARE (nothing written).
    Outcome keepMine(const Env& env, const std::string& project);
    Outcome takeTheirs(const Env& env, const std::string& project);
    int64_t commitTimeOf(const Env& env, const std::string& project, const std::string& sha);   // its date, ms (0: none)
    std::optional<projecttree::Tree> theirsOf(const Env& env, const std::string& project, std::string& sha, std::string& why);
    Outcome disconnect(const std::string& project);

    // Words added to git's own for what a sandboxed host, an SSH key with a passphrase or a missing identity need.
    std::string advice(const std::string& why, bool notStarted);
}
