// PROBE name=installer.engine timeout=240
//
// installer.engine: the installer's engine (Source/installer/Engine.h) against a root of the probe's own (Fixture.h:
// Places::under(<sandbox>/root with spaces 'and' "quotes")), with a made-up payload of two products. Nothing outside
// that root is written: ditto copies inside it, the Trash is a folder of it, the AU registrar and the administrator
// prompt are stand-ins (the prompt runs the engine's script with /bin/sh as this user, in the root).
//   PAYLOAD   payload.json and the parts beside it: two products, four parts each, the bundles' versions from their
//             Info.plists, the extensions' from their manifests; a missing payload is an error in words
//   CLEAN     every part "Just for me" into an empty root: each where Engine.h says (the app in /Applications, which is
//             writable here), each bundle whole (its version, its signature where it had one), no staging folder left,
//             the AU registrar restarted once, the log written
//   AGAIN     the same plan again: every part "already installed", nothing copied, the registrar left alone; a payload
//             whose VST3 is another build of the same version (the bundle's bytes) and whose AU is re-signed (its
//             CDHash): only those two are replaced, their old copies in the Trash
//   VERSIONS  an older and a newer version installed are told apart (upgrade, downgrade, each with both versions);
//             versions compare number by number
//   FAILURE   the VST3's folder made unwritable after the plan: the AU before it installed, the VST3 failed with words
//             that say why, the parts after it not run; the old VST3 copy whole (its version, its bytes), nothing in
//             its folder but it; the report says what was and was not changed
//   STALE     a staging folder an earlier run left beside a part (holding only that part) goes to the Trash when the
//             part is installed again, and the step says so; one that holds anything else is left
//   UNINSTALL every copy moved to the Trash (Places::trash): gone from its folder, there by its own name; the registrar
//             restarted; a path that is not one of the parts the engine knows is refused
//   LINKS     a folder on the way that is a link to a folder outside (the VST3 folder) and a target that is a link (an
//             Audio Unit) are refused with words naming the link; nothing is written where they point; a scan does not
//             look into the linked folder
//   ADMIN     "All users": the plan wants the administrator; its script quotes every path it names (each source and
//             folder appears only between single quotes, a target only so or not at all: the script works by names
//             from the folder it pinned; the root has spaces and both quotes) and reaches the prompt as text, and run
//             (as this user, by the stand-in) puts every part in the system's folders, replacing an older copy (to the
//             Trash), its status folder gone after; a cancelled prompt changes nothing and says so; the uninstall's
//             script quotes its paths too. Run directly: a status folder already there (a link to a folder outside)
//             stops the script before it changes anything; the uninstall's script refuses a parent folder swapped for a
//             link after the engine looked (the copy where the link points stays), and a Trash that is a link (nothing
//             moved into where it points); with a home below the root and reached through a link (another disk's), it
//             moves the system's copy and the home's to that home's Trash. The lines say the password is awaited until
//             the first step starts
//   NOTES     a running Standalone of a product whose app changes, and a running host, are named in the plan's notes;
//             a product installed in both scopes is one note naming its parts; an uninstall's notes name the open app
//             and the host
// On Windows (its own body, below): the same sections over its three parts (no Audio Unit) and folders (Engine.h),
// each app a folder whose exe's version resource is its version and each VST3's in its moduleinfo.json; no code
// signature (rebuilds are told by their bytes) and no AU registrar; links are junctions (cmd's mklink /J), a folder this
// user may not write in is an icacls deny; and "All users" is the PowerShell script, its exit code its report: every
// path a quoted literal, no cmdlet, nothing deleted but an empty staging folder, the user's SID named for the grant, a
// parent folder swapped for a junction refused (1000 + 100 * step + 2), a target that is a junction refused (+ 4), and
// the old copy reaching the Trash folder after the run, as this user. STALE there has also what a run stopped in its
// swap leaves, the new copy and the old one as `old`; and HELD: a file of the staged copy open for half a second as the
// copy ends (an antivirus): the renames wait for it, a part replaced and one put where nothing was.
#include "Probe.h"

#include "Fixture.h"

#include "installer/Engine.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#if !defined(_WIN32)
#include <sys/stat.h>
#endif

namespace
{
    namespace fs = std::filesystem;
    namespace pi = playground::installer;

    std::vector<pi::Selection> everything(const pi::Payload& pay)
    {
        std::vector<pi::Selection> s;
        for (const pi::Product& pr : pay.products)
            for (const pi::Part part : pi::kParts)
                s.push_back({ pr.key, part });
        return s;
    }

    int countAction(const pi::Plan& plan, pi::Action a)
    {
        return static_cast<int>(std::count_if(plan.steps.begin(), plan.steps.end(), [&](const pi::Step& s) { return s.action == a; }));
    }

    const pi::Step* stepOf(const pi::Plan& plan, const std::string& key, pi::Part part)
    {
        for (const pi::Step& s : plan.steps)
            if (s.key == key && s.part == part)
                return &s;
        return nullptr;
    }

    bool under(const fs::path& p, const fs::path& root)
    {
        const fs::path rel = p.lexically_normal().lexically_relative(root.lexically_normal());
        return !rel.empty() && *rel.begin() != "..";
    }

    bool contains(const std::string& s, const std::string& what)
    {
        return s.find(what) != std::string::npos;
    }

#if !defined(_WIN32)
    // The script with every quoted occurrence of `p` taken out: what is left must not name `p` (it is never unquoted).
    bool quotedOnly(const std::string& script, const std::string& p, bool mayBeAbsent = false)
    {
        const std::string q = pi::shellQuote(p);
        if (!contains(script, q))
            return mayBeAbsent && !contains(script, p);
        std::string rest = script;
        for (std::size_t at = rest.find(q); at != std::string::npos; at = rest.find(q))
            rest.erase(at, q.size());
        return !contains(rest, p);
    }

    int sh(const std::string& script)
    {
        return pi::runProgram({ "/bin/sh", "-c", script }, nullptr, nullptr);
    }
#endif
}

#if defined(_WIN32)
namespace
{
    // A path as the engine writes it into a script and shows it: Windows' separators.
    std::string win(fs::path p)
    {
        return p.make_preferred().string();
    }

    // The script's code: what is left with its strings in single quotes ('' within one a quote) and its comments (# to
    // the line's end, outside a string) taken out. A name in a comment ("# 0: Tone.vst3") runs nothing: Windows' file
    // names hold no line break.
    std::string psCode(const std::string& script)
    {
        std::string code;
        bool quoted = false, comment = false;
        for (std::size_t i = 0; i < script.size(); ++i)
        {
            const char c = script[i];
            if (comment)
            {
                if (c != '\n')
                    continue;
                comment = false;
            }
            else if (quoted)
            {
                if (c == '\'' && i + 1 < script.size() && script[i + 1] == '\'')
                    ++i;
                else if (c == '\'')
                    quoted = false;
                continue;
            }
            else if (c == '\'' || c == '#')
            {
                quoted = c == '\'';
                comment = c == '#';
                continue;
            }
            code += c;
        }
        return code;
    }

    // `p` is named in the script only within its quoted strings, whole or in a longer path: never in its code
    // (psCode), and (unless it may be absent) quoted whole at least once.
    bool psQuotedOnly(const std::string& script, const std::string& p, bool mayBeAbsent = false)
    {
        if (contains(psCode(script), p))
            return false;
        return mayBeAbsent || contains(script, pi::psQuote(p));
    }

    int countOf(const std::string& s, const std::string& what)
    {
        int n = 0;
        for (std::size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1))
            ++n;
        return n;
    }

    // A script run as this user, as the stand-in prompt runs it: its exit code.
    int ps(const std::string& script)
    {
        return pi::runProgram({ pi::powershellExe().string(), "-NoLogo", "-NoProfile", "-NonInteractive", "-ExecutionPolicy",
                                "Bypass", "-EncodedCommand", pi::psEncoded(script) },
                              nullptr, nullptr);
    }

    std::string dataOf(const fs::path& bundle)
    {
        return fixture::readText(bundle / "Contents" / "Resources" / "data.txt");
    }

    int64_t entries(const fs::path& dir)
    {
        std::error_code ec;
        int64_t n = 0;
        for (fs::recursive_directory_iterator it(dir, fs::directory_options::none, ec), end; !ec && it != end; it.increment(ec))
            ++n;
        return n;
    }
}

// Windows: the same sections over Windows' parts (VST3, app, extension: no Audio Unit) and folders (Engine.h), with
// junctions for links, icacls for a folder this user may not add to, and the PowerShell script (its exit code its
// report) in place of the shell script and its status folder.
PROBE(installer, engine)
{
    const funkgui::HeadlessGuiScope gui;               // juce's message thread, for the zip reader
    const fs::path root = fixture::root("installer.engine");
    const fs::path payloadDir = root / "payload";
    fixture::writePayload(payloadDir);
    const pi::Places places = pi::Places::under(root);
    std::error_code ec;
    fs::create_directories(places.home, ec);
    fs::create_directories(places.root, ec);
    fixture::FakeSystem sys;
    constexpr int kAll = 2 * static_cast<int>(std::size(pi::kParts));   // two products, three parts each
    const fs::path vst3Home = places.home / "Programs" / "Common" / "VST3";
    const fs::path vst3Root = places.root / "Common Files" / "VST3";
    const fs::path appsHome = places.home / "Programs" / fixture::kCompany;
    const fs::path appsRoot = places.root / fixture::kCompany;

    // ---- PAYLOAD -----------------------------------------------------------------------------------------------------
    {
        const pi::Payload pay = pi::Payload::read(payloadDir);
        P.eq("payload.read", pay.error.empty() ? 1 : 0, 1);
        if (!pay.error.empty())
            std::printf("payload: %s\n", pay.error.c_str());
        P.eq("payload.products", static_cast<int64_t>(pay.products.size()), 2);
        P.eq("payload.project", pay.project == "Tone" ? 1 : 0, 1);
        int present = 0, versions = 0;
        for (const pi::Product& pr : pay.products)
            for (const pi::Part part : pi::kParts)
            {
                const std::string want = part == pi::Part::extension ? "0.3.1" : "1.2.0";
                present += pr.offer(part).present ? 1 : 0;
                versions += pr.offer(part).version == want ? 1 : 0;
                if (pr.offer(part).version != want)
                    std::printf("payload: %s's %s has version '%s'\n", pr.name.c_str(), pi::partName(part),
                                pr.offer(part).version.c_str());
            }
        P.eq("payload.parts_present", present, kAll);
        P.eq("payload.versions_read", versions, kAll);
        P.eq("payload.no_audio_unit", !pay.products.empty() && !pay.products[0].offer(pi::Part::au).present ? 1 : 0, 1);
        P.eq("payload.kinds", pay.products.size() == 2 && !pay.products[0].instrument() && pay.products[1].instrument() ? 1 : 0, 1);
        const pi::Payload none = pi::Payload::read(root / "no payload here");
        P.eq("payload.missing_is_an_error", !none.error.empty() && none.products.empty() ? 1 : 0, 1);
        std::printf("missing payload: %s\n", none.error.c_str());
    }

    // ---- CLEAN -------------------------------------------------------------------------------------------------------
    pi::Engine engine(pi::Payload::read(payloadDir), places, sys);
    {
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        P.eq("clean.steps", static_cast<int64_t>(plan.steps.size()), kAll);
        P.eq("clean.all_install", countAction(plan, pi::Action::install), kAll);
        P.eq("clean.no_admin", plan.admin() ? 1 : 0, 0);
        int inside = 0;
        for (const pi::Step& s : plan.steps)
            inside += under(s.target, root) ? 1 : 0;
        P.eq("clean.targets_inside_the_root", inside, kAll);
        const pi::Step* vst = stepOf(plan, "effect", pi::Part::vst3);
        const pi::Step* app = stepOf(plan, "effect", pi::Part::app);
        const pi::Step* ext = stepOf(plan, "synth", pi::Part::extension);
        P.eq("clean.vst3_in_home_vst3", vst != nullptr && vst->target == vst3Home / "Tone.vst3" ? 1 : 0, 1);
        P.eq("clean.app_in_home_programs", app != nullptr && app->target == appsHome / "Tone" ? 1 : 0, 1);
        P.eq("clean.extension_beside_the_apps", ext != nullptr && ext->target == appsHome / "ToneSynth.mcpb" ? 1 : 0, 1);
        std::printf("where: %s; %s\n", engine.shown(vst3Home).c_str(), engine.shown(appsRoot).c_str());
        P.eq("clean.shown_as_windows_names_them", engine.shown(vst3Home) == "%LOCALAPPDATA%\\Programs\\Common\\VST3"
                                                  && engine.shown(appsRoot) == "%ProgramFiles%\\Funk Test" ? 1 : 0, 1);

        const pi::Report r = engine.install(plan, {});
        P.eq("clean.ok", r.ok() ? 1 : 0, 1);
        if (!r.ok())
            std::printf("clean: %s\n", r.error.c_str());
        P.eq("clean.done", r.count(pi::State::done), kAll);
        int whole = 0, versions = 0;
        for (const pi::Step& s : plan.steps)
        {
            whole += pi::Engine::sameContents(s.target, s.source) ? 1 : 0;
            const std::string v = s.part == pi::Part::extension ? pi::Engine::extensionVersion(s.target)
                                                                : pi::Engine::bundleVersion(s.target);
            versions += v == s.to ? 1 : 0;
        }
        P.eq("clean.bundles_whole", whole, kAll);
        P.eq("clean.versions", versions, kAll);
        P.eq("clean.no_staging_left", static_cast<int64_t>(fixture::named(places.home, ".installing").size()
                                                           + fixture::named(places.root, ".installing").size()), 0);
        P.eq("clean.registrar_untouched", sys.registrarRestarts, 0);
        P.eq("clean.log_written", contains(fixture::readText(places.log), "Tone.vst3") ? 1 : 0, 1);
        P.eq("clean.installed_found", static_cast<int64_t>(engine.installed().size()), kAll);
    }

    // ---- AGAIN -------------------------------------------------------------------------------------------------------
    {
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        P.eq("again.all_already_installed", countAction(plan, pi::Action::same), kAll);
        P.eq("again.nothing_changes", plan.changing(), 0);
        const int copies = sys.copiesStarted.load();
        const pi::Report r = engine.install(plan, {});
        P.eq("again.skipped", r.count(pi::State::skipped), kAll);
        P.eq("again.nothing_copied", sys.copiesStarted.load() - copies, 0);
        P.eq("again.says_already_installed", !r.lines.empty() && contains(r.lines[0], "already installed") ? 1 : 0, 1);

        // Another build of the same version: the effect's VST3 and app (their bytes).
        fixture::writeText(payloadDir / "Tone.vst3" / "Contents" / "Resources" / "data.txt", "build 2");
        fixture::writeText(payloadDir / "Tone" / "Contents" / "Resources" / "data.txt", "build 2");
        pi::Engine again(pi::Payload::read(payloadDir), places, sys);
        const pi::Plan plan2 = again.plan(everything(again.payload()), pi::Scope::user);
        P.eq("again.rebuilds", countAction(plan2, pi::Action::rebuild), 2);
        P.eq("again.rebuild_is_the_vst3", stepOf(plan2, "effect", pi::Part::vst3)->action == pi::Action::rebuild ? 1 : 0, 1);
        P.eq("again.rebuild_is_the_app", stepOf(plan2, "effect", pi::Part::app)->action == pi::Action::rebuild ? 1 : 0, 1);
        P.eq("again.the_rest_same", countAction(plan2, pi::Action::same), kAll - 2);
        const int before = sys.copiesStarted.load();
        const pi::Report r2 = again.install(plan2, {});
        P.eq("again.replaced_two", r2.count(pi::State::done), 2);
        P.eq("again.copied_two", sys.copiesStarted.load() - before, 2);
        P.eq("again.new_build_in_place", dataOf(vst3Home / "Tone.vst3") == "build 2" ? 1 : 0, 1);
        P.eq("again.old_copies_in_trash", fs::exists(places.trash / "Tone.vst3") && fs::exists(places.trash / "Tone") ? 1 : 0, 1);
        P.eq("again.old_copy_whole", dataOf(places.trash / "Tone.vst3") == "build 1" ? 1 : 0, 1);
        P.eq("again.registrar_untouched", sys.registrarRestarts, 0);
    }

    // ---- VERSIONS ----------------------------------------------------------------------------------------------------
    {
        fixture::setVersion(vst3Home / "ToneSynth.vst3", "1.1.0");
        fixture::setVersion(appsHome / "ToneSynth", "2.0.0");
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        const pi::Step* older = stepOf(plan, "synth", pi::Part::vst3);
        const pi::Step* newer = stepOf(plan, "synth", pi::Part::app);
        std::printf("versions: the VST3 %s to %s, the app %s to %s\n", older->from.c_str(), older->to.c_str(), newer->from.c_str(),
                    newer->to.c_str());
        P.eq("versions.older_is_upgrade", older->action == pi::Action::upgrade && older->from == "1.1.0" && older->to == "1.2.0" ? 1 : 0, 1);
        P.eq("versions.newer_is_downgrade", newer->action == pi::Action::downgrade && newer->from == "2.0.0" && newer->to == "1.2.0" ? 1 : 0, 1);
        P.eq("versions.cmp_numbers", pi::Engine::compareVersions("0.10.0", "0.9.1"), 1);
        P.eq("versions.cmp_equal_padded", pi::Engine::compareVersions("1.2", "1.2.0"), 0);
        P.eq("versions.cmp_less", pi::Engine::compareVersions("1.1.9", "1.2.0"), -1);
        P.eq("versions.cmp_text", pi::Engine::compareVersions("1.2.0b", "1.2.0a"), 1);
    }

    // ---- FAILURE -----------------------------------------------------------------------------------------------------
    {
        // The synth's VST3 (older) and app (newer) are to be replaced; the apps' folder turns unwritable after the plan.
        const pi::Plan plan = engine.plan({ { "synth", pi::Part::vst3 }, { "synth", pi::Part::app }, { "synth", pi::Part::extension } },
                                          pi::Scope::user);
        P.eq("failure.plan_changes", plan.changing(), 2);       // the extension is the same
        const fs::path old = appsHome / "ToneSynth";
        const std::string oldExe = fixture::readText(old / "ToneSynth.exe");
        P.eq("failure.folder_denied", fixture::denyWrite(appsHome) ? 1 : 0, 1);
        const std::string passed = fixture::denialPassed(appsHome);
        const pi::Report r = engine.install(plan, {});
        fixture::allowWrite(appsHome);
        // A row that needs the folder to refuse the app: judged, or skipped where the denial does not bind this process.
        const auto refused = [&](const char* key, bool holds) {
            if (passed.empty())
                P.eq(key, holds ? 1 : 0, 1);
            else
                probe::skip(P, key, passed);
        };
        const std::size_t vstAt = static_cast<std::size_t>(stepOf(plan, "synth", pi::Part::vst3) - plan.steps.data());
        const std::size_t appAt = static_cast<std::size_t>(stepOf(plan, "synth", pi::Part::app) - plan.steps.data());
        refused("failure.not_ok", !r.ok());
        P.eq("failure.vst3_before_it_done", r.states[vstAt] == pi::State::done ? 1 : 0, 1);
        refused("failure.app_failed", r.states[appAt] == pi::State::failed);
        refused("failure.says_why", contains(r.lines[appAt], "may not write in %LOCALAPPDATA%\\Programs\\Funk Test"));
        refused("failure.old_copy_whole", fixture::readText(old / "ToneSynth.exe") == oldExe && dataOf(old) == "build 1");
        refused("failure.old_version_kept", pi::Engine::bundleVersion(old) == "2.0.0");
        P.eq("failure.folder_holds_only_them",               // the apps and the extensions, no staging folder
             static_cast<int64_t>(std::distance(fs::directory_iterator(appsHome), fs::directory_iterator{})), 4);
        refused("failure.error_names_what_changed", contains(r.error, "ToneSynth's App was not installed")
                                                    && contains(r.error, "Installed: ToneSynth's VST3"));
        std::printf("failure: %s\n", r.error.c_str());
    }

    // ---- LINKS -------------------------------------------------------------------------------------------------------
    {
        const fs::path outside = root / "outside";
        fs::create_directories(outside / "VST3", ec);
        fs::create_directories(outside / "Apps", ec);
        // The VST3 folder: a junction to a folder outside (the copies there are moved aside first, to the probe's spare).
        fs::rename(vst3Home, root / "spare-vst3", ec);
        P.eq("links.folder_junction_made", fixture::junction(vst3Home, outside / "VST3") ? 1 : 0, 1);
        // The effect's app: a junction to a folder outside (that is not there).
        const fs::path app = appsHome / "Tone";
        fs::rename(app, root / "spare-app", ec);
        P.eq("links.target_junction_made", fixture::junction(app, outside / "Apps" / "Tone") ? 1 : 0, 1);
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        const pi::Step* v = stepOf(plan, "effect", pi::Part::vst3);
        const pi::Step* a = stepOf(plan, "effect", pi::Part::app);
        P.eq("links.folder_link_refused", v->action == pi::Action::blocked && contains(v->why, "is a link") ? 1 : 0, 1);
        P.eq("links.target_link_refused", a->action == pi::Action::blocked && contains(a->why, "is a link") ? 1 : 0, 1);
        std::printf("links: %s\nlinks: %s\n", v->why.c_str(), a->why.c_str());
        const pi::Report r = engine.install(plan, {});
        P.eq("links.nothing_written_outside", entries(outside), 2);
        P.eq("links.link_left_as_it_was", fixture::isLink(app) && fixture::isLink(vst3Home) ? 1 : 0, 1);
        P.eq("links.blocked_skipped", r.count(pi::State::failed), 0);
        int seenInside = 0;
        for (const pi::Copy& c : engine.installed())
            seenInside += under(c.path, outside) ? 1 : 0;
        P.eq("links.scan_does_not_follow", seenInside, 0);
        // An uninstall of a path the engine does not know: refused.
        pi::Copy stranger;
        stranger.key = "effect";
        stranger.part = pi::Part::vst3;
        stranger.path = outside / "VST3" / "Tone.vst3";
        const pi::Report u = engine.uninstall({ stranger }, {});
        P.eq("links.unknown_path_refused", u.states[0] == pi::State::skipped && contains(u.lines[0], "left as it was") ? 1 : 0, 1);
        // Back as they were (removing a junction removes the link, never what it leads to).
        fs::remove(app, ec);
        fs::rename(root / "spare-app", app, ec);
        fs::remove(vst3Home, ec);
        fs::rename(root / "spare-vst3", vst3Home, ec);
    }

    // ---- STALE -------------------------------------------------------------------------------------------------------
    {
        fixture::writeBundle(vst3Home / ".installing-Ab12Cd" / "ToneSynth.vst3", "1.2.0", "half", false);   // ours
        fixture::writeBundle(vst3Home / ".installing-Ab12Cd" / "old", "1.0.0", "was", false);                 // and what it replaced
        fixture::writeText(vst3Home / ".installing-Ef34Gh" / "notes.txt", "not ours");                        // another's
        fixture::setVersion(vst3Home / "ToneSynth.vst3", "1.1.0");                                              // upgrades
        const pi::Plan plan = engine.plan({ { "synth", pi::Part::vst3 } }, pi::Scope::user);
        const pi::Report r = engine.install(plan, {});
        P.eq("stale.ok", r.ok() ? 1 : 0, 1);
        if (!r.ok())
            std::printf("stale: %s\n", r.error.c_str());
        P.eq("stale.ours_gone", fs::exists(vst3Home / ".installing-Ab12Cd") ? 1 : 0, 0);
        int half = 0, was = 0;
        for (const auto& e : fs::directory_iterator(places.trash))
        {
            half += e.path().extension() == ".vst3" && dataOf(e.path()) == "half" ? 1 : 0;
            was += e.path().extension() == ".vst3" && dataOf(e.path()) == "was" && contains(win(e.path().filename()), "(old)") ? 1 : 0;
        }
        P.eq("stale.in_the_trash", half, 1);
        P.eq("stale.old_in_the_trash", was, 1);
        P.eq("stale.others_left", fs::exists(vst3Home / ".installing-Ef34Gh" / "notes.txt") ? 1 : 0, 1);
        P.eq("stale.said", !r.lines.empty() && contains(r.lines[0], "an earlier run left") ? 1 : 0, 1);
        std::printf("stale: %s\n", r.lines.empty() ? "" : r.lines[0].c_str());
        fs::remove_all(vst3Home / ".installing-Ef34Gh", ec);
    }

    // ---- HELD --------------------------------------------------------------------------------------------------------
    {
        // A file of each staged copy open as its copy ends, without leave to delete it (a std::ifstream's), for half a
        // second: Windows then refuses to rename the folder it is in.
        std::vector<std::thread> holders;
        int held = 0;
        sys.copied = [&](const fs::path& to) {
            for (const auto& e : fs::recursive_directory_iterator(to))
                if (e.is_regular_file())
                {
                    auto in = std::make_shared<std::ifstream>(e.path(), std::ios::binary);
                    held += in->is_open() ? 1 : 0;
                    holders.emplace_back([in] {
                        std::this_thread::sleep_for(std::chrono::milliseconds(500));
                        in->close();
                    });
                    return;
                }
        };
        fixture::setVersion(vst3Home / "ToneSynth.vst3", "1.1.0");                // replaced
        fs::rename(vst3Home / "Tone.vst3", root / "spare-held.vst3", ec);         // put where nothing is
        const pi::Report r = engine.install(engine.plan({ { "synth", pi::Part::vst3 }, { "effect", pi::Part::vst3 } }, pi::Scope::user), {});
        sys.copied = {};
        for (std::thread& t : holders)
            t.join();
        P.eq("held.files", held, 2);
        P.eq("held.installed", r.ok() && r.count(pi::State::done) == 2 ? 1 : 0, 1);
        if (!r.ok())
            std::printf("held: %s\n", r.error.c_str());
        int stages = 0;
        for (const auto& e : fs::directory_iterator(vst3Home))
            stages += contains(win(e.path().filename()), ".installing-") ? 1 : 0;
        P.eq("held.no_staging_left", stages, 0);
        fs::remove_all(root / "spare-held.vst3", ec);
    }

    // ---- UNINSTALL ---------------------------------------------------------------------------------------------------
    {
        const std::vector<pi::Copy> copies = engine.installed();
        P.eq("uninstall.found", static_cast<int64_t>(copies.size()), kAll);
        fs::remove_all(places.trash, ec);                // the probe's own stand-in Trash, emptied for the count
        const pi::Report r = engine.uninstall(copies, {});
        P.eq("uninstall.ok", r.ok() ? 1 : 0, 1);
        if (!r.ok())
            std::printf("uninstall: %s\n", r.error.c_str());
        P.eq("uninstall.done", r.count(pi::State::done), kAll);
        int gone = 0, inTrash = 0;
        for (const pi::Copy& c : copies)
        {
            gone += fs::exists(fs::symlink_status(c.path)) ? 0 : 1;
            inTrash += fs::exists(places.trash / c.path.filename()) ? 1 : 0;
        }
        P.eq("uninstall.gone", gone, kAll);
        P.eq("uninstall.in_trash", inTrash, kAll);
        P.eq("uninstall.registrar_untouched", sys.registrarRestarts, 0);
        P.eq("uninstall.none_left", static_cast<int64_t>(engine.installed().size()), 0);
    }

    // ---- ADMIN -------------------------------------------------------------------------------------------------------
    {
        // An older copy for all users already, to be replaced.
        const fs::path sysVst = vst3Root / "Tone.vst3";
        fixture::writeBundle(sysVst, "1.0.0", "old", false);
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::system);
        P.eq("admin.wants_the_administrator", plan.admin() ? 1 : 0, 1);
        P.eq("admin.older_upgrades", stepOf(plan, "effect", pi::Part::vst3)->action == pi::Action::upgrade ? 1 : 0, 1);
        int systemPlaces = 0;
        for (const pi::Step& s : plan.steps)
            systemPlaces += under(s.target, places.root) ? 1 : 0;
        P.eq("admin.targets_in_the_system", systemPlaces, kAll);
        const std::string script = engine.adminScript(plan, places.scratch / "status dir");
        int quoted = 0;
        for (const pi::Step& s : plan.steps)
            quoted += (psQuotedOnly(script, win(s.source)) ? 1 : 0) + (psQuotedOnly(script, s.target.filename().string()) ? 1 : 0);
        P.eq("admin.every_path_quoted", quoted, 2 * kAll);
        P.eq("admin.base_quoted", psQuotedOnly(script, win(places.root)) ? 1 : 0, 1);
        P.eq("admin.root_has_a_quote", contains(root.string(), "'") && contains(root.string(), " ") ? 1 : 0, 1);
        P.eq("admin.no_delete", !contains(script, "Remove-Item") && !contains(script, " del ") && !contains(script, "rmdir")
                                    && !contains(script, " rd ") ? 1 : 0, 1);
        P.eq("admin.deletes_empty_folders_only",
             countOf(script, "::Delete(") > 0 && countOf(script, "::Delete(") == countOf(script, "::Delete($st, $false)") ? 1 : 0, 1);
        P.eq("admin.no_cmdlet", !contains(script, "-Item") && !contains(script, "Get-") && !contains(script, "New-Object") ? 1 : 0, 1);
        P.eq("admin.user_named", contains(script, pi::psQuote(fixture::userSid())) ? 1 : 0, 1);

        // The prompt cancelled: nothing changes.
        sys.cancelPrompt = true;
        const pi::Report cancelled = engine.install(plan, {});
        sys.cancelPrompt = false;
        P.eq("admin.cancel_reported", cancelled.cancelled ? 1 : 0, 1);
        P.eq("admin.cancel_changes_nothing", cancelled.count(pi::State::done), 0);
        P.eq("admin.cancel_old_copy_kept", pi::Engine::bundleVersion(sysVst) == "1.0.0" ? 1 : 0, 1);
        P.eq("admin.cancel_says_so", contains(cancelled.error, "no administrator approved it") ? 1 : 0, 1);
        std::printf("cancelled: %s\n", cancelled.error.c_str());

        // Run (as this user, by the stand-in: the root is the probe's).
        const int runs = sys.adminRuns;
        std::vector<pi::State> seen;
        const pi::Report r = engine.install(plan, [&](int, pi::State s, const std::string&) { seen.push_back(s); });
        P.eq("admin.one_prompt", sys.adminRuns - runs, 1);
        P.eq("admin.prompt_names_the_installer", contains(sys.lastPrompt, "Tone Installer") ? 1 : 0, 1);
        P.eq("admin.script_as_text", sys.lastScript.rfind("# Installing", 0) == 0 ? 1 : 0, 1);
        P.eq("admin.ok", r.ok() ? 1 : 0, 1);
        if (!r.ok())
            std::printf("admin: %s\n", r.error.c_str());
        P.eq("admin.done", r.count(pi::State::done), kAll);
        P.eq("admin.progress_reported", std::count(seen.begin(), seen.end(), pi::State::waiting) >= 1
                                        && std::count(seen.begin(), seen.end(), pi::State::done) >= kAll ? 1 : 0, 1);
        int whole = 0;
        for (const pi::Step& s : plan.steps)
            whole += pi::Engine::sameContents(s.target, s.source) ? 1 : 0;
        P.eq("admin.bundles_whole", whole, kAll);
        int oldInTrash = 0;                              // by a free name: the Trash may have a Tone.vst3 already
        for (const auto& e : fs::directory_iterator(places.trash))
            oldInTrash += e.path().extension() == ".vst3" && dataOf(e.path()) == "old" ? 1 : 0;
        P.eq("admin.old_copy_in_trash", oldInTrash, 1);
        P.eq("admin.no_staging_left", static_cast<int64_t>(fixture::named(places.root, ".installing").size()), 0);

        // A step of the script that fails (a folder it may not write in, as this user): said in words, the step after
        // it not run, the old copy whole.
        fixture::setVersion(sysVst, "1.0.0");
        fixture::setVersion(appsRoot / "Tone", "1.0.0");
        const pi::Plan again = engine.plan({ { "effect", pi::Part::vst3 }, { "effect", pi::Part::app } }, pi::Scope::system);
        P.eq("admin.failure_folder_denied", fixture::denyWrite(vst3Root) ? 1 : 0, 1);
        const std::string passed = fixture::denialPassed(vst3Root);   // the script's .NET makes its folder as the engine
        const pi::Report failed = engine.install(again, {});
        fixture::allowWrite(vst3Root);
        std::printf("admin failure: %s\n", failed.error.c_str());
        const auto refused = [&](const char* key, bool holds) {
            if (passed.empty())
                P.eq(key, holds ? 1 : 0, 1);
            else
                probe::skip(P, key, passed);
        };
        refused("admin.failure_reported", !failed.ok());
        refused("admin.failure_in_words", contains(failed.error, "Tone's VST3 was not installed: it may not write in "
                                                                 "%ProgramFiles%\\Common Files\\VST3"));
        refused("admin.failure_next_not_run", failed.states.size() == 2 && failed.states[1] == pi::State::notRun);
        refused("admin.failure_old_copy_kept", pi::Engine::bundleVersion(sysVst) == "1.0.0");

        // The uninstall's script: every path quoted, nothing deleted.
        const std::vector<pi::Copy> copies = engine.installed();
        const std::string un = engine.adminUninstallScript(copies, places.scratch / "status");
        int q = 0;
        for (const pi::Copy& c : copies)
            q += psQuotedOnly(un, c.path.filename().string()) ? 1 : 0;
        P.eq("admin.uninstall_paths_quoted", q, static_cast<int64_t>(copies.size()));
        P.eq("admin.uninstall_no_delete", !contains(un, "Remove-Item") && !contains(un, "rmdir")
                                          && countOf(un, "::Delete(") == countOf(un, "::Delete($st, $false)") ? 1 : 0, 1);

        // Run directly (as this user, in the root). The uninstall's script for the system's VST3, whose folder is then
        // swapped for a junction to a folder outside holding a copy of the same name: refused, and that copy stays.
        {
            const std::vector<pi::Copy> all = engine.installed();
            int vst = -1;
            for (std::size_t i = 0; i < all.size(); ++i)
                if (all[i].key == "effect" && all[i].part == pi::Part::vst3 && all[i].scope == pi::Scope::system)
                    vst = static_cast<int>(i);
            P.ge("admin.system_vst3_found", vst, 0);
            if (vst >= 0)
            {
                const std::string text = engine.adminUninstallScript(all, places.scratch / "un1", { vst });
                const fs::path decoy = root / "outside-vst3";
                fixture::writeBundle(decoy / "Tone.vst3", "9.9.9", "decoy", false);
                fs::rename(vst3Root, root / "spare-system-vst3", ec);
                fixture::junction(vst3Root, decoy);
                const int status = ps(text);
                std::printf("uninstall through a junction: exit %d\n", status);
                P.eq("admin.uninstall_link_parent_refused", status, 1000 + 100 * vst + 2);
                P.eq("admin.uninstall_link_target_kept", pi::Engine::bundleVersion(decoy / "Tone.vst3") == "9.9.9"
                                                         && fixture::named(decoy, ".installing").empty() ? 1 : 0, 1);
                fs::remove(vst3Root, ec);
                fs::rename(root / "spare-system-vst3", vst3Root, ec);
            }
        }
        // The install's script, whose target is then swapped for a junction to a folder outside: refused, and nothing
        // is written where it leads.
        {
            fixture::setVersion(sysVst, "1.0.0");
            const pi::Plan one = engine.plan({ { "effect", pi::Part::vst3 } }, pi::Scope::system);
            const std::string text = engine.adminScript(one, places.scratch / "in1");
            const fs::path outside = root / "outside-target";
            fs::create_directories(outside, ec);
            fs::rename(sysVst, root / "spare-system-tone", ec);
            fixture::junction(sysVst, outside);
            const int status = ps(text);
            std::printf("install over a junction: exit %d\n", status);
            P.eq("admin.target_link_refused", status == 1000 + 4 && fs::is_empty(outside, ec) ? 1 : 0, 1);
            fs::remove(sysVst, ec);
            fs::rename(root / "spare-system-tone", sysVst, ec);
        }
        std::printf("script (its first step):\n");
        const std::size_t from = script.find("\n# 0: ");
        if (from != std::string::npos)
            std::printf("%s\n", script.substr(from, std::min<std::size_t>(2000, script.find("\n# ", from + 1) - from)).c_str());
    }

    // ---- NOTES -------------------------------------------------------------------------------------------------------
    {
        sys.apps = { fs::path("C:/Program Files/REAPER (x64)/reaper.exe"), appsRoot / "Tone" / "Tone.exe",
                     fs::path("C:/Program Files/Mozilla Firefox/firefox.exe") };
        fixture::setVersion(appsRoot / "Tone", "1.0.0");
        fixture::setVersion(vst3Root / "ToneSynth.vst3", "1.0.0");
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::system);
        std::string notes;
        for (const std::string& n : plan.notes)
            notes += n + "\n";
        std::printf("notes:\n%s", notes.c_str());
        P.eq("notes.standalone_named", contains(notes, "Tone is open") ? 1 : 0, 1);
        P.eq("notes.host_named", contains(notes, "REAPER is open: restart your DAW") ? 1 : 0, 1);
        P.eq("notes.other_apps_not_named", contains(notes, "firefox") || contains(notes, "Firefox") ? 1 : 0, 0);
        // Installing just for me what is installed for all users: one note a product, its parts named.
        const pi::Plan mine = engine.plan(everything(engine.payload()), pi::Scope::user);
        std::string other;
        for (const std::string& n : mine.notes)
            other += n + "\n";
        std::printf("notes, just for me:\n%s", other.c_str());
        P.eq("notes.other_scope_one_a_product", contains(other, "Tone is also installed for all users")
                                                && contains(other, "ToneSynth is also installed for all users") ? 1 : 0, 1);
        const std::vector<pi::Copy> copies = engine.installed();
        std::string un;
        for (const std::string& n : engine.uninstallNotes(copies))
            un += n + "\n";
        P.eq("notes.uninstall_names_the_app_and_host", contains(un, "Tone is open") && contains(un, "REAPER is open") ? 1 : 0, 1);
        sys.apps.clear();
    }
    return P.finish();
}
#else

PROBE(installer, engine)
{
    const funkgui::HeadlessGuiScope gui;               // juce's message thread, for the zip reader
    const fs::path root = fixture::root("installer.engine");
    const fs::path payloadDir = root / "payload";
    fixture::writePayload(payloadDir);
    const pi::Places places = pi::Places::under(root);
    std::error_code ec;
    fs::create_directories(places.root / "Applications", ec);
    fs::create_directories(places.home, ec);
    fixture::FakeSystem sys;

    // ---- PAYLOAD -----------------------------------------------------------------------------------------------------
    {
        const pi::Payload pay = pi::Payload::read(payloadDir);
        P.eq("payload.read", pay.error.empty() ? 1 : 0, 1);
        P.eq("payload.products", static_cast<int64_t>(pay.products.size()), 2);
        P.eq("payload.project", pay.project == "Tone" ? 1 : 0, 1);
        int present = 0, versions = 0;
        for (const pi::Product& pr : pay.products)
            for (const pi::Part part : pi::kParts)
            {
                present += pr.offer(part).present ? 1 : 0;
                versions += pr.offer(part).version == (part == pi::Part::extension ? "0.3.1" : "1.2.0") ? 1 : 0;
            }
        P.eq("payload.parts_present", present, 8);
        P.eq("payload.versions_read", versions, 8);
        P.eq("payload.kinds", pay.products.size() == 2 && !pay.products[0].instrument() && pay.products[1].instrument() ? 1 : 0, 1);
        const pi::Payload none = pi::Payload::read(root / "no payload here");
        P.eq("payload.missing_is_an_error", !none.error.empty() && none.products.empty() ? 1 : 0, 1);
        std::printf("missing payload: %s\n", none.error.c_str());
    }

    // ---- CLEAN -------------------------------------------------------------------------------------------------------
    pi::Engine engine(pi::Payload::read(payloadDir), places, sys);
    {
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        P.eq("clean.steps", static_cast<int64_t>(plan.steps.size()), 8);
        P.eq("clean.all_install", countAction(plan, pi::Action::install), 8);
        P.eq("clean.no_admin", plan.admin() ? 1 : 0, 0);
        int inside = 0;
        for (const pi::Step& s : plan.steps)
            inside += under(s.target, root) ? 1 : 0;
        P.eq("clean.targets_inside_the_root", inside, 8);
        const pi::Step* au = stepOf(plan, "effect", pi::Part::au);
        const pi::Step* app = stepOf(plan, "effect", pi::Part::app);
        const pi::Step* ext = stepOf(plan, "synth", pi::Part::extension);
        P.eq("clean.au_in_home_components",
             au != nullptr && au->target == places.home / "Library/Audio/Plug-Ins/Components/Tone.component" ? 1 : 0, 1);
        P.eq("clean.app_in_applications", app != nullptr && app->target == places.root / "Applications/Tone.app" ? 1 : 0, 1);
        P.eq("clean.extension_in_app_support", ext != nullptr
             && ext->target == places.home / "Library/Application Support/Funk Test/ToneSynth/ToneSynth.mcpb" ? 1 : 0, 1);

        const pi::Report r = engine.install(plan, {});
        P.eq("clean.ok", r.ok() ? 1 : 0, 1);
        P.eq("clean.done", r.count(pi::State::done), 8);
        int whole = 0, versions = 0;
        for (const pi::Step& s : plan.steps)
        {
            whole += pi::Engine::sameContents(s.target, s.source) ? 1 : 0;
            const std::string v = s.part == pi::Part::extension ? pi::Engine::extensionVersion(s.target)
                                                                : pi::Engine::bundleVersion(s.target);
            versions += v == s.to ? 1 : 0;
        }
        P.eq("clean.bundles_whole", whole, 8);
        P.eq("clean.versions", versions, 8);
        P.eq("clean.au_signature_holds",
             pi::runProgram({ "/usr/bin/codesign", "--verify", "--strict", au->target.string() }, nullptr, nullptr), 0);
        P.eq("clean.no_staging_left", static_cast<int64_t>(fixture::named(root / "home", ".installing").size()
                                                           + fixture::named(root / "system", ".installing").size()), 0);
        P.eq("clean.registrar_restarted", sys.registrarRestarts, 1);
        P.eq("clean.report_says_so", r.registrarRestarted ? 1 : 0, 1);
        P.eq("clean.log_written", contains(fixture::readText(places.log), "Tone.component") ? 1 : 0, 1);
        P.eq("clean.installed_found", static_cast<int64_t>(engine.installed().size()), 8);
    }

    // ---- AGAIN -------------------------------------------------------------------------------------------------------
    {
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        P.eq("again.all_already_installed", countAction(plan, pi::Action::same), 8);
        P.eq("again.nothing_changes", plan.changing(), 0);
        const int copies = sys.copiesStarted.load();
        const pi::Report r = engine.install(plan, {});
        P.eq("again.skipped", r.count(pi::State::skipped), 8);
        P.eq("again.nothing_copied", sys.copiesStarted.load() - copies, 0);
        P.eq("again.registrar_left_alone", sys.registrarRestarts, 1);
        P.eq("again.says_already_installed", contains(r.lines[0], "already installed") ? 1 : 0, 1);

        // Another build of the same version: the effect's VST3 (bytes) and its AU (re-signed: the CDHash).
        fixture::writeText(payloadDir / "Tone.vst3/Contents/Resources/data.txt", "build 2");
        fixture::writeText(payloadDir / "Tone.component/Contents/Resources/data.txt", "build 2");
        fixture::sign(payloadDir / "Tone.component");
        pi::Engine again(pi::Payload::read(payloadDir), places, sys);
        const pi::Plan plan2 = again.plan(everything(again.payload()), pi::Scope::user);
        P.eq("again.rebuilds", countAction(plan2, pi::Action::rebuild), 2);
        P.eq("again.rebuild_is_the_vst3", stepOf(plan2, "effect", pi::Part::vst3)->action == pi::Action::rebuild ? 1 : 0, 1);
        P.eq("again.rebuild_is_the_au", stepOf(plan2, "effect", pi::Part::au)->action == pi::Action::rebuild ? 1 : 0, 1);
        P.eq("again.the_rest_same", countAction(plan2, pi::Action::same), 6);
        const int before = sys.copiesStarted.load();
        const pi::Report r2 = again.install(plan2, {});
        P.eq("again.replaced_two", r2.count(pi::State::done), 2);
        P.eq("again.copied_two", sys.copiesStarted.load() - before, 2);
        const fs::path vst3Data = places.home / "Library/Audio/Plug-Ins/VST3/Tone.vst3/Contents/Resources/data.txt";
        P.eq("again.new_build_in_place", fixture::readText(vst3Data) == "build 2" ? 1 : 0, 1);
        P.eq("again.old_copies_in_trash", fs::exists(places.trash / "Tone.vst3") && fs::exists(places.trash / "Tone.component") ? 1 : 0, 1);
        P.eq("again.old_copy_whole", fixture::readText(places.trash / "Tone.vst3/Contents/Resources/data.txt") == "build 1" ? 1 : 0, 1);
        P.eq("again.registrar_restarted_for_the_au", sys.registrarRestarts, 2);
    }

    // ---- VERSIONS ----------------------------------------------------------------------------------------------------
    {
        fixture::setVersion(places.home / "Library/Audio/Plug-Ins/Components/ToneSynth.component", "1.1.0");
        fixture::setVersion(places.home / "Library/Audio/Plug-Ins/VST3/ToneSynth.vst3", "2.0.0");
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        const pi::Step* older = stepOf(plan, "synth", pi::Part::au);
        const pi::Step* newer = stepOf(plan, "synth", pi::Part::vst3);
        P.eq("versions.older_is_upgrade", older->action == pi::Action::upgrade && older->from == "1.1.0" && older->to == "1.2.0" ? 1 : 0, 1);
        P.eq("versions.newer_is_downgrade", newer->action == pi::Action::downgrade && newer->from == "2.0.0" && newer->to == "1.2.0" ? 1 : 0, 1);
        P.eq("versions.cmp_numbers", pi::Engine::compareVersions("0.10.0", "0.9.1"), 1);
        P.eq("versions.cmp_equal_padded", pi::Engine::compareVersions("1.2", "1.2.0"), 0);
        P.eq("versions.cmp_less", pi::Engine::compareVersions("1.1.9", "1.2.0"), -1);
        P.eq("versions.cmp_text", pi::Engine::compareVersions("1.2.0b", "1.2.0a"), 1);
    }

    // ---- FAILURE -----------------------------------------------------------------------------------------------------
    {
        // The synth's AU (older) and VST3 (newer) are to be replaced; its VST3 folder becomes unwritable after the plan.
        const pi::Plan plan = engine.plan({ { "synth", pi::Part::au }, { "synth", pi::Part::vst3 }, { "synth", pi::Part::app } },
                                          pi::Scope::user);
        P.eq("failure.plan_changes", plan.changing(), 2);       // the app is the same
        fixture::setVersion(places.home / "Library/Audio/Plug-Ins/Components/ToneSynth.component", "1.1.0");
        const fs::path vst3Dir = places.home / "Library/Audio/Plug-Ins/VST3";
        const fs::path old = vst3Dir / "ToneSynth.vst3";
        const std::string oldPlist = fixture::readText(old / "Contents/Info.plist");
        fs::permissions(vst3Dir, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                        fs::perm_options::remove, ec);
        const pi::Report r = engine.install(plan, {});
        fs::permissions(vst3Dir, fs::perms::owner_write, fs::perm_options::add, ec);
        const pi::Step* au = stepOf(plan, "synth", pi::Part::au);
        const std::size_t auAt = static_cast<std::size_t>(au - plan.steps.data());
        const std::size_t vstAt = static_cast<std::size_t>(stepOf(plan, "synth", pi::Part::vst3) - plan.steps.data());
        P.eq("failure.not_ok", r.ok() ? 1 : 0, 0);
        P.eq("failure.au_before_it_done", r.states[auAt] == pi::State::done ? 1 : 0, 1);
        P.eq("failure.vst3_failed", r.states[vstAt] == pi::State::failed ? 1 : 0, 1);
        P.eq("failure.says_why", contains(r.lines[vstAt], "may not write in ~/Library/Audio/Plug-Ins/VST3") ? 1 : 0, 1);
        P.eq("failure.old_copy_whole", fixture::readText(old / "Contents/Info.plist") == oldPlist
                                       && fixture::readText(old / "Contents/Resources/data.txt") == "build 1" ? 1 : 0, 1);
        P.eq("failure.old_version_kept", pi::Engine::bundleVersion(old) == "2.0.0" ? 1 : 0, 1);
        P.eq("failure.folder_holds_only_them",
             static_cast<int64_t>(std::distance(fs::directory_iterator(vst3Dir), fs::directory_iterator{})), 2);
        P.eq("failure.error_names_what_changed", contains(r.error, "ToneSynth's VST3 was not installed")
                                                 && contains(r.error, "Installed: ToneSynth's Audio Unit") ? 1 : 0, 1);
        std::printf("failure: %s\n", r.error.c_str());
    }

    // ---- LINKS -------------------------------------------------------------------------------------------------------
    {
        const fs::path outside = root / "outside";
        fs::create_directories(outside / "VST3", ec);
        fs::create_directories(outside / "Components", ec);
        // The VST3 folder: a link to a folder outside (the copies there are moved aside first, to the probe's spare).
        const fs::path vst3Dir = places.home / "Library/Audio/Plug-Ins/VST3";
        fs::rename(vst3Dir, root / "spare-vst3", ec);
        fs::create_directory_symlink(outside / "VST3", vst3Dir, ec);
        // The effect's AU: a link to a bundle outside.
        const fs::path au = places.home / "Library/Audio/Plug-Ins/Components/Tone.component";
        fs::rename(au, root / "spare-au.component", ec);
        fs::create_directory_symlink(outside / "Components" / "Tone.component", au, ec);
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::user);
        const pi::Step* v = stepOf(plan, "effect", pi::Part::vst3);
        const pi::Step* a = stepOf(plan, "effect", pi::Part::au);
        P.eq("links.folder_link_refused", v->action == pi::Action::blocked && contains(v->why, "is a link") ? 1 : 0, 1);
        P.eq("links.target_link_refused", a->action == pi::Action::blocked && contains(a->why, "is a link") ? 1 : 0, 1);
        std::printf("links: %s\nlinks: %s\n", v->why.c_str(), a->why.c_str());
        const pi::Report r = engine.install(plan, {});
        P.eq("links.nothing_written_outside",
             static_cast<int64_t>(std::distance(fs::recursive_directory_iterator(outside), fs::recursive_directory_iterator{})), 2);
        P.eq("links.link_left_as_it_was", fs::is_symlink(au) && fs::is_symlink(vst3Dir) ? 1 : 0, 1);
        P.eq("links.blocked_skipped", r.count(pi::State::failed), 0);
        int seenInside = 0;
        for (const pi::Copy& c : engine.installed())
            seenInside += under(c.path, outside) ? 1 : 0;
        P.eq("links.scan_does_not_follow", seenInside, 0);
        // An uninstall of a path the engine does not know: refused.
        pi::Copy stranger;
        stranger.key = "effect";
        stranger.part = pi::Part::vst3;
        stranger.path = outside / "VST3" / "Tone.vst3";
        const pi::Report u = engine.uninstall({ stranger }, {});
        P.eq("links.unknown_path_refused", u.states[0] == pi::State::skipped && contains(u.lines[0], "left as it was") ? 1 : 0, 1);
        // Back as they were.
        fs::remove(au, ec);
        fs::rename(root / "spare-au.component", au, ec);
        fs::remove(vst3Dir, ec);
        fs::rename(root / "spare-vst3", vst3Dir, ec);
    }

    // ---- STALE -------------------------------------------------------------------------------------------------------
    {
        const fs::path comps = places.home / "Library/Audio/Plug-Ins/Components";
        fixture::writeBundle(comps / ".installing-Ab12Cd/ToneSynth.component", "1.2.0", "half", false);   // ours
        fixture::writeText(comps / ".installing-Ef34Gh/notes.txt", "not ours");                            // another's
        fixture::setVersion(comps / "ToneSynth.component", "1.1.0");                                        // upgrades
        const pi::Plan plan = engine.plan({ { "synth", pi::Part::au } }, pi::Scope::user);
        const pi::Report r = engine.install(plan, {});
        P.eq("stale.ok", r.ok() ? 1 : 0, 1);
        P.eq("stale.ours_gone", fs::exists(fs::symlink_status(comps / ".installing-Ab12Cd")) ? 1 : 0, 0);
        int half = 0;
        for (const auto& e : fs::directory_iterator(places.trash))
            half += e.path().extension() == ".component"
                    && fixture::readText(e.path() / "Contents/Resources/data.txt") == "half" ? 1 : 0;
        P.eq("stale.in_the_trash", half, 1);
        P.eq("stale.others_left", fs::exists(comps / ".installing-Ef34Gh/notes.txt") ? 1 : 0, 1);
        P.eq("stale.said", !r.lines.empty() && contains(r.lines[0], "an earlier run left") ? 1 : 0, 1);
        std::printf("stale: %s\n", r.lines.empty() ? "" : r.lines[0].c_str());
        fs::remove_all(comps / ".installing-Ef34Gh", ec);
    }

    // ---- UNINSTALL ---------------------------------------------------------------------------------------------------
    {
        const std::vector<pi::Copy> copies = engine.installed();
        P.eq("uninstall.found", static_cast<int64_t>(copies.size()), 8);
        const int restarts = sys.registrarRestarts;
        fs::remove_all(places.trash, ec);                // the probe's own stand-in Trash, emptied for the count
        const pi::Report r = engine.uninstall(copies, {});
        P.eq("uninstall.ok", r.ok() ? 1 : 0, 1);
        P.eq("uninstall.done", r.count(pi::State::done), 8);
        int gone = 0, inTrash = 0;
        for (const pi::Copy& c : copies)
        {
            gone += fs::exists(fs::symlink_status(c.path)) ? 0 : 1;
            inTrash += fs::exists(places.trash / c.path.filename()) ? 1 : 0;
        }
        P.eq("uninstall.gone", gone, 8);
        P.eq("uninstall.in_trash", inTrash, 8);
        P.eq("uninstall.registrar_restarted", sys.registrarRestarts - restarts, 1);
        P.eq("uninstall.none_left", static_cast<int64_t>(engine.installed().size()), 0);
    }

    // ---- ADMIN -------------------------------------------------------------------------------------------------------
    {
        // An older copy for all users already, to be replaced.
        const fs::path sysAu = places.root / "Library/Audio/Plug-Ins/Components/Tone.component";
        fixture::writeBundle(sysAu, "1.0.0", "old", false);
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::system);
        P.eq("admin.wants_the_administrator", plan.admin() ? 1 : 0, 1);
        P.eq("admin.older_upgrades", stepOf(plan, "effect", pi::Part::au)->action == pi::Action::upgrade ? 1 : 0, 1);
        int systemPlaces = 0;
        for (const pi::Step& s : plan.steps)
            systemPlaces += under(s.target, places.root) ? 1 : 0;
        P.eq("admin.targets_in_the_system", systemPlaces, 8);
        const std::string script = engine.adminScript(plan, places.scratch / "status \"dir\"");
        int quoted = 0;
        for (const pi::Step& s : plan.steps)
            quoted += (quotedOnly(script, s.source.string()) ? 1 : 0) + (quotedOnly(script, s.target.string(), true) ? 1 : 0)
                      + (quotedOnly(script, s.folder.string()) ? 1 : 0);
        P.eq("admin.every_path_quoted", quoted, 24);
        P.eq("admin.root_has_quotes", contains(root.string(), "'") && contains(root.string(), "\"") && contains(root.string(), " ") ? 1 : 0, 1);
        P.eq("admin.no_rm", contains(script, "rm ") ? 1 : 0, 0);
        P.eq("admin.status_quoted", quotedOnly(script, (places.scratch / "status \"dir\"").string()) ? 1 : 0, 1);
        P.eq("admin.status_folder_made_new", contains(script, "mkdir -m 755 \"$SDIR\" || exit 1") ? 1 : 0, 1);
        const auto count = [&](const std::string& what) {
            int n = 0;
            for (std::size_t at = script.find(what); at != std::string::npos; at = script.find(what, at + 1))
                ++n;
            return n;
        };
        P.eq("admin.renames_never_follow", count("mv ") > 0 && count("mv ") == count("mv -h ") ? 1 : 0, 1);

        // The prompt cancelled: nothing changes.
        sys.cancelPrompt = true;
        const pi::Report cancelled = engine.install(plan, {});
        sys.cancelPrompt = false;
        P.eq("admin.cancel_reported", cancelled.cancelled ? 1 : 0, 1);
        P.eq("admin.cancel_changes_nothing", cancelled.count(pi::State::done), 0);
        P.eq("admin.cancel_old_copy_kept", pi::Engine::bundleVersion(sysAu) == "1.0.0" ? 1 : 0, 1);
        P.eq("admin.cancel_says_so", contains(cancelled.error, "password was not given") ? 1 : 0, 1);
        std::printf("cancelled: %s\n", cancelled.error.c_str());

        // Run (as this user, by the stand-in: the root is the probe's).
        const int runs = sys.adminRuns;
        std::vector<pi::State> seen;
        std::vector<std::string> lines(plan.steps.size());
        const auto asking = [&] {
            return std::count_if(lines.begin(), lines.end(), [](const std::string& l) { return contains(l, "administrator's password"); });
        };
        int64_t askedAtFirst = 0, askedAfter = 0;        // the lines that ask as the first step starts, as one ends
        const pi::Report r = engine.install(plan, [&](int i, pi::State s, const std::string& l) {
            seen.push_back(s);
            if (s == pi::State::working && askedAtFirst == 0)
                askedAtFirst = asking();
            if (i >= 0 && i < static_cast<int>(lines.size()))
                lines[static_cast<std::size_t>(i)] = l;
            if (s == pi::State::done)
                askedAfter = std::max<int64_t>(askedAfter, asking());
        });
        P.eq("admin.asks_for_the_password", askedAtFirst, 8);
        P.eq("admin.asks_no_more_once_given", askedAfter, 0);
        P.eq("admin.one_prompt", sys.adminRuns - runs, 1);
        P.eq("admin.prompt_names_the_installer", contains(sys.lastPrompt, "Tone Installer") ? 1 : 0, 1);
        P.eq("admin.script_as_text", sys.lastScript.rfind("#!/bin/sh\n", 0) == 0 ? 1 : 0, 1);
        P.eq("admin.status_folder_gone", static_cast<int64_t>(fixture::named(places.scratch, "installer-").size()), 0);
        P.eq("admin.ok", r.ok() ? 1 : 0, 1);
        if (!r.ok())
            std::printf("admin: %s\n", r.error.c_str());
        P.eq("admin.done", r.count(pi::State::done), 8);
        P.eq("admin.progress_reported", std::count(seen.begin(), seen.end(), pi::State::working) >= 1 ? 1 : 0, 1);
        int whole = 0;
        for (const pi::Step& s : plan.steps)
            whole += pi::Engine::sameContents(s.target, s.source) ? 1 : 0;
        P.eq("admin.bundles_whole", whole, 8);
        int oldInTrash = 0;                              // by a free name: the Trash has a Tone.component already
        for (const auto& e : fs::directory_iterator(places.trash))
            oldInTrash += e.path().extension() == ".component"
                          && fixture::readText(e.path() / "Contents/Resources/data.txt") == "old" ? 1 : 0;
        P.eq("admin.old_copy_in_trash", oldInTrash, 1);
        P.eq("admin.no_staging_left", static_cast<int64_t>(fixture::named(places.root, ".installing").size()), 0);

        // A step of the script that fails (a folder it may not write in, as this user): said in words, the step after
        // it not run, the old copy whole.
        fixture::setVersion(sysAu, "1.0.0");
        fixture::setVersion(places.root / "Library/Audio/Plug-Ins/VST3/Tone.vst3", "1.0.0");
        const pi::Plan again = engine.plan({ { "effect", pi::Part::au }, { "effect", pi::Part::vst3 } }, pi::Scope::system);
        const fs::path comps = sysAu.parent_path();
        fs::permissions(comps, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                        fs::perm_options::remove, ec);
        const pi::Report failed = engine.install(again, {});
        fs::permissions(comps, fs::perms::owner_write, fs::perm_options::add, ec);
        std::printf("admin failure: %s\n", failed.error.c_str());
        P.eq("admin.failure_reported", failed.ok() ? 1 : 0, 0);
        P.eq("admin.failure_in_words", contains(failed.error, "Tone's Audio Unit was not installed: it may not write in "
                                                              "/Library/Audio/Plug-Ins/Components") ? 1 : 0, 1);
        P.eq("admin.failure_next_not_run", failed.states.size() == 2 && failed.states[1] == pi::State::notRun ? 1 : 0, 1);
        P.eq("admin.failure_old_copy_kept", pi::Engine::bundleVersion(sysAu) == "1.0.0" ? 1 : 0, 1);

        // The uninstall's script: every path quoted.
        const std::vector<pi::Copy> copies = engine.installed();
        const std::string un = engine.adminUninstallScript(copies, places.scratch / "status");
        int q = 0;
        for (const pi::Copy& c : copies)
            q += quotedOnly(un, c.path.string(), true) && quotedOnly(un, c.path.parent_path().string()) ? 1 : 0;
        P.eq("admin.uninstall_paths_quoted", q, static_cast<int64_t>(copies.size()));
        P.eq("admin.uninstall_no_rm", contains(un, "rm ") ? 1 : 0, 0);

        // Run directly (as this user, in the root). A status folder there already (a link to a folder outside): the
        // script stops before it changes anything, and writes nothing where the link points.
        {
            const fs::path outside = root / "outside-status";
            fs::create_directories(outside, ec);
            const fs::path planted = places.scratch / "planted";
            fs::create_directory_symlink(outside, planted, ec);
            fixture::setVersion(sysAu, "1.0.0");
            const pi::Plan one = engine.plan({ { "effect", pi::Part::au } }, pi::Scope::system);
            const int status = sh(engine.adminScript(one, planted));
            P.eq("admin.planted_status_folder_stops_it", status != 0 && fs::is_empty(outside, ec)
                                                         && pi::Engine::bundleVersion(sysAu) == "1.0.0" ? 1 : 0, 1);
            fs::remove(planted, ec);
        }
        // The uninstall's script for the system's VST3, whose folder is then swapped for a link to a folder outside
        // holding a copy of the same name: refused, and that copy stays where it is.
        {
            const std::vector<pi::Copy> all = engine.installed();
            int vst = -1;
            for (std::size_t i = 0; i < all.size(); ++i)
                if (all[i].key == "effect" && all[i].part == pi::Part::vst3 && all[i].scope == pi::Scope::system)
                    vst = static_cast<int>(i);
            P.ge("admin.system_vst3_found", vst, 0);
            if (vst >= 0)
            {
                const fs::path dir = all[static_cast<std::size_t>(vst)].path.parent_path();
                const std::string text = engine.adminUninstallScript(all, places.scratch / "un1", { vst });
                const fs::path decoy = root / "outside-vst3";
                fixture::writeBundle(decoy / "Tone.vst3", "9.9.9", "decoy", false);
                fs::rename(dir, root / "spare-system-vst3", ec);
                fs::create_directory_symlink(decoy, dir, ec);
                const int status = sh(text);
                const std::string said = fixture::readText(places.scratch / "un1" / "status");
                P.eq("admin.uninstall_link_parent_refused", status != 0 && contains(said, "fail") ? 1 : 0, 1);
                P.eq("admin.uninstall_link_target_kept", pi::Engine::bundleVersion(decoy / "Tone.vst3") == "9.9.9" ? 1 : 0, 1);
                std::printf("uninstall through a link: %s", said.c_str());
                fs::remove(dir, ec);
                fs::rename(root / "spare-system-vst3", dir, ec);
            }
        }
        // A Trash that is a link (to a folder outside): the uninstall's script moves nothing into where it points.
        {
            const std::vector<pi::Copy> all = engine.installed();
            int au = -1;
            for (std::size_t i = 0; i < all.size(); ++i)
                if (all[i].key == "effect" && all[i].part == pi::Part::au && all[i].scope == pi::Scope::system)
                    au = static_cast<int>(i);
            const fs::path outside = root / "outside-trash";
            fs::create_directories(outside, ec);
            fs::rename(places.trash, root / "spare-trash", ec);
            fs::create_directory_symlink(outside, places.trash, ec);
            const int status = au >= 0 ? sh(engine.adminUninstallScript(all, places.scratch / "un2", { au })) : 0;
            P.eq("admin.trash_link_refused", status != 0 && fs::is_empty(outside, ec) && fs::exists(sysAu) ? 1 : 0, 1);
            std::printf("a Trash that is a link: %s", fixture::readText(places.scratch / "un2" / "status").c_str());
            fs::remove(places.trash, ec);
            fs::rename(root / "spare-trash", places.trash, ec);
        }
        // A home below the root, as every one is below /, and reached through a link: the script moves the system's copy
        // and the home's to that home's Trash.
        {
            const fs::path base = root / "one-root", real = base / "disk" / "me";
            fs::create_directories(real / ".Trash", ec);
            fs::create_directories(base / "Users", ec);
            fs::create_directories(base / "tmp", ec);
            fs::create_directory_symlink(real, base / "Users" / "me", ec);
            pi::Places linked;
            linked.root = base;
            linked.home = base / "Users" / "me";
            linked.scratch = base / "tmp";
            fixture::FakeSystem none;
            const pi::Engine there(engine.payload(), linked, none);
            fixture::writeBundle(base / "Library/Audio/Plug-Ins/VST3/Tone.vst3", "1.0.0", "the system's", false);
            fixture::writeBundle(real / "Library/Audio/Plug-Ins/VST3/ToneSynth.vst3", "1.0.0", "the home's", false);
            const std::vector<pi::Copy> all = there.installed();
            const int status = sh(there.adminUninstallScript(all, linked.scratch / "un3"));
            std::printf("a home through a link: exit %d, %s", status, fixture::readText(linked.scratch / "un3" / "status").c_str());
            P.eq("admin.linked_home_found", static_cast<int64_t>(all.size()), 2);
            P.eq("admin.linked_home_trash", status == 0 && pi::Engine::bundleVersion(real / ".Trash" / "Tone.vst3") == "1.0.0"
                                                && pi::Engine::bundleVersion(real / ".Trash" / "ToneSynth.vst3") == "1.0.0" ? 1 : 0, 1);
        }
        std::printf("script (its first step):\n");
        const std::size_t from = script.find("# 0: ");
        std::printf("%s\n", script.substr(from, std::min<std::size_t>(5000, script.find("# 1: ") - from)).c_str());
    }

    // ---- NOTES -------------------------------------------------------------------------------------------------------
    {
        sys.apps = { fs::path("/Applications/Tone.app"), fs::path("/Applications/Logic Pro.app"), fs::path("/Applications/Safari.app") };
        fixture::setVersion(places.root / "Applications/Tone.app", "1.0.0");
        fixture::setVersion(places.root / "Library/Audio/Plug-Ins/VST3/ToneSynth.vst3", "1.0.0");
        const pi::Plan plan = engine.plan(everything(engine.payload()), pi::Scope::system);
        std::string notes;
        for (const std::string& n : plan.notes)
            notes += n + "\n";
        std::printf("notes:\n%s", notes.c_str());
        P.eq("notes.standalone_named", contains(notes, "Tone is open") ? 1 : 0, 1);
        P.eq("notes.host_named", contains(notes, "Logic Pro is open: restart your DAW") ? 1 : 0, 1);
        P.eq("notes.other_apps_not_named", contains(notes, "Safari") ? 1 : 0, 0);
        // Installing just for me what is installed for all users: one note a product, its parts named.
        const pi::Plan mine = engine.plan(everything(engine.payload()), pi::Scope::user);
        std::string other;
        for (const std::string& n : mine.notes)
            other += n + "\n";
        std::printf("notes, just for me:\n%s", other.c_str());
        P.eq("notes.other_scope_one_a_product", contains(other, "Tone is also installed for all users (Audio Unit and VST3)")
                                                && contains(other, "ToneSynth is also installed for all users") ? 1 : 0, 1);
        const std::vector<pi::Copy> copies = engine.installed();
        std::string un;
        for (const std::string& n : engine.uninstallNotes(copies))
            un += n + "\n";
        P.eq("notes.uninstall_names_the_app_and_host", contains(un, "Tone is open") && contains(un, "Logic Pro is open") ? 1 : 0, 1);
        sys.apps.clear();
    }
    return P.finish();
}
#endif
