// Source/text/Json.h: JSON that comes from outside, parsed, for every part of the source that uses JUCE: the plugin (a
// project's file, a package or a zip, a git tree, what the website sent, the small files beside the projects), the MCP
// server (a client's line, an instance's), the sandbox's helper and the renderer (its request). Bounded before it is
// parsed, since a small file may name far more than its size says (a package unpacks to a thousand times its bytes):
// - juce::JSON::parse calls itself once a level of nesting, so a few KB of '[' would use up the thread's stack, which ends
//   the program (the host, for the plugin): no catch sees it. What the plugin writes nests under ten but where it holds a
//   tool call's input (a chat, a message): that is read to kOwnDepth.
// - It keeps 16 bytes and more a value, however few the value takes in the text; it looks for each member of an object
//   among all before it (kMaxLookups counts those); and it keeps the members' names of every text in one sorted array,
//   moving what follows a new one: a wide text could hold the host for minutes and take gigabytes. What the plugin writes
//   takes over 20 bytes a value in all, so a project's file at its largest (128 MB) stays under kMaxValues, and its
//   objects have a few members each, of the same few names.
// A text past a bound is refused as one that is no JSON is. The numbers it holds may be any double: wholeOf, intOf and
// floatOf take them within their type.
#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_set>
#include <vector>

namespace playground::json
{
    inline constexpr int kMaxDepth = 64;
    // For what the plugin wrote with a tool call's input in it (a chat's file, a copy of a message): the input may nest
    // kMaxDepth on its own, and the chats an earlier build kept hold deeper ones. A level takes juce::JSON::parse about
    // 200 bytes of stack.
    inline constexpr int kOwnDepth = 4 * kMaxDepth;
    inline constexpr int kMaxValues = 7000000;           // in the whole text
    inline constexpr juce::int64 kMaxLookups = 100000000;   // the members before each one in its object, summed over the text
    inline constexpr std::size_t kMaxNames = 20000;      // of members, different ones in the whole text

    enum class Bound { within, tooDeep, tooWide };

    // Whether `text` keeps the bounds, its nesting `most` at most, as juce::JSON::parse reads it: its brackets, commas and
    // names outside strings (which it takes in either quote, a backslash keeping the character after it), up to the end
    // of the first value. One that is both is too deep, wherever it is so: parsing it would end the host, where a wide one
    // only takes long. Only a text `within` may go to juce::JSON; `held` gets the values it holds.
    inline Bound boundOf(const juce::String& text, int most = kMaxDepth, int* held = nullptr)
    {
        struct Level
        {
            bool object = false, name = false;           // an object, and a member's name may come next
            int members = 0;
        };
        std::vector<Level> levels;
        std::unordered_set<uint64_t> names;              // each by its FNV-1a's 64 bits
        int values = 0;
        juce::int64 lookups = 0;
        bool wide = false;                               // past a width: the depth alone is looked at from there on
        juce::juce_wchar quote = 0;
        bool name = false;
        uint64_t hash = 0;
        for (auto p = text.getCharPointer(); !p.isEmpty();)
        {
            const juce::juce_wchar c = p.getAndAdvance();
            if (quote != 0)
            {
                if (c == quote)
                {
                    quote = 0;
                    wide = wide || (name && names.insert(hash).second && names.size() > kMaxNames);
                    continue;
                }
                const juce::juce_wchar escaped = c == '\\' && !p.isEmpty() ? p.getAndAdvance() : 0;
                if (name)
                    for (const juce::juce_wchar w : { c, escaped })
                        hash = (hash ^ static_cast<uint64_t>(w)) * 1099511628211ull;
            }
            else if (c == '"' || c == '\'')
            {
                quote = c;
                name = !wide && !levels.empty() && levels.back().name;
                hash = 14695981039346656037ull;
                if (name)
                {
                    levels.back().name = false;
                    lookups += levels.back().members++;
                    wide = lookups > kMaxLookups;
                }
            }
            else if (c == '[' || c == '{')
            {
                if (static_cast<int>(levels.size()) >= most)
                    return Bound::tooDeep;
                levels.push_back({ c == '{', c == '{', 0 });
                wide = wide || ++values > kMaxValues;
            }
            else if (c == ']' || c == '}')
            {
                if (levels.size() <= 1)
                    break;
                levels.pop_back();
            }
            else if (c == ',')
            {
                if (!levels.empty())
                    levels.back().name = levels.back().object;
                wide = wide || ++values > kMaxValues;
            }
        }
        if (held != nullptr)
            *held = values;
        return wide ? Bound::tooWide : Bound::within;
    }

    // Whether it nests past `most`, which says nothing of its width: boundOf's `within` is what a parse asks for.
    inline bool tooDeep(const juce::String& text, int most = kMaxDepth) { return boundOf(text, most) == Bound::tooDeep; }

    inline juce::Result parse(const juce::String& text, juce::var& out, int most = kMaxDepth, int* held = nullptr)
    {
        switch (boundOf(text, most, held))
        {
            case Bound::tooDeep: return juce::Result::fail("it is nested too deeply");
            case Bound::tooWide: return juce::Result::fail("it holds too many values");
            case Bound::within: break;
        }
        return juce::JSON::parse(text, out);
    }

    // The value, or none (void) when it does not parse.
    inline juce::var parse(const juce::String& text)
    {
        juce::var v;
        return parse(text, v).wasOk() ? v : juce::var();
    }

    // A number as a whole one, its fraction cut off, the nearest a type has when it is past it (a cast of such a double is
    // undefined).
    inline juce::int64 wholeOf(const juce::var& v)
    {
        if (!v.isDouble())
            return static_cast<juce::int64>(v);
        const double d = static_cast<double>(v);
        if (std::isnan(d))
            return 0;
        return d >= 9.2e18 ? std::numeric_limits<juce::int64>::max()
             : d <= -9.2e18 ? std::numeric_limits<juce::int64>::min()
                            : static_cast<juce::int64>(d);
    }
    inline int intOf(const juce::var& v)
    {
        return static_cast<int>(std::clamp(wholeOf(v), static_cast<juce::int64>(std::numeric_limits<int>::min()),
                                           static_cast<juce::int64>(std::numeric_limits<int>::max())));
    }
    // A number as a float: 0 for one a float has no finite value for.
    inline float floatOf(const juce::var& v)
    {
        const double d = static_cast<double>(v);
        return std::fabs(d) <= static_cast<double>(std::numeric_limits<float>::max()) ? static_cast<float>(d) : 0.0f;
    }
}
