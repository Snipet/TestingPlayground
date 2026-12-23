// Source/mcp/Main.cpp: <plugin>MCP, this playground's MCP server, for Claude Desktop (or any MCP client) to act as the
// AI in the plugin: JSON-RPC 2.0 a line at a time on stdin and stdout (MCP's stdio transport), the plugin's instances
// reached through their sockets (mcp/McpProtocol.h, plugin/McpLink.h).
//
// It is made for someone who never sees a tool's name: the instructions tell Claude to talk about sounds, tracks and
// projects, never ids or tools; each tool has a title in words; an instance is named as the user would name it.
//   tools/list   list_instances ("Find the open synths"), playground_guide ("Read the guide", in parts: mcp/McpGuide.h),
//                and the chat's own tools (ChatAgent::mcpTools, each with its title) from an instance running, else
//                from the tools.json the last one left; each takes `instance` (described on the first alone:
//                mcp/McpSchema.h's rule, as the plugin's own repeated words)
//   tools/call   any of the chat's tools goes to the instance named: by its name (the user's, "Bass", or its number's,
//                "Synth 2", or just "2"), its track's, or its project's (whole or in part, case aside); else to Claude
//                Desktop's target (mcp/McpTarget.h: the one the user chose in the plugin, else the only one open). With
//                several open, none named and none chosen, the call is refused, never guessed: the reply describes
//                them so that Claude asks the user
//   prompts      Make a sound, Improve the sound, Explain the sound, Fix what I hear: requests the user picks in Claude
//                Desktop (one whose tools the plugin lacks is not listed); those about what plays carry the plugin's
//                state, so Claude starts from it
//
// One thread, one loop: poll() over stdin and every instance's socket. A request from the client never waits for an
// instance: what it asks of one is sent with a deadline and a continuation, and its answer is written when the
// instance's reply comes, so a long call (tune_dials) never holds up another request, a quick read (list_instances,
// get_status) answers meanwhile, and replies go out in the order they are ready, each a whole line, from this one
// writer. A call that passes its deadline (kCallMs, under Claude Desktop's own limit) is answered then ("still running;
// asked the plugin to stop") and the plugin is asked to stop it; its late reply is dropped, as is the reply to a request
// the client cancelled (notifications/cancelled, passed on to the plugin as a cancel): never two answers to one id.
// Nor is a request left unanswered because its line does not read (a NUL or half a surrogate pair in a string, an empty
// key, nesting past kLineDepth): it is answered by its id, saying why, and so is each of a batch.
// A slow instance is never dropped: only one whose socket closes. Nor does the loop ever wait to write to one: the
// sockets are non-blocking, what an instance has not taken yet waits in its outbox (sent on POLLOUT), and the loop
// keeps reading meanwhile, so a large request and a large reply crossing each other cannot leave the server and the
// plugin each waiting for the other to read.
//
// stdout carries the protocol only; what went wrong, and what the client is, go to stderr (Claude Desktop keeps it in
// its MCP logs).
#include "mcp/McpGuide.h"
#include "mcp/McpProtocol.h"
#include "mcp/McpSchema.h"
#include "mcp/McpTarget.h"
#include "sandbox/SandboxProtocol.h"
#include "text/Json.h"
#include "text/JuceText.h"

#include "Library.h"
#include "Product.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <filesystem>
#else
#include <dirent.h>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>

extern char** environ;
#endif

namespace pg = playground;

namespace
{
    using Clock = std::chrono::steady_clock;

    // ---- child processes (the sandbox's helper): POSIX's pid_t, or on Windows the process id with its handle -------
#if defined(_WIN32)
    using ChildId = int;

    std::map<int, HANDLE>& children()
    {
        static std::map<int, HANDLE> handles;
        return handles;
    }

    // 1: the child has ended (and is reaped: `exitCode` is its status), 0: it runs.
    int childEnded(ChildId pid, int& exitCode)
    {
        exitCode = -1;
        const auto it = children().find(pid);
        if (it == children().end())
            return 1;
        if (WaitForSingleObject(it->second, 0) != WAIT_OBJECT_0)
            return 0;
        DWORD code = 0;
        if (GetExitCodeProcess(it->second, &code))
            exitCode = static_cast<int>(code);
        CloseHandle(it->second);
        children().erase(it);
        return 1;
    }

    void killChild(ChildId pid)
    {
        if (const auto it = children().find(pid); it != children().end())
            TerminateProcess(it->second, 1);
    }
#else
    using ChildId = pid_t;

    int childEnded(ChildId pid, int& exitCode)
    {
        exitCode = -1;
        int status = 0;
        const pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == pid)
        {
            if (WIFEXITED(status))
                exitCode = WEXITSTATUS(status);
            return 1;
        }
        return r < 0 && errno == ECHILD ? 1 : 0;
    }

    void killChild(ChildId pid) { ::kill(pid, SIGKILL); }
#endif

    constexpr int kQuickMs = 5000;                      // info, tools, guide, a prompt's state: answered beside a call
    constexpr int kCallMs = 200000;                     // a tool call: under Claude Desktop's 240 s (its docs), above
                                                        // tune_dials' own limit (170 s at most)
    constexpr std::size_t kPictureBytes = 75000;         // a picture's bytes at most in a result: ChatAgent::kMcpPictureBytes's
                                                        // own copy (100,000 base64 characters), the same rule
    constexpr bool kInstrument = pg::product::kIsInstrument;
    const char* const kThing = kInstrument ? "synth" : "effect";          // what the user calls it
    const char* const kThings = kInstrument ? "synths" : "effects";

    juce::var object(std::initializer_list<std::pair<const char*, juce::var>> props)
    {
        auto* o = new juce::DynamicObject();
        for (const auto& [k, v] : props)
            o->setProperty(k, v);
        return juce::var(o);
    }

    juce::String str(const std::string& s) { return pg::juceText(s); }

    juce::var textContent(const std::string& text, bool error = false)
    {
        juce::Array<juce::var> content;
        content.add(object({ { "type", "text" }, { "text", str(text) } }));
        return object({ { "content", content }, { "isError", error } });
    }

    // The text of a tool result's first text block.
    std::string firstText(const juce::var& result)
    {
        if (const juce::Array<juce::var>* c = result["content"].getArray())
            for (const juce::var& b : *c)
                if (b["type"].toString() == "text")
                    return b["text"].toString().toStdString();
        return {};
    }

    // A code point in lower case: ASCII, Latin-1, Latin Extended-A, Greek and Cyrillic, by table (towlower, which
    // juce_core's toLowerCase calls, folds nothing past ASCII in the C locale the server runs in).
    juce::juce_wchar foldChar(juce::juce_wchar c)
    {
        if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3AB && c != 0x3A2)
            || (c >= 0x410 && c <= 0x42F))
            return c + 0x20;
        if (c >= 0x400 && c <= 0x40F)
            return c + 0x50;
        if ((c >= 0x100 && c <= 0x137 && c != 0x130) || (c >= 0x14A && c <= 0x177) || (c >= 0x460 && c <= 0x481)
            || (c >= 0x48A && c <= 0x4BF) || (c >= 0x4D0 && c <= 0x52F))
            return (c & 1) == 0 ? c + 1 : c;            // pairs: upper even, lower odd
        if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E) || (c >= 0x4C1 && c <= 0x4CE))
            return (c & 1) == 1 ? c + 1 : c;            // pairs: upper odd, lower even
        return c;
    }

    // Whether a code point is part of a word: ASCII's letters and digits, and every other script's characters but
    // its spaces and punctuation (Latin-1's signs, the general and CJK punctuation, the full-width ASCII signs).
    bool wordChar(juce::juce_wchar c)
    {
        if (c < 0x80)
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        return !(c <= 0xBF || c == 0xD7 || c == 0xF7 || (c >= 0x2000 && c <= 0x206F) || (c >= 0x3000 && c <= 0x303F)
                 || (c >= 0xFF00 && c <= 0xFF0F) || c == 0xFEFF);
    }

    // Lower case by code point (a track named in another script is matched case aside).
    std::string lower(const std::string& s)
    {
        juce::String out;
        for (const juce::juce_wchar c : pg::juceText(s))
            out += foldChar(c);
        return out.toStdString();
    }

    // A JSON-RPC id as a key (a number and a string are different ids).
    std::string key(const juce::var& id) { return juce::JSON::toString(id, true).toStdString(); }

    // How deep a line may nest: more than a call's arguments may (json::kMaxDepth), so that the plugin refuses those
    // itself, in a tool's result.
    constexpr int kLineDepth = pg::json::kOwnDepth;

    // A line that does not parse: why, in words, and the id its request has, or each one's of a batch, read from the text.
    // Beside what is no JSON, and what nests past kLineDepth, JUCE's parser refuses a NUL (\u0000), half of a surrogate
    // pair and an empty key, all of which a client may send as JSON (a tool call's arguments are the model's words).
    struct Refused
    {
        std::string why;
        juce::Array<juce::var> ids;
        bool batch = false;
    };

    // `read`: what the parser said, the reason given when it is none of those.
    Refused refusedLine(const std::string& line, const juce::Result& read)
    {
        Refused r;
        const std::size_t size = line.size();
        const auto past = [&](std::size_t at) {          // the white space from `at` on
            while (at < size && std::strchr(" \t\r\n", line[at]) != nullptr && line[at] != 0)
                ++at;
            return at;
        };
        const auto unit = [&](std::size_t at) {          // the four digits of the \u at `at`, or -1 when it is none
            if (at + 6 > size || line[at] != '\\' || line[at + 1] != 'u')
                return -1;
            int v = 0;
            for (std::size_t k = at + 2; k < at + 6; ++k)
            {
                const int d = juce::CharacterFunctions::getHexDigitValue(static_cast<juce::juce_wchar>(static_cast<unsigned char>(line[k])));
                if (d < 0)
                    return -1;
                v = v * 16 + d;
            }
            return v;
        };
        bool nul = false, half = false, noKey = false;
        // The end, past its closing quote, of the string whose opening one is at `at`.
        const auto stringEnd = [&](std::size_t at) {
            for (++at; at < size && line[at] != '"';)
            {
                const int u = unit(at);
                const bool low = u >= 0xdc00 && u < 0xe000, high = u >= 0xd800 && u < 0xdc00;
                const int next = high ? unit(at + 6) : -1;
                const bool pair = next >= 0xdc00 && next < 0xe000;
                nul = nul || u == 0;
                half = half || low || (high && !pair);
                at += pair ? 12 : u >= 0 ? 6 : line[at] == '\\' ? 2 : 1;
            }
            return std::min(at + 1, size);
        };
        std::size_t at = past(0);
        r.batch = at < size && line[at] == '[';
        const int request = r.batch ? 2 : 1;             // how deep a request's own keys are
        int depth = 0;
        while (at < size)
        {
            const char c = line[at];
            depth += c == '{' || c == '[' ? 1 : c == '}' || c == ']' ? -1 : 0;
            if (c != '"')
            {
                ++at;
                continue;
            }
            const std::size_t begin = at + 1;
            at = stringEnd(at);
            const std::size_t colon = past(at);
            if (colon >= size || line[colon] != ':')
                continue;                                // no key
            noKey = noKey || at == begin + 1;
            if (depth != request || line.compare(begin, at - begin, "id\"") != 0)
                continue;
            // A string or a number: nothing of an array or an object, which is no id, and may be the depth refused.
            const std::size_t value = at = past(colon + 1);
            if (value < size && line[value] == '"')
                at = stringEnd(value);
            else if (value < size && line[value] != '[' && line[value] != '{')
                at = std::min(line.find_first_of(",]} \t\r\n", value), size);
            r.ids.add(at > value ? juce::JSON::fromString(str(line.substr(value, at - value))) : juce::var());
        }
        r.why = pg::json::tooDeep(str(line), kLineDepth) ? "nested too deeply (" + std::to_string(kLineDepth) + " levels at most)"
              : nul   ? "a string holds a NUL (\\u0000), which no text here may hold"
              : half  ? "a string holds half of a surrogate pair (a \\ud800 to \\udfff without its other half)"
              : noKey ? "an object has an empty key"
                      : read.getErrorMessage().toStdString();
        return r;
    }

    // Whether the other end of `fd` is still there (a peer gone reads as end of file).
    bool alive(int fd) { return pg::mcp::peerAlive(fd); }

    // This program's own file, what sits beside it its siblings. JUCE's currentExecutableFile on Linux is argv[0] as
    // typed, taken against the working folder: no such file when a client starts the server by its name through PATH.
    juce::File ownFile()
    {
#if defined(__linux__)
        if (const juce::File self("/proc/self/exe"); self.isSymbolicLink())
            return self.getLinkedTarget();
#endif
        return juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    }

    // `line` and a line feed on stdout, all of it (the one writer).
    void writeOut(const std::string& line)
    {
        const std::string out = line + "\n";
        std::size_t sent = 0;
        while (sent < out.size())
        {
            const long long n = pg::mcp::writeFd(1, out.data() + sent, out.size() - sent);
            if (n < 0 && errno == EINTR)
                continue;
            if (n <= 0)
                return;
            sent += static_cast<std::size_t>(n);
        }
    }

    // The deadline of a tool call, in ms: kCallMs, or <ENV_PREFIX>MCP_DEADLINE_MS (the probes' own, shorter).
    int callDeadlineMs()
    {
        const std::string var = std::string(pg::product::kEnvPrefix) + "MCP_DEADLINE_MS";
        if (const char* v = std::getenv(var.c_str()); v != nullptr && std::atoi(v) > 0)
            return std::atoi(v);
        return kCallMs;
    }

    // A sandbox request's deadline, in ms: sandbox::kDeadlineMs, or <ENV_PREFIX>SANDBOX_DEADLINE_MS (the probes').
    int sandboxDeadlineMs()
    {
        const std::string var = std::string(pg::product::kEnvPrefix) + "SANDBOX_DEADLINE_MS";
        if (const char* v = std::getenv(var.c_str()); v != nullptr && std::atoi(v) > 0)
            return std::atoi(v);
        return pg::sandbox::kDeadlineMs;
    }

    // How long the sandbox's helper may sit idle before the server closes it, in ms: sandbox::kIdleSeconds, or
    // <ENV_PREFIX>SANDBOX_IDLE_MS (the probes').
    int sandboxIdleMs()
    {
        const std::string var = std::string(pg::product::kEnvPrefix) + "SANDBOX_IDLE_MS";
        if (const char* v = std::getenv(var.c_str()); v != nullptr && std::atoi(v) > 0)
            return std::atoi(v);
        return pg::sandbox::kIdleSeconds * 1000;
    }

    // What of `pending` the non-blocking pipe `fd` takes now, written and removed from it (the rest waits for POLLOUT);
    // false when its reader is gone.
    bool flushPipe(int fd, std::string& pending)
    {
        std::size_t sent = 0;
        bool open = true;
        while (sent < pending.size())
        {
            const long long n = pg::mcp::pairWrite(fd, pending.data() + sent, pending.size() - sent);   // Windows: a socket
            if (n > 0)
            {
                sent += static_cast<std::size_t>(n);
                continue;
            }
            if (n < 0 && pg::mcp::interrupted())
                continue;
            if (n < 0 && pg::mcp::wouldBlock())
                break;
            open = false;
            sent = pending.size();
        }
        pending.erase(0, sent);
        return open;
    }

    // Lines added and removed between two texts, as a multiset of lines (what a summary says).
    std::pair<int, int> lineChanges(const std::string& before, const std::string& after)
    {
        const auto lines = [](const std::string& t) {
            std::vector<std::string> out;
            std::size_t from = 0;
            while (from < t.size())
            {
                const std::size_t nl = t.find('\n', from);
                out.push_back(t.substr(from, nl == std::string::npos ? std::string::npos : nl - from));
                if (nl == std::string::npos)
                    break;
                from = nl + 1;
            }
            return out;
        };
        std::map<std::string, int> count;
        for (const std::string& l : lines(before))
            ++count[l];
        int added = 0, removed = 0;
        for (const std::string& l : lines(after))
            if (auto it = count.find(l); it != count.end() && it->second > 0)
                --it->second;
            else
                ++added;
        for (const auto& entry : count)
            removed += entry.second;
        return { added, removed };
    }

    int lineCount(const std::string& t)
    {
        if (t.empty())
            return 0;
        return static_cast<int>(std::count(t.begin(), t.end(), '\n')) + (t.back() == '\n' ? 0 : 1);
    }

    // The files get_status lists with files "all" ("<file name=\"x\">\n...\n</file>\n"), in order.
    std::vector<std::pair<std::string, std::string>> filesIn(const std::string& status)
    {
        std::vector<std::pair<std::string, std::string>> out;
        const std::size_t list = status.find("The files:\n");
        if (list == std::string::npos)
            return out;
        for (std::size_t p = status.find("<file name=\"", list); p != std::string::npos; p = status.find("<file name=\"", p + 1))
        {
            const std::size_t q = status.find("\">\n", p);
            if (q == std::string::npos)
                break;
            const std::size_t end = status.find("\n</file>\n", q + 2);
            if (end == std::string::npos)
                break;
            out.push_back({ status.substr(p + 12, q - p - 12), status.substr(q + 3, end + 1 - (q + 3)) });
            p = end;
        }
        return out;
    }

    struct Instance
    {
        std::string id, path;
        std::string identity;                            // its socket file's when it was connected to (pathIdentity)
        int fd = -1;                                     // non-blocking
        uint64_t serial = 0;                             // its connection's number: the same id reconnected is another
        std::unique_ptr<pg::mcp::LineReader> reader;
        std::string out;                                 // requests its socket has not taken yet, whole lines, in order
        int next = 1;
    };

    // What the user knows an instance by: its name, its track, its project, where it runs.
    struct Seen
    {
        std::string id, name, number, track, project, host, preset, files;   // number: its number's name, "Synth 2"
        int version = 0;
        bool edited = false, compiled = true, busy = false;

        std::string describe() const
        {
            std::string s = name + (name == number ? std::string() : " (" + number + ")");
            if (!track.empty())
                s += " on the track \"" + track + "\"";
            if (!project.empty())
                s += std::string(track.empty() ? " with" : ",") + " the project \"" + project + "\" (version " + std::to_string(version)
                   + (preset.empty() ? std::string() : ", preset \"" + preset + "\"") + (edited ? ", changed since it was saved" : "") + ")";
            else
                s += ", no project saved yet";
            s += host.empty() || host == "Unknown" ? std::string(", in its own window or a host") : ", in " + host;
            return s;
        }
    };

    // How a request to an instance ended.
    enum class Got
    {
        result,                                          // its reply's result
        error,                                           // its reply's error (why)
        late,                                            // its deadline passed
        closed                                           // the instance is gone
    };

    using Done = std::function<void(Got, const juce::var& result, const std::string& why)>;
    using Then = std::function<void(const juce::var&)>;

    // A request sent to an instance, waiting for its reply.
    struct Ask
    {
        std::string instance;
        int number = 0;                                  // its id on the instance's socket
        Clock::time_point deadline;
        bool call = false;                               // a tool call: past its deadline, the instance is asked to stop it
        std::string client;                              // the client's request it answers (key(id); "" for none)
        Done done;
    };

    // A prompt: its name and title, whether it carries the plugin's state, and the plugin's tools it needs (it is not
    // listed without them). Its words are promptList's and prompt's.
    struct PromptInfo
    {
        const char* name;
        const char* title;
        bool state;                                      // its message carries the plugin's state (get_status)
        std::vector<const char*> needs;
    };

    const std::vector<PromptInfo>& prompts()
    {
        static const std::vector<PromptInfo> all{
            { "make_a_sound", kInstrument ? "Make a sound" : "Make an effect", false, { "write_file", "run_program" } },
            { "improve_the_sound", "Improve the sound", true, { "get_status", "measure_output", "edit_file", "run_program" } },
            { "explain_the_sound", "Explain the sound", true, { "get_status", "read_file", "measure_output" } },
            { "fix_what_i_hear", "Fix what I hear", true,
              { "get_status", "listen", "capture", "trace", "compare", "measure_output", "view_sound", "edit_file", "run_program",
                "set_checks" } },
        };
        return all;
    }

    class Server
    {
    public:
        int run()
        {
            const int stdinFd = pg::mcp::stdinFd();
            if (stdinFd < 0)
                return 1;
            pg::mcp::LineReader in(stdinFd);
            for (;;)
            {
                std::vector<pg::mcp::PollFd> fds;
                std::vector<std::pair<std::string, uint64_t>> order;   // each instance polled: its id and connection
                fds.push_back({ stdinFd, POLLIN, 0 });
                for (const auto& entry : instances_)
                {
                    const short events = static_cast<short>(POLLIN | (entry.second.out.empty() ? 0 : POLLOUT));
                    fds.push_back({ entry.second.fd, events, 0 });
                    order.push_back({ entry.first, entry.second.serial });
                }
                // The sandbox's helper: its replies, and room for what it has not taken yet.
                std::size_t sbRead = 0, sbWrite = 0;
                if (sbOut_ >= 0)
                {
                    fds.push_back({ sbOut_, POLLIN, 0 });
                    sbRead = fds.size() - 1;
                }
                if (sbIn_ >= 0 && !sbOutbox_.empty())
                {
                    fds.push_back({ sbIn_, POLLOUT, 0 });
                    sbWrite = fds.size() - 1;
                }
                const uint64_t helper = sbSerial_;
                const int r = pg::mcp::pollFds(fds.data(), fds.size(), msToNextDeadline());
                if (r < 0)
                {
                    if (pg::mcp::interrupted())
                        continue;
                    break;
                }
                if (fds[0].revents != 0)
                {
                    if (!in.readSome())
                        break;                           // the client has gone
                    std::string line;
                    while (in.take(line))
                        onClientLine(line);
                }
                for (std::size_t k = 0; k < order.size(); ++k)
                    if (fds[k + 1].revents != 0)
                        onInstance(order[k].first, order[k].second, fds[k + 1].revents);
                if (sbWrite != 0 && fds[sbWrite].revents != 0 && helper == sbSerial_ && sbIn_ >= 0 && !flushPipe(sbIn_, sbOutbox_))
                    helperGone("stopped reading");
                if (sbRead != 0 && fds[sbRead].revents != 0 && helper == sbSerial_)
                    onHelper();
                expire();
            }
            // Nobody waits for what is still running: the plugin need not finish it (a cancel the socket cannot take now
            // is lost, but the plugin cancels a closed connection's calls anyway).
            for (const Ask& a : asks_)
                if (a.call)
                    stop(a.instance, a.number);
            for (auto& entry : instances_)
                pg::mcp::closeFd(entry.second.fd);
            // The sandbox's helper reads the end of its stdin and quits by itself, unless it is busy (a request hung, or
            // still at work): that one would outlive us, holding its GPU context, so it is stopped.
            if (sbPid_ > 0 && sbBusy_)
                killChild(sbPid_);
            if (sbIn_ >= 0)
                pg::mcp::closeFd(sbIn_);
            if (sbOut_ >= 0)
                pg::mcp::closeFd(sbOut_);
            return 0;
        }

    private:
        // ---- the client ---------------------------------------------------------------------------------------------
        void send(const juce::var& msg) { writeOut(juce::JSON::toString(msg, true).toStdString()); }

        // The answer to the client's request `id`: once, and only while it is open (not answered, not cancelled).
        void reply(const juce::var& id, const juce::var& result)
        {
            if (open_.erase(key(id)) == 0)
                return;
            answer(id, object({ { "jsonrpc", "2.0" }, { "id", id }, { "result", result } }));
        }

        void fail(const juce::var& id, int code, const std::string& message)
        {
            if (open_.erase(key(id)) == 0)
                return;
            answer(id, object({ { "jsonrpc", "2.0" }, { "id", id }, { "error", object({ { "code", code }, { "message", str(message) } }) } }));
        }

        // ---- a batch (JSON-RPC's array of requests, which MCP 2025-03-26 has clients send): its requests handled as
        // any, their answers (continuations, in any order) kept and written as one array once the last is in; a request
        // of it cancelled has none. ------------------------------------------------------------------------------------
        struct Batch
        {
            juce::Array<juce::var> answers;
            std::size_t waiting = 0;                     // its requests not yet answered (and 1 while it is read)
        };
        std::map<uint64_t, Batch> batches_;
        std::map<std::string, uint64_t> batched_;        // an open request's key -> its batch
        uint64_t batchSerial_ = 0;

        static juce::var invalidRequest()
        {
            return object({ { "jsonrpc", "2.0" }, { "id", juce::var() }, { "error", object({ { "code", -32600 }, { "message", "Invalid Request" } }) } });
        }

        // Request `id`'s answer `msg`: written, or into its batch.
        void answer(const juce::var& id, const juce::var& msg)
        {
            const auto b = batched_.find(key(id));
            if (b == batched_.end())
            {
                send(msg);
                return;
            }
            const uint64_t n = b->second;
            batched_.erase(b);
            batches_[n].answers.add(msg);
            settleBatch(n);
        }

        // One fewer of batch `n`'s answers to wait for: written once none is left (nothing when it has none).
        void settleBatch(uint64_t n)
        {
            const auto it = batches_.find(n);
            if (it == batches_.end() || --it->second.waiting > 0)
                return;
            if (!it->second.answers.isEmpty())
                send(juce::var(it->second.answers));
            batches_.erase(it);
        }

        void batch(const juce::Array<juce::var>& items)
        {
            if (items.isEmpty())
            {
                send(invalidRequest());
                return;
            }
            const uint64_t n = ++batchSerial_;
            batches_[n].waiting = 1;
            for (const juce::var& m : items)
            {
                const juce::DynamicObject* o = m.getDynamicObject();
                if (o == nullptr)                        // a number, a string; an array too, which isObject() takes
                {
                    batches_[n].answers.add(invalidRequest());
                    continue;
                }
                if (o->hasProperty("id"))
                    if (const std::string k = key(m["id"]); open_.count(k) == 0 && batched_.count(k) == 0)
                    {
                        batched_[k] = n;
                        ++batches_[n].waiting;
                    }
                handle(m);
            }
            settleBatch(n);
        }

        // A line that does not read: its request answered by its id, saying why, or each of a batch's, in one array. The
        // id is null when the line has none, or when it is another request's still open, whose own answer is to come.
        void refuse(const std::string& line, const juce::Result& read)
        {
            const Refused r = refusedLine(line, read);
            const auto error = [&](const juce::var& id) {
                return object({ { "jsonrpc", "2.0" }, { "id", stillOpen(id) ? juce::var() : id },
                                { "error", object({ { "code", -32700 },
                                                    { "message", str("Parse error" + (r.why.empty() ? std::string() : ": " + r.why)) } }) } });
            };
            if (!r.batch || r.ids.isEmpty())
            {
                send(error(r.ids.isEmpty() ? juce::var() : r.ids[0]));
                return;
            }
            juce::Array<juce::var> answers;
            for (const juce::var& id : r.ids)
                answers.add(error(id));
            send(juce::var(answers));
        }

        bool stillOpen(const juce::var& id) const { return open_.count(key(id)) != 0; }

        void onClientLine(std::string line)
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty())
                return;
            const juce::String text = str(line);
            juce::var msg;
            const juce::Result read = pg::json::parse(text, msg, kLineDepth);
            if (const juce::Array<juce::var>* items = msg.getArray())
            {
                batch(*items);
                return;
            }
            if (!msg.isObject())
            {
                // JSON that is no request (a number, a string) is an invalid request; what does not read, a parse error:
                // an object or an array that json::parse refused above, never parsed again without its limits.
                const juce::String trimmed = text.trim();
                const bool nests = trimmed.startsWithChar('{') || trimmed.startsWithChar('[');
                if (!nests && (!juce::JSON::fromString(trimmed).isVoid() || trimmed == "null"))
                    send(invalidRequest());
                else
                    refuse(line, read);
                return;
            }
            handle(msg);
        }

        void handle(const juce::var& msg)
        {
            const juce::String method = msg["method"].toString();
            const juce::DynamicObject* o = msg.getDynamicObject();
            if (o == nullptr || !o->hasProperty("id"))
            {
                // A notification: initialized; cancelled, which goes on to the plugin.
                if (method == "notifications/cancelled")
                    cancelled(msg["params"]["requestId"], msg["params"]["reason"].toString().toStdString());
                return;
            }
            const juce::var id = msg["id"];
            const juce::var params = msg["params"];
            open_.insert(key(id));
            if (method == "initialize")
                reply(id, initialize(params));
            else if (method == "ping")
                reply(id, juce::var(new juce::DynamicObject()));
            else if (method == "tools/list")
                withTools([this, id](const juce::var& tools) { reply(id, object({ { "tools", toolList(tools) } })); });
            else if (method == "tools/call")
                call(id, params);
            else if (method == "prompts/list")
                withTools([this, id](const juce::var& tools) { reply(id, object({ { "prompts", promptList(tools) } })); });
            else if (method == "prompts/get")
                prompt(id, params);
            else if (method == "resources/list")
                reply(id, object({ { "resources", juce::Array<juce::var>() } }));
            else
                fail(id, -32601, "Method not found: " + method.toStdString());
            // A first instance since the tools were listed: say the list changed (a client may list them again).
            if (method != "tools/list" && listedPlain_)
            {
                discover();
                if (!instances_.empty())
                {
                    listedPlain_ = false;
                    send(object({ { "jsonrpc", "2.0" }, { "method", "notifications/tools/list_changed" } }));
                }
            }
        }

        // The client gave up on request `id`: no answer goes to it, and the plugin is asked to stop what it does for it.
        void cancelled(const juce::var& id, const std::string& reason)
        {
            if (open_.erase(key(id)) == 0)
                return;
            if (const auto b = batched_.find(key(id)); b != batched_.end())
            {
                const uint64_t n = b->second;            // a batch's request: the others' answers go without it
                batched_.erase(b);
                settleBatch(n);
            }
            std::cerr << "cancelled: request " << key(id) << (reason.empty() ? std::string() : " (" + reason + ")") << std::endl;
            for (auto it = asks_.begin(); it != asks_.end();)
                if (it->client == key(id))
                {
                    if (it->call)
                        stop(it->instance, it->number);
                    it = asks_.erase(it);                // its reply, when it comes, is dropped
                }
                else
                    ++it;
        }

        juce::var initialize(const juce::var& params)
        {
            juce::String version = params["protocolVersion"].toString();
            std::cerr << "initialize: protocol " << version.toStdString() << ", client "
                      << juce::JSON::toString(params["clientInfo"], true).toStdString() << ", capabilities "
                      << juce::JSON::toString(params["capabilities"], true).toStdString() << std::endl;
            if (version != "2024-11-05" && version != "2025-03-26" && version != "2025-06-18" && version != "2025-11-25")
                version = "2025-11-25";
            oldTitles_ = version == "2024-11-05" || version == "2025-03-26";
            const std::string thing = kThing;
            const std::string instructions =
                std::string(pg::product::kName) + " is " + (kInstrument ? "a synth" : "an effect")
                + " plugin whose sound is a short program in FMinus, a small language it compiles as you write. With it open "
                  "in the user's DAW (or as its own app), these tools let you make and change its sound as the plugin's "
                  "own chat would: write the program, run it, measure it, look at it, and set its dials.\n"
                  "The person you talk to is a musician, not a programmer of this plugin: never ask them about tools, ids or "
                  "file names, and never tell them to call a tool. Talk about the sound, their tracks and their projects. "
                  "When they ask for a sound, just make it.\n"
                  "Before you first write or change code in a conversation, read playground_guide once (its start, the "
                  "default): it teaches FMinus and how the plugin works, and it ends by naming its other parts. Read the "
                  "part it names before you write a panel (\"interface\") or use a building block (\"library\"). Then check "
                  "the plugin's state, write the program, run it, measure it and look at it, fix what is wrong, and leave "
                  "its dials at good settings. Tell the user what you made in a few plain sentences, and what to play to "
                  "hear it.\n"
                  "Each open " + thing + " has a name the plugin shows (\"" + (kInstrument ? "Synth" : "Effect") + " 2\", or one "
                  "the user gave it). A call without `instance` goes to the target: the one the user chose in the plugin, "
                  "else the only one open (list_instances says which). When the user means another, or several are open "
                  "and none is chosen, work out from what they said which one they mean (its name, its track, its project) "
                  "and pass that as `instance` (its name, its number as \"2\", or its track's or its project's, in the "
                  "user's words); if you cannot tell, ask them in their words, describing each by its track and project, "
                  "or ask them to choose one in the plugin (Use with Claude Desktop).\n"
                  "To design or rework a panel (the plugin's interface, panel.gui), with or without the plugin open, use "
                  "gui_sandbox (read the guide's \"interface\" part first): it draws the panel as the plugin would and never "
                  "touches what the plugin plays or shows; apply its design to the plugin only when the user asks.";
            return object({ { "protocolVersion", version },
                            { "capabilities", object({ { "tools", object({ { "listChanged", true } }) },
                                                       { "prompts", object({ { "listChanged", false } }) } }) },
                            { "serverInfo", object({ { "name", pg::product::kName }, { "title", pg::product::kName }, { "version", pg::product::kVersion } }) },
                            { "instructions", str(instructions) } });
        }

        // ---- the instances ----------------------------------------------------------------------------------------------
        void discover()
        {
            const std::string dir = pg::mcp::folder();
            if (dir.empty())
                return;
            // The sockets, by readdir: a socket is no regular file to JUCE's listing.
            std::vector<std::string> socks;
            const auto take = [&socks](const std::string& n) {
                if (n.size() > 5 && n.compare(n.size() - 5, 5, ".sock") == 0)
                    socks.push_back(n.substr(0, n.size() - 5));
            };
#if defined(_WIN32)
            std::error_code ec;
            for (std::filesystem::directory_iterator it(pg::mcp::wide(dir), ec), end; !ec && it != end; it.increment(ec))
                take(pg::mcp::utf8(it->path().filename().wstring()));
#else
            if (DIR* d = opendir(dir.c_str()))
            {
                while (const dirent* e = readdir(d))
                    take(e->d_name);
                closedir(d);
            }
#endif
            // A connection whose instance went away goes (its number may already be another's, whose socket the file
            // then is, even while a program the host started still holds the connection open). Dropping one runs what
            // waited for it, which may ask, and so drop, another first.
            for (const std::string& id : ids())
                if (const auto it = instances_.find(id);
                    it != instances_.end() && (!alive(it->second.fd) || replaced(it->second)))
                    drop(id);
            std::map<std::string, bool> present;
            for (const std::string& id : socks)
            {
                present[id] = true;
                if (instances_.count(id) != 0)
                    continue;
                const std::string path = dir + "/" + id + ".sock";
                // Before the connection: a file replaced between the two is seen as replaced at the next look.
                const std::string identity = pg::mcp::pathIdentity(path);
                const int fd = pg::mcp::connectTo(path);
                if (fd < 0)
                {
                    // Nothing listens: its instance is gone (a crash, a host killed), unless it is one binding its
                    // socket now (asked again under the folder's claim lock, never waited for).
                    if (pg::mcp::refused() && pg::mcp::removeIfStale(dir, path))
                        pg::mcp::target::removeCard(dir, id);
                    continue;
                }
                if (!pg::mcp::nonBlocking(fd))
                {
                    pg::mcp::closeFd(fd);
                    continue;
                }
                Instance in;
                in.id = id;
                in.path = path;
                in.identity = identity;
                in.fd = fd;
                in.serial = ++serials_;
                in.reader = std::make_unique<pg::mcp::LineReader>(fd);
                instances_.emplace(id, std::move(in));
            }
            for (const std::string& id : ids())
                if (present.count(id) == 0)
                    drop(id);
        }

        // Whether `in`'s socket file is another instance's now, which took its number.
        static bool replaced(const Instance& in)
        {
            const std::string now = pg::mcp::pathIdentity(in.path);
            return !now.empty() && now != in.identity;
        }

        // The instances' ids, a copy (asking one may drop it).
        std::vector<std::string> ids() const
        {
            std::vector<std::string> out;
            for (const auto& entry : instances_)
                out.push_back(entry.first);
            return out;
        }

        // An instance gone: its connection closed, and what waited for it told so.
        void drop(const std::string& id)
        {
            const auto it = instances_.find(id);
            if (it == instances_.end())
                return;
            pg::mcp::closeFd(it->second.fd);
            instances_.erase(it);
            std::vector<Ask> lost;
            for (auto a = asks_.begin(); a != asks_.end();)
                if (a->instance == id)
                {
                    lost.push_back(std::move(*a));
                    a = asks_.erase(a);
                }
                else
                    ++a;
            for (Ask& a : lost)
                a.done(Got::closed, juce::var(), "it has closed");
        }

        // A request to instance `in`: into its outbox, and sent as far as its socket takes it now (the loop sends the
        // rest). It never waits, and never drops the instance (a socket gone is the loop's to find): its number.
        static int post(Instance& in, const char* method, const juce::var& params)
        {
            const int n = in.next++;
            in.out += juce::JSON::toString(object({ { "id", n }, { "method", method }, { "params", params } }), true).toStdString() + "\n";
            pg::mcp::flush(in.fd, in.out);
            return n;
        }

        // Request `method` of instance `id`, its answer to `done` when its reply comes (or it fails, or `ms` pass). `call`:
        // a tool call, which the instance is asked to stop past its deadline; `client`, the client's request it serves.
        void ask(const std::string& id, const char* method, const juce::var& params, int ms, bool call, const std::string& client, Done done)
        {
            const auto it = instances_.find(id);
            if (it == instances_.end())
            {
                done(Got::closed, juce::var(), "it is no longer open");
                return;
            }
            const int n = post(it->second, method, params);
            asks_.push_back({ id, n, Clock::now() + std::chrono::milliseconds(ms), call, client, std::move(done) });
        }

        // Ask instance `id` to stop the call it was sent as request `number` (its reply, if any, is dropped).
        void stop(const std::string& id, int number)
        {
            if (const auto it = instances_.find(id); it != instances_.end())
                post(it->second, "cancel", object({ { "id", number } }));
        }

        // Instance `id`'s socket has news (`revents`), if it is still connection `serial`: room for its outbox, its
        // replies, or its end.
        void onInstance(const std::string& id, uint64_t serial, short revents)
        {
            {
                const auto it = instances_.find(id);
                if (it == instances_.end() || it->second.serial != serial)
                    return;                              // dropped (or replaced) meanwhile
                if ((revents & POLLOUT) != 0 && !pg::mcp::flush(it->second.fd, it->second.out))
                {
                    drop(id);
                    return;
                }
                if ((revents & ~POLLOUT) == 0)
                    return;
                if (!it->second.reader->readSome())
                {
                    drop(id);
                    return;
                }
            }
            for (;;)
            {
                const auto it = instances_.find(id);
                if (it == instances_.end() || it->second.serial != serial)
                    return;
                std::string line;
                if (!it->second.reader->take(line))
                    return;
                juce::var r;
                if (const juce::Result read = pg::json::parse(str(line), r, kLineDepth); read.failed())
                {
                    const Refused bad = refusedLine(line, read);   // answered at once, not at its deadline
                    r = object({ { "id", bad.ids.isEmpty() ? juce::var() : bad.ids[0] },
                                 { "error", str("its answer does not read" + (bad.why.empty() ? std::string() : ": " + bad.why)) } });
                }
                const int number = static_cast<int>(r["id"]);
                const auto a = std::find_if(asks_.begin(), asks_.end(), [&](const Ask& x) { return x.instance == id && x.number == number; });
                if (a == asks_.end())
                    continue;                            // a late reply (past its deadline, cancelled) or a cancel's
                Ask got = std::move(*a);
                asks_.erase(a);
                if (r.hasProperty("error"))
                    got.done(Got::error, juce::var(), r["error"].toString().toStdString());
                else
                    got.done(Got::result, r["result"], {});
            }
        }

        // The poll's timeout: the next deadline (an ask's, the sandbox's request's, its helper's idle end), soon while a
        // helper ended waits to be reaped; -1 for none.
        int msToNextDeadline() const
        {
            std::optional<Clock::time_point> first;
            const auto consider = [&first](Clock::time_point t) {
                if (!first || t < *first)
                    first = t;
            };
            for (const Ask& a : asks_)
                consider(a.deadline);
            if (sbBusy_)
                consider(sbDeadline_);
            else if (sbPid_ > 0 && sbQueue_.empty())
                consider(sbUsed_ + std::chrono::milliseconds(sbIdleMs_));
            if (!sbReap_.empty())
                consider(Clock::now() + std::chrono::milliseconds(250));
            if (!first)
                return -1;
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(*first - Clock::now()).count();
            return static_cast<int>(std::clamp<long long>(ms + 1, 0, 60000));
        }

        // The asks past their deadline: answered as late; a tool call's instance asked to stop it.
        void expire()
        {
            const Clock::time_point now = Clock::now();
            std::vector<Ask> late;
            for (auto a = asks_.begin(); a != asks_.end();)
                if (a->deadline <= now)
                {
                    late.push_back(std::move(*a));
                    a = asks_.erase(a);
                }
                else
                    ++a;
            for (Ask& a : late)
            {
                if (a.call)
                {
                    std::cerr << "deadline: request " << a.client << " still running on " << a.instance << ", asked to stop" << std::endl;
                    stop(a.instance, a.number);
                }
                a.done(Got::late, juce::var(), "it did not answer in time");
            }
            if (sbBusy_ && sbDeadline_ <= now)
            {
                std::cerr << "deadline: the sandbox's helper did not answer in " << sbMs_ << " ms: stopped" << std::endl;
                helperGone("did not answer in " + std::to_string((sbMs_ + 500) / 1000) + " s, so it was stopped", true);
            }
            // The helper idle for sbIdleMs_: the server ends it (closing its stdin), so that no request ever crosses its
            // quitting; the next call starts it again, with the panel as it was.
            if (!sbBusy_ && sbQueue_.empty() && sbPid_ > 0 && sbUsed_ + std::chrono::milliseconds(sbIdleMs_) <= now)
                retireHelper("idle for " + std::to_string(sbIdleMs_) + " ms");
            reapHelpers();
        }

        // The first instance whose reply to `method` passes `accept` (in id order), to `done`; Got::closed when none
        // does. An instance's error ends it (the same request is refused by every one).
        void firstOf(const char* method, const juce::var& params, std::function<bool(const juce::var&)> accept, Done done)
        {
            discover();
            tryEach(std::make_shared<std::vector<std::string>>(ids()), 0, method, params, std::move(accept), std::move(done));
        }

        void tryEach(std::shared_ptr<std::vector<std::string>> order, std::size_t k, const char* method, const juce::var& params,
                     std::function<bool(const juce::var&)> accept, Done done)
        {
            if (k >= order->size())
            {
                done(Got::closed, juce::var(), "none is open");
                return;
            }
            ask((*order)[k], method, params, kQuickMs, false, {},
                [this, order, k, method, params, accept, done](Got g, const juce::var& r, const std::string& why) {
                    if ((g == Got::result && accept(r)) || g == Got::error)
                        done(g, r, why);
                    else
                        tryEach(order, k + 1, method, params, accept, done);
                });
        }

        // What each open instance is, as the user knows it (those that answer), in id order.
        void gather(std::function<void(std::vector<Seen>)> then)
        {
            discover();
            const std::vector<std::string> all = ids();
            if (all.empty())
            {
                then({});
                return;
            }
            struct State
            {
                std::vector<std::optional<Seen>> got;
                std::size_t left = 0;
            };
            auto state = std::make_shared<State>();
            state->got.resize(all.size());
            state->left = all.size();
            for (std::size_t k = 0; k < all.size(); ++k)
                ask(all[k], "info", juce::var(), kQuickMs, false, {},
                    [state, k, id = all[k], then](Got g, const juce::var& i, const std::string&) {
                        if (g == Got::result)
                        {
                            Seen s;
                            s.id = id;
                            s.number = pg::mcp::target::numberName(id);
                            s.name = i["name"].toString().toStdString();
                            if (s.name.empty())
                                s.name = s.number;
                            s.track = i["track"].toString().toStdString();
                            s.project = i["project"].toString().toStdString();
                            s.host = i["host"].toString().toStdString();
                            s.preset = i["preset"].toString().toStdString();
                            s.version = static_cast<int>(i["version"]);
                            s.edited = static_cast<bool>(i["edited"]);
                            s.compiled = static_cast<bool>(i["compiled"]);
                            s.busy = static_cast<bool>(i["busy"]);
                            if (const juce::Array<juce::var>* f = i["files"].getArray())
                                for (const juce::var& v : *f)
                                    s.files += (s.files.empty() ? "" : ", ") + v.toString().toStdString();
                            state->got[k] = std::move(s);
                        }
                        if (--state->left == 0)
                        {
                            std::vector<Seen> out;
                            for (std::optional<Seen>& s : state->got)
                                if (s)
                                    out.push_back(std::move(*s));
                            then(std::move(out));
                        }
                    });
        }

        // Its words, lower case, but those that say nothing of which one ("the", "one", "track", "synth", ...).
        static std::vector<std::string> words(const std::string& text)
        {
            static constexpr const char* kFiller[] = { "the", "a", "an", "one", "on", "my", "track", "project", "synth", "effect",
                                                       "instance", "with", "of", "in", "that", "this", "called", "named", "plugin",
                                                       "playground", "use", "please", "it", "its", "for", "and" };
            std::vector<std::string> out;
            juce::String w;
            const auto flush = [&] {
                const std::string word = w.toStdString();
                if (!word.empty() && std::none_of(std::begin(kFiller), std::end(kFiller), [&](const char* f) { return word == f; }))
                    out.push_back(word);
                w.clear();
            };
            // By code point: a letter or a digit of any script is a word's (a track named "Бас" is the word "бас").
            for (const juce::juce_wchar ch : pg::juceText(text))
            {
                if (wordChar(ch))
                    w += foldChar(ch);
                else
                    flush();
            }
            flush();
            return out;
        }

        // The number `w` (lower case, trimmed) names in a number's form: digits alone, "<kind> N", or ending "(<kind> N)"
        // as list_instances writes a named one; "" when it is no such form.
        static std::string numberNamed(const std::string& w)
        {
            const auto digits = [](const std::string& t) {
                return !t.empty() && t.size() <= 6 && std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; });
            };
            if (digits(w))
                return std::to_string(std::stoi(w));
            std::string inner = w;
            if (const std::size_t open = w.rfind('('); open != std::string::npos && !w.empty() && w.back() == ')')
                inner = w.substr(open + 1, w.size() - open - 2);
            const std::string kind = lower(kThing) + " ";
            if (inner.rfind(kind, 0) == 0)
            {
                const std::string n = juce::String(inner.substr(kind.size())).trim().toStdString();
                if (digits(n))
                    return std::to_string(std::stoi(n));
            }
            return {};
        }

        // The instances `wanted` names: its id, its name or its number's name ("2", "Bass", "Synth 2"), both as
        // list_instances writes them ("Bass (Synth 2)"), its track's or its project's name, whole (case aside); else
        // those sharing the most words with it ("the moog one" for the project "Moog Bass"; a named one's number counts
        // as its words too).
        static std::vector<const Seen*> matching(const std::vector<Seen>& all, const std::string& wanted)
        {
            const std::string w = lower(juce::String(str(wanted)).trim().toStdString());
            std::vector<const Seen*> exact;
            for (const Seen& s : all)
                if (w == s.id || w == lower(s.name) || w == lower(s.number)
                    || (s.name != s.number && w == lower(s.name + " (" + s.number + ")"))
                    || (!s.track.empty() && w == lower(s.track)) || (!s.project.empty() && w == lower(s.project)))
                    exact.push_back(&s);
            if (!exact.empty())
                return exact;
            // A number's name ("3", "Synth 3", "Bass (Synth 3)") no open instance has names none: never another one
            // whose track or project holds that digit.
            if (const std::string n = numberNamed(w); !n.empty() && std::none_of(all.begin(), all.end(), [&](const Seen& s) { return s.id == n; }))
                return {};
            const std::vector<std::string> asked = words(wanted);
            std::vector<const Seen*> best;
            int top = 0;
            for (const Seen& s : all)
            {
                int score = 0;
                const std::string named = s.name == s.number ? s.name : s.name + " " + s.number;
                for (const std::string& mine : words(named + " " + s.track + " " + s.project))
                    score += std::count(asked.begin(), asked.end(), mine) > 0 ? 1 : 0;
                if (score > top)
                {
                    top = score;
                    best.clear();
                }
                if (score == top && score > 0)
                    best.push_back(&s);
            }
            return best;
        }

        // ---- the tools -------------------------------------------------------------------------------------------------
        // The chat's tools: from an instance, else from the last one's tools.json; void when there are none to be had.
        void withTools(Then then)
        {
            firstOf("tools", juce::var(), [](const juce::var& t) { return t.isArray(); },
                    [then](Got g, const juce::var& tools, const std::string&) {
                        if (g == Got::result)
                        {
                            then(tools);
                            return;
                        }
                        const std::string dir = pg::mcp::folder();
                        const juce::var cached = dir.empty() ? juce::var() : juce::JSON::parse(juce::File(str(dir)).getChildFile("tools.json"));
                        then(cached.isArray() ? cached : juce::var());
                    });
        }

        static juce::var ownTool(const char* name, const std::string& title, const std::string& description, juce::var properties)
        {
            return object({ { "name", name },
                            { "title", str(title) },
                            { "description", str(description) },
                            { "inputSchema", object({ { "type", "object" }, { "properties", properties } }) },
                            { "annotations", pg::mcp::annotations(true, false) } });
        }

        juce::var toolList(const juce::var& tools)
        {
            juce::Array<juce::var> out;
            const std::string thing = kThing, things = kThings;
            out.add(ownTool("list_instances", "Find the open " + things,
                            "Which " + things + " (" + pg::product::kName + ") are open now: each one's name, track and "
                            "project, where it runs, and the target (the one the user chose in the plugin, else the only one "
                            "open), which calls without `instance` go to.",
                            juce::var(new juce::DynamicObject())));
            out.add(ownTool("playground_guide", "Read the guide",
                            "The guide to this plugin and to FMinus, the language its sound is written in, in parts. Read its "
                            "start once in a conversation, before you first write or change code; it names the other parts.",
                            object({ { "part", object({ { "type", "string" },
                                                        { "description", "The part: start (the default), large-program, "
                                                                         "interface, library, library:<file>, "
                                                                         "library:<file>:code, debugging, examples, "
                                                                         "projects, circuits, cheatsheet or all" } }) } })));
            out.add(sandboxDefinition());
            listedPlain_ = tools.isVoid();
            if (const juce::Array<juce::var>* a = tools.getArray())
                for (const juce::var& t : *a)
                {
                    juce::var tool = juce::JSON::parse(juce::JSON::toString(t));   // a copy
                    juce::DynamicObject* schema = tool["inputSchema"].getDynamicObject();
                    if (schema != nullptr)
                    {
                        if (!schema->hasProperty("properties"))
                            schema->setProperty("properties", juce::var(new juce::DynamicObject()));
                        // Short: this goes on every tool, and the instructions say how to name one (its name, its
                        // track or its project, in the user's words).
                        if (juce::DynamicObject* props = schema->getProperty("properties").getDynamicObject())
                            props->setProperty("instance",
                                               object({ { "type", "string" },
                                                        { "description", str("Which " + thing + " (else the target)") } }));
                    }
                    out.add(tool);
                }
            // The plugin's rule for a property's words (mcp/McpSchema.h) over the whole list, now that `instance` is on
            // the plugin's tools: its words on the first of them alone (the plugin's tools come with the rule run).
            std::set<std::pair<juce::String, juce::String>> described;
            for (const juce::var& tool : out)
                pg::mcp::dropRepeated(tool["inputSchema"], described);
            // A client from before 2025-06-18 knows no tool's own title: it reads annotations.title, as MCP had it.
            if (oldTitles_)
                for (const juce::var& tool : out)
                    if (juce::DynamicObject* a = tool["annotations"].getDynamicObject())
                        a->setProperty("title", tool["title"]);
            return out;
        }

        // gui_sandbox: the server's own, as list_instances is (listed with no instance open, routed to none but for apply).
        // Its schema is lean: what each setting does in full is in the guide's interface part (ChatAgent::mcpGuide).
        static juce::var sandboxDefinition()
        {
            const auto prop = [](const char* type, const char* description) {
                return object({ { "type", type }, { "description", description } });
            };
            const auto choice = [](std::initializer_list<const char*> words, const char* description) {
                juce::Array<juce::var> e;
                for (const char* w : words)
                    e.add(w);
                return description == nullptr ? object({ { "type", "string" }, { "enum", e } })
                                              : object({ { "type", "string" }, { "enum", e }, { "description", description } });
            };
            juce::var edit = object({ { "type", "object" },
                                      { "properties", object({ { "old_text", object({ { "type", "string" } }) },
                                                               { "new_text", object({ { "type", "string" } }) } }) },
                                      { "required", juce::Array<juce::var>{ "old_text", "new_text" } } });
            const juce::var properties = object({
                { "action", choice({ "open", "edit", "render", "apply", "close" }, nullptr) },
                { "from", choice({ "blank", "instance", "file" }, "open: a blank panel, the open plugin's, or a file the user named (text alone: that .gui)") },
                { "path", prop("string", "open from file: a .gui file or a program's folder, as the user named it") },
                { "text", prop("string", "open, edit: the .gui's whole text") },
                { "edits", object({ { "type", "array" }, { "items", edit }, { "description", "edit: replacements in the .gui, each old_text found exactly once" } }) },
                { "dials", object({ { "type", "array" }, { "items", object({ { "type", "object" } }) },
                                    { "description", "open, edit: dials to mock: {name, range: [lo, hi], default, type, unit, options, style}" } }) },
                { "width", prop("integer", "render: the panel's width in px (853, the plugin's PANEL view)") },
                { "height", prop("integer", "render: its height in px (612)") },
                { "theme", choice({ "graphite", "paper" }, nullptr) },
                { "page", prop("string", "render: a tabs page to show, by its title") },
                { "values", object({ { "type", "object" }, { "description", pg::mcp::kPanelValues } }) },
                { "detail", choice({ "high" }, "render: the picture whole; open, edit: the whole report") },
                { "instance", prop("string", "open from instance, apply: which plugin, when several are open") },
                { "sandbox", prop("integer", "edit, render, apply (needed), close: the number your open gave (Sandbox #n)") },
            });
            const std::string title = "Design a panel";
            return object({ { "name", "gui_sandbox" },
                            { "title", str(title) },
                            { "description", "Design the plugin's panel (panel.gui) in a sandbox and see it drawn exactly as the plugin draws "
                                             "it, with or without the plugin open; nothing an open plugin plays or shows changes. open, then "
                                             "edit and render as needed; apply only when the user asks for the design in their plugin." },
                            { "inputSchema", object({ { "type", "object" }, { "properties", properties },
                                                      { "required", juce::Array<juce::var>{ "action" } } }) },
                            { "annotations", pg::mcp::annotations(false, false) } });
        }

        void call(const juce::var& id, const juce::var& params)
        {
            const std::string name = params["name"].toString().toStdString();
            // An object, else none given (an empty array too: some clients' languages write an empty map so).
            juce::var args = params["arguments"].getDynamicObject() != nullptr ? juce::JSON::parse(juce::JSON::toString(params["arguments"]))
                                                                               : juce::var(new juce::DynamicObject());
            discover();
            if (name == "list_instances")
            {
                gather([this, id](std::vector<Seen> all) { reply(id, listInstances(all)); });
                return;
            }
            if (name == "playground_guide")
            {
                guide(args["part"].toString().toStdString(), [this, id](const juce::var& r) { reply(id, r); });
                return;
            }
            if (name == "gui_sandbox")
            {
                sandboxTool(id, args);
                return;
            }
            const std::string wanted = args["instance"].toString().toStdString();
            args.getDynamicObject()->removeProperty("instance");
            withInstance(id, wanted, [this, id, name, args](const std::string& instance) { callTool(id, instance, name, args); });
        }

        // Claude Desktop's target among those open (mcp/McpTarget.h): the one the user chose, else the only one open; ""
        // for none (several open, none chosen).
        std::string targetId() const
        {
            const std::string dir = pg::mcp::folder();
            if (const std::string c = dir.empty() ? std::string() : pg::mcp::target::chosen(dir); !c.empty() && instances_.count(c) != 0)
                return c;
            return instances_.size() == 1 ? instances_.begin()->first : std::string();
        }

        // The instance `wanted` names (its name, number, track or project), else the target, to `go`; when none is
        // open, or it is not clear which, the client is answered (for Claude to ask the user), never guessed.
        void withInstance(const juce::var& id, const std::string& wanted, std::function<void(const std::string&)> go)
        {
            const std::string thing = kThing;
            if (instances_.empty())
            {
                reply(id, textContent("No " + thing + " is open (" + pg::product::kName + "). Ask the user to open it in their DAW ("
                                      + (kInstrument ? "on an instrument track" : "on an audio track") + ") or as its own app, then try again.",
                                      true));
                return;
            }
            if (!wanted.empty())
            {
                gather([this, id, wanted, go](std::vector<Seen> all) {
                    if (!stillOpen(id))
                        return;                          // cancelled while the instances were asked (apply writes nothing)
                    const std::string thing2 = kThing;
                    const std::vector<const Seen*> found = matching(all, wanted);
                    if (found.size() == 1)
                    {
                        go(found.front()->id);
                        return;
                    }
                    std::string list;
                    if (found.size() > 1)
                        for (const Seen* s : found)
                            list += "- " + s->describe() + "\n";
                    else
                        for (const Seen& s : all)
                            list += "- " + s.describe() + "\n";
                    reply(id, textContent(std::string(found.empty() ? "No open " + thing2 + " matches \"" + wanted + "\"."
                                                                    : "More than one open " + thing2 + " matches \"" + wanted + "\".")
                                              + " Ask the user which one they mean, in their words:\n" + list,
                                          true));
                });
                return;
            }
            if (const std::string target = targetId(); !target.empty())
                go(target);
            else
                gather([this, id](std::vector<Seen> all) {
                    std::string list;
                    for (const Seen& s : all)
                        list += "- " + s.describe() + "\n";
                    reply(id, textContent(std::to_string(all.size()) + " " + kThings + " are open and the user has chosen none "
                                          "for you, so nothing was done. Ask the user which one they mean (by its name, its "
                                          "track or its project, as below), then call again with `instance` set to what they "
                                          "said (or they can choose one in the plugin: Use with Claude Desktop):\n" + list,
                                          true));
                });
        }

        // The tool call itself, on instance `instance`, answered when it answers or when its deadline passes.
        void callTool(const juce::var& id, const std::string& instance, const std::string& name, const juce::var& args)
        {
            if (!stillOpen(id))
                return;                                  // cancelled while the instance was found
            ask(instance, "call", object({ { "name", str(name) }, { "arguments", args } }), callMs_, true, key(id),
                [this, id, instance](Got g, const juce::var& r, const std::string& why) {
                    const std::string thing = kThing;
                    if (g == Got::result)
                        reply(id, r);
                    else if (g == Got::late)
                        reply(id, textContent("Still running after " + std::to_string(callMs_ / 1000) + " s, longer than a call may "
                                              "take here, so the " + thing + " was asked to stop it; nothing more will come of "
                                              "this call. Check the plugin's state before going on (a tuning stopped this way "
                                              "leaves the dials as they were), and ask for less at a time.",
                                              true));
                    else if (g == Got::error)
                        reply(id, textContent("The " + thing + " could not do it: " + why, true));
                    else
                        reply(id, textContent("The " + thing + " did not answer: " + why + ". Ask the user whether it is still open.", true));
                });
        }

        juce::var listInstances(const std::vector<Seen>& all)
        {
            const std::string thing = kThing, things = kThings;
            if (all.empty())
                return textContent("No " + thing + " is open (" + pg::product::kName + "). Ask the user to open it in their DAW ("
                                   + (kInstrument ? "on an instrument track" : "on an audio track") + ") or as its own app.");
            const std::string target = targetId();
            const bool chosen = !target.empty() && all.size() > 1;
            std::string text = std::to_string(all.size()) + (all.size() == 1 ? " " + thing + " is" : " " + things + " are") + " open:\n";
            for (const Seen& s : all)
                text += "- " + s.describe() + (s.id != target ? std::string()
                                               : chosen      ? std::string(" (the target, which the user chose)")
                                                             : std::string(" (the target, the only one open)"))
                      + "; its files: " + s.files + (s.compiled ? "" : "; its last run did not compile")
                      + (s.busy ? "; its own chat is busy" : "") + "\n";
            if (all.size() > 1)
                text += target.empty() ? "None is the target (the user has chosen none in the plugin), so pass the one the user means "
                                         "as `instance` (its name, its track or its project) with every call."
                                       : "Calls without `instance` go to the target; pass `instance` (its name, its track or its project) "
                                         "for another the user means.";
            return textContent(text);
        }

        // A part of the guide (mcp/McpGuide.h): from an instance, else cut from the guide.md the last one left.
        // The headless renderer beside this server (<Name>Render: README, "The headless renderer"), named with its path
        // at the end of the guide's debugging part, for a client that runs commands on this Mac; "" when it is not there.
        static std::string rendererNote(const std::string& part)
        {
            if (part != "debugging")
                return {};
#if defined(_WIN32)
            const juce::String name = juce::String(pg::product::kName) + "Render.exe";
#else
            const juce::String name = juce::String(pg::product::kName) + "Render";
#endif
            const juce::File r = ownFile().getSiblingFile(name);
            if (!r.existsAsFile())
                return {};
            return "\n\nTHE RENDERER\n" + name.toStdString() + ", beside this server (" + r.getFullPathName().toStdString()
                 + "), renders and measures a program from a shell with the plugin's own code, the same bits as "
                   "measure_output and trace's export, with nothing open: the program's files (a folder) and measure_output's "
                   "JSON in (-r, -d name=value), the report on stdout, a WAV (-w), the fields as a CSV (-f, -c) and the "
                   "metrics as JSON (-m) out; exit 2 when it does not compile, 3 when it stopped; --help says the rest. Only "
                   "for a client that runs commands on the user's computer (Claude Desktop does not); it changes nothing in "
                   "the plugin.\n";
        }

        void guide(const std::string& part, Then then)
        {
            // The part always named: a plugin answers a guide request without one (a 0.2.0 server's) with all of it.
            firstOf("guide", object({ { "part", str(part.empty() ? std::string("start") : part) } }), [](const juce::var& g) { return g.isString(); },
                    [part, then](Got g, const juce::var& r, const std::string& why) {
                        if (g == Got::result)
                        {
                            then(textContent(r.toString().toStdString() + rendererNote(part)));
                            return;
                        }
                        if (g == Got::error)
                        {
                            then(textContent(why, true));        // a part the plugin does not have
                            return;
                        }
                        const std::string dir = pg::mcp::folder();
                        const juce::File cached = juce::File(str(dir)).getChildFile("guide.md");
                        if (dir.empty() || !cached.existsAsFile())
                        {
                            then(textContent(std::string("The guide comes from the plugin: ask the user to open ") + pg::product::kName + " once.", true));
                            return;
                        }
                        bool found = true;
                        const std::string text = pg::mcp::guide::part(cached.loadFileAsString().toStdString(), part,
                                                                      [](const std::string& file) {
                                                                          const pg::LibraryFile* f = pg::findLibraryFile(file);
                                                                          return f != nullptr ? std::string(f->source) : std::string();
                                                                      },
                                                                      found);
                        then(textContent(found ? text + rendererNote(part) : text, !found));
                    });
        }

        // ---- the GUI sandbox (sandbox/SandboxProtocol.h) ----------------------------------------------------------------
        // Sandboxes by number, in a helper process started on the first call. Claude Desktop runs one server for the
        // extension, so its conversations share it: each open makes a sandbox with a number of its own (each answer names
        // it, "Sandbox #3"), and a call naming one (`sandbox`) acts on that one, whichever another conversation opened
        // since. The helper holds one at a time; the server keeps the newest kSandboxesKept as the helper last said they
        // are (their `state`: sbKept_, the one in the helper sbState_), and puts the one asked for in the helper first
        // (`load`), as it does in a helper started again (one that died, was killed at its deadline, or was ended after
        // sbIdleMs_ idle). apply needs the number. Requests go one at a time, queued, each with a deadline (sbMs_): past
        // it the helper is killed and the call says so. Never a blocking write: what the helper has not taken waits in
        // sbOutbox_ (POLLOUT), as an instance's does; never a blocking wait for its end either (sbReap_).
        using SandboxDone = std::function<void(bool ok, const juce::var& reply, const std::string& why)>;

        static constexpr std::size_t kSandboxesKept = 8;

        struct SandboxJob
        {
            juce::var msg;                               // the request (its id set when sent; `expect`: the sandbox it is for)
            std::string client;                          // the client's request it serves (key(id)); "" for the server's own
            SandboxDone done;
        };

        static int numberOf(const juce::var& state) { return state.isObject() ? static_cast<int>(state["number"]) : 0; }

        // The number before this server's first sandbox: drawn at random (10000 to 89999), so that a number given before
        // Claude Desktop started the extension again (in yesterday's conversation) names none of this server's.
        static int firstSandboxNumber()
        {
            std::random_device random;
            return 10000 + static_cast<int>(random() % 80000u);
        }

        // A sandbox kept (its state as the helper last said it), by its number; nullptr when none is.
        const juce::var* keptSandbox(int number) const
        {
            for (const juce::var& k : sbKept_)
                if (numberOf(k) == number)
                    return &k;
            return nullptr;
        }

        void keepSandbox(const juce::var& state)
        {
            const int n = numberOf(state);
            sbKept_.erase(std::remove_if(sbKept_.begin(), sbKept_.end(), [n](const juce::var& k) { return numberOf(k) == n; }), sbKept_.end());
            sbKept_.push_front(state);
            while (sbKept_.size() > kSandboxesKept)
                sbKept_.pop_back();
        }

        void forgetSandbox(int number)
        {
            sbKept_.erase(std::remove_if(sbKept_.begin(), sbKept_.end(), [number](const juce::var& k) { return numberOf(k) == number; }),
                          sbKept_.end());
        }

        static std::string noSandbox(int number)
        {
            return "There is no sandbox #" + std::to_string(number) + " now (it was closed, more than " + std::to_string(kSandboxesKept)
                 + " were opened since, or Claude Desktop started the extension again)";
        }

        std::string helperPath() const
        {
            const std::string var = std::string(pg::product::kEnvPrefix) + "GUI_SANDBOX";
            if (const char* v = std::getenv(var.c_str()); v != nullptr && *v != '\0')
                return v;
            return ownFile().getSiblingFile(str(pg::sandbox::helperName())).getFullPathName().toStdString();
        }

        // The helper started, on two pipes (its stdin and stdout; its stderr is ours), holding none of our other
        // descriptors (an instance's socket kept open by it would outlive our closing it).
        bool startHelper(std::string& why)
        {
            const std::string path = helperPath();
#if defined(_WIN32)
            if (!pg::mcp::pathExists(path))
            {
                why = "its helper is not there (" + path + ")";
                return false;
            }
            // Its stdin and stdout on two pipes, bridged to sockets the loop polls (McpProtocol.h); its stderr ours.
            // Only those three handles are inherited (the handle list): it holds none of our sockets.
            SECURITY_ATTRIBUTES sa{ sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
            HANDLE inRead = nullptr, inWrite = nullptr, outRead = nullptr, outWrite = nullptr;
            if (!CreatePipe(&inRead, &inWrite, &sa, 0))
            {
                why = "no pipe";
                return false;
            }
            if (!CreatePipe(&outRead, &outWrite, &sa, 0))
            {
                CloseHandle(inRead);
                CloseHandle(inWrite);
                why = "no pipe";
                return false;
            }
            SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);
            SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
            HANDLE err = nullptr;
            const HANDLE ourErr = GetStdHandle(STD_ERROR_HANDLE);
            if (ourErr != nullptr && ourErr != INVALID_HANDLE_VALUE)
                DuplicateHandle(GetCurrentProcess(), ourErr, GetCurrentProcess(), &err, 0, TRUE, DUPLICATE_SAME_ACCESS);
            std::vector<HANDLE> inherit{ inRead, outWrite };
            if (err != nullptr)
                inherit.push_back(err);
            SIZE_T attrBytes = 0;
            InitializeProcThreadAttributeList(nullptr, 1, 0, &attrBytes);
            std::vector<char> attrs(attrBytes);
            auto* list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrs.data());
            bool started = false;
            PROCESS_INFORMATION pi{};
            if (InitializeProcThreadAttributeList(list, 1, 0, &attrBytes))
            {
                if (UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit.data(),
                                              inherit.size() * sizeof(HANDLE), nullptr, nullptr))
                {
                    STARTUPINFOEXW si{};
                    si.StartupInfo.cb = sizeof si;
                    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
                    si.StartupInfo.hStdInput = inRead;
                    si.StartupInfo.hStdOutput = outWrite;
                    si.StartupInfo.hStdError = err;
                    si.lpAttributeList = list;
                    const std::wstring exe = pg::mcp::wide(path);
                    std::wstring line = L"\"" + exe + L"\"";
                    started = CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, TRUE,
                                             EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW, nullptr, nullptr,
                                             &si.StartupInfo, &pi) != 0;
                }
                DeleteProcThreadAttributeList(list);
            }
            const DWORD failure = GetLastError();
            CloseHandle(inRead);
            CloseHandle(outWrite);
            if (err != nullptr)
                CloseHandle(err);
            if (!started)
            {
                CloseHandle(inWrite);
                CloseHandle(outRead);
                why = "its helper did not start (Windows error " + std::to_string(failure) + ")";
                return false;
            }
            CloseHandle(pi.hThread);
            const ChildId pid = static_cast<ChildId>(pi.dwProcessId);
            children()[pid] = pi.hProcess;
            const int toChild[2] = { -1, pg::mcp::bridgeTo(inWrite) };
            const int fromChild[2] = { pg::mcp::bridgeFrom(outRead, true), -1 };
            if (toChild[1] < 0 || fromChild[0] < 0)
            {
                if (toChild[1] >= 0)
                    pg::mcp::closeFd(toChild[1]);
                if (fromChild[0] >= 0)
                    pg::mcp::closeFd(fromChild[0]);
                killChild(pid);
                sbReap_.push_back(pid);
                why = "its helper could not be reached (no socket)";
                return false;
            }
            for (const int fd : { toChild[1], fromChild[0] })
                pg::mcp::nonBlocking(fd);
#else
            if (access(path.c_str(), X_OK) != 0)
            {
                why = "its helper is not there (" + path + ")";
                return false;
            }
            int toChild[2], fromChild[2];
            if (pipe(toChild) != 0)
            {
                why = "no pipe";
                return false;
            }
            if (pipe(fromChild) != 0)
            {
                close(toChild[0]);
                close(toChild[1]);
                why = "no pipe";
                return false;
            }
            posix_spawn_file_actions_t fa;
            posix_spawn_file_actions_init(&fa);
            posix_spawn_file_actions_adddup2(&fa, toChild[0], 0);
            posix_spawn_file_actions_adddup2(&fa, fromChild[1], 1);
            posix_spawnattr_t attr;
            posix_spawnattr_init(&attr);
#if defined(POSIX_SPAWN_CLOEXEC_DEFAULT)
            posix_spawn_file_actions_addinherit_np(&fa, 2);
            posix_spawnattr_setflags(&attr, POSIX_SPAWN_CLOEXEC_DEFAULT);
#elif defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 34))
            posix_spawn_file_actions_addclosefrom_np(&fa, 3);   // Linux: its pipes and stderr alone
#endif
            char* argv[] = { const_cast<char*>(path.c_str()), nullptr };
            pid_t pid = -1;
            const int rc = posix_spawn(&pid, path.c_str(), &fa, &attr, argv, environ);
            posix_spawn_file_actions_destroy(&fa);
            posix_spawnattr_destroy(&attr);
            close(toChild[0]);
            close(fromChild[1]);
            if (rc != 0)
            {
                close(toChild[1]);
                close(fromChild[0]);
                why = "its helper did not start (" + std::string(std::strerror(rc)) + ")";
                return false;
            }
            for (const int fd : { toChild[1], fromChild[0] })
            {
                pg::mcp::nonBlocking(fd);
                fcntl(fd, F_SETFD, FD_CLOEXEC);
            }
#endif
            sbPid_ = pid;
            sbIn_ = toChild[1];
            sbOut_ = fromChild[0];
            sbReader_ = std::make_unique<pg::mcp::LineReader>(sbOut_);
            sbOutbox_.clear();
            sbUsed_ = Clock::now();
            ++sbSerial_;
            std::cerr << "sandbox: started its helper, pid " << pid << std::endl;
            return true;
        }

        // The helper's pipes closed and the helper forgotten (its process reaped later: sbReap_).
        void dropHelper()
        {
            if (sbIn_ >= 0)
                pg::mcp::closeFd(sbIn_);
            if (sbOut_ >= 0)
                pg::mcp::closeFd(sbOut_);
            if (sbPid_ > 0)
                sbReap_.push_back(sbPid_);
            sbPid_ = -1;
            sbIn_ = sbOut_ = -1;
            sbReader_.reset();
            sbOutbox_.clear();
            ++sbSerial_;
        }

        // The helper ended on purpose (idle, or closed; nothing waits for it): it reads the end of its stdin and quits.
        void retireHelper(const std::string& why)
        {
            if (sbPid_ > 0)
                std::cerr << "sandbox: its helper ended (" << why << ")" << std::endl;
            dropHelper();
        }

        // The helpers ended, reaped as they go (never a waitpid that blocks: one stuck in the kernel takes its time).
        void reapHelpers()
        {
            sbReap_.erase(std::remove_if(sbReap_.begin(), sbReap_.end(),
                                         [](ChildId p) {
                                             int code = 0;
                                             return childEnded(p, code) == 1;
                                         }),
                          sbReap_.end());
        }

        // The helper is gone (it closed its end, stopped reading, or is killed here: `kill`); the request it had fails
        // with `why`, and the next one starts it again.
        void helperGone(const std::string& why, bool kill = false)
        {
            if (sbPid_ > 0)
            {
                int code = -1;
                const int ended = kill ? 0 : childEnded(sbPid_, code);
                if (ended == 0)
                    killChild(sbPid_);           // hung, or closed its end and lingers: of no use either way (reaped later)
                const bool quit = ended == 1 && code == 0;
                std::cerr << "sandbox: its helper ended (" << why << (quit ? ", exit 0" : "") << ")" << std::endl;
                if (ended == 1)
                    sbPid_ = -1;                 // reaped already
                if (!quit && !sbState_.isVoid())
                    sbNote_ = "(The sandbox's helper had stopped; it started again, with the panel as it was.)";
            }
            dropHelper();
            if (sbBusy_)
            {
                SandboxJob job = std::move(*sbBusy_);
                sbBusy_.reset();
                sbNote_.clear();
                job.done(false, juce::var(), "the sandbox's helper " + why + "; it starts again, with the panel as it was, on the next call");
            }
            pumpSandbox();
        }

        // Its replies: the one it owes, then the next request. A reply's `state` is the sandbox in the helper now (kept);
        // render's `area` goes into it.
        void onHelper()
        {
            if (!sbReader_ || !sbReader_->readSome())
            {
                helperGone("closed its end (it quit or crashed)");
                return;
            }
            std::string line;
            while (sbReader_ && sbReader_->take(line))
            {
                juce::var r;
                pg::json::parse(str(line), r, kLineDepth);
                if (!sbBusy_ || static_cast<int>(r["id"]) != sbBusyId_)
                    continue;                            // a reply nobody waits for
                sbUsed_ = Clock::now();
                SandboxJob job = std::move(*sbBusy_);
                sbBusy_.reset();
                if (r["state"].isObject())
                {
                    // One closed while the request was at work stays closed (the helper holds it, so none other).
                    const bool closed = sbClosed_.count(numberOf(r["state"])) != 0;
                    sbState_ = closed ? juce::var() : r["state"];
                    if (!closed)
                        keepSandbox(sbState_);
                }
                if (r["area"].isArray())
                    if (juce::DynamicObject* o = sbState_.getDynamicObject())
                        o->setProperty("area", r["area"]);   // the kept copy too: it is the same object
                job.done(static_cast<bool>(r["ok"]), r, {});
                pumpSandbox();
                return;
            }
        }

        // A request for the helper, answered to `done` (never twice); `client`: the client's request (dropped when it
        // is cancelled before it is sent).
        void sandboxAsk(const juce::var& msg, const std::string& client, SandboxDone done)
        {
            sbQueue_.push_back({ msg, client, std::move(done) });
            pumpSandbox();
        }

        void pumpSandbox()
        {
            while (!sbBusy_ && !sbQueue_.empty())
            {
                if (!sbQueue_.front().client.empty() && open_.count(sbQueue_.front().client) == 0)
                {
                    sbQueue_.pop_front();                // cancelled meanwhile
                    continue;
                }
                // The sandbox the request is for (`expect`), put in the helper first when it holds another.
                juce::var load;
                if (const juce::var want = sbQueue_.front().msg["expect"]; !want.isVoid())
                {
                    const int n = static_cast<int>(want);
                    const juce::var* kept = keptSandbox(n);
                    if (kept == nullptr)
                    {
                        SandboxJob job = std::move(sbQueue_.front());
                        sbQueue_.pop_front();
                        job.done(false, juce::var(), noSandbox(n) + ": open it again (text: its .gui) to go on");
                        continue;
                    }
                    if (sbPid_ < 0 || numberOf(sbState_) != n)
                        load = *kept;
                }
                if (sbPid_ < 0)
                {
                    std::string why;
                    if (!startHelper(why))
                    {
                        std::deque<SandboxJob> failed;
                        failed.swap(sbQueue_);
                        for (SandboxJob& j : failed)
                            j.done(false, juce::var(), why);
                        return;
                    }
                    // A helper started again holds the sandbox as it was before what is asked of it now (so that an open
                    // that fails leaves it so, as it would have in the helper that ended).
                    if (load.isVoid() && !sbState_.isVoid())
                        load = sbState_;
                }
                SandboxJob job = std::move(sbQueue_.front());
                sbQueue_.pop_front();
                sbBusyId_ = sbNext_++;
                if (juce::DynamicObject* o = job.msg.getDynamicObject())
                {
                    o->setProperty("id", sbBusyId_);
                    if (!load.isVoid())
                        o->setProperty("load", load);
                }
                sbOutbox_ += juce::JSON::toString(job.msg, true).toStdString() + "\n";
                sbDeadline_ = Clock::now() + std::chrono::milliseconds(sbMs_);
                sbUsed_ = Clock::now();
                sbBusy_ = std::move(job);
                if (!flushPipe(sbIn_, sbOutbox_))
                {
                    helperGone("could not be written to");
                    return;
                }
            }
        }

        // The files of instance `instance`'s program, read through its get_status (files "all", peek: read only, live,
        // and unseen by the plugin's record of what MCP was last told, so that the user's changes still reach Claude's
        // next result), to `then` (false, and why, when it could not).
        void instanceFiles(const std::string& instance, const std::string& client,
                           std::function<void(bool, std::vector<std::pair<std::string, std::string>>, const std::string&)> then,
                           int ms = 20000)
        {
            ask(instance, "call", object({ { "name", "get_status" }, { "arguments", object({ { "files", "all" }, { "peek", true } }) } }), ms,
                false, client, [then](Got g, const juce::var& r, const std::string& why) {
                    if (g != Got::result || static_cast<bool>(r["isError"]))
                    {
                        then(false, {}, g == Got::result ? firstText(r) : why);
                        return;
                    }
                    std::string all;
                    if (const juce::Array<juce::var>* c = r["content"].getArray())
                        for (const juce::var& b : *c)
                            if (b["type"].toString() == "text")
                                all += b["text"].toString().toStdString() + "\n";
                    then(true, filesIn(all), {});
                });
        }

        // A sandbox reply as the tool's result: its picture (render's) and its text, the note of a helper started again
        // first.
        juce::var sandboxResult(bool ok, const juce::var& r, const std::string& why)
        {
            juce::Array<juce::var> content;
            std::string text = r.isVoid() ? "The sandbox could not do it: " + why + "." : r["text"].toString().toStdString();
            if (!sbNote_.empty() && ok)
            {
                text = sbNote_ + "\n" + text;
                sbNote_.clear();
            }
            if (ok && r.hasProperty("png"))
                content.add(object({ { "type", "image" }, { "data", r["png"] }, { "mimeType", "image/png" } }));
            content.add(object({ { "type", "text" }, { "text", str(text) } }));
            return object({ { "content", content }, { "isError", !ok } });
        }

        std::string instanceName(const std::string& instance) const { return std::string(kInstrument ? "Synth " : "Effect ") + instance; }

        // A sandbox's .gui (its name and text), as kept.
        static std::pair<std::string, std::string> guiOf(const juce::var& state)
        {
            const std::string name = state["gui"].toString().toStdString();
            if (const juce::Array<juce::var>* f = state["files"].getArray())
                for (const juce::var& x : *f)
                    if (x["name"].toString().toStdString() == name)
                        return { name, x["text"].toString().toStdString() };
            return { name, {} };
        }

        void sandboxTool(const juce::var& id, const juce::var& args)
        {
            const std::string action = args["action"].toString().toStdString();
            const std::string wanted = args["instance"].toString().trim().toStdString();
            const juce::var detail = args["detail"];
            // The sandbox the call names (`sandbox`, its number), 0 when it names none.
            const juce::var named = args["sandbox"];
            const int number = named.isInt() || named.isInt64() || named.isDouble() ? static_cast<int>(named)
                             : named.isString() ? named.toString().retainCharacters("0123456789").getIntValue()
                                                : 0;
            const auto answer = [this, id](bool ok, const juce::var& r, const std::string& why) { reply(id, sandboxResult(ok, r, why)); };
            // What the call gives; a property null is not given (a client may fill in every optional one so).
            const auto copy = [args](juce::DynamicObject& o, std::initializer_list<const char*> keys) {
                for (const char* k : keys)
                    if (!args[k].isVoid())
                        o.setProperty(k, args[k]);
            };
            if (action == "open")
            {
                const std::string from = args["from"].toString().toStdString();
                if (from == "instance")
                {
                    withInstance(id, wanted, [this, id, copy, answer](const std::string& instance) {
                        instanceFiles(instance, key(id), [this, id, copy, instance, answer](bool ok, std::vector<std::pair<std::string, std::string>> files,
                                                                                           const std::string& why) {
                            if (!ok)
                            {
                                reply(id, textContent("Could not read the " + std::string(kThing) + "'s program: " + why, true));
                                return;
                            }
                            juce::Array<juce::var> list;
                            for (const auto& [name, text] : files)
                                list.add(object({ { "name", str(name) }, { "text", str(text) } }));
                            juce::var msg = object({ { "op", "open" }, { "from", "files" }, { "files", list }, { "number", ++sbOpens_ },
                                                     { "origin", str("the program of " + instanceName(instance) + " (read only)") } });
                            copy(*msg.getDynamicObject(), { "dials", "detail" });
                            sandboxAsk(msg, key(id), answer);
                        });
                    });
                    return;
                }
                if (!from.empty() && from != "blank" && from != "file")
                {
                    reply(id, textContent("from is blank, instance or file (or give text alone: that .gui).", true));
                    return;
                }
                juce::var msg = object({ { "op", "open" }, { "number", ++sbOpens_ } });
                juce::DynamicObject& o = *msg.getDynamicObject();
                o.setProperty("from", from == "file" ? "file" : (!args["text"].isVoid() && from.empty() ? "text" : "blank"));
                copy(o, { "path", "text", "dials", "detail" });
                sandboxAsk(msg, key(id), answer);
                return;
            }
            if (action == "edit" || action == "render")
            {
                juce::var msg = object({ { "op", str(action) } });
                juce::DynamicObject& o = *msg.getDynamicObject();
                if (action == "edit")
                    copy(o, { "text", "edits", "dials", "detail" });
                else
                {
                    copy(o, { "width", "height", "theme", "page", "values" });
                    o.setProperty("cap", detail.toString() == "high" ? 0 : static_cast<int>(kPictureBytes));
                }
                if (number > 0)
                    o.setProperty("expect", number);    // that sandbox, put in the helper first if another is there
                else if (sbState_.isVoid())
                {
                    reply(id, textContent("Nothing is open in the sandbox: open it first (a blank panel, the open plugin's, a file "
                                          "the user named, or a .gui as text).", true));
                    return;
                }
                sandboxAsk(msg, key(id), answer);
                return;
            }
            if (action == "apply")
            {
                // By number only: another conversation may have opened a sandbox since this one's.
                if (number <= 0)
                {
                    reply(id, textContent("Nothing was applied: apply needs sandbox, the number of the sandbox to apply (its answers "
                                          "name it, Sandbox #n: the one you designed).", true));
                    return;
                }
                const juce::var* kept = keptSandbox(number);
                if (kept == nullptr)
                {
                    reply(id, textContent(noSandbox(number) + ", so nothing was applied: open it again (text: its .gui) and apply that.", true));
                    return;
                }
                const juce::var st = *kept;
                if (instances_.empty())
                {
                    discover();
                    if (instances_.empty())
                    {
                        const auto [guiName, text] = guiOf(st);
                        reply(id, textContent("No " + std::string(kThing) + " is open (" + pg::product::kName + "), so nothing was applied. "
                                              "Sandbox #" + std::to_string(number) + "'s " + guiName + " is below. Tell the user how to "
                                              "use it: open " + pg::product::kName + " and ask you again to apply it, or paste it in "
                                              "place of the program's .gui file in the plugin's editor (into a new tab named panel.gui "
                                              "when it has none) and press RUN.\n\n" + text, false));
                        return;
                    }
                }
                // One deadline from the request (callMs_, under Claude Desktop's own), each ask given what is left of it.
                const Clock::time_point until = Clock::now() + std::chrono::milliseconds(callMs_);
                withInstance(id, wanted, [this, id, st, until](const std::string& instance) { applyTo(id, instance, st, until); });
                return;
            }
            if (action == "close")
            {
                const int n = number > 0 ? number : numberOf(sbState_);
                const bool here = n > 0 && numberOf(sbState_) == n;
                const bool kept = n > 0 && keptSandbox(n) != nullptr;
                forgetSandbox(n);
                if (here || kept)
                    sbClosed_.insert(n);                 // for a request for it at work or waiting now (onHelper)
                if (!here)
                {
                    reply(id, textContent(n <= 0 ? std::string("The sandbox is closed.")
                                          : kept ? "Sandbox #" + std::to_string(n) + " is closed."
                                                 : "There was no sandbox #" + std::to_string(n) + " open: nothing to close."));
                    return;
                }
                // The one in the helper: the helper ends too, unless another conversation's request is at work or waits
                // (it ends when idle then).
                sbState_ = juce::var();
                sbNote_.clear();
                const bool ends = sbPid_ > 0 && !sbBusy_ && sbQueue_.empty();
                if (ends)
                    retireHelper("closed");              // it reads the end of its stdin and quits; reaped later
                reply(id, textContent("Sandbox #" + std::to_string(n) + " is closed" + (ends ? " (its helper ended)." : ".")));
                return;
            }
            reply(id, textContent("action is open, edit, render, apply or close.", true));
        }

        // A tool result's line of what the user changed since the last MCP call (ChatAgent::mcpHint, its first text
        // block), "" when it has none.
        static std::string hintOf(const juce::var& result)
        {
            const juce::Array<juce::var>* c = result["content"].getArray();
            if (c == nullptr || c->size() < 2 || (*c)[0]["type"].toString() != "text")
                return {};
            const std::string t = (*c)[0]["text"].toString().toStdString();
            return t.find("since the last MCP call here") != std::string::npos ? t : std::string();
        }

        // A tool result's text blocks but its hint (hintOf), joined: what the tool itself said.
        static std::string textAfterHint(const juce::var& result)
        {
            std::string out;
            const bool hinted = !hintOf(result).empty();
            if (const juce::Array<juce::var>* c = result["content"].getArray())
                for (int k = hinted ? 1 : 0; k < c->size(); ++k)
                    if ((*c)[k]["type"].toString() == "text")
                        out += (out.empty() ? "" : "\n") + (*c)[k]["text"].toString().toStdString();
            return out;
        }

        // apply: sandbox `st`'s .gui written into instance `instance`'s program (into its own .gui file when it has one,
        // else as panel.gui), and run there, so that it shows; what changed said, and what the user changed since the
        // last MCP call (write_file's hint), as any other result says it.
        void applyTo(const juce::var& id, const std::string& instance, const juce::var& st, Clock::time_point until)
        {
            if (!stillOpen(id))
                return;                                  // cancelled while the instance was found: nothing written
            const std::string text = guiOf(st).second;
            const int number = numberOf(st);
            // What is left of the request's deadline, for each ask (a millisecond at least: past it, an ask expires at once).
            const auto left = [until] {
                const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(until - Clock::now()).count();
                return static_cast<int>(std::clamp<long long>(ms, 1, 1000000));
            };
            const std::string late = "Still running after " + std::to_string(callMs_ / 1000) + " s, longer than a call may take here, so the "
                                   + std::string(kThing) + " was asked to stop it";
            instanceFiles(instance, key(id), [this, id, instance, text, number, left, late](bool ok, std::vector<std::pair<std::string, std::string>> files,
                                                                                          const std::string& why) {
                if (!ok)
                {
                    reply(id, textContent("Could not read the " + std::string(kThing) + "'s program, so nothing was applied: " + why, true));
                    return;
                }
                std::string target = "panel.gui", before;
                bool had = false;
                for (const auto& [name, t] : files)
                    if (name.size() > 4 && name.compare(name.size() - 4, 4, ".gui") == 0)
                    {
                        target = name;                   // the interface is the program's first .gui file
                        before = t;
                        had = true;
                        break;
                    }
                const std::string thing = kThing;
                ask(instance, "call", object({ { "name", "write_file" }, { "arguments", object({ { "name", str(target) }, { "content", str(text) } }) } }),
                    left(), true, key(id),
                    [this, id, instance, target, text, before, had, number, thing, left, late](Got g, const juce::var& w, const std::string& why2) {
                        if (g == Got::late)
                        {
                            reply(id, textContent(late + ": " + target + " may or may not have been written. Check the plugin's "
                                                  "state before going on.", true));
                            return;
                        }
                        if (g != Got::result || static_cast<bool>(w["isError"]))
                        {
                            // Its refusal, not the line of what changed since the last MCP call before it.
                            reply(id, textContent("The " + thing + " did not take it, so nothing was applied: "
                                                  + (g == Got::result ? textAfterHint(w) : why2), true));
                            return;
                        }
                        const std::string hint = hintOf(w);
                        ask(instance, "call", object({ { "name", "run_program" }, { "arguments", juce::var(new juce::DynamicObject()) } }), left(), true,
                            key(id), [this, id, instance, target, text, before, had, number, thing, hint, late](Got g3, const juce::var& run, const std::string& why3) {
                                const auto [added, removed] = lineChanges(before, text);
                                const bool ran = g3 == Got::result && !static_cast<bool>(run["isError"]);
                                std::string said = (hint.empty() ? std::string() : hint + "\n") + "Applied sandbox #" + std::to_string(number)
                                                 + " to " + instanceName(instance) + ": wrote " + target + " into its program ("
                                                 + std::to_string(lineCount(text)) + " lines; "
                                                 + (!had ? std::string("it had no .gui file")
                                                         : before == text ? std::string("the same as it was")
                                                                          : "it had " + std::to_string(lineCount(before)) + ": +" + std::to_string(added)
                                                                                + " -" + std::to_string(removed) + " lines")
                                                 + (ran                 ? ") and ran it, so the user sees it in the plugin's PANEL view. "
                                                    : g3 == Got::result ? ") and ran it, but the run failed, so the PANEL view does not "
                                                                          "show it yet. "
                                                                        : ") and asked it to run it. ");
                                if (g3 == Got::late)
                                    said += late + ".";
                                else if (g3 != Got::result)
                                    said += "The run did not answer: " + why3 + ".";
                                else
                                {
                                    std::string runText;
                                    if (const juce::Array<juce::var>* c = run["content"].getArray())
                                        for (const juce::var& b : *c)
                                            if (b["type"].toString() == "text")
                                                runText += b["text"].toString().toStdString() + "\n";
                                    said += "The run:\n" + runText;
                                }
                                reply(id, textContent(said, !ran));
                            });
                    });
            }, left());
        }

        // ---- the prompts: requests the user picks in Claude Desktop ------------------------------------------------------
        // Those whose tools `tools` has (all of them when it is void: no instance, no tools.json).
        juce::var promptList(const juce::var& tools) const
        {
            juce::Array<juce::var> out;
            const auto arg = [](const char* n, const char* d, bool required) {
                return object({ { "name", n }, { "description", d }, { "required", required } });
            };
            for (const PromptInfo& p : prompts())
            {
                if (!offered(p, tools))
                    continue;
                juce::Array<juce::var> args;
                std::string description;
                const std::string name = p.name;
                if (name == "make_a_sound")
                {
                    args.add(arg("sound", kInstrument ? "What it should sound like: \"a warm pad with a slow filter sweep\""
                                                      : "What it should do: \"a tape delay with a little wow\"", true));
                    description = kInstrument ? "Describe a sound; Claude builds it in the synth and sets its dials."
                                              : "Describe an effect; Claude builds it in the plugin and sets its dials.";
                }
                else if (name == "improve_the_sound")
                {
                    args.add(arg("change", "What to change: \"brighter\", \"less harsh\", \"more movement\"", false));
                    description = std::string("Claude listens (looks at what plays now, measures it and looks at it) and makes what the ")
                                + kThing + " plays better.";
                }
                else if (name == "explain_the_sound")
                    description = std::string("Claude explains, in plain words, what the ") + kThing + " plays now and what each dial does.";
                else if (name == "fix_what_i_hear")
                {
                    args.add(arg("what", "What you hear: \"a click on fast notes\", \"it crackles with the drive up\", \"it goes silent\"", true));
                    args.add(arg("when", "When it happens: \"in the chorus\", \"on high notes\", \"after a minute\"", false));
                    description = std::string("Tell Claude what sounds wrong (a click, a crackle, silence, a sound that blows up); it "
                                              "finds where it comes from in the ") + kThing + ", fixes it, and tells you how to check.";
                }
                out.add(object({ { "name", p.name }, { "title", p.title }, { "description", str(description) }, { "arguments", args } }));
            }
            return out;
        }

        static bool offered(const PromptInfo& p, const juce::var& tools)
        {
            const juce::Array<juce::var>* a = tools.getArray();
            if (a == nullptr)
                return true;
            for (const char* need : p.needs)
                if (std::none_of(a->begin(), a->end(), [need](const juce::var& t) { return t["name"].toString() == need; }))
                    return false;
            return true;
        }

        void prompt(const juce::var& id, const juce::var& params)
        {
            const std::string name = params["name"].toString().toStdString();
            const juce::var a = params["arguments"];
            const auto info = std::find_if(prompts().begin(), prompts().end(), [&](const PromptInfo& p) { return name == p.name; });
            if (info == prompts().end())
            {
                fail(id, -32602, "There is no prompt " + name);
                return;
            }
            const std::string thing = std::string(kThing) + " (" + pg::product::kName + ")";
            const auto arg = [&](const char* k) { return juce::String(a[k].toString()).trim().toStdString(); };
            std::string text;
            if (name == "make_a_sound")
                text = "In the " + thing + ", make this: " + arg("sound")
                     + ". Read its guide first if you have not in this conversation, build it, run it, measure it and look at it, fix "
                       "what is wrong, and leave its dials at good settings. Then tell me in a few plain sentences what you made and "
                       "how to play it.";
            else if (name == "improve_the_sound")
                text = "Listen to what the " + thing + " plays now: start from what it is doing in my song as it is, then measure it "
                       "and look at it. " + (arg("change").empty() ? std::string("Make it sound better") : "Make it " + arg("change"))
                     + ", keeping what already works. Tell me briefly what you changed and why.";
            else if (name == "explain_the_sound")
                text = "Explain in plain words what the " + thing + " plays now: start from what it is doing in my song as it is, then "
                       "how the sound is made and what each of its dials does. Read its program and measure it; change nothing.";
            else
                text = "Something in the " + thing + " sounds wrong: " + arg("what") + (arg("when").empty() ? std::string() : ", " + arg("when"))
                     + ". Find out why and fix it:\n"
                       "1. First hear what it plays now in my song, as it is, before you guess.\n"
                       "2. If it happens only while I play, tell me you will record me and what to play, record me playing it, "
                       "and work from that recording; otherwise work from what I told you.\n"
                       "3. Reproduce it away from my song (on my recording, or on notes and moves you write), so you can study "
                       "it without me.\n"
                       "4. Find where it starts: the moment, the note, and the part of the program that goes wrong first.\n"
                       "5. Try a fix on a copy, without changing what I hear, and play it the same way against what plays now "
                       "until you know it works; then put it in.\n"
                       "6. Set a check, on a passage like mine, so it stays fixed.\n"
                       "7. Tell me in a few plain sentences what was wrong, what you changed, and what to play to hear that it is gone.";
            const auto finish = [this, id](const std::string& t) {
                juce::Array<juce::var> messages;
                messages.add(object({ { "role", "user" }, { "content", object({ { "type", "text" }, { "text", str(t) } }) } }));
                reply(id, object({ { "description", "" }, { "messages", messages } }));
            };
            withTools([this, id, info, text, finish](const juce::var& tools) {
                if (!offered(*info, tools))
                {
                    fail(id, -32602, std::string("The prompt ") + info->name + " needs tools this " + kThing + " does not have");
                    return;
                }
                // The plugin's state, when it is clear which instance (the target): what Claude would read first anyway.
                const std::string which = targetId();
                if (!info->state || which.empty())
                {
                    finish(text);
                    return;
                }
                ask(which, "call", object({ { "name", "get_status" }, { "arguments", juce::var(new juce::DynamicObject()) } }), kQuickMs, false, {},
                    [text, finish](Got g, const juce::var& r, const std::string&) {
                        const std::string state = g == Got::result && !static_cast<bool>(r["isError"]) ? firstText(r) : std::string();
                        finish(state.empty() ? text : text + "\n\n(What the plugin reports now:)\n" + state);
                    });
            });
        }

        std::map<std::string, Instance> instances_;
        uint64_t serials_ = 0;                           // the connections made so far
        std::list<Ask> asks_;
        std::set<std::string> open_;                     // the client's requests not answered yet (key(id))
        bool listedPlain_ = false;                       // the last tools/list had none of the plugin's tools
        bool oldTitles_ = false;                         // a client of MCP before 2025-06-18: titles in the annotations
        const int callMs_ = callDeadlineMs();
        // The GUI sandbox's helper (above): its process and pipes (non-blocking), its connection's number (a helper
        // started again is another), the requests waiting and the one it works on, the sandbox in it as it last said it
        // is and the newest kept, when it was last used, and the helpers ended but not yet reaped.
        ChildId sbPid_ = -1;
        int sbIn_ = -1, sbOut_ = -1;
        uint64_t sbSerial_ = 0;
        std::unique_ptr<pg::mcp::LineReader> sbReader_;
        std::string sbOutbox_;
        std::deque<SandboxJob> sbQueue_;
        std::optional<SandboxJob> sbBusy_;
        int sbBusyId_ = 0, sbNext_ = 1;
        int sbOpens_ = firstSandboxNumber();             // the last sandbox's number (each open the next)
        Clock::time_point sbDeadline_;
        juce::var sbState_;
        std::deque<juce::var> sbKept_;                   // newest first, sbState_ among them (the same object)
        std::set<int> sbClosed_;                         // the numbers of those closed (never given again)
        Clock::time_point sbUsed_;
        std::vector<ChildId> sbReap_;
        std::string sbNote_;                             // said first in the next answer: the helper was started again
        const int sbMs_ = sandboxDeadlineMs();
        const int sbIdleMs_ = sandboxIdleMs();
    };
}

int main()
{
#if defined(_WIN32)
    _setmode(1, _O_BINARY);                      // stdout is the protocol's: no CR before a line feed
#else
    std::signal(SIGPIPE, SIG_IGN);
#endif
    Server server;
    return server.run();
}
