// Source/plugin/ClaudeApi.h: the Claude Messages API over HTTPS (raw HTTP: there is no Anthropic SDK for C++), for the
// chat (ChatAgent.h).
//
//   Transport       POST and GET against a host: https://api.anthropic.com, with the user's own key (or another
//                   provider's server: Providers.h). httpsTransport() is JUCE's WebInputStream; the probes give the
//                   agent a scripted one. A POST's body streams to a callback as it arrives (JUCE's, a line at a
//                   time: its read waits for the whole count asked, so it reads a byte at a time). A redirect is never
//                   followed: the request goes to the host it names or nowhere (a 3xx is returned as it came, with
//                   its location), so a conversation and a key never reach another origin.
//   SseParser       Server-Sent Events: the stream cut into (event, data) pairs, however the chunks fall.
//   MessageBuilder  a streamed message (message_start, content_block_start/delta/stop, message_delta, error) put back
//                   together: its content blocks exactly as the API sent them (thinking blocks with their signatures,
//                   tool_use blocks with their input parsed from the streamed JSON, a compaction block's summary), the
//                   stop reason and the usage (summed over the request's iterations when the API lists them), and
//                   callbacks as text, thinking, tool calls and compactions arrive, for the chat's live view.
//   apiError        an error response's message ("invalid x-api-key"), from its JSON body, or the start of a body that
//                   is none (a proxy's or a firewall's page: bodyText).
//
// Requests are built by ChatAgent; the API version is kApiVersion (2026-10-21: no temperature, top_p or top_k).
#pragma once

#include <juce_core/juce_core.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace playground::claude
{
    inline constexpr const char* kHost = "https://api.anthropic.com";
    inline constexpr const char* kApiVersion = "2026-10-21";

    // The host part of an address ("api.anthropic.com"), for messages.
    std::string hostName(const std::string& host);

    using Headers = std::vector<std::pair<std::string, std::string>>;

    struct HttpResult
    {
        int status = 0;                       // 0: no response (error says why)
        std::string error;                    // a connection failure
        std::string body;                     // the body when it was not streamed (a GET, or an error status)
        int retryAfterSeconds = -1;           // the retry-after header, when there is one
        std::string location;                 // a redirect's (3xx) location header: where it pointed, never followed
        bool cut = false;                     // getLimited's: the connection went before a 200's body was whole, where the
                                              // answer said how long it was (never when onChunk stopped the reading)
    };

    class Transport
    {
    public:
        virtual ~Transport() = default;

        // POST `body` (JSON) to `host` + `path` (host: kHost). A 200's body goes to onChunk as it
        // arrives (false from it stops reading); any other status's body, or a 200's when onChunk is empty, is
        // returned whole. `cancel` set from another thread ends the call soon.
        virtual HttpResult post(const std::string& host, const std::string& path, const std::string& body,
                                const Headers& headers, const std::function<bool(std::string_view)>& onChunk,
                                const std::atomic<bool>& cancel) = 0;
        virtual HttpResult get(const std::string& host, const std::string& path, const Headers& headers,
                               const std::atomic<bool>& cancel) = 0;

        // GET with a 200's body given to onChunk as it arrives (false from it stops reading), and any other status's
        // body returned whole but cut at `maxOther` bytes: so that a caller with a limit (the factory projects,
        // FactoryStore.h) never holds more than it takes, whatever a server sends. `cancel` as above. The default,
        // for a scripted transport that overrides get() alone, is get()'s whole body handed on in one piece.
        virtual HttpResult getLimited(const std::string& host, const std::string& path, const Headers& headers,
                                      const std::function<bool(std::string_view)>& onChunk, std::size_t maxOther,
                                      const std::atomic<bool>& cancel)
        {
            HttpResult r = get(host, path, headers, cancel);
            if (r.status == 200 && r.error.empty())
            {
                (void)onChunk(r.body);
                r.body.clear();
            }
            else if (r.body.size() > maxOther)
            {
                r.body.resize(maxOther);
            }
            return r;
        }
    };

    std::unique_ptr<Transport> httpsTransport();

    class SseParser
    {
    public:
        // Feeds a chunk; calls onEvent(event, data) for each complete event (a blank line ends one).
        void feed(std::string_view chunk, const std::function<void(const std::string&, const std::string&)>& onEvent);

    private:
        std::string line_, event_, data_;
        bool cr_ = false;
    };

    struct Usage
    {
        int64_t input = 0, output = 0, cacheRead = 0, cacheWrite = 0;
        // cacheWrite by the cache's lifetime (usage.cache_creation's ephemeral_5m_input_tokens and
        // ephemeral_1h_input_tokens, over a compaction's iterations too); what no split says counts as five minutes'.
        int64_t cacheWrite5m = 0, cacheWrite1h = 0;
        int64_t costMicroUsd = -1;            // the provider's own cost (OpenRouter's usage.cost), -1 unsaid
        bool reported = false;                // a usage object came (message_start's or message_delta's)
        int compactions = 0;                  // compaction iterations in the request (usage.iterations)
        // The request's input as the API read it, cache reads and writes included: its first iteration's when the
        // usage lists them (a compaction's input is the whole request), else the top-level counts' (0: not said).
        int64_t sent = 0;
        int webSearches = 0, webFetches = 0;  // usage.server_tool_use: searches cost $10 a thousand
        std::string speed;                    // the speed it ran at, "fast" or "standard" (usage.speed); "" unsaid
    };

    class MessageBuilder
    {
    public:
        struct Callbacks
        {
            std::function<void(std::string_view text)> text;           // a text delta
            std::function<void(std::string_view text)> thinking;       // a thinking (summary) delta
            std::function<void(const std::string& name)> toolStart;    // a tool_use block begins
            std::function<void(const std::string& json)> toolInput;    // its input so far (partial JSON)
            // A server tool's call (web_search, web_fetch, code_execution) begins, and its input once complete; a
            // server tool's result block (web_search_tool_result, ...) as it came; a citation of a text block.
            std::function<void(const std::string& name)> serverTool;
            std::function<void(const std::string& name, const juce::var& input)> serverInput;
            std::function<void(const juce::var& block)> serverResult;
            std::function<void(const juce::var& citation)> citation;
            std::function<void(const std::string& from, const std::string& to)> fallback;   // a fallback block
            std::function<void(std::size_t chars)> compaction;         // a compaction block (the summary's size)
        };

        explicit MessageBuilder(Callbacks callbacks = {}) : cb_(std::move(callbacks)) {}

        void event(const std::string& type, const std::string& data);

        bool finished() const noexcept { return finished_; }          // message_stop arrived
        const std::string& stopReason() const noexcept { return stopReason_; }
        const std::string& model() const noexcept { return model_; }
        const std::string& error() const noexcept { return error_; }  // an error event's message
        const std::string& errorType() const noexcept { return errorType_; }   // its type ("overloaded_error")
        const Usage& usage() const noexcept { return usage_; }
        // How many events were meant as JSON (they begin with a '{') and could not be read: what they held is missing.
        int unread() const noexcept { return unread_; }
        // The id of the container the response names ("" for none): where the server tools' code ran.
        const std::string& container() const noexcept { return container_; }

        // The content blocks as received (an array of objects). A tool_use block whose streamed input is not one JSON
        // object and nothing after it, or has an escape JSON lacks, has input {} here and its raw text in
        // invalidToolInputs (by tool_use id).
        juce::var content() const;
        const std::vector<std::pair<std::string, std::string>>& invalidToolInputs() const noexcept { return invalid_; }

    private:
        struct Block
        {
            juce::var object;                 // the block as it stands
            std::string text, thinking, signature, json, summary;
            std::string type;
            juce::Array<juce::var> citations;   // a text block's, as they streamed
        };

        void readUsageExtras(const juce::var& usage);
        void readContainer(const juce::var& holder);

        Callbacks cb_;
        std::vector<Block> blocks_;
        std::string stopReason_, model_, error_, errorType_, container_;
        Usage usage_;
        bool finished_ = false;
        int unread_ = 0;
        std::vector<std::pair<std::string, std::string>> invalid_;
    };

    // The message of an error response ({"type":"error","error":{"type":..,"message":..}}), or the body itself.
    std::string apiError(int status, const std::string& body);

    // Just the message of an error response's body ("" when it has none).
    std::string errorMessage(const std::string& body);

    // An error response's body as UTF-8, for its words: a page that is none, from a proxy, a firewall or a gateway on the
    // way, is in Windows-1252 as a rule (or Latin-1, which it holds), so a byte that is part of no character is read so.
    std::string bodyText(std::string_view body);

    // JSON helpers on juce::var. object() is inline: the request reading (ChatScenario.cpp), which the headless renderer
    // (Source/render) compiles too, needs it without this file's client. parseJson reads what came from outside (none past
    // json::kMaxDepth, Json.h; an escaped NUL and half a surrogate pair, which JUCE's parser refuses with the whole text
    // they stand in, as U+FFFD: a chunk of an answer keeps its words); parseOwnJson what toJson wrote, a tool call's input
    // in it (a chat's file, a copy of a message: to json::kOwnDepth).
    juce::var parseJson(const std::string& text);
    juce::var parseOwnJson(const std::string& text);
    std::string toJson(const juce::var& v);
    inline juce::var object(std::initializer_list<std::pair<const char*, juce::var>> fields)
    {
        auto* o = new juce::DynamicObject();
        for (const auto& [k, v] : fields)
            o->setProperty(k, v);
        return juce::var(o);
    }

    // Whether `t` is one JSON object, with nothing but white space after it and only JSON's escapes in its strings: what
    // JUCE's parser lets pass, as it stops after the first value and takes an unknown escape's letter as it is ("a\.b" as
    // a.b). It takes a value in single quotes, and \' in a string, as they are meant, so both pass here.
    bool oneObject(std::string_view t);
}
