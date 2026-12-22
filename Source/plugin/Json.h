// Source/plugin/Json.h: JSON that comes from outside the plugin (a project's file, a package or a zip, a git tree, what
// the website sent, the small files beside the projects), parsed. juce::JSON::parse calls itself once a level of
// nesting, so a few KB of '[' would use up the thread's stack, which ends the host: no catch sees it. A text nested
// deeper than kMaxDepth is refused before it is parsed, as one that is no JSON is. The plugin's own files nest under ten.
#pragma once

#include <juce_core/juce_core.h>

namespace playground::json
{
    inline constexpr int kMaxDepth = 64;

    // Whether `text` nests past kMaxDepth as juce::JSON::parse reads it: its brackets outside strings (which it takes in
    // either quote, a backslash keeping the character after it), up to the end of the first value.
    inline bool tooDeep(const juce::String& text)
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
            else if ((c == '[' || c == '{') && ++depth > kMaxDepth)
                return true;
            else if ((c == ']' || c == '}') && --depth <= 0)
                return false;
        }
        return false;
    }

    inline juce::Result parse(const juce::String& text, juce::var& out)
    {
        return tooDeep(text) ? juce::Result::fail("it is nested too deeply") : juce::JSON::parse(text, out);
    }

    // The value, or none (void) when it does not parse.
    inline juce::var parse(const juce::String& text)
    {
        juce::var v;
        return parse(text, v).wasOk() ? v : juce::var();
    }
}
