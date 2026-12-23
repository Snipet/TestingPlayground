// Source/text/Json.h: JSON that comes from outside, parsed, for every part of the source that uses JUCE: the plugin (a
// project's file, a package or a zip, a git tree, what the website sent, the small files beside the projects), the MCP
// server (a client's line, an instance's), the sandbox's helper and the renderer (its request). juce::JSON::parse calls
// itself once a level of nesting, so a few KB of '[' would use up the thread's stack, which ends the program (the host,
// for the plugin): no catch sees it. A text nested deeper than kMaxDepth is refused before it is parsed, as one that is no
// JSON is. What the plugin writes nests under ten but where it holds a tool call's input (a chat, a message): that is read
// to kOwnDepth.
#pragma once

#include <juce_core/juce_core.h>

namespace playground::json
{
    inline constexpr int kMaxDepth = 64;
    // For what the plugin wrote with a tool call's input in it (a chat's file, a copy of a message): the input may nest
    // kMaxDepth on its own, and the chats an earlier build kept hold deeper ones. A level takes juce::JSON::parse about
    // 200 bytes of stack.
    inline constexpr int kOwnDepth = 4 * kMaxDepth;

    // Whether `text` nests past `most` as juce::JSON::parse reads it: its brackets outside strings (which it takes in
    // either quote, a backslash keeping the character after it), up to the end of the first value.
    inline bool tooDeep(const juce::String& text, int most = kMaxDepth)
    {
        int depth = 0;
        juce::juce_wchar quote = 0;
        for (auto p = text.getCharPointer(); !p.isEmpty();)
        {
            const juce::juce_wchar c = p.getAndAdvance();
            if (quote != 0)
            {
                if (c == '\\' && !p.isEmpty())
                    ++p;
                else if (c == quote)
                    quote = 0;
            }
            else if (c == '"' || c == '\'')
                quote = c;
            else if ((c == '[' || c == '{') && ++depth > most)
                return true;
            else if ((c == ']' || c == '}') && --depth <= 0)
                return false;
        }
        return false;
    }

    inline juce::Result parse(const juce::String& text, juce::var& out, int most = kMaxDepth)
    {
        return tooDeep(text, most) ? juce::Result::fail("it is nested too deeply") : juce::JSON::parse(text, out);
    }

    // The value, or none (void) when it does not parse.
    inline juce::var parse(const juce::String& text)
    {
        juce::var v;
        return parse(text, v).wasOk() ? v : juce::var();
    }
}
