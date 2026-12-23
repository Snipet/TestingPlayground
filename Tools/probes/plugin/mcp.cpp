// PROBE name=plugin.mcp timeout=240
//
// plugin.mcp: Claude Desktop's way into the plugin (plugin/McpLink.h, mcp/Main.cpp), in a folder of the probe's own:
//   CLAIM    a socket's number: an instance listening and never accepting, its queue full, skipped at once (the next
//            number; skipped, saying why, where a full queue refuses as nobody listening does: macOS); a socket removed by its own instance alone; the folder's claim lock one at a time, a scan
//            clearing nothing while a claim holds it, and a stale socket once it is free; no program this process
//            starts holds a socket of ours (close-on-exec: listening, connected, accepted, the wake-up's pair)
//   LINK     a processor listens on a private socket in the folder (0600, the folder 0700) and leaves tools.json and
//            guide.md there; info names its kind, plugin and files; a request whose handling throws (fminus/Failure.h's
//            seam) is answered in words and the next is answered; tools are the chat's, but ask_user and
//            ask_planner, each MCP description its first sentence or paragraph (tools.json's size printed, with the
//            full descriptions for comparison, and compact), a setting's description given once (view_sound's render
//            settings, set_checks' goals: not again in a check's or tune_dials'); tune_dials' metric a plain string,
//            set_checks' the metrics' names, its dials_from (current, snapshot, defaults), its mode (replace, merge,
//            remove) and a check's index, own dials_from and snapshot, nothing required (without checks it lists
//            them; a check's label its metric's by default); measure_output's,
//            view_sound's and trace's (current, defaults), described once, in no check's nor tune_dials'; the render
//            settings' window described on measure_output alone (view_sound, a check, tune_dials), not trace's;
//            measure_output's spectrum (octave, third, semitone), described, on no other tool; an instrument's base_hz
//            described on measure_output, undescribed in a check's and tune_dials', on no other tool, none of the effect's;
//            tune_dials' sweep (numbers, its cap said, its first sentence naming it) and compare's b_rate and
//            previous_run, each on its own tool alone; read_file's from, lines,
//            find, regex, context, count and skip (nothing required), edit_file's edits, expected, files (a list or a diff)
//            and find (its regex undescribed: read_file's words; nothing required), trace's render settings (its dials; the
//            synth's notes); an instrument's notes,
//            velocity and wheels in the synth's measure_output and
//            in none of the effect's tools; edit_circuit's description its first sentence, its face "Edit a circuit", its `name`
//            undescribed (edit_file's words), view_panel's naming the schematic, its `name` too; the guide's start says it is driven
//            from outside; a guide request naming no part (a 0.2.0 server's) gets the whole guide
//   GUIDE    the guide in parts (mcp/McpGuide.h): start (working from outside, FMINUS, DSP PRACTICE, CHECKING, the
//            notes of the tools it uses and the other parts named; none of the lines only the plugin's chat needs;
//            the target rule (a call without `instance` goes to the one the user chose); host.fm in short, every field of its module named; its size printed, in bytes and about tokens),
//            large-program (with THREADS), interface, library (a line a file), debugging (the notes of listen, capture,
//            trace and compare, not in start), examples, projects (with the projects tool's notes alone), circuits
//            (CIRCUITS: .cir NETLISTS, which ends
//            projects, with THE SCHEMATIC and edit_circuit's notes; start names it), all (the system prompt whole, the
//            lines only the plugin's chat needs at its end); library:host.fm (and :code) host.fm whole; a
//            guide from before the circuits (an older
//            plugin's guide.md) still cuts, its projects as they were, and has no circuits part; cheatsheet (FMINUS
//            AND DSP AT A GLANCE: the contract of this kind, the language, the numbers, the slow-state pitfall, every
//            library file; in "all", in no other part; start names it; one from before it has none);
//            library:<file> its header, library:<file>:code its whole text with no tab added to the editor; an unknown
//            part refused, naming the parts and library:host.fm (a library file that is none too)
//   CALL     write_file through the socket writes the processor's draft (the chat's card notes Claude Desktop once);
//            run_program compiles and plays it; a dial set reads back at once (before the message thread applies it);
//            read_file gives it back (after its line count and version); view_panel answers with a PNG (drawn by the
//            GPU, its text says; on Linux by SoftRaster, saying why), its arguments an empty array (an empty map as some
//            languages write it) no harm; an unknown tool, and ask_user, are errors;
//            tune_dials refuses a metric that is none, naming the plugin's; a call whose arguments nest past the link's
//            limit (text/Json.h) is answered by its id, saying so
//   WAVE     on a second connection, with a slow program in the editor: get_status and info answered while a tune runs
//            (each reply a whole line); the tune cancelled, its dial as it was (another call cancelled right after it
//            too); a call waiting behind it cancelled, answered at once; a tune with a time limit of a second stops
//            there with the best so far; pictures fit
//            (view_panel's window and view_sound at most 100,000 base64 characters, the text saying what was sent;
//            detail "high" the picture whole)
//   CROSSING a large request (half a megabyte) sent while the link answers the guide's start (more than the socket's
//            buffers hold), without reading meanwhile: the link keeps reading, so the request goes through; then both
//            replies come, whole lines
//   NAMES    the first processor is "Synth 1" ("Effect 1"), its socket 1.sock; a second one "Synth 2"
//   SERVER   the server program (<Name>MCP) over stdio, as Claude Desktop runs it: initialize (its protocol version,
//            2025-11-25 too, tools with listChanged, prompts, instructions that keep tools and ids from the user),
//            tools/list (list_instances, playground_guide, gui_sandbox and the chat's tools, each with `instance` (in a
//            few words on the first of the chat's alone: the instructions say how to name one) and a title in words,
//            the ones that only look marked read-only (trace not: its export writes files, adding and never replacing,
//            so destructiveHint false; capture not: it changes what plays and lets a take go, so destructiveHint
//            true), the annotations without a title or a read-only tool's destructiveHint; a client of 2025-03-26 gets each title in the annotations; the reply's line, what
//            Claude Desktop receives,
//            at most kToolsBound bytes: its size and the slack printed), list_instances naming this processor by its name,
//            get_status and write_file routed to it, arguments that are an empty array taken as none, ones nested too
//            deeply answered as an error that says so, long before the deadline, and the next call as usual,
//            playground_guide (its start, a part, and the debugging part naming the
//            headless renderer beside the server with its path); the processor then knows
//            Claude Desktop is connected, and its port says so with its name; the prompts (Make a sound, Improve the
//            sound, Explain the sound, Fix what I hear), one filled in with the user's words, fix_what_i_hear naming no
//            tool and carrying the plugin's state
//   DEADLINE a server whose calls may take 1.5 s: a tune past it is answered then ("still running"), once, while
//            list_instances and get_status answer meanwhile; the plugin stops the tune (its dial as it was) and stays
//            reachable
//   STUCK    an instance that never reads (a socket nobody accepts on): a large call to it waits in the server's
//            outbox, a ping is answered meanwhile, and the call is answered at its deadline; one whose queue is full
//            when the server looks for it passed over (skipped where such a queue refuses: macOS); one whose number
//            another took while its old connection stays open (a program its host started holds it): the new one reached
//   MATCH    a second processor, on the track "Bass Line" with the project "Moog Bass": `instance` reaches it by its
//            name, by "2", by its track's name in another case, by part of its project's; a word matching nothing
//            describes both so that Claude asks; a number's name no open instance has ("3", "Synth 3", "Bass (Synth
//            3)") reaches none, though a track's name holds the digit; a track named in Cyrillic reached in another case
//            and by its words; a fresh server, with both open and none named, asks which one; to that server (of
//            2025-03-26) a batch answered as one array (a request, a notification, an unknown method, a number), and
//            JSON that is no request an invalid request, alone or in a batch (an array too); a call with a NUL, half of
//            a surrogate pair or an empty key in its arguments, or nested 200,000 deep, or with more different names than
//            a line may hold, answered by its id with a parse error that says which, one cut short with where it ends, a batch with one by each of its ids, and the next
//            request as usual
//   TARGET   Claude Desktop's target (mcp/McpTarget.h): two open and none chosen, a call naming none is refused with
//            both described, never guessed (though the server's calls went to the second just before), and
//            list_instances says none is; the second chosen in its plugin (EditorPort::chooseDesktop), such calls go
//            to it, list_instances says so, one naming the first goes there; each plugin's EditorPort::desktop shows it
//            (the second the target, chosen; the first another's, by the second's name, its track and project, while
//            connected); the first chosen in its own plugin, the choice moves; the second chosen from the first's
//            list of the others; the choice cleared, refused again; a choice whose token is not its instance's card's
//            (the number since taken again) is none: refused, list_instances saying none is the target; a choice that
//            cannot be written (the folder read-only) not shown as made; a socket nothing listens on (a crash) and its
//            card, removed by the server, which lists neither. In folders of their own: a card whose process is gone is
//            not listed, nor chosen, while the same card with a live process is; target.json rewritten 300 times while
//            a thread looks for it, never missing (renamed over, never deleted first), and on a full disk (DiskFaults.h)
//            the choice there as it was, the write said failed
//   RENAME   the second named "Bass" (trimmed): the host told its state changed, once (not again for the same name
//            nor for one refused); its link, its port and list_instances say "Bass (Synth 2)", `instance` reaches it
//            as "bass", "2", "Synth 2" and "Bass (Synth 2)", and by words naming its number ("moog synth 2" while the
//            first's track is "Moog Line"), the first's list of the others shows the name; another's number's name, a
//            number alone and a name too long refused, the name kept; its state in a third processor names that one
//            "Bass" too (the host not told), and "Bass" then asks which, never guessed; that state in a processor
//            whose link cannot listen keeps the name in its own state; "" (or its number's name) gives it its
//            number's name back. The indicator: a tune acting on the first while a read runs beside it (WAVE), then
//            ended; the second's last call, a write, ended
//   GONE     a processor gone, its socket, its card and the choice of it go, and a call naming none goes to the one
//            left (the only one open); the server, asked again, finds the one left; the server gone, the
//            processor no longer counts as connected; with none open, a call says to open the plugin, the tools
//            still list (from tools.json) and the guide's parts come from guide.md, as the plugin gave them (host.fm
//            among them)
#include "Pictures.h"
#include "DiskFaults.h"
#include "Probe.h"

#include "dsp/Measure.h"
#include "fminus/Failure.h"
#include "fminus/Patch.h"
#include "mcp/McpGuide.h"
#include "mcp/McpProtocol.h"
#include "mcp/McpTarget.h"
#include "plugin/ChatAgent.h"
#include "plugin/EditorPort.h"
#include "plugin/McpLink.h"
#include "plugin/Processor.h"
#include "text/Json.h"

#include "Library.h"
#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <functional>
#include <map>
#include <poll.h>
#include <spawn.h>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <thread>
#include <vector>

extern char** environ;

namespace pg = playground;

namespace
{
    constexpr bool kInstrument = pg::product::kIsInstrument;

    // The tool budget: what Claude Desktop receives of the tools, which goes into every one of its conversations: the
    // server's tools/list reply as it writes it on stdout (one line, as JUCE writes it: the chat's tools as MCP has them,
    // each with the server's `instance`, and the server's own), the same bound for both products. It was set at the
    // synth's size when it was first measured so, 23,963 bytes (the effect's 23,124), rounded up to the next 100; until
    // then the bound was 26,000 bytes on tools.json as the link writes it (pretty-printed), which LINK still prints.
    constexpr std::size_t kToolsBound = 24000;

    std::string program()
    {
        return kInstrument ? "module Voice\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                             "    bool held;\n    float phase;\n"
                             "    void start(float n, float v) { held = true; }\n    void stop() { held = false; }\n"
                             "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                             "        for (int i = 0; i < n; ++i) { phase += 0.01f; if (phase > 1.0f) phase -= 1.0f;\n"
                             "            left[i] += level[i] * (phase - 0.5f); right[i] += level[i] * (phase - 0.5f); }\n"
                             "        return held;\n    }\n};\n"
                           : "module Effect\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                             "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                             "        for (int i = 0; i < n; ++i) { left[i] *= level[i]; right[i] *= level[i]; }\n    }\n};\n";
    }

    // The same, but slow (a few hundred operations a sample): a tune's renders take a while, so it can be cancelled.
    std::string slowProgram()
    {
        return kInstrument ? "module Voice\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                             "    bool held;\n    float phase;\n"
                             "    void start(float n, float v) { held = true; }\n    void stop() { held = false; }\n"
                             "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                             "        for (int i = 0; i < n; ++i) { phase += 0.01f; if (phase > 1.0f) phase -= 1.0f;\n"
                             "            float x = phase - 0.5f;\n"
                             "            for (int k = 0; k < 300; ++k) x = x * 0.9999f + 0.00001f;\n"
                             "            left[i] += level[i] * x; right[i] += level[i] * x; }\n"
                             "        return held;\n    }\n};\n"
                           : "module Effect\n{\n    param float level [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                             "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                             "        for (int i = 0; i < n; ++i) { float x = left[i];\n"
                             "            for (int k = 0; k < 300; ++k) x = x * 0.9999f + 0.00001f;\n"
                             "            left[i] = x * level[i]; right[i] *= level[i]; }\n    }\n};\n";
    }

    juce::var object(std::initializer_list<std::pair<const char*, juce::var>> props)
    {
        auto* o = new juce::DynamicObject();
        for (const auto& [k, v] : props)
            o->setProperty(k, v);
        return juce::var(o);
    }

    std::string line(const juce::var& v) { return juce::JSON::toString(v, true).toStdString(); }

    // A request on a link's socket, its reply, the processor's message-thread work done meanwhile (view_panel's
    // picture is drawn there).
    juce::var ask(pg::Processor& p, pg::mcp::LineReader& r, int id, const char* method, const juce::var& params)
    {
        std::atomic<bool> done{ false };
        std::string got;
        std::thread t([&] {
            if (pg::mcp::writeLine(r.fd(), line(object({ { "id", id }, { "method", method }, { "params", params } }))))
                r.next(got, 20000);
            done.store(true);
        });
        while (!done.load())
        {
            p.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        t.join();
        return juce::JSON::parse(juce::String::fromUTF8(got.c_str()));
    }

    std::string firstText(const juce::var& result)
    {
        if (const juce::Array<juce::var>* c = result["content"].getArray())
            for (const juce::var& b : *c)
                if (b["type"].toString() == "text")
                    return b["text"].toString().toStdString();
        return {};
    }

    bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

    // tune_dials on `level` toward a level it cannot reach, over long renders: it runs until stopped, or `seconds`.
    juce::var tuneCall(double seconds)
    {
        juce::Array<juce::var> tune{ "level" }, goals;
        goals.add(kInstrument ? object({ { "metric", "rms_db" }, { "target", 20.0 } }) : object({ { "metric", "sine_gain_db" }, { "target", 30.0 } }));
        return object({ { "name", "tune_dials" },
                        { "arguments", object({ { "tune", tune }, { "goals", goals }, { "budget", 400 }, { "hold_seconds", 10.0 },
                                                { "tail_seconds", 0.2 }, { "seconds", seconds } }) } });
    }

    // Until the chat's activity starts with `what` (the message thread's work done meanwhile); false after `ms`.
    bool waitActivity(pg::Processor& p, const char* what, int ms)
    {
        const auto t0 = std::chrono::steady_clock::now();
        while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(ms))
        {
            if (p.chatAgent().chatState().activity.rfind(what, 0) == 0)
                return true;
            p.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return false;
    }

    // Until the chat is no longer busy (an MCP call ended); false after `ms`.
    bool waitIdle(pg::Processor& p, int ms)
    {
        const auto t0 = std::chrono::steady_clock::now();
        while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(ms))
        {
            if (!p.chatAgent().chatState().busy)
                return true;
            p.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return false;
    }

    // A dial's value as get_status says it ("now 0.25").
    bool dialNow(pg::Processor& p, const std::string& value)
    {
        p.poll();
        const pg::ChatAgent::McpResult status = p.chatAgent().mcpCall("get_status", juce::var(new juce::DynamicObject()));
        std::string said;
        if (const juce::Array<juce::var>* c = status.content.getArray())
            said = (*c)[0]["text"].toString().toStdString();
        return said.find("level: float [0, 1] default 0.50, now " + value + "\n") != std::string::npos;
    }

    // A link's socket as the server uses it: several requests in flight, their replies read as they come (each line
    // counted, and those that are whole JSON objects), the processor's message-thread work done meanwhile.
    struct Wire
    {
        pg::Processor& p;
        int fd;
        pg::mcp::LineReader r;
        std::vector<juce::var> got;                      // the replies, in the order they came
        int lines = 0, whole = 0;

        Wire(pg::Processor& proc, int f) : p(proc), fd(f), r(f) {}

        bool send(int id, const char* method, const juce::var& params)
        {
            return pg::mcp::writeLine(fd, line(object({ { "id", id }, { "method", method }, { "params", params } })));
        }

        int position(int id) const
        {
            for (std::size_t k = 0; k < got.size(); ++k)
                if (static_cast<int>(got[k]["id"]) == id)
                    return static_cast<int>(k);
            return -1;
        }

        // The reply to `id` (void when none comes within `ms`).
        juce::var wait(int id, int ms)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (;;)
            {
                if (const int k = position(id); k >= 0)
                    return got[static_cast<std::size_t>(k)];
                if (std::chrono::steady_clock::now() - t0 > std::chrono::milliseconds(ms))
                    return {};
                std::string l;
                const int n = r.next(l, 5);
                if (n < 0)
                    return {};
                if (n == 1)
                {
                    ++lines;
                    const juce::var v = juce::JSON::parse(juce::String::fromUTF8(l.c_str()));
                    whole += v.isObject() ? 1 : 0;
                    got.push_back(v);
                }
                p.poll();
            }
        }
    };

    // `text` written to `fd` without reading from it meanwhile: false when the other end stops taking it for `ms` (it
    // waits for this end to read what it sent).
    bool writeWithin(int fd, const std::string& text, int ms)
    {
        const int flags = fcntl(fd, F_GETFL, 0);
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        std::size_t sent = 0;
        auto last = std::chrono::steady_clock::now();
        while (sent < text.size() && std::chrono::steady_clock::now() - last < std::chrono::milliseconds(ms))
        {
            const ssize_t n = send(fd, text.data() + sent, text.size() - sent, 0);
            if (n > 0)
            {
                sent += static_cast<std::size_t>(n);
                last = std::chrono::steady_clock::now();
                continue;
            }
            if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR && errno != ENOBUFS)
                break;
            pollfd p{ fd, POLLOUT, 0 };
            poll(&p, 1, 20);
        }
        fcntl(fd, F_SETFL, flags);
        return sent == text.size();
    }

    // A picture in a tool's result: its base64 characters, its type, and the text after it.
    struct Picture
    {
        std::size_t chars = 0;
        std::string type, text;
    };

    Picture pictureOf(const juce::var& result)
    {
        Picture out;
        if (const juce::Array<juce::var>* c = result["content"].getArray())
            for (const juce::var& b : *c)
            {
                if (b["type"].toString() == "image")
                {
                    out.chars = static_cast<std::size_t>(b["data"].toString().length());
                    out.type = b["mimeType"].toString().toStdString();
                }
                else if (b["type"].toString() == "text")
                    out.text += b["text"].toString().toStdString() + "\n";
            }
        return out;
    }

    // The queue of the listening socket at `path`, whose owner never accepts, filled: the connections that wait in it
    // (closed by the caller), and in `error` the errno of the connect the full queue refused, 0 when it never filled.
    std::vector<int> fillQueue(const std::string& path, int& error)
    {
        std::vector<int> queued;
        error = 0;
        for (int k = 0; k < 128 && error == 0; ++k)      // listenFresh's backlog is 8: Linux queues 9, macOS about 12
        {
            const int c = socket(AF_UNIX, SOCK_STREAM, 0);
            sockaddr_un addr{};
            addr.sun_family = AF_UNIX;
            std::strncpy(addr.sun_path, path.c_str(), sizeof addr.sun_path - 1);
            fcntl(c, F_SETFL, fcntl(c, F_GETFL, 0) | O_NONBLOCK);
            if (connect(c, reinterpret_cast<const sockaddr*>(&addr), sizeof addr) != 0)
                error = errno;
            queued.push_back(c);
        }
        return queued;
    }

    // The next call the listening socket `listener` gets, answered with the text `says`, as an instance would: its
    // connection, left open, or -1 when none comes within `ms`.
    int answerCall(int listener, const char* says, int ms)
    {
        pollfd p{ listener, POLLIN, 0 };
        if (poll(&p, 1, ms) <= 0)
            return -1;
        const int c = pg::mcp::acceptOn(listener);
        std::string got;
        if (pg::mcp::LineReader reader(c); c >= 0 && reader.next(got, ms) > 0)
        {
            const juce::var asked = juce::JSON::parse(juce::String::fromUTF8(got.c_str()));
            juce::Array<juce::var> content;
            content.add(object({ { "type", "text" }, { "text", says } }));
            pg::mcp::writeLine(c, line(object({ { "id", asked["id"] }, { "result", object({ { "content", content }, { "isError", false } }) } })));
        }
        return c;
    }

    bool hasTool(const juce::var& tools, const char* name)
    {
        if (const juce::Array<juce::var>* a = tools.getArray())
            for (const juce::var& t : *a)
                if (t["name"].toString() == name)
                    return true;
        return false;
    }

    // The server, as Claude Desktop runs it: its stdin and stdout, the probe's environment (its folder) passed on.
    struct Server
    {
        pid_t pid = -1;
        int in = -1, out = -1;
        std::unique_ptr<pg::mcp::LineReader> reader;
        int next = 1;

        bool start(const std::string& path)
        {
            int toChild[2], fromChild[2];
            if (pipe(toChild) != 0 || pipe(fromChild) != 0)
                return false;
            posix_spawn_file_actions_t fa;
            posix_spawn_file_actions_init(&fa);
            posix_spawn_file_actions_adddup2(&fa, toChild[0], 0);
            posix_spawn_file_actions_adddup2(&fa, fromChild[1], 1);
            posix_spawn_file_actions_addclose(&fa, toChild[1]);
            posix_spawn_file_actions_addclose(&fa, fromChild[0]);
            char* argv[] = { const_cast<char*>(path.c_str()), nullptr };
            const int rc = posix_spawn(&pid, path.c_str(), &fa, nullptr, argv, environ);
            posix_spawn_file_actions_destroy(&fa);
            close(toChild[0]);
            close(fromChild[1]);
            in = toChild[1];
            out = fromChild[0];
            reader = std::make_unique<pg::mcp::LineReader>(out);
            return rc == 0;
        }

        std::map<int, juce::var> early;                  // replies read while waiting for another's
        std::map<int, std::size_t> bytes;                // each reply's line as the server wrote it, its line feed aside
        std::vector<int> order;                          // the ids of the replies, in the order they came
        int lines = 0, whole = 0;

        // A request sent, its reply not waited for: its id.
        int post(const char* method, const juce::var& params)
        {
            const int id = next++;
            const std::string msg = line(object({ { "jsonrpc", "2.0" }, { "id", id }, { "method", method }, { "params", params } })) + "\n";
            [[maybe_unused]] const ssize_t n = write(in, msg.data(), msg.size());
            return id;
        }

        // The reply to `id` (a notification, or another's reply, kept aside), the processors' work done meanwhile.
        juce::var wait(std::vector<pg::Processor*> ps, int id, int ms = 60000)
        {
            if (const auto it = early.find(id); it != early.end())
                return it->second;
            std::atomic<bool> done{ false };
            juce::var reply;
            std::thread t([&] {
                std::string got;
                const auto t0 = std::chrono::steady_clock::now();
                while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(ms) && reader->next(got, 100) >= 0)
                {
                    if (got.empty())
                        continue;
                    ++lines;
                    const juce::var v = juce::JSON::parse(juce::String::fromUTF8(got.c_str()));
                    const std::size_t size = got.size();
                    got.clear();
                    whole += v.isObject() ? 1 : 0;
                    if (!v.hasProperty("id"))
                        continue;
                    bytes[static_cast<int>(v["id"])] = size;
                    order.push_back(static_cast<int>(v["id"]));
                    if (static_cast<int>(v["id"]) == id)
                    {
                        reply = v;
                        break;
                    }
                    early[static_cast<int>(v["id"])] = v;
                }
                done.store(true);
            });
            while (!done.load())
            {
                for (pg::Processor* p : ps)
                    p->poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            t.join();
            return reply;
        }

        // A request and its reply.
        juce::var request(std::vector<pg::Processor*> ps, const char* method, const juce::var& params)
        {
            return wait(std::move(ps), post(method, params));
        }

        // The replies that come within `ms` (the processors' work done meanwhile), by id.
        std::vector<int> drain(std::vector<pg::Processor*> ps, int ms)
        {
            const std::size_t from = order.size();
            wait(std::move(ps), -1, ms);
            return { order.begin() + static_cast<std::ptrdiff_t>(from), order.end() };
        }

        // Gone at once (a server stuck writing would never see its stdin close).
        void kill()
        {
            if (pid > 0)
                ::kill(pid, SIGKILL);
        }

        void stop()
        {
            if (in >= 0)
                close(in);
            int status = 0;
            if (pid > 0)
                waitpid(pid, &status, 0);
            if (out >= 0)
                close(out);
        }
    };
}

PROBE(plugin, mcp)
{
    const funkgui::HeadlessGuiScope gui;
    std::setvbuf(stdout, nullptr, _IONBF, 0);            // its lines as they come (a hang shows where)
    // A folder of the probe's own, short enough for a socket's path.
    const std::string dir = "/tmp/" + std::string(pg::product::kEnvPrefix) + "mcp-" + std::to_string(getpid());
    const std::string var = std::string(pg::product::kEnvPrefix) + "MCP_DIR";
    setenv(var.c_str(), dir.c_str(), 1);
    const char* serverPath = std::getenv((std::string(pg::product::kEnvPrefix) + "MCP_SERVER").c_str());

    // ---- CLAIM: a socket's number, in a folder of its own ----------------------------------------------------------------
    {
        const std::string cdir = "/tmp/" + std::string(pg::product::kEnvPrefix) + "claim-" + std::to_string(getpid());
        mkdir(cdir.c_str(), 0700);
        // An instance whose host is stopped: it listens and never accepts, its queue full. A claim skips it at once.
        const std::string one = cdir + "/1.sock";
        const int stuck = pg::mcp::listenFresh(one);
        int fullErrno = 0;                               // the connect the full queue refused: its errno
        const std::vector<int> queued = fillQueue(one, fullErrno);
        std::atomic<bool> done{ false };
        int number = 0, fd = -1;
        std::string path;
        std::thread claimer([&] {
            fd = pg::mcp::claim(cdir, number, path);
            done.store(true);
        });
        for (int k = 0; k < 1000 && !done.load(); ++k)  // 10 s: a claim not blocked returns in microseconds
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        const bool atOnce = done.load();
        for (const int c : queued)
            close(c);
        if (stuck >= 0)
            close(stuck);                                // (a claim still waiting is let go)
        claimer.join();
        std::printf("claim beside a stuck instance: the full queue's connect gave %s (%d), queued %zu; the claim %s, number %d\n",
                    fullErrno == 0 ? "nothing (never full)" : std::strerror(fullErrno), fullErrno, queued.size(),
                    atOnce ? "at once" : "WAITED", number);
        // Only where a full queue says so (EAGAIN: Linux) can a stuck instance be told from one gone. macOS, as the
        // BSDs, refuses a connect to a full queue as one nobody listens on, blocking or not: a stuck instance reads as
        // gone there (as it always did), and nothing waits.
        if (fullErrno == EAGAIN || fullErrno == EWOULDBLOCK)
            P.eq("claim.stuck_skipped", stuck >= 0 && atOnce && number == 2 && fd >= 0 ? 1 : 0, 1);
        else
            probe::skip(P, "claim.stuck_skipped",
                        fullErrno == 0 ? "the stuck instance's queue never filled, so there is nothing to skip"
                                       : "this system refuses a connect to a full queue as it refuses one nobody listens on, "
                                         "so a stuck instance reads as gone here");
        {
            // No program the host starts holds one of ours: it would answer for the instance once that has gone.
            const auto own = [](int f) { return f >= 0 && (fcntl(f, F_GETFD, 0) & FD_CLOEXEC) != 0; };
            const int c = fd >= 0 ? pg::mcp::connectTo(path) : -1;
            const int accepted = c >= 0 ? pg::mcp::acceptOn(fd) : -1;
            int pair[2] = { -1, -1 };
            const bool paired = pg::mcp::socketPair(pair);
            P.eq("claim.close_on_exec", own(fd) && own(c) && own(accepted) && paired && own(pair[0]) && own(pair[1]) ? 1 : 0, 1);
            for (const int f : { c, accepted, pair[0], pair[1] })
                if (f >= 0)
                    close(f);
        }
        // Its socket removed by its own instance alone: one another bound in its place stays.
        const std::string mine = pg::mcp::pathIdentity(path);
        if (fd >= 0)
            close(fd);
        pg::mcp::removePath(path);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));   // past a coarse file clock's tick
        const int other = pg::mcp::listenFresh(path);
        pg::mcp::removeOwn(path, mine);
        struct stat st{};
        P.eq("claim.removes_own_alone", !mine.empty() && other >= 0 && lstat(path.c_str(), &st) == 0 ? 1 : 0, 1);
        if (other >= 0)
            close(other);
        // While a claim holds the folder's lock, a scan clears nothing (a socket bound, not yet listening, refuses as a
        // stale one does).
        {
            const pg::mcp::ClaimLock held(cdir, true);
            const pg::mcp::ClaimLock second(cdir, false);
            P.eq("claim.lock_one_at_a_time", held.held() && !second.held() ? 1 : 0, 1);
            P.eq("claim.scan_waits", pg::mcp::removeIfStale(cdir, path) || lstat(path.c_str(), &st) != 0 ? 0 : 1, 1);
        }
        P.eq("claim.scan_clears_stale", pg::mcp::removeIfStale(cdir, path) && lstat(path.c_str(), &st) != 0 ? 1 : 0, 1);
        juce::File(juce::String(cdir)).deleteRecursively();
    }

    // ---- LINK ------------------------------------------------------------------------------------------------------------
    auto a = std::make_unique<pg::Processor>();
    const pg::McpLink* link = a->mcpLink();
    P.eq("link.listening", link != nullptr && link->listening() ? 1 : 0, 1);
    struct stat st{};
    P.eq("link.private", stat(dir.c_str(), &st) == 0 && (st.st_mode & 0777) == 0700 && link != nullptr
                             && stat(link->socketPath().c_str(), &st) == 0 && (st.st_mode & 0777) == 0600 ? 1 : 0, 1);
    const juce::File folder(juce::String::fromUTF8(dir.c_str()));
    P.eq("link.cache", folder.getChildFile("tools.json").existsAsFile() && folder.getChildFile("guide.md").existsAsFile() ? 1 : 0, 1);
    const int fd = link != nullptr ? pg::mcp::connectTo(link->socketPath()) : -1;
    P.eq("link.connects", fd >= 0 ? 1 : 0, 1);
    pg::mcp::LineReader r(fd);
    std::printf("link: %s, fd %d\n", link != nullptr ? link->socketPath().c_str() : "-", fd);
    const juce::var info = ask(*a, r, 1, "info", {});
    std::printf("info: %s\n", line(info).substr(0, 200).c_str());
    const std::string first = std::string(kInstrument ? "Synth" : "Effect") + " 1";
    P.eq("names.first", link != nullptr && link->id() == "1" && link->name() == first
                            && juce::File(juce::String::fromUTF8(link->socketPath().c_str())).getFileName() == "1.sock" ? 1 : 0, 1);
    P.eq("link.info", info["result"]["id"].toString() == juce::String(link != nullptr ? link->id() : "") && info["result"]["name"].toString() == juce::String(first)
                          && info["result"]["plugin"].toString() == pg::product::kName
                          && info["result"]["kind"].toString() == pg::product::kKind ? 1 : 0, 1);
    {
        // A request whose handling throws (fminus/Failure.h's seam): answered in words, and the link lives.
        pg::failure::plant("request", pg::failure::Kind::runtime);
        const juce::var thrown = ask(*a, r, 90, "info", {});
        pg::failure::unplant();
        const juce::var again = ask(*a, r, 91, "info", {});
        std::printf("thrown: %s\n", line(thrown).substr(0, 200).c_str());
        P.eq("link.thrown_answered", static_cast<int>(thrown["id"]) == 90
                                         && thrown["error"].toString().toStdString()
                                                == "the plugin itself failed while answering: a planted failure; this is not a fault in "
                                                   "your program" ? 1 : 0, 1);
        P.eq("link.thrown_lives", static_cast<int>(again["id"]) == 91 && again["result"]["id"].toString() == juce::String("1") ? 1 : 0, 1);
    }
    const juce::var tools = ask(*a, r, 2, "tools", {})["result"];
    P.eq("link.tools", hasTool(tools, "write_file") && hasTool(tools, "run_program") && hasTool(tools, "view_panel")
                           && !hasTool(tools, "ask_user") && !hasTool(tools, "ask_planner") ? 1 : 0, 1);
    {
        // Each MCP description is the chat's first sentence (or paragraph); tools.json's size, and with the full ones.
        const juce::var full = pg::ChatAgent::toolDefinitions();
        juce::var whole = juce::JSON::parse(juce::JSON::toString(tools));
        bool leads = tools.size() > 0;
        if (const juce::Array<juce::var>* t = whole.getArray())
            for (const juce::var& tool : *t)
                if (const juce::Array<juce::var>* f = full.getArray())
                    for (const juce::var& d : *f)
                        if (d["name"] == tool["name"])
                        {
                            const juce::String lead = tool["description"].toString();
                            leads = leads && lead.isNotEmpty() && d["description"].toString().startsWith(lead)
                                 && (lead == d["description"].toString() || lead.endsWithChar('.'));
                            tool.getDynamicObject()->setProperty("description", d["description"]);
                        }
        const juce::int64 size = folder.getChildFile("tools.json").getSize();
        std::printf("tools.json: %lld bytes (with the chat's full descriptions: %d bytes)\n", static_cast<long long>(size),
                    juce::JSON::toString(whole, false).length());
        std::string each;
        if (const juce::Array<juce::var>* t = tools.getArray())
            for (const juce::var& tool : *t)
                each += " " + tool["name"].toString().toStdString() + " " + std::to_string(juce::JSON::toString(tool, false).length())
                      + " (" + std::to_string(juce::JSON::toString(tool["inputSchema"], false).length()) + ")";
        std::printf("tools.json by tool, bytes (its schema's):%s\n", each.c_str());
        P.eq("link.tools_short", leads ? 1 : 0, 1);
        // A setting described once: a goal's min keeps its words in set_checks and leaves them out in tune_dials; one
        // with a number in its words (hold_seconds: a default and a cap) keeps them in every copy.
        juce::var viewSound, setChecks, tuneDials;
        if (const juce::Array<juce::var>* t = tools.getArray())
            for (const juce::var& tool : *t)
            {
                const juce::String name = tool["name"].toString();
                if (name == "view_sound")
                    viewSound = tool;
                else if (name == "set_checks")
                    setChecks = tool;
                else if (name == "tune_dials")
                    tuneDials = tool;
            }
        P.eq("link.tools_described_once",
             viewSound["inputSchema"]["properties"]["hold_seconds"].hasProperty("description")
                     && tuneDials["inputSchema"]["properties"]["hold_seconds"].hasProperty("description")
                     && setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["hold_seconds"].hasProperty("description")
                     && !tuneDials["inputSchema"]["properties"]["goals"]["items"]["properties"]["min"].hasProperty("description")
                     && setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["min"].hasProperty("description")
                 ? 1 : 0, 1);
        // tune_dials' metric a plain string (the tool checks it: CALL), set_checks' the metrics' names.
        const juce::var tunedMetric = tuneDials["inputSchema"]["properties"]["goals"]["items"]["properties"]["metric"];
        const juce::var checkedMetric = setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["metric"];
        P.eq("link.tune_metric_string", tunedMetric["type"].toString() == "string" && !tunedMetric.hasProperty("enum")
                                            && checkedMetric["enum"].size() == static_cast<int>(pg::measure::metrics().size()) ? 1 : 0, 1);
        // read_file's part (from, lines, find, regex, and find's context, count and skip; find with no name searches every
        // file: nothing required) and edit_file's list, guard, files and find (edits, expected; files a list or a diff,
        // in place of name; find every match, its regex described once, read_file's words: nothing required).
        {
            juce::var readFile, editFile, trace;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                {
                    if (tool["name"].toString() == "read_file")
                        readFile = tool["inputSchema"];
                    else if (tool["name"].toString() == "edit_file")
                        editFile = tool["inputSchema"];
                    else if (tool["name"].toString() == "trace")
                        trace = tool["inputSchema"];
                }
            // trace's render settings, measure_output's, undescribed (lean).
            P.eq("link.trace_render", trace["properties"].hasProperty("dials") && trace["properties"].hasProperty("hold_seconds")
                                          && trace["properties"].hasProperty("notes") == kInstrument
                                          && !trace["properties"]["dials"].hasProperty("description") ? 1 : 0, 1);
            P.eq("link.file_tools", readFile["properties"].hasProperty("from") && readFile["properties"].hasProperty("lines")
                                        && readFile["properties"].hasProperty("find") && readFile["properties"]["regex"]["type"].toString() == "boolean"
                                        && readFile["properties"]["context"]["type"].toString() == "integer"
                                        && readFile["properties"]["count"]["type"].toString() == "boolean"
                                        && readFile["properties"]["skip"]["type"].toString() == "integer"
                                        && editFile["properties"]["find"]["type"].toString() == "string"
                                        && editFile["properties"]["regex"]["type"].toString() == "boolean"
                                        && !editFile["properties"]["regex"].hasProperty("description")
                                        && !readFile.hasProperty("required") && editFile["properties"].hasProperty("edits")
                                        && editFile["properties"].hasProperty("expected")
                                        && editFile["properties"]["files"]["anyOf"].size() == 2 && !editFile.hasProperty("required") ? 1 : 0, 1);
        }
        // set_checks' dials_from: where a check takes the dials it does not name (its three words, described), and on
        // each item its own (the three words) and its snapshot, as the listing gives them back; its mode (replace, merge,
        // remove); nothing required (without checks it lists them; an item's label defaults to its metric).
        const juce::var dialsFrom = setChecks["inputSchema"]["properties"]["dials_from"];
        const juce::var checksMode = setChecks["inputSchema"]["properties"]["mode"];
        P.eq("link.checks_dials_from", dialsFrom["enum"].size() == 3 && dialsFrom["enum"][1].toString() == "snapshot"
                                           && dialsFrom.hasProperty("description")
                                           && checksMode["enum"].size() == 3 && checksMode["enum"][1].toString() == "merge"
                                           && setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"].hasProperty("index")
                                           && setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["dials_from"]["enum"].size() == 3
                                           && setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"].hasProperty("snapshot")
                                           && !setChecks["inputSchema"]["properties"]["checks"]["items"].hasProperty("required")
                                           && !setChecks["inputSchema"].hasProperty("required") ? 1 : 0, 1);
        // The one-shot renders' dials_from (current or defaults): described on measure_output alone, in no check's
        // render settings (set_checks' own three words there) and not in tune_dials (it tunes from the dials as they are).
        {
            juce::var measureOutput, trace;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                {
                    if (tool["name"].toString() == "measure_output")
                        measureOutput = tool["inputSchema"]["properties"]["dials_from"];
                    else if (tool["name"].toString() == "trace")
                        trace = tool["inputSchema"]["properties"]["dials_from"];
                }
            const juce::var seen = viewSound["inputSchema"]["properties"]["dials_from"];
            const auto twoWords = [](const juce::var& p) {
                return p["enum"].size() == 2 && p["enum"][0].toString() == "current" && p["enum"][1].toString() == "defaults";
            };
            P.eq("link.render_dials_from", twoWords(measureOutput) && twoWords(seen) && twoWords(trace)
                                               && measureOutput.hasProperty("description") && !seen.hasProperty("description")
                                               && !trace.hasProperty("description")
                                               && !twoWords(setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["dials_from"])
                                               && !tuneDials["inputSchema"]["properties"].hasProperty("dials_from") ? 1 : 0, 1);
        }
        // The render settings' window: described on measure_output, the first that has it, and in view_sound, a check's
        // settings and tune_dials undescribed (dropRepeated: no number in its words); not trace's.
        {
            juce::var measureOutput, trace;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                {
                    if (tool["name"].toString() == "measure_output")
                        measureOutput = tool["inputSchema"]["properties"]["window"];
                    else if (tool["name"].toString() == "trace")
                        trace = tool["inputSchema"];
                }
            const juce::var seen = viewSound["inputSchema"]["properties"]["window"];
            const juce::var checked = setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["window"];
            const juce::var tuned = tuneDials["inputSchema"]["properties"]["window"];
            P.eq("link.render_window", measureOutput["type"].toString() == "object" && measureOutput.hasProperty("description")
                                           && seen["type"].toString() == "object" && !seen.hasProperty("description")
                                           && checked["type"].toString() == "object" && !checked.hasProperty("description")
                                           && tuned["type"].toString() == "object" && !tuned.hasProperty("description")
                                           && !trace["properties"].hasProperty("window") ? 1 : 0, 1);
            // measure_output's spectrum (its report's bands): its three widths, described, and on no other tool.
            juce::var spectrum;
            int elsewhere = 0;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                {
                    if (tool["name"].toString() == "measure_output")
                        spectrum = tool["inputSchema"]["properties"]["spectrum"];
                    else
                        elsewhere += tool["inputSchema"]["properties"].hasProperty("spectrum") ? 1 : 0;
                }
            const juce::Array<juce::var>* widths = spectrum["enum"].getArray();
            P.eq("link.spectrum", widths != nullptr && widths->size() == 3 && (*widths)[0].toString() == "octave"
                                      && (*widths)[1].toString() == "third" && (*widths)[2].toString() == "semitone"
                                      && spectrum.hasProperty("description") && elsewhere == 0 ? 1 : 0, 1);
            // An instrument's base_hz (off_order_db's): described on measure_output, undescribed in a check's settings and
            // tune_dials (dropRepeated), on no other tool; the effect's tools have none (its orders are its sine's).
            juce::var base;
            int bases = 0;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                {
                    if (tool["name"].toString() == "measure_output")
                        base = tool["inputSchema"]["properties"]["base_hz"];
                    bases += tool["inputSchema"]["properties"].hasProperty("base_hz") ? 1 : 0;
                }
            const juce::var checkedBase = setChecks["inputSchema"]["properties"]["checks"]["items"]["properties"]["base_hz"];
            const bool baseOk = kInstrument ? base["type"].toString() == "number" && base.hasProperty("description")
                                                  && checkedBase["type"].toString() == "number" && !checkedBase.hasProperty("description")
                                                  && !tuneDials["inputSchema"]["properties"]["base_hz"].hasProperty("description")
                                                  && !viewSound["inputSchema"]["properties"].hasProperty("base_hz") && bases == 2
                                            : bases == 0 && !checkedBase.isObject();
            P.eq("link.base_hz", baseOk ? 1 : 0, 1);
            // tune_dials' sweep (a list of numbers, its cap in its words; the first sentence names it) and compare's b_rate
            // (a number) and previous_run (in a's words), each on its own tool alone.
            juce::var compareProps;
            int sweeps = 0, rates = 0;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                {
                    if (tool["name"].toString() == "compare")
                        compareProps = tool["inputSchema"]["properties"];
                    sweeps += tool["inputSchema"]["properties"].hasProperty("sweep") ? 1 : 0;
                    rates += tool["inputSchema"]["properties"].hasProperty("b_rate") ? 1 : 0;
                }
            const juce::var sweep = tuneDials["inputSchema"]["properties"]["sweep"];
            P.eq("link.sweep", sweep["type"].toString() == "array" && sweep["items"]["type"].toString() == "number"
                                   && sweep["description"].toString().contains("32") && sweeps == 1
                                   && tuneDials["description"].toString().contains("or sweep one dial over values") ? 1 : 0, 1);
            P.eq("link.compare_rate", compareProps["b_rate"]["type"].toString() == "number" && rates == 1
                                          && compareProps["a"]["description"].toString().contains("previous_run") ? 1 : 0, 1);
        }
        // An instrument's render settings (its notes, velocity and wheels) in an instrument's tools only: measure_output
        // has them in the synth, and no tool of the effect's lists them.
        {
            std::vector<std::string> found;
            std::function<void(const juce::var&, const std::string&)> walk = [&](const juce::var& node, const std::string& at) {
                if (juce::DynamicObject* o = node.getDynamicObject())
                {
                    if (juce::DynamicObject* props = o->getProperty("properties").getDynamicObject())
                        for (const char* k : { "notes", "velocity", "modwheel", "pitchbend" })
                            if (props->hasProperty(k))
                                found.push_back(at + "." + k);
                    for (const auto& kv : o->getProperties())
                        walk(kv.value, at);
                }
                else if (const juce::Array<juce::var>* arr = node.getArray())
                    for (const juce::var& v : *arr)
                        walk(v, at);
            };
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                    walk(tool["inputSchema"], tool["name"].toString().toStdString());
            const auto listed = [&](const std::string& path) { return std::find(found.begin(), found.end(), path) != found.end(); };
            std::string all;
            for (const std::string& f : found)
                all += " " + f;
            std::printf("an instrument's settings in the tools:%s\n", all.empty() ? " none" : all.c_str());
            const bool own = kInstrument ? listed("measure_output.notes") && listed("measure_output.velocity")
                                               && listed("measure_output.modwheel") && listed("measure_output.pitchbend")
                                         : found.empty();
            P.eq("link.instrument_settings", own ? 1 : 0, 1);
        }
        // tools.json as the link writes it (pretty-printed, above) and on one line, for comparison: the budget is on what
        // the server sends Claude Desktop (kToolsBound, SERVER).
        std::printf("tools.json compact: %d bytes\n", juce::JSON::toString(tools, true).length());
        // edit_circuit and view_panel's schematic, as MCP has them: each description its first sentence, standing alone;
        // `name` described once (edit_file's words: "The file's name"), dropped from theirs
        juce::var editCircuit, viewPanel, editFile;
        if (const juce::Array<juce::var>* t = tools.getArray())
            for (const juce::var& tool : *t)
            {
                const juce::String name = tool["name"].toString();
                if (name == "edit_circuit")
                    editCircuit = tool;
                else if (name == "view_panel")
                    viewPanel = tool;
                else if (name == "edit_file")
                    editFile = tool;
            }
        const juce::String circuitLead = editCircuit["description"].toString();
        std::printf("edit_circuit: %s\nview_panel: %s\n", circuitLead.toRawUTF8(), viewPanel["description"].toString().toRawUTF8());
        P.eq("link.edit_circuit_lead", circuitLead == "Change a .cir netlist's parts and wires as the schematic editor does, one "
                                                      "command a line in ops, as one step the user can undo." ? 1 : 0, 1);
        P.eq("link.edit_circuit_schema", static_cast<int>(editCircuit["inputSchema"]["properties"]["ops"]["maxItems"]) == 64
                                             && editCircuit["inputSchema"]["properties"]["ops"].hasProperty("description")
                                             && !editCircuit["inputSchema"]["properties"]["name"].hasProperty("description")
                                             && editFile["inputSchema"]["properties"]["name"]["description"].toString() == "The file's name"
                                             && editCircuit["title"].toString() == "Edit a circuit"
                                             && !static_cast<bool>(editCircuit["annotations"]["readOnlyHint"]) ? 1 : 0, 1);
        P.eq("link.view_panel_schematic", viewPanel["description"].toString().contains("schematic")
                                              && viewPanel["description"].toString().endsWithChar('.')
                                              && !viewPanel["inputSchema"]["properties"]["name"].hasProperty("description")
                                              && viewPanel["inputSchema"]["properties"]["view"]["enum"].size() == 3 ? 1 : 0, 1);
    }
    const std::string guide = ask(*a, r, 3, "guide", object({ { "part", "start" } }))["result"].toString().toStdString();
    P.eq("link.guide", guide.rfind("WORKING FROM OUTSIDE THE PLUGIN", 0) == 0 ? 1 : 0, 1);
    // A 0.2.0 server asks for the guide with no part, and has no way to ask for the others: it gets all of it.
    const std::string unnamed = ask(*a, r, 10, "guide", {})["result"].toString().toStdString();
    P.eq("link.guide_unnamed_whole", unnamed == pg::ChatAgent::mcpGuide() && unnamed != guide ? 1 : 0, 1);

    // ---- GUIDE -----------------------------------------------------------------------------------------------------------
    std::string interfacePart, debuggingPart;
    {
        int id = 100;
        const auto part = [&](const std::string& name) { return ask(*a, r, id++, "guide", object({ { "part", juce::String(name) } })); };
        const auto text = [&](const std::string& name) { return part(name)["result"].toString().toStdString(); };
        const std::string all = text("all");
        // all: the system prompt but the lines of How you work only the plugin's own chat needs, which end it, under
        // their heading (the two together the prompt's text).
        const std::string chatOnly = pg::ChatAgent::chatOnlyLines();
        P.eq("guide.all", all.rfind("WORKING FROM OUTSIDE THE PLUGIN", 0) == 0 && has(all, pg::ChatAgent::guidePrompt())
                              && !chatOnly.empty() && all.size() > chatOnly.size()
                              && all.compare(all.size() - chatOnly.size(), chatOnly.size(), chatOnly) == 0
                              && has(all, std::string("\n") + pg::mcp::guide::kChatOnly + "\n")
                              && pg::ChatAgent::guidePrompt().size() + chatOnly.size() == pg::ChatAgent::systemPrompt().size() ? 1 : 0, 1);
        {
            // start: none of those five lines (the chat's <plugin_state>, planner, web search, ask_user, markdown).
            int lines = 0, kept = 0;
            for (std::size_t p = 0; p < chatOnly.size();)
            {
                const std::size_t eol = chatOnly.find('\n', p);
                kept += has(guide, chatOnly.substr(p, std::min<std::size_t>(80, eol - p))) ? 1 : 0;
                ++lines;
                p = eol == std::string::npos ? chatOnly.size() : eol + 1;
            }
            P.eq("guide.start_chat_only", lines == 5 && kept == 0 ? 1 : 0, 1);
        }
        {
            // start: host.fm in short, no <host_file>: every field of its module on its line, and where it is whole.
            const std::string src(pg::Patch::hostSource());
            const std::size_t open = src.find('{', src.find("module Host")), close = src.find("};", open);
            std::vector<std::string> fields;
            std::string word;
            for (const char ch : src.substr(open + 1, close - open - 1) + " ")
                if (std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '_')
                    word += ch;
                else
                {
                    if (!word.empty() && word != "float" && word != "int" && word != "bool")
                        fields.push_back(word);
                    word.clear();
                }
            const std::size_t at = guide.find("\nmodule Host { ");
            const std::string line = at == std::string::npos ? std::string() : guide.substr(at + 1, guide.find('\n', at + 1) - at - 1);
            bool named = fields.size() >= 16;
            for (const std::string& f : fields)
                named = named && (has(line, " " + f + ";") || has(line, " " + f + ","));
            std::printf("host.fm in start: %s\n", line.c_str());
            P.eq("guide.start_host", named && !has(guide, "<host_file") && has(guide, "part \"library:host.fm\"")
                                         && has(guide, "declare `Host* host;`") ? 1 : 0, 1);
            // library:host.fm (and :code): host.fm whole, as THE HOST quotes it in the prompt.
            const std::string whole = "<host_file name=\"host.fm\">\n" + src + "</host_file>\n";
            P.eq("guide.host_file", text("library:host.fm") == whole && text("library:host.fm:code") == whole
                                        && has(pg::ChatAgent::systemPrompt(), whole) ? 1 : 0, 1);
        }
        P.eq("guide.start", has(guide, "\nFMINUS, THE LANGUAGE\n") && has(guide, "\nDSP PRACTICE IN THIS PLUGIN\n")
                                && has(guide, "\nCHECKING YOUR WORK\n") && has(guide, "\nTHE OTHER PARTS OF THIS GUIDE\n")
                                && has(guide, "<tool name=\"write_file\" part=\"start\">") && has(guide, "\"library:<file>:code\"")
                                && !has(guide, "\nTHE INTERFACE: panel.gui\n") && !has(guide, "<library_file")
                                && !has(guide, "\nBUILDING A LARGE PROGRAM\n") && !has(guide, "\nTHREADS: parallel for")
                                && !has(guide, "<tool name=\"trace\"") && has(guide, "- \"debugging\": ")
                                && guide == text("start") ? 1 : 0, 1);
        // The server's target rule, as its instructions and list_instances give it: never `instance` on every call.
        P.eq("guide.start_target", has(guide, "A call without `instance` goes to the target, the instance the user chose in the plugin")
                                       && !has(guide, "every tool takes `instance`") ? 1 : 0, 1);
        std::printf("guide: start %zu bytes (about %zu tokens); all %zu bytes (about %zu tokens)\n", guide.size(), guide.size() / 4,
                    all.size(), all.size() / 4);
        // The first MCP wave's budget, and the circuits part's line in the list of parts.
        P.le("guide.start_tokens", static_cast<double>(guide.size() / 4), kInstrument ? 9200.0 : 8100.0);
        const std::string large = text("large-program");
        interfacePart = text("interface");
        const std::string library = text("library"), examples = text("examples"), projects = text("projects");
        const std::string debugging = text("debugging"), circuits = text("circuits");
        debuggingPart = debugging;
        std::printf("guide parts: large-program %zu, interface %zu, library %zu, debugging %zu, examples %zu, projects %zu, "
                    "circuits %zu bytes\n", large.size(), interfacePart.size(), library.size(), debugging.size(), examples.size(),
                    projects.size(), circuits.size());
        for (const auto& [name, body] : { std::pair<const char*, const std::string*>{ "start", &guide }, { "large-program", &large },
                                          { "interface", &interfacePart }, { "library", &library }, { "debugging", &debugging },
                                          { "examples", &examples }, { "projects", &projects }, { "circuits", &circuits } })
            juce::File(juce::String(probe::outPath(std::string("plugin.mcp.guide.") + name + ".md"))).replaceWithText(juce::String::fromUTF8(body->c_str()));
        juce::File(juce::String(probe::outPath("plugin.mcp.tools.json"))).replaceWithText(juce::JSON::toString(tools, false));
        P.eq("guide.large_program", large.rfind("BUILDING A LARGE PROGRAM\n", 0) == 0 && has(large, "\nTHREADS: parallel for")
                                        && has(large, "\nA PROGRAM BUILT FROM THE LIBRARY")
                                        && has(large, "<example_program") && !has(large, "\nTHE INTERFACE: panel.gui\n") ? 1 : 0, 1);
        P.eq("guide.interface", interfacePart.rfind("THE INTERFACE: panel.gui\n", 0) == 0 && has(interfacePart, "<tool name=\"view_panel\"")
                                    && !has(interfacePart, "<library_file") ? 1 : 0, 1);
        int listed = 0;
        for (const pg::LibraryFile& f : pg::kLibrary)
            listed += has(library, std::string("\n- ") + f.name + " (" + f.category + "): " + f.summary + "\n") ? 1 : 0;
        P.eq("guide.library", library.rfind("THE LIBRARY\n", 0) == 0 && has(library, "<tool name=\"add_library_file\"")
                                  && !has(library, "<library_file") && listed == static_cast<int>(std::size(pg::kLibrary)) ? 1 : 0, 1);
        P.eq("guide.debugging", debugging.rfind(std::string(pg::mcp::guide::kDebugging) + "\n", 0) == 0
                                    && has(debugging, "<tool name=\"listen\" part=\"debugging\">") && has(debugging, "<tool name=\"capture\"")
                                    && has(debugging, "<tool name=\"trace\"") && has(debugging, "<tool name=\"compare\"")
                                    && !has(debugging, "<tool name=\"get_status\"") && !has(debugging, "<library_file") ? 1 : 0, 1);
        P.eq("guide.examples", examples.rfind("THIS PLUGIN'S EXAMPLES", 0) == 0 && has(examples, "<example title=") ? 1 : 0, 1);
        P.eq("guide.projects", projects.rfind("RANDOM AND PROJECTS\n", 0) == 0 && has(projects, "<tool name=\"projects\" part=\"projects\">")
                                   && !has(projects, "<tool name=\"get_status\"") && !has(projects, pg::mcp::guide::kCircuits) ? 1 : 0, 1);
        P.eq("guide.circuits", circuits.rfind(std::string(pg::mcp::guide::kCircuits) + "\n", 0) == 0 && has(circuits, "pedal.tick(x)")
                                   && has(circuits, "screamer.cir") && !has(circuits, "<library_file") ? 1 : 0, 1);
        // the schematic: THE SCHEMATIC in the part, and edit_circuit's notes (kFaces puts them there), nowhere else
        P.eq("guide.circuits_schematic", has(circuits, "\nTHE SCHEMATIC\n") && has(circuits, "connect <end> <end>")
                                             && has(circuits, "<tool name=\"edit_circuit\" part=\"circuits\">")
                                             && !has(guide, "<tool name=\"edit_circuit\"") && !has(guide, "\nTHE SCHEMATIC\n") ? 1 : 0, 1);
        P.eq("guide.start_names_circuits", has(guide, "- \"circuits\": ") && !has(guide, pg::mcp::guide::kCircuits) ? 1 : 0, 1);
        {
            // The cheat sheet: its own part, in "all" (before the chat's own lines), in no other part; start names it.
            const std::string cheat = text("cheatsheet");
            int files = 0;
            for (const pg::LibraryFile& f : pg::kLibrary)
                files += has(cheat, std::string("\n  ") + f.name + " ") ? 1 : 0;
            const std::string kind = kInstrument ? "bool process(float* restrict left, float* restrict right, int n)"
                                                 : "void process(float* restrict left, float* restrict right, int n)";
            std::printf("guide part cheatsheet: %zu bytes (about %zu tokens)\n", cheat.size(), cheat.size() / 4);
            juce::File(juce::String(probe::outPath("plugin.mcp.guide.cheatsheet.md"))).replaceWithText(juce::String::fromUTF8(cheat.c_str()));
            P.eq("guide.cheatsheet", cheat.rfind(std::string(pg::mcp::guide::kCheatSheet) + "\n", 0) == 0 && has(cheat, kind)
                                         && has(cheat, "\nFMINUS\n") && has(cheat, "0.0577622650f") && has(cheat, "in a double")
                                         && files == static_cast<int>(std::size(pg::kLibrary)) && !has(cheat, pg::mcp::guide::kChatOnly)
                                         && all.find(cheat.substr(0, 200)) < all.find(std::string("\n") + pg::mcp::guide::kChatOnly + "\n")
                                         && cheat.size() / 4 < 3000 ? 1 : 0, 1);
            P.eq("guide.cheatsheet_alone", has(guide, "- \"cheatsheet\": ") && !has(guide, pg::mcp::guide::kCheatSheet)
                                               && !has(large, pg::mcp::guide::kCheatSheet) && !has(debugging, pg::mcp::guide::kCheatSheet)
                                               && !has(circuits, pg::mcp::guide::kCheatSheet) && !has(projects, pg::mcp::guide::kCheatSheet)
                                               && !has(pg::ChatAgent::systemPrompt(), pg::mcp::guide::kCheatSheet) ? 1 : 0, 1);
            // DSP PRACTICE (start) names the slow-state pitfall.
            P.eq("guide.slow_state", has(guide, "\n- Slow state (a temperature, a long fade) in a double: ") ? 1 : 0, 1);
            // An older plugin's guide.md, from before the cheat sheet: no such part.
            const std::string whole = pg::ChatAgent::mcpGuide();
            const std::size_t from = whole.find(std::string("\n") + pg::mcp::guide::kCheatSheet + "\n");
            const std::size_t to = whole.find(std::string("\n") + pg::mcp::guide::kChatOnly + "\n");
            std::string older = whole;
            if (from != std::string::npos && to != std::string::npos && to > from)
                older.erase(from, to - from);
            bool foundCheat = true, foundCircuits = false;
            pg::mcp::guide::part(older, "cheatsheet", {}, foundCheat);
            const std::string olderCircuits = pg::mcp::guide::part(older, "circuits", {}, foundCircuits);
            P.eq("guide.cheatsheet_older", from != std::string::npos && to != std::string::npos && !foundCheat && foundCircuits
                                               && olderCircuits == circuits ? 1 : 0, 1);
        }
        {
            // An older plugin's guide.md, from before the circuits: it cuts as it did, and has no circuits part.
            const std::string whole = pg::ChatAgent::mcpGuide();
            const std::size_t from = whole.find(std::string("\n") + pg::mcp::guide::kCircuits + "\n");
            const std::size_t to = whole.find(std::string("\n") + pg::mcp::guide::kNotes, from == std::string::npos ? 0 : from);
            std::string older = whole;
            if (from != std::string::npos && to != std::string::npos)
                older.erase(from, to - from);
            bool foundProjects = false, foundLibrary = false, foundCircuits = true;
            const std::string olderProjects = pg::mcp::guide::part(older, "projects", {}, foundProjects);
            const std::string olderLibrary = pg::mcp::guide::part(older, "library", {}, foundLibrary);
            pg::mcp::guide::part(older, "circuits", {}, foundCircuits);
            P.eq("guide.older_cuts", from != std::string::npos && to != std::string::npos && foundProjects && foundLibrary
                                         && olderProjects == projects && olderLibrary == library && !foundCircuits ? 1 : 0, 1);
        }
        const pg::LibraryFile& lib = pg::kLibrary[0];
        const std::string header = text(std::string("library:") + lib.name);
        const std::string firstLine = std::string(lib.source).substr(0, std::string(lib.source).find('\n'));
        P.eq("guide.library_file", header.rfind(std::string("<library_file name=\"") + lib.name + "\"", 0) == 0 && has(header, firstLine)
                                       && header.size() < std::string(lib.source).size() ? 1 : 0, 1);
        const pg::Draft before = a->editorPort().draft();
        const std::string code = text(std::string("library:") + lib.name + ":code");
        a->poll();
        const pg::Draft after = a->editorPort().draft();
        P.eq("guide.library_code", has(code, lib.source) && before.files.size() == after.files.size() && before.files == after.files ? 1 : 0, 1);
        const juce::var unknown = part("nonsense"), noFile = part("library:nosuch.fm");
        std::printf("unknown part: %s\nno such library file: %s\n", unknown["error"].toString().toRawUTF8(),
                    noFile["error"].toString().toRawUTF8());
        P.eq("guide.unknown", unknown.hasProperty("error") && unknown["error"].toString().contains("\"interface\"")
                                  && unknown["error"].toString().contains("\"library:host.fm\"")
                                  && noFile["error"].toString().contains("\"library:host.fm\"") ? 1 : 0, 1);
    }

    // ---- CALL ------------------------------------------------------------------------------------------------------------
    const std::string text = program();
    juce::var res = ask(*a, r, 4, "call", object({ { "name", "write_file" },
                                                   { "arguments", object({ { "name", "program.fm" }, { "content", juce::String(text) } }) } }))["result"];
    std::printf("write_file: %s\n", firstText(res).c_str());
    P.eq("call.write", !static_cast<bool>(res["isError"]) && a->editorPort().draft().files.front().text == text ? 1 : 0, 1);
    {
        const pg::ChatState cs = a->chatAgent().chatState();
        int notes = 0;
        for (const pg::ChatEntry& e : cs.entries)
            notes += e.kind == pg::ChatEntry::Kind::note && e.text.find("Claude Desktop") != std::string::npos ? 1 : 0;
        P.eq("call.noted_once", notes, 1);
    }
    res = ask(*a, r, 5, "call", object({ { "name", "run_program" }, { "arguments", juce::var(new juce::DynamicObject()) } }))["result"];
    std::printf("run_program: %s\n", firstText(res).substr(0, 120).c_str());
    a->settle();
    P.eq("call.run", !static_cast<bool>(res["isError"]) && a->editorPort().status().ok && a->editorPort().running().front().text == text ? 1 : 0, 1);
    {
        // A dial set and read back at once, before the message thread has applied it: the value set (a measurement
        // right after set_dial renders it).
        pg::ChatAgent& agent = a->chatAgent();
        const pg::ChatAgent::McpResult set = agent.mcpCall("set_dial", object({ { "name", "level" }, { "value", 0.25 } }));
        const pg::ChatAgent::McpResult status = agent.mcpCall("get_status", juce::var(new juce::DynamicObject()));
        const std::string said = firstText(object({ { "content", status.content } }));
        std::printf("dial now: %s\n", said.substr(said.find("level"), 60).c_str());
        P.eq("call.dial_now", !set.isError && said.find("now 0.25") != std::string::npos ? 1 : 0, 1);
        a->poll();
    }
    res = ask(*a, r, 6, "call", object({ { "name", "read_file" }, { "arguments", object({ { "name", "program.fm" } }) } }))["result"];
    // The file whole after a line of its count and version.
    {
        const std::string read = firstText(res);
        const std::size_t eol = read.find('\n');
        std::printf("read_file's first line: %s\n", read.substr(0, eol).c_str());
        P.eq("call.read", eol != std::string::npos && read.rfind("program.fm: ", 0) == 0 && read.find(", version ") < eol
                              && read.substr(eol + 1) == text ? 1 : 0, 1);
    }
    res = ask(*a, r, 7, "call", object({ { "name", "view_panel" }, { "arguments", juce::var(new juce::DynamicObject()) } }))["result"];
    bool png = false;
    if (const juce::Array<juce::var>* c = res["content"].getArray())
        for (const juce::var& b : *c)
            png = png || (b["type"].toString() == "image" && b["mimeType"].toString() == "image/png" && b["data"].toString().startsWith("iVBOR"));
    P.eq("call.picture", png ? 1 : 0, 1);
    std::printf("view_panel: %s\n", firstText(res).c_str());
    if (const std::string noGpu = probe::noGpuPictures(); noGpu.empty())
        P.eq("call.picture_gpu", has(firstText(res), "Drawn by the GPU as the user's screen draws it") ? 1 : 0, 1);
    else   // Linux: SoftRaster's picture, saying why
        P.eq("call.picture_gpu", has(firstText(res), "Drawn without the GPU (" + noGpu + ")") ? 1 : 0, 1);
    res = ask(*a, r, 10, "call", object({ { "name", "view_panel" }, { "arguments", juce::Array<juce::var>() } }))["result"];
    P.eq("call.array_is_none", res["content"].size() == 2 && !static_cast<bool>(res["isError"]) ? 1 : 0, 1);
    res = ask(*a, r, 8, "call", object({ { "name", "no_such_tool" }, { "arguments", juce::var(new juce::DynamicObject()) } }))["result"];
    P.eq("call.unknown", static_cast<bool>(res["isError"]) ? 1 : 0, 1);
    res = ask(*a, r, 9, "call", object({ { "name", "ask_user" }, { "arguments", juce::var(new juce::DynamicObject()) } }))["result"];
    P.eq("call.chat_only", static_cast<bool>(res["isError"]) ? 1 : 0, 1);
    {
        // tune_dials' metric is a plain string in its schema: one that is no metric is refused, naming this plugin's.
        juce::Array<juce::var> goals;
        goals.add(object({ { "metric", "loudness" }, { "max", 1.0 } }));
        res = ask(*a, r, 11, "call", object({ { "name", "tune_dials" },
                                              { "arguments", object({ { "tune", juce::Array<juce::var>{ "level" } }, { "goals", goals } }) } }))["result"];
        const std::string said = firstText(res);
        std::printf("tune_dials, metric loudness: %s\n", said.c_str());
        bool named = !pg::measure::metrics().empty();
        for (const pg::measure::MetricInfo& m : pg::measure::metrics())
            named = named && has(said, m.name);
        P.eq("call.tune_metric_refused", static_cast<bool>(res["isError"]) && has(said, "no metric 'loudness'") && named ? 1 : 0, 1);
    }
    // run_function's args in 100 brackets.
    juce::var nest = 1;
    for (int k = 0; k < 100; ++k)
        nest = juce::Array<juce::var>{ nest };
    const juce::var nestedCall = object({ { "name", "run_function" }, { "arguments", object({ { "name", "f" }, { "args", nest } }) } });
    {
        const juce::var refused = ask(*a, r, 12, "call", nestedCall);
        std::printf("nested: %s\n", line(refused).c_str());
        P.eq("call.nested_answered", static_cast<int>(refused["id"]) == 12 && has(refused["error"].toString().toStdString(), "nested too deeply") ? 1 : 0, 1);
    }
    close(fd);

    // ---- WAVE: calls side by side, cancel, the time limit, pictures that fit ---------------------------------------------
    {
        Wire w(*a, link != nullptr ? pg::mcp::connectTo(link->socketPath()) : -1);
        const auto call = [](const char* name, const juce::var& arguments) { return object({ { "name", name }, { "arguments", arguments } }); };
        const juce::var none(new juce::DynamicObject());
        w.send(200, "call", call("write_file", object({ { "name", "program.fm" }, { "content", juce::String(slowProgram()) } })));
        w.wait(200, 20000);
        P.eq("wave.level_before", dialNow(*a, "0.25") ? 1 : 0, 1);

        // A tune running; get_status and info answered meanwhile; then the tune cancelled: its dial as it was.
        w.send(201, "call", tuneCall(60.0));
        const bool tuning = waitActivity(*a, "Tuning", 20000);
        w.send(202, "call", call("get_status", none));
        w.send(203, "info", none);
        const juce::var status = w.wait(202, 10000), info2 = w.wait(203, 10000);
        P.eq("live.beside_a_call", tuning && w.position(201) < 0 && !static_cast<bool>(status["result"]["isError"])
                                       && has(firstText(status["result"]), "Dials:") && info2["result"]["name"].toString() == juce::String(first) ? 1 : 0, 1);
        // What the plugin shows meanwhile: the tune acting on it now (the read beside it, ended, is not what it shows).
        const pg::DesktopState acting = a->editorPort().desktop();
        P.eq("indicator.running", tuning && acting.running && acting.doing == "Tune the dials" && acting.ago < 60.0 ? 1 : 0, 1);
        w.send(204, "cancel", object({ { "id", 201 } }));
        const juce::var cancelled = w.wait(204, 5000);
        // Another call's cancel right after the tune's (a listen's, as a connection closing sends them): the tune
        // still knows it was cancelled itself.
        a->chatAgent().mcpCancel(987654321);
        const juce::var tuned = w.wait(201, 30000);
        std::printf("cancelled tune: %s\n", firstText(tuned["result"]).c_str());
        waitIdle(*a, 10000);
        P.eq("cancel.answered", static_cast<bool>(cancelled["result"]["cancelled"]) ? 1 : 0, 1);
        const pg::DesktopState ended = a->editorPort().desktop();
        P.eq("indicator.ended", !ended.running && ended.doing == "Tune the dials" && ended.ago >= 0.0 && ended.ago < 60.0 ? 1 : 0, 1);
        P.eq("cancel.dials_kept", has(firstText(tuned["result"]), "Claude Desktop stopped this call") && dialNow(*a, "0.25") ? 1 : 0, 1);

        // A call waiting behind a running one, cancelled: answered at once, never run.
        w.send(205, "call", tuneCall(60.0));
        waitActivity(*a, "Tuning", 20000);
        w.send(206, "call", call("set_dial", object({ { "name", "level" }, { "value", 0.9 } })));
        w.send(207, "cancel", object({ { "id", 206 } }));
        const juce::var dropped = w.wait(206, 5000);
        P.eq("cancel.waiting", static_cast<bool>(dropped["result"]["isError"]) && has(firstText(dropped["result"]), "before it started")
                                   && w.position(205) < 0 ? 1 : 0, 1);
        w.send(208, "cancel", object({ { "id", 205 } }));
        w.wait(205, 30000);
        waitIdle(*a, 10000);
        P.eq("cancel.never_ran", dialNow(*a, "0.25") ? 1 : 0, 1);
        P.eq("live.whole_lines", w.lines > 0 && w.whole == w.lines ? 1 : 0, 1);

        // A time limit of a second: the search stops there, with the best so far (applied: no cancel). A busy machine may
        // not finish the first render in it: tried again with twice the time, eight seconds at most.
        std::string said;
        int id = 209;
        for (double limit = 1.0; limit <= 8.0 && !has(said, "the best so far"); limit *= 2.0, id += 1000)
        {
            w.send(id, "call", tuneCall(limit));
            said = firstText(w.wait(id, 60000)["result"]);
            std::printf("tune with a limit of %.0f s: %s\n", limit, said.c_str());
            waitIdle(*a, 10000);
        }
        P.eq("tune.time_limit", has(said, "stopped at the time limit: the best so far")
                                    && (has(said, "found before the time limit") ? !dialNow(*a, "0.25") : dialNow(*a, "0.25")) ? 1 : 0, 1);
        a->chatAgent().mcpCall("set_dial", object({ { "name", "level" }, { "value", 0.25 } }));
        a->poll();

        // Pictures that fit a tool's result, the text saying what was sent; detail "high": whole.
        w.send(210, "call", call("view_panel", object({ { "view", "window" } })));
        const Picture window = pictureOf(w.wait(210, 30000)["result"]);
        w.send(211, "call", call("view_panel", object({ { "view", "window" }, { "detail", "high" } })));
        const Picture high = pictureOf(w.wait(211, 30000)["result"]);
        w.send(212, "call", call("view_sound", none));
        const Picture sound = pictureOf(w.wait(212, 60000)["result"]);
        std::printf("pictures: the window %zu characters (%s; whole %zu, %s), the sound %zu (%s)\n", window.chars, window.type.c_str(),
                    high.chars, high.type.c_str(), sound.chars, sound.type.c_str());
        std::printf("the window's text: %s", window.text.c_str());
        P.eq("picture.window_fits", window.chars > 0 && window.chars <= 100000
                                        && (high.chars <= 100000 || has(window.text, "sent smaller")) ? 1 : 0, 1);
        P.eq("picture.whole", high.type == "image/png" && high.chars >= window.chars && has(high.text, "sent whole") ? 1 : 0, 1);
        P.eq("picture.sound_fits", sound.chars > 0 && sound.chars <= 100000 ? 1 : 0, 1);
        w.send(213, "call", call("write_file", object({ { "name", "program.fm" }, { "content", juce::String(text) } })));
        w.wait(213, 20000);
        close(w.fd);
    }

    // ---- CROSSING: a large request while a large reply waits to be read -------------------------------------------------
    {
        Wire w(*a, link != nullptr ? pg::mcp::connectTo(link->socketPath()) : -1);
        w.send(300, "guide", object({ { "part", "start" } }));
        const std::string big = line(object({ { "id", 301 }, { "method", "call" },
                                              { "params", object({ { "name", "no_such_tool" },
                                                                   { "arguments", object({ { "padding", juce::String::repeatedString("x", 512 * 1024) } }) } }) } }))
                              + "\n";
        const bool through = writeWithin(w.fd, big, 5000);
        const juce::var start = w.wait(300, 10000), refused = w.wait(301, 10000);
        std::printf("crossing: the request %s, the guide's reply %zu bytes, the call's %s\n", through ? "went through" : "STUCK",
                    start["result"].toString().toStdString().size(), firstText(refused["result"]).substr(0, 60).c_str());
        P.eq("link.crossing", through && start["result"].toString().toStdString() == guide && static_cast<bool>(refused["result"]["isError"])
                                  && w.lines == 2 && w.whole == 2 ? 1 : 0, 1);
        close(w.fd);
    }

    // ---- SERVER ----------------------------------------------------------------------------------------------------------
    P.eq("server.built", serverPath != nullptr && juce::File(serverPath).existsAsFile() ? 1 : 0, 1);
    Server s;
    const bool started = serverPath != nullptr && s.start(serverPath);
    P.eq("server.starts", started ? 1 : 0, 1);
    if (started)
    {
        juce::var rep = s.request({ a.get() }, "initialize", object({ { "protocolVersion", "2025-06-18" }, { "capabilities", juce::var(new juce::DynamicObject()) },
                                                                    { "clientInfo", object({ { "name", "probe" }, { "version", "1" } }) } }));
        std::printf("initialize: %s\n", line(rep["result"]["serverInfo"]).c_str());
        P.eq("server.initialize", rep["result"]["protocolVersion"].toString() == "2025-06-18" && static_cast<bool>(rep["result"]["capabilities"]["tools"]["listChanged"])
                                      && rep["result"]["capabilities"].hasProperty("prompts")
                                      && rep["result"]["instructions"].toString().contains("playground_guide")
                                      && rep["result"]["instructions"].toString().contains("never ask them about tools")
                                      && rep["result"]["instructions"].toString().contains("or its track's or its project's, in the user's words") ? 1 : 0, 1);
        const int listId = s.post("tools/list", {});
        rep = s.wait({ a.get() }, listId);
        const juce::var list = rep["result"]["tools"];
        {
            // The budget: the reply as Claude Desktop receives it, its line's bytes (kToolsBound).
            const std::size_t wire = s.bytes[listId];
            std::string each;
            if (const juce::Array<juce::var>* t = list.getArray())
                for (const juce::var& tool : *t)
                    each += " " + tool["name"].toString().toStdString() + " " + std::to_string(juce::JSON::toString(tool, true).length());
            std::printf("tools/list by tool, bytes on one line:%s\n", each.c_str());
            std::printf("tools/list over stdio (%s): %zu bytes; slack: %lld bytes under %zu\n", pg::product::kName, wire,
                        static_cast<long long>(kToolsBound) - static_cast<long long>(wire), kToolsBound);
            P.le("server.tools_bytes", static_cast<double>(wire > 0 ? wire : kToolsBound + 1), static_cast<double>(kToolsBound));
        }
        bool instanceArg = true;
        int pluginTools = 0;
        if (const juce::Array<juce::var>* t = list.getArray())
            for (const juce::var& tool : *t)
                if (tool["name"].toString() != "list_instances" && tool["name"].toString() != "playground_guide"
                    && tool["name"].toString() != "gui_sandbox")   // the server's own (plugin.sandbox)
                {
                    // `instance` on each, its words short (the instructions and list_instances say how to name one
                    // and what the target is) and on the first of the plugin's tools alone (dropRepeated's rule, as
                    // the server runs it over the whole list)
                    const juce::var instance = tool["inputSchema"]["properties"]["instance"];
                    instanceArg = instanceArg && instance["type"].toString() == "string"
                               && (pluginTools == 0 ? instance["description"].toString()
                                                          == juce::String(kInstrument ? "Which synth" : "Which effect") + " (else the target)"
                                                    : !instance.hasProperty("description"));
                    ++pluginTools;
                }
        std::printf("tools/list: %d of the plugin's, %d bytes in all\n", pluginTools, juce::JSON::toString(list, false).length());
        P.eq("server.tools", hasTool(list, "list_instances") && hasTool(list, "playground_guide") && hasTool(list, "gui_sandbox") && hasTool(list, "write_file")
                                 && !hasTool(list, "ask_user") && pluginTools == tools.size() && instanceArg ? 1 : 0, 1);
        {
            juce::var measure, write, del, trace, capture;
            bool titled = true, lean = true;
            if (const juce::Array<juce::var>* t = list.getArray())
                for (const juce::var& tool : *t)
                {
                    titled = titled && tool["title"].toString().isNotEmpty() && tool["title"].toString() != tool["name"].toString();
                    // the annotations: no title (the tool's own), a read-only tool no destructiveHint, never openWorld,
                    // a writing tool no readOnlyHint (false is MCP's default)
                    const juce::var hints = tool["annotations"];
                    lean = lean && !hints.hasProperty("title") && hints.hasProperty("openWorldHint") && !static_cast<bool>(hints["openWorldHint"])
                        && (static_cast<bool>(hints["readOnlyHint"]) ? !hints.hasProperty("destructiveHint") : hints.hasProperty("destructiveHint"))
                        && (static_cast<bool>(hints["readOnlyHint"]) || !hints.hasProperty("readOnlyHint"));
                    if (tool["name"].toString() == "measure_output")
                        measure = tool;
                    if (tool["name"].toString() == "write_file")
                        write = tool;
                    if (tool["name"].toString() == "delete_file")
                        del = tool;
                    if (tool["name"].toString() == "trace")
                        trace = tool;
                    if (tool["name"].toString() == "capture")
                        capture = tool;
                }
            P.eq("server.titles", titled && measure["title"].toString() == "Measure the sound"
                                      && static_cast<bool>(measure["annotations"]["readOnlyHint"]) && !static_cast<bool>(write["annotations"]["readOnlyHint"]) ? 1 : 0, 1);
            P.eq("server.annotations", lean && !static_cast<bool>(write["annotations"]["destructiveHint"])
                                           && static_cast<bool>(del["annotations"]["destructiveHint"]) ? 1 : 0, 1);
            // trace writes files when asked (its export), adding them and never replacing one: not read-only, not
            // destructive.
            P.eq("server.trace_writes", trace.isObject() && !trace["annotations"].hasProperty("readOnlyHint")
                                            && trace["annotations"].hasProperty("destructiveHint")
                                            && !static_cast<bool>(trace["annotations"]["destructiveHint"]) ? 1 : 0, 1);
            // capture changes what plays (an arm takes the program's own code, a restart compiles it again and cuts
            // what sounds) and lets the take kept go (a new arm, forget): not read-only, destructive.
            P.eq("server.capture_writes", capture.isObject() && !capture["annotations"].hasProperty("readOnlyHint")
                                              && static_cast<bool>(capture["annotations"]["destructiveHint"]) ? 1 : 0, 1);
        }
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "list_instances" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        std::printf("list_instances: %s", firstText(rep["result"]).c_str());
        P.eq("server.lists", firstText(rep["result"]).find(first) != std::string::npos ? 1 : 0, 1);
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        std::printf("get_status: %s\n", firstText(rep["result"]).substr(0, 160).c_str());
        P.eq("server.routes", !static_cast<bool>(rep["result"]["isError"]) && !firstText(rep["result"]).empty() ? 1 : 0, 1);
        // Arguments that are an array: none given.
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "get_status" }, { "arguments", juce::Array<juce::var>() } }));
        P.eq("server.array_is_none", !static_cast<bool>(rep["result"]["isError"]) && has(firstText(rep["result"]), "Dials:") ? 1 : 0, 1);
        // Arguments nested past the link's limit: answered as an error well before the call's deadline (200 s; a tenth
        // of it is waited here).
        rep = s.wait({ a.get() }, s.post("tools/call", nestedCall), 20000);
        std::printf("nested arguments: %s\n", firstText(rep["result"]).c_str());
        P.eq("server.nested_answered", static_cast<bool>(rep["result"]["isError"]) && has(firstText(rep["result"]), "nested too deeply") ? 1 : 0, 1);
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        P.eq("server.nested_next", !static_cast<bool>(rep["result"]["isError"]) && has(firstText(rep["result"]), "Dials:") ? 1 : 0, 1);
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "playground_guide" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        P.eq("server.guide", firstText(rep["result"]) == guide ? 1 : 0, 1);
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "playground_guide" }, { "arguments", object({ { "part", "interface" } }) } }));
        P.eq("server.guide_part", firstText(rep["result"]) == interfacePart ? 1 : 0, 1);
        // The debugging part names the headless renderer beside the server, with its path (Main.cpp's rendererNote).
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "playground_guide" }, { "arguments", object({ { "part", "debugging" } }) } }));
        {
            const std::string said = firstText(rep["result"]);
#if defined(_WIN32)
            const juce::String exe = ".exe";     // as Main.cpp's rendererNote names it
#else
            const juce::String exe;
#endif
            const std::string renderer = juce::File(juce::String::fromUTF8(serverPath)).getSiblingFile(juce::String(pg::product::kName) + "Render" + exe)
                                             .getFullPathName().toStdString();
            P.eq("server.guide_renderer", said.rfind(debuggingPart, 0) == 0 && has(said, "\n\nTHE RENDERER\n")
                                              && has(said, "(" + renderer + "), renders and measures") ? 1 : 0, 1);
        }
        P.eq("server.connected", a->editorPort().desktopConnected() && a->editorPort().desktopName() == first ? 1 : 0, 1);
        rep = s.request({ a.get() }, "prompts/list", {});
        bool fixListed = false;
        if (const juce::Array<juce::var>* ps = rep["result"]["prompts"].getArray())
            for (const juce::var& pr : *ps)
                fixListed = fixListed || (pr["name"].toString() == "fix_what_i_hear" && pr["title"].toString() == "Fix what I hear");
        P.eq("server.prompts", rep["result"]["prompts"].size() == 4 && rep["result"]["prompts"][0]["title"].toString().isNotEmpty() && fixListed ? 1 : 0, 1);
        rep = s.request({ a.get() }, "prompts/get", object({ { "name", "make_a_sound" }, { "arguments", object({ { "sound", "a warm pad" } }) } }));
        P.eq("server.prompt_filled", rep["result"]["messages"][0]["content"]["text"].toString().contains("a warm pad") ? 1 : 0, 1);
        {
            rep = s.request({ a.get() }, "prompts/get", object({ { "name", "fix_what_i_hear" },
                                                               { "arguments", object({ { "what", "a click on fast notes" }, { "when", "in the chorus" } }) } }));
            const std::string asked = rep["result"]["messages"][0]["content"]["text"].toString().toStdString();
            const std::size_t mark = asked.find("(What the plugin reports now:)");
            const std::string words = asked.substr(0, mark);
            bool namesTool = false;
            if (const juce::Array<juce::var>* t = tools.getArray())
                for (const juce::var& tool : *t)
                    namesTool = namesTool || has(words, tool["name"].toString().toStdString());
            std::printf("fix_what_i_hear:\n%s\n", asked.substr(0, 1200).c_str());
            P.eq("server.prompt_fix", has(words, "a click on fast notes") && has(words, "in the chorus") && !namesTool && !has(words, "_")
                                          && mark != std::string::npos && has(asked.substr(mark), "Dials:") ? 1 : 0, 1);
            rep = s.request({ a.get() }, "prompts/get", object({ { "name", "improve_the_sound" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
            P.eq("server.prompt_state", rep["result"]["messages"][0]["content"]["text"].toString().contains("in my song")
                                            && rep["result"]["messages"][0]["content"]["text"].toString().contains("(What the plugin reports now:)") ? 1 : 0, 1);
        }

        // ---- DEADLINE: a server whose calls may take 1.5 s ------------------------------------------------------------
        {
            const std::string var2 = std::string(pg::product::kEnvPrefix) + "MCP_DEADLINE_MS";
            setenv(var2.c_str(), "1500", 1);
            Server d;
            const bool dstarted = d.start(serverPath);
            unsetenv(var2.c_str());
            if (dstarted)
            {
                const std::vector<pg::Processor*> ps{ a.get() };
                rep = d.request(ps, "initialize", object({ { "protocolVersion", "2025-11-25" }, { "capabilities", juce::var(new juce::DynamicObject()) },
                                                          { "clientInfo", object({ { "name", "probe" }, { "version", "1" } }) } }));
                P.eq("server.protocol_2025_11_25", rep["result"]["protocolVersion"].toString() == "2025-11-25" ? 1 : 0, 1);
                d.request(ps, "tools/call", object({ { "name", "write_file" },
                                                    { "arguments", object({ { "name", "program.fm" }, { "content", juce::String(slowProgram()) } }) } }));
                const auto t0 = std::chrono::steady_clock::now();
                const int tuneId = d.post("tools/call", tuneCall(60.0));
                waitActivity(*a, "Tuning", 20000);
                const juce::var listed = d.request(ps, "tools/call", object({ { "name", "list_instances" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
                const juce::var statusNow = d.request(ps, "tools/call", object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
                const bool beside = d.early.count(tuneId) == 0 && has(firstText(listed["result"]), first) && has(firstText(statusNow["result"]), "Dials:");
                const juce::var late = d.wait(ps, tuneId, 30000);
                const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                std::printf("past the deadline (%.1f s): %s\n", secs, firstText(late["result"]).c_str());
                const std::vector<int> after = d.drain(ps, 1500);
                waitIdle(*a, 10000);
                P.eq("deadline.beside", beside ? 1 : 0, 1);
                P.eq("deadline.answered", static_cast<bool>(late["result"]["isError"]) && has(firstText(late["result"]), "Still running")
                                              && secs < 10.0 ? 1 : 0, 1);
                P.eq("deadline.once", std::count(after.begin(), after.end(), tuneId) == 0 ? 1 : 0, 1);
                P.eq("deadline.dials_kept", dialNow(*a, "0.25") ? 1 : 0, 1);
                rep = d.request(ps, "tools/call", object({ { "name", "write_file" },
                                                          { "arguments", object({ { "name", "program.fm" }, { "content", juce::String(text) } }) } }));
                P.eq("deadline.still_reached", !static_cast<bool>(rep["result"]["isError"]) && a->editorPort().draft().files.front().text == text ? 1 : 0, 1);
                P.eq("deadline.whole_lines", d.lines > 0 && d.whole == d.lines ? 1 : 0, 1);
                d.stop();
            }
        }

        // ---- STUCK: an instance that never reads ---------------------------------------------------------------------
        {
            // A folder of its own, with one "instance": a socket nobody accepts on (it takes 8 KB, then nothing).
            const std::string stuckDir = dir + "-stuck";
            mkdir(stuckDir.c_str(), 0700);
            const int deaf = pg::mcp::listenAt(stuckDir + "/1.sock");
            const std::string var2 = std::string(pg::product::kEnvPrefix) + "MCP_DEADLINE_MS";
            setenv(var.c_str(), stuckDir.c_str(), 1);
            setenv(var2.c_str(), "1500", 1);
            Server k;
            const bool kstarted = deaf >= 0 && k.start(serverPath);
            setenv(var.c_str(), dir.c_str(), 1);
            unsetenv(var2.c_str());
            if (kstarted)
            {
                k.request({}, "initialize", object({ { "protocolVersion", "2025-11-25" } }));
                const int callId = k.post("tools/call", object({ { "name", "write_file" },
                                                                 { "arguments", object({ { "name", "big.fm" },
                                                                                       { "content", juce::String::repeatedString("x", 256 * 1024) } }) } }));
                const juce::var pong = k.wait({}, k.post("ping", juce::var(new juce::DynamicObject())), 5000);
                const bool answered = pong.hasProperty("result");
                const juce::var late = answered ? k.wait({}, callId, 10000) : juce::var();
                std::printf("stuck instance: ping %s; the call: %s\n", answered ? "answered" : "NOT answered",
                            firstText(late["result"]).substr(0, 80).c_str());
                P.eq("stuck.ping_answered", answered ? 1 : 0, 1);
                P.eq("stuck.call_deadline", static_cast<bool>(late["result"]["isError"]) && has(firstText(late["result"]), "Still running") ? 1 : 0, 1);
                if (!answered)
                    k.kill();
                k.stop();
            }
            if (deaf >= 0)
                close(deaf);

            // Its queue full when a server looks for it: passed over for now, and everything else answered.
            const int full = pg::mcp::listenAt(stuckDir + "/1.sock");
            int fullErrno = 0;
            const std::vector<int> queued = fillQueue(stuckDir + "/1.sock", fullErrno);
            setenv(var.c_str(), stuckDir.c_str(), 1);
            Server q;
            const bool qstarted = full >= 0 && q.start(serverPath);
            if (fullErrno != EAGAIN && fullErrno != EWOULDBLOCK)
                probe::skip(P, "stuck.full_passed_over", "this system refuses a connect to a full queue (claim.stuck_skipped)");
            else if (qstarted)
            {
                q.request({}, "initialize", object({ { "protocolVersion", "2025-11-25" } }));
                const juce::var listed = q.wait({}, q.post("tools/list", {}), 5000);
                const juce::var pong = q.wait({}, q.post("ping", juce::var(new juce::DynamicObject())), 5000);
                P.eq("stuck.full_passed_over", hasTool(listed["result"]["tools"], "gui_sandbox") && pong.hasProperty("result")
                                                   && pg::mcp::pathExists(stuckDir + "/1.sock") ? 1 : 0, 1);
            }
            q.kill();
            q.stop();
            for (const int c : queued)
                close(c);
            if (full >= 0)
                close(full);

            // Its number another's while its old connection stays open (a program its host started holds it): the calls
            // go to the new one.
            const int before = pg::mcp::listenAt(stuckDir + "/1.sock");
            setenv(var2.c_str(), "8000", 1);
            Server n;
            const bool nstarted = before >= 0 && n.start(serverPath);
            setenv(var.c_str(), dir.c_str(), 1);
            unsetenv(var2.c_str());
            if (nstarted)
            {
                n.request({}, "initialize", object({ { "protocolVersion", "2025-11-25" } }));
                const juce::var status = object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } });
                const int one = n.post("tools/call", status);
                const int held = answerCall(before, "the first", 5000);
                const std::string said = firstText(n.wait({}, one, 5000)["result"]);
                close(before);
                std::this_thread::sleep_for(std::chrono::milliseconds(20));   // past a coarse file clock's tick
                const int after = pg::mcp::listenAt(stuckDir + "/1.sock");
                const int two = n.post("tools/call", status);
                const int taken = answerCall(after, "the second", 5000);
                const std::string then = firstText(n.wait({}, two, 10000)["result"]);
                std::printf("a number taken again: %s, then %s\n", said.c_str(), then.c_str());
                P.eq("stuck.number_taken_again", said == "the first" && then == "the second" ? 1 : 0, 1);
                n.stop();
                for (const int f : { held, taken, after })
                    if (f >= 0)
                        close(f);
            }
            juce::File(juce::String::fromUTF8(stuckDir.c_str())).deleteRecursively();
        }

        // ---- MATCH: a second instance, on a track, with a project ---------------------------------------------------
        auto b = std::make_unique<pg::Processor>();
        const std::string second = std::string(kInstrument ? "Synth" : "Effect") + " 2";
        P.eq("names.second", b->mcpLink() != nullptr && b->mcpLink()->name() == second ? 1 : 0, 1);
        juce::AudioProcessor::TrackProperties track;
        track.name = "Bass Line";
        b->updateTrackProperties(track);
        {
            std::string why;
            pg::SavedVersion saved;
            b->editorPort().saveVersion("Moog Bass", saved, why);
        }
        const auto writeTo = [&](const char* instance, const char* file) {
            return s.request({ a.get(), b.get() }, "tools/call",
                             object({ { "name", "write_file" },
                                      { "arguments", object({ { "name", file }, { "content", "// a file\n" }, { "instance", instance } }) } }))["result"];
        };
        const auto hasFile = [](pg::Processor& p, const char* file) {
            for (const pg::SourceFile& f : p.editorPort().draft().files)
                if (f.name == file)
                    return true;
            return false;
        };
        juce::var res2 = writeTo(second.c_str(), "byname.fm");
        P.eq("match.name", !static_cast<bool>(res2["isError"]) && hasFile(*b, "byname.fm") && !hasFile(*a, "byname.fm") ? 1 : 0, 1);
        res2 = writeTo("2", "bynumber.fm");
        P.eq("match.number", hasFile(*b, "bynumber.fm") ? 1 : 0, 1);
        res2 = writeTo("bass line", "bytrack.fm");
        P.eq("match.track", hasFile(*b, "bytrack.fm") ? 1 : 0, 1);
        res2 = writeTo("the moog one", "byproject.fm");
        std::printf("by project: %s\n", firstText(res2).substr(0, 200).c_str());
        P.eq("match.project_part", hasFile(*b, "byproject.fm") || hasFile(*b, "byproject.fm") ? 1 : 0, 1);
        {
            // A number's name no open instance has ("3", "Synth 3", "Bass (Synth 3)") reaches none, even one on a track
            // whose name holds that digit; a track named in another script is matched case aside, and by its words.
            const pg::Draft aBefore = a->editorPort().draft();
            juce::AudioProcessor::TrackProperties inst;
            inst.name = "Inst 3";
            a->updateTrackProperties(inst);
            const std::string kind = kInstrument ? "Synth" : "Effect";
            const juce::var bare = writeTo("3", "gone_bare.fm");
            const juce::var named = writeTo((kind + " 3").c_str(), "gone_named.fm");
            const juce::var listed = writeTo(("Bass (" + kind + " 3)").c_str(), "gone_listed.fm");
            std::printf("a number no instance has: %s\n", firstText(named).substr(0, 120).c_str());
            bool none = true;
            for (const char* f : { "gone_bare.fm", "gone_named.fm", "gone_listed.fm" })
                none = none && !hasFile(*a, f) && !hasFile(*b, f);
            P.eq("match.gone_number_refused", none && static_cast<bool>(bare["isError"]) && static_cast<bool>(named["isError"])
                                                  && static_cast<bool>(listed["isError"]) && has(firstText(named), "matches") ? 1 : 0, 1);
            inst.name = juce::String::fromUTF8("\xd0\x91\xd0\xb0\xd1\x81");          // "Бас"
            a->updateTrackProperties(inst);
            const auto writeUtf8 = [&](const char* instance, const char* file) {   // `instance` as UTF-8, as JSON carries it
                return s.request({ a.get(), b.get() }, "tools/call",
                                 object({ { "name", "write_file" },
                                          { "arguments", object({ { "name", file }, { "content", "// a file\n" },
                                                                  { "instance", juce::String::fromUTF8(instance) } }) } }))["result"];
            };
            const juce::var lowered = writeUtf8("\xd0\xb1\xd0\xb0\xd1\x81", "script_case.fm");       // "бас"
            const juce::var worded = writeUtf8("the \xd0\x91\xd0\xb0\xd1\x81 track", "script_words.fm");
            std::printf("a track in another script: %s\n", firstText(lowered).substr(0, 120).c_str());
            P.eq("match.any_script", hasFile(*a, "script_case.fm") && hasFile(*a, "script_words.fm") && !hasFile(*b, "script_case.fm") ? 1 : 0, 1);
            inst.name = {};
            a->updateTrackProperties(inst);
            a->editorPort().setDraft(aBefore);
            a->poll();
        }
        res2 = writeTo("the drums", "nowhere.fm");
        std::printf("no match: %s\n", firstText(res2).c_str());
        P.eq("match.none_asks", static_cast<bool>(res2["isError"]) && firstText(res2).find("Ask the user") != std::string::npos
                                    && firstText(res2).find("Bass Line") != std::string::npos ? 1 : 0, 1);
        rep = s.request({ a.get(), b.get() }, "tools/call", object({ { "name", "list_instances" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        std::printf("list_instances: %s", firstText(rep["result"]).c_str());
        P.eq("server.lists_two", firstText(rep["result"]).rfind(std::string("2 ") + (kInstrument ? "synths" : "effects") + " are open", 0) == 0
                                     && firstText(rep["result"]).find("Moog Bass") != std::string::npos ? 1 : 0, 1);
        {
            // A server just started, two open and none named: it asks which.
            Server fresh;
            if (serverPath != nullptr && fresh.start(serverPath))
            {
                // A client of 2025-03-26, which knows no tool's own title: each title in the annotations too.
                fresh.request({ a.get(), b.get() }, "initialize", object({ { "protocolVersion", "2025-03-26" } }));
                const juce::var r2 = fresh.request({ a.get(), b.get() }, "tools/call", object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } }))["result"];
                std::printf("several open: %s\n", firstText(r2).c_str());
                P.eq("match.several_ask", static_cast<bool>(r2["isError"]) && firstText(r2).find("Ask the user which one") != std::string::npos ? 1 : 0, 1);
                const juce::var older = fresh.request({ a.get(), b.get() }, "tools/list", {})["result"]["tools"];
                bool titles = older.size() > 3;
                if (const juce::Array<juce::var>* t = older.getArray())
                    for (const juce::var& tool : *t)
                        titles = titles && tool["annotations"]["title"].toString() == tool["title"].toString() && tool["title"].toString().isNotEmpty();
                P.eq("server.older_client_titles", titles ? 1 : 0, 1);
                // 2025-03-26's batches: each request answered, as one array once all are in (a notification has none,
                // an element that is no object an invalid request); JSON that is no request, an invalid request.
                {
                    const auto lineOf = [&](const std::string& request) {
                        const std::string l = request + "\n";
                        [[maybe_unused]] const ssize_t wrote = write(fresh.in, l.data(), l.size());
                        std::string got;
                        for (int k = 0; k < 500; ++k)
                        {
                            got.clear();
                            if (fresh.reader->next(got, 10) > 0 && !got.empty())
                                if (const juce::var v = juce::JSON::parse(juce::String::fromUTF8(got.c_str())); !v.hasProperty("method"))
                                    return v;                // (a notification read past)
                            a->poll();
                            b->poll();
                        }
                        return juce::var();
                    };
                    const juce::var answers = lineOf("[{\"jsonrpc\":\"2.0\",\"id\":\"b1\",\"method\":\"ping\"},"
                                                     "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"},"
                                                     "{\"jsonrpc\":\"2.0\",\"id\":\"b2\",\"method\":\"no/such\"},5]");
                    std::printf("a batch: %s\n", juce::JSON::toString(answers, true).toRawUTF8());
                    bool pinged = false, unknown = false, invalid = false;
                    if (const juce::Array<juce::var>* got = answers.getArray())
                        for (const juce::var& x : *got)
                        {
                            pinged = pinged || (x["id"].toString() == "b1" && x.hasProperty("result"));
                            unknown = unknown || (x["id"].toString() == "b2" && static_cast<int>(x["error"]["code"]) == -32601);
                            invalid = invalid || (x["id"].isVoid() && static_cast<int>(x["error"]["code"]) == -32600);
                        }
                    P.eq("server.batch", answers.isArray() && answers.size() == 3 && pinged && unknown && invalid ? 1 : 0, 1);
                    const juce::var number = lineOf("5");
                    P.eq("server.not_a_request", static_cast<int>(number["error"]["code"]) == -32600 ? 1 : 0, 1);
                    const juce::var nested = lineOf("[[]]");
                    P.eq("server.batch_of_array", nested.size() == 1 && static_cast<int>(nested[0]["error"]["code"]) == -32600 ? 1 : 0, 1);
                    // Lines JUCE's parser refuses, JSON as a client may write it or nested without end: each answered by
                    // its request's id (the request's own, not one deeper in it), saying why, a batch's by each of its ids.
                    const auto refusedCall = [&](const char* key, const std::string& id, const std::string& argument, const char* why) {
                        const juce::var v = lineOf("{\"params\":{\"id\":0,\"name\":\"read_file\",\"arguments\":{" + argument + "}},\"id\":" + id
                                                   + ",\"jsonrpc\":\"2.0\",\"method\":\"tools/call\"}");
                        const std::string said = v["error"]["message"].toString().toStdString();
                        std::printf("%s: %s\n", key, line(v).c_str());
                        P.eq(key, line(v["id"]) == id && static_cast<int>(v["error"]["code"]) == -32700 && has(said, why) ? 1 : 0, 1);
                    };
                    refusedCall("server.refused_nul", "901", "\"find\":\"a\\u0000b\"", "a NUL");
                    refusedCall("server.refused_half_pair", "\"nine\"", "\"find\":\"\\ud83d\\ude00 \\ud83d\"", "half of a surrogate pair");
                    refusedCall("server.refused_empty_key", "903", "\"\":1", "an empty key");
                    refusedCall("server.refused_deep", "904", "\"find\":" + std::string(200000, '[') + std::string(200000, ']'), "nested too deeply");
                    std::string names;                           // more different ones than a line may hold (text/Json.h)
                    for (std::size_t k = 0; k <= pg::json::kMaxNames; ++k)
                        names += (k == 0 ? "\"m" : ",\"m") + std::to_string(k) + "\":0";
                    refusedCall("server.refused_wide", "909", names, "too many values");
                    const juce::var cut = lineOf("{\"id\":908,\"method\":\"ping\",\"params\":{");   // no JSON: where, as the parser says
                    P.eq("server.refused_cut", static_cast<int>(cut["id"]) == 908 && static_cast<int>(cut["error"]["code"]) == -32700
                                                   && has(cut["error"]["message"].toString().toStdString(), "Parse error: 1:") ? 1 : 0, 1);
                    const juce::var two = lineOf("[{\"id\":905,\"method\":\"ping\"},{\"method\":\"notifications/initialized\"},"
                                                 "{\"id\":\"b906\",\"method\":\"ping\",\"params\":{\"id\":1,\"x\":\"\\u0000\"}}]");
                    P.eq("server.refused_batch", two.size() == 2 && static_cast<int>(two[0]["id"]) == 905 && two[1]["id"].toString() == "b906"
                                                     && has(two[0]["error"]["message"].toString().toStdString(), "a NUL")
                                                     && two[1].hasProperty("error") ? 1 : 0, 1);
                    const juce::var after = lineOf("{\"id\":907,\"method\":\"ping\"}");
                    P.eq("server.refused_next", static_cast<int>(after["id"]) == 907 && after.hasProperty("result") ? 1 : 0, 1);
                }
                fresh.stop();
            }
        }

        // ---- TARGET: Claude Desktop's target, the user's choice in a plugin (Use with Claude Desktop) ---------------
        const std::string bid = b->mcpLink() != nullptr ? b->mcpLink()->id() : "2";
        const auto untilBoth = [&](const std::function<bool()>& ok) {
            for (int k = 0; k < 400 && !ok(); ++k)
            {
                a->poll();
                b->poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            return ok();
        };
        const auto writeNone = [&](const char* file) {
            return s.request({ a.get(), b.get() }, "tools/call",
                             object({ { "name", "write_file" }, { "arguments", object({ { "name", file }, { "content", "// a file\n" } }) } }))["result"];
        };
        const auto listed = [&] {
            return firstText(s.request({ a.get(), b.get() }, "tools/call",
                                       object({ { "name", "list_instances" }, { "arguments", juce::var(new juce::DynamicObject()) } }))["result"]);
        };
        {
            // Two open, none chosen: refused, never guessed (this server's calls went to the second just before).
            juce::var t = writeNone("unaimed.fm");
            std::printf("none chosen: %s\n", firstText(t).c_str());
            P.eq("target.ambiguous_refused", static_cast<bool>(t["isError"]) && has(firstText(t), "chosen none") && has(firstText(t), first)
                                                 && has(firstText(t), second) && has(firstText(t), "Use with Claude Desktop")
                                                 && !hasFile(*a, "unaimed.fm") && !hasFile(*b, "unaimed.fm") ? 1 : 0, 1);
            P.eq("target.listed_none", has(listed(), "None is the target") ? 1 : 0, 1);
            // The user chooses the second in its plugin: calls without `instance` go there; one naming the first, there.
            b->editorPort().chooseDesktop(bid, true);
            t = writeNone("aimed.fm");
            P.eq("target.chosen", !static_cast<bool>(t["isError"]) && hasFile(*b, "aimed.fm") && !hasFile(*a, "aimed.fm") ? 1 : 0, 1);
            const std::string l = listed();
            std::printf("list_instances, one chosen: %s", l.c_str());
            P.eq("target.listed", has(l, second + " on the track \"Bass Line\"") && has(l, "(the target, which the user chose)")
                                      && has(l, "Calls without `instance` go to the target") ? 1 : 0, 1);
            t = writeTo("1", "named.fm");
            P.eq("target.named_wins", hasFile(*a, "named.fm") && !hasFile(*b, "named.fm") ? 1 : 0, 1);
            // Each plugin shows it: the second the target, chosen; the first another's, the second's name, both open.
            const bool seen = untilBoth([&] { return a->editorPort().desktop().targetName == second; });
            const pg::DesktopState ad = a->editorPort().desktop(), bd = b->editorPort().desktop();
            std::printf("first sees: target %d, chosen %d, target's name %s, others %zu; second: target %d, chosen %d\n", ad.target ? 1 : 0,
                        ad.chosen ? 1 : 0, ad.targetName.c_str(), ad.others.size(), bd.target ? 1 : 0, bd.chosen ? 1 : 0);
            P.eq("target.shown", seen && bd.target && bd.chosen && bd.targetName.empty() && !ad.target && !ad.chosen && ad.connected
                                     && ad.others.size() == 1 && ad.others[0].target && ad.others[0].track == "Bass Line"
                                     && ad.others[0].project == "Moog Bass" && bd.others.size() == 1 && bd.others[0].name == first
                                     && !bd.others[0].target ? 1 : 0, 1);
            // The first chosen in its own plugin: the choice moves (one target, never two).
            a->editorPort().chooseDesktop(a->mcpLink()->id(), true);
            t = writeNone("moved.fm");
            const bool moved = untilBoth([&] { return !b->editorPort().desktop().target && b->editorPort().desktop().targetName == first; });
            P.eq("target.moved", hasFile(*a, "moved.fm") && !hasFile(*b, "moved.fm") && moved && a->editorPort().desktop().chosen ? 1 : 0, 1);
            // The second chosen from the first's list of the others.
            a->editorPort().chooseDesktop(bid, true);
            t = writeNone("from_list.fm");
            P.eq("target.from_others", hasFile(*b, "from_list.fm") && !hasFile(*a, "from_list.fm") ? 1 : 0, 1);
            // Cleared: none chosen, two open, refused again.
            b->editorPort().chooseDesktop(bid, false);
            t = writeNone("cleared.fm");
            P.eq("target.cleared", static_cast<bool>(t["isError"]) && !hasFile(*a, "cleared.fm") && !hasFile(*b, "cleared.fm")
                                       && !b->editorPort().desktop().chosen ? 1 : 0, 1);
            // A choice naming the first by a token that is not its card's (the choice of one gone, whose number the first
            // took again): none, so refused, and list_instances says none is the target.
            const std::string aid = a->mcpLink()->id();
            const std::optional<pg::mcp::target::Card> aCard = pg::mcp::target::readCard(dir, aid);
            const std::string staleToken = "00000000feedface";
            const bool staleWritten = pg::mcp::target::writeTarget(dir, { aid, staleToken });
            t = writeNone("stale.fm");
            P.eq("target.stale_token", staleWritten && aCard && aCard->token != staleToken && pg::mcp::target::chosen(dir).empty()
                                           && static_cast<bool>(t["isError"]) && has(firstText(t), "chosen none")
                                           && !hasFile(*a, "stale.fm") && !hasFile(*b, "stale.fm")
                                           && has(listed(), "None is the target") ? 1 : 0, 1);
            pg::mcp::target::clearTarget(dir);
            // A choice that cannot be written (the folder read-only for a moment): not shown as made.
            chmod(dir.c_str(), 0500);
            a->editorPort().chooseDesktop(aid, true);
            const bool shownUnwritten = a->editorPort().desktop().chosen;
            chmod(dir.c_str(), 0700);
            P.eq("target.write_failed", !shownUnwritten && !folder.getChildFile(pg::mcp::target::kTargetFile).exists() ? 1 : 0, 1);
            // A socket nothing listens on (its instance crashed) beside its card: the server, refused, removes both and
            // lists neither.
            const int crashed = pg::mcp::listenAt(dir + "/9.sock");
            if (crashed >= 0)
                close(crashed);                          // its file stays, refusing
            const bool ghostWritten = pg::mcp::target::writeCard(dir, { "0123456789abcdef", "9", "Ghost", "", "", pg::mcp::processId() });
            const std::string afterCrash = listed();
            P.eq("target.refused_removed", crashed >= 0 && ghostWritten && !has(afterCrash, "Ghost")
                                               && afterCrash.rfind(std::string("2 ") + (kInstrument ? "synths" : "effects") + " are open", 0) == 0
                                               && !pg::mcp::pathExists(dir + "/9.sock") && !folder.getChildFile("9.json").exists() ? 1 : 0, 1);
        }
        {
            // In a folder of its own: a card whose process is gone (a crash) is not listed, nor chosen, though its socket
            // is there; the same card with a live process is.
            const std::string ghostDir = dir + "-ghost";
            mkdir(ghostDir.c_str(), 0700);
            const int listening = pg::mcp::listenAt(ghostDir + "/9.sock");
            const pid_t gone = fork();
            if (gone == 0)
                _exit(0);
            int status = 0;
            const bool reaped = gone > 0 && waitpid(gone, &status, 0) == gone;
            pg::mcp::target::Card ghost{ "0123456789abcdef", "9", "Ghost", "", "", static_cast<int>(gone) };
            const bool written = pg::mcp::target::writeCard(ghostDir, ghost) && pg::mcp::target::writeTarget(ghostDir, { "9", ghost.token });
            const bool hidden = pg::mcp::target::cards(ghostDir).empty() && pg::mcp::target::chosen(ghostDir).empty();
            ghost.pid = pg::mcp::processId();
            pg::mcp::target::writeCard(ghostDir, ghost);
            const bool alive = pg::mcp::target::cards(ghostDir).size() == 1 && pg::mcp::target::chosen(ghostDir) == "9";
            P.eq("target.dead_pid", listening >= 0 && reaped && written && hidden && alive ? 1 : 0, 1);
            if (listening >= 0)
                close(listening);
            juce::File(juce::String::fromUTF8(ghostDir.c_str())).deleteRecursively();
        }
        {
            // In a folder of its own: target.json rewritten while a thread looks for it, never missing.
            const std::string atomicDir = dir + "-atomic";
            mkdir(atomicDir.c_str(), 0700);
            bool written = pg::mcp::target::writeTarget(atomicDir, { "1", "aaaaaaaaaaaaaaaa" });
            std::atomic<bool> stop{ false };
            std::atomic<int> looks{ 0 }, missing{ 0 };
            std::thread looker([&] {
                const std::string path = atomicDir + "/" + pg::mcp::target::kTargetFile;
                while (!stop.load())
                {
                    missing += pg::mcp::pathExists(path) ? 0 : 1;
                    ++looks;
                }
            });
            for (int k = 0; k < 300; ++k)
                written = pg::mcp::target::writeTarget(atomicDir, { std::to_string(k % 9 + 1), "aaaaaaaaaaaaaaaa" }) && written;
            stop.store(true);
            looker.join();
            std::printf("target.json rewritten 300 times: %d looks, %d found none\n", looks.load(), missing.load());
            P.eq("target.atomic", written && looks.load() > 0 && missing.load() == 0 ? 1 : 0, 1);
            bool cut = true;
            {
                const probe::FullDisk full(10);
                cut = pg::mcp::target::writeTarget(atomicDir, { "5", "bbbbbbbbbbbbbbbb" });
            }
            const pg::mcp::target::Choice still = pg::mcp::target::readTarget(atomicDir);
            P.eq("target.full_disk_kept", !cut && still.token == "aaaaaaaaaaaaaaaa" ? 1 : 0, 1);
            juce::File(juce::String::fromUTF8(atomicDir.c_str())).deleteRecursively();
        }

        // ---- RENAME: the user's name for an instance --------------------------------------------------------------------
        {
            // The host's view of the session: told when its state changed (a rename), as for a panel dial.
            struct Told final : juce::AudioProcessorListener
            {
                int changed = 0;
                void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
                void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& d) override { changed += d.nonParameterStateChanged ? 1 : 0; }
            };
            Told told;
            b->addListener(&told);
            std::string why;
            const bool renamed = b->editorPort().setDesktopName("  Bass ", why);
            const int toldOnce = told.changed;
            const bool again = b->editorPort().setDesktopName("Bass", why);
            std::string refusedWhy;
            const bool refusedOne = b->editorPort().setDesktopName(first, refusedWhy);
            b->removeListener(&told);
            P.eq("rename.host_told", toldOnce == 1 && again && !refusedOne && told.changed == 1 ? 1 : 0, 1);
            const pg::DesktopState bd = b->editorPort().desktop();
            P.eq("rename.named", renamed && b->mcpLink()->name() == "Bass" && bd.name == "Bass" && bd.number == second ? 1 : 0, 1);
            // Claude Desktop reaches it by its name, and still by its number and its number's name.
            writeTo("bass", "by_new_name.fm");
            writeTo("2", "by_number_still.fm");
            writeTo(second.c_str(), "by_number_name_still.fm");
            P.eq("rename.reached", hasFile(*b, "by_new_name.fm") && hasFile(*b, "by_number_still.fm") && hasFile(*b, "by_number_name_still.fm")
                                       && !hasFile(*a, "by_new_name.fm") ? 1 : 0, 1);
            // As list_instances writes it, and by words naming its number: "moog synth 2" ties on "moog" with the first
            // (its track "Moog Line" for now) but for the "2".
            {
                juce::AudioProcessor::TrackProperties moog;
                moog.name = "Moog Line";
                a->updateTrackProperties(moog);
                const juce::var described = writeTo(("Bass (" + second + ")").c_str(), "as_listed.fm");
                const juce::var worded = writeTo((std::string("moog ") + (kInstrument ? "synth" : "effect") + " 2").c_str(), "by_words.fm");
                std::printf("by words naming its number: %s\n", firstText(worded).substr(0, 120).c_str());
                P.eq("rename.reached_as_listed", !static_cast<bool>(described["isError"]) && hasFile(*b, "as_listed.fm") && !hasFile(*a, "as_listed.fm")
                                                     && !static_cast<bool>(worded["isError"]) && hasFile(*b, "by_words.fm")
                                                     && !hasFile(*a, "by_words.fm") ? 1 : 0, 1);
                a->updateTrackProperties(juce::AudioProcessor::TrackProperties{});
            }
            P.eq("rename.listed", has(listed(), "Bass (" + second + ") on the track") ? 1 : 0, 1);
            P.eq("rename.others_see", untilBoth([&] {
                     const pg::DesktopState ad = a->editorPort().desktop();
                     return ad.others.size() == 1 && ad.others[0].name == "Bass";
                 }) ? 1 : 0, 1);
            // Refused: another's number's name, a number alone, a name too long; the name stays.
            std::string w1, w2, w3;
            const bool refused = !b->editorPort().setDesktopName(first, w1) && !b->editorPort().setDesktopName("7", w2)
                              && !b->editorPort().setDesktopName(std::string(40, 'x'), w3);
            std::printf("names refused: %s | %s | %s\n", w1.c_str(), w2.c_str(), w3.c_str());
            P.eq("rename.refused", refused && has(w1, "number") && !w2.empty() && !w3.empty() && b->mcpLink()->name() == "Bass" ? 1 : 0, 1);
            // Kept with the session: its state in another processor (the third) names that one so; two named alike are
            // then asked about, never guessed.
            juce::MemoryBlock state;
            b->getStateInformation(state);
            auto c = std::make_unique<pg::Processor>();
            Told restored;
            c->addListener(&restored);
            c->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
            c->removeListener(&restored);
            P.eq("rename.kept", c->editorPort().desktop().name == "Bass" && c->mcpLink() != nullptr && c->mcpLink()->id() == "3"
                                    && restored.changed == 0 ? 1 : 0, 1);
            {
                // A processor whose link cannot listen (its folder no folder: a file): the name it is given by a session
                // is still its state's (its name to Claude Desktop "" meanwhile), so a save there loses nothing.
                setenv(var.c_str(), (dir + "/tools.json").c_str(), 1);
                auto deaf = std::make_unique<pg::Processor>();
                setenv(var.c_str(), dir.c_str(), 1);
                deaf->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
                juce::MemoryBlock again2;
                deaf->getStateInformation(again2);
                const std::unique_ptr<juce::XmlElement> xml = juce::AudioProcessor::getXmlFromBinary(again2.getData(), static_cast<int>(again2.getSize()));
                const bool unlinked = deaf->mcpLink() != nullptr && !deaf->mcpLink()->listening();
                P.eq("rename.kept_unlinked", unlinked && deaf->editorPort().desktopName().empty() && xml != nullptr
                                                 && xml->toString().contains("desktopName=\"Bass\"") ? 1 : 0, 1);
            }
            const juce::var twice = s.request({ a.get(), b.get(), c.get() }, "tools/call",
                                              object({ { "name", "write_file" },
                                                       { "arguments", object({ { "name", "twice.fm" }, { "content", "// a file\n" }, { "instance", "Bass" } }) } }))["result"];
            P.eq("rename.alike_asks", static_cast<bool>(twice["isError"]) && has(firstText(twice), "More than one") && !hasFile(*b, "twice.fm")
                                          && !hasFile(*c, "twice.fm") ? 1 : 0, 1);
            c.reset();
            // Its number's name again ("" or that name itself).
            P.eq("rename.back", b->editorPort().setDesktopName("", why) && b->mcpLink()->name() == second && !b->mcpLink()->named()
                                    && b->editorPort().setDesktopName("Bass", why) && b->editorPort().setDesktopName(second, why)
                                    && !b->mcpLink()->named() ? 1 : 0, 1);
            // What it did here: the last call, ended.
            const pg::DesktopState after = b->editorPort().desktop();
            P.eq("indicator.last_call", !after.running && after.doing == "Write a file" && after.ago < 60.0 ? 1 : 0, 1);
        }

        // ---- GONE ------------------------------------------------------------------------------------------------------
        b->editorPort().chooseDesktop(bid, true);        // the choice goes with the instance
        const std::string bsock = b->mcpLink() != nullptr ? b->mcpLink()->socketPath() : "";
        b.reset();
        P.eq("gone.socket", !juce::File(juce::String::fromUTF8(bsock.c_str())).exists() ? 1 : 0, 1);
        {
            const juce::var t = s.request({ a.get() }, "tools/call",
                                          object({ { "name", "write_file" }, { "arguments", object({ { "name", "alone.fm" }, { "content", "// a file\n" } }) } }))["result"];
            P.eq("target.gone_with_it", !folder.getChildFile(pg::mcp::target::kTargetFile).exists()
                                            && !folder.getChildFile(bid + ".json").exists() ? 1 : 0, 1);
            P.eq("target.only_one_open", !static_cast<bool>(t["isError"]) && hasFile(*a, "alone.fm") ? 1 : 0, 1);
        }
        rep = s.request({ a.get() }, "tools/call", object({ { "name", "list_instances" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        P.eq("gone.one_left", firstText(rep["result"]).rfind(std::string("1 ") + (kInstrument ? "synth" : "effect") + " is open", 0) == 0 ? 1 : 0, 1);
        a.reset();
        rep = s.request({}, "tools/call", object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        std::printf("none open: %s\n", firstText(rep["result"]).c_str());
        P.eq("gone.says_open_it", static_cast<bool>(rep["result"]["isError"]) && firstText(rep["result"]).find("open it") != std::string::npos ? 1 : 0, 1);
        rep = s.request({}, "tools/list", {});
        P.eq("gone.tools_cached", hasTool(rep["result"]["tools"], "write_file") ? 1 : 0, 1);
        rep = s.request({}, "tools/call", object({ { "name", "playground_guide" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
        const juce::var cachedPart = s.request({}, "tools/call", object({ { "name", "playground_guide" }, { "arguments", object({ { "part", "interface" } }) } }));
        const juce::var cachedCode = s.request({}, "tools/call", object({ { "name", "playground_guide" },
                                                                          { "arguments", object({ { "part", juce::String("library:") + pg::kLibrary[0].name + ":code" } }) } }));
        const juce::var cachedHost = s.request({}, "tools/call", object({ { "name", "playground_guide" }, { "arguments", object({ { "part", "library:host.fm" } }) } }));
        P.eq("gone.guide_cached", firstText(rep["result"]) == guide && firstText(cachedPart["result"]) == interfacePart
                                      && has(firstText(cachedCode["result"]), pg::kLibrary[0].source)
                                      && has(firstText(cachedHost["result"]), std::string(pg::Patch::hostSource())) ? 1 : 0, 1);
        s.stop();
    }
    {
        // The server gone: a processor no longer counts as connected (its link saw the connection close).
        auto c = std::make_unique<pg::Processor>();
        Server t;
        if (serverPath != nullptr && t.start(serverPath))
        {
            t.request({ c.get() }, "tools/call", object({ { "name", "list_instances" }, { "arguments", juce::var(new juce::DynamicObject()) } }));
            const bool during = c->editorPort().desktopConnected();
            t.stop();
            bool after = true;
            for (int k = 0; k < 100 && after; ++k)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                after = c->editorPort().desktopConnected();
            }
            P.eq("gone.disconnected", during && !after ? 1 : 0, 1);
        }
    }
    a.reset();
    folder.deleteRecursively();
    return P.finish();
}
