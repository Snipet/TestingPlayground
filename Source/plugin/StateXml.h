// Source/plugin/StateXml.h: a saved state read: the block a host keeps for the plugin (juce::AudioProcessor's
// copyXmlToBinary: a word, a length, then an XML text) into the juce::ValueTree its elements and attributes are. A state
// comes from anyone (a project, a preset, a session someone sent), and JUCE's own parser is not for that: it calls itself
// once a level of nesting, expands the entities a document declares (one that names itself without end), and copies an
// attribute whole at each of its escapes, so that a file of a megabyte, whose every newline is one, takes most of a
// second. This one is a pass over the text, its time in proportion to it. It reads what JUCE writes as JUCE reads it
// (plugin.state XML holds the two together): elements and attributes, the escapes in their values, white space and the
// text between elements passed over. It refuses the whole state, as JUCE does one cut short, for any markup that starts
// with "<!" (a document type, a comment: JUCE writes none), for elements nested past kMaxDepth (the plugin's nest four
// deep) and for more names than kMaxNames (JUCE keeps every name in one sorted array, so each new one moves those after
// it: a text of nothing but names would take time in the square of its length; a full session has some thousands).
#pragma once

#include "text/JuceText.h"

#include <juce_data_structures/juce_data_structures.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace playground::statexml
{
    inline constexpr int kMaxDepth = 64;
    inline constexpr int kMaxNames = 32768;                      // the elements and the attributes, together

    class Reader
    {
    public:
        explicit Reader(std::string_view text) : t_(text.substr(0, text.find('\0'))) {}

        // The document's element; an invalid tree when it is refused.
        juce::ValueTree read()
        {
            juce::ValueTree root;
            skipSpace();
            return peek() == '<' && element(root, 1) ? root : juce::ValueTree();
        }

    private:
        char peek(std::size_t ahead = 0) const { return at_ + ahead < t_.size() ? t_[at_ + ahead] : '\0'; }

        // White space, and what is between "<?" and "?>" (the document's first line).
        void skipSpace()
        {
            for (;;)
            {
                while (peek() == ' ' || (peek() >= '\t' && peek() <= '\r'))
                    ++at_;
                if (peek() != '<' || peek(1) != '?')
                    return;
                const std::size_t end = t_.find("?>", at_ + 2);
                at_ = end == std::string_view::npos ? t_.size() : end + 2;
            }
        }

        std::string_view name()
        {
            const std::size_t from = at_;
            const auto part = [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '-' && c <= ':' && c != '/') || c == '_';
            };
            while (part(peek()))
                ++at_;
            return t_.substr(from, at_ - from);
        }

        // The element whose '<' is next; false when the state is refused.
        bool element(juce::ValueTree& out, int depth)
        {
            ++at_;
            std::string_view tag = name();
            if (tag.empty())
            {
                skipSpace();
                tag = name();
            }
            if (tag.empty() || depth > kMaxDepth || ++names_ > kMaxNames)
                return false;
            out = juce::ValueTree(juce::Identifier(juceText(tag)));
            for (;;)
            {
                skipSpace();
                if (peek() == '/' && peek(1) == '>')
                {
                    at_ += 2;
                    return true;
                }
                if (peek() == '>')
                {
                    ++at_;
                    return children(out, depth);
                }
                const std::string_view attribute = name();
                skipSpace();
                if (attribute.empty() || peek() != '=' || ++names_ > kMaxNames)
                    return false;
                ++at_;
                skipSpace();
                if (peek() != '"' && peek() != '\'')
                    return true;                                 // (damaged: the element ends here, as JUCE reads it)
                std::string value;
                if (!quoted(value))
                    return false;
                if (const juce::Identifier id(juceText(attribute)); !out.hasProperty(id))
                    out.setProperty(id, juceText(value), nullptr);
            }
        }

        // `parent`'s, up to its end tag.
        bool children(juce::ValueTree& parent, int depth)
        {
            for (;;)
            {
                skipSpace();
                if (peek() == '\0')
                    return false;                                // cut short
                if (peek() != '<')
                {
                    at_ = std::min(t_.find('<', at_), t_.size());
                    continue;
                }
                if (peek(1) == '/')
                {
                    const std::size_t end = t_.find('>', at_);
                    at_ = end == std::string_view::npos ? at_ : end + 1;
                    return true;
                }
                juce::ValueTree child;
                if (!element(child, depth + 1))
                    return false;
                parent.appendChild(child, nullptr);
            }
        }

        // The quoted value that is next, its escapes read.
        bool quoted(std::string& out)
        {
            const char stops[] = { peek(), '&', '\0' };
            ++at_;
            for (;;)
            {
                const std::size_t stop = t_.find_first_of(stops, at_);
                if (stop == std::string_view::npos)
                    return false;
                out.append(t_, at_, stop - at_);
                at_ = stop + 1;
                if (t_[stop] == stops[0])
                    return true;
                if (!escape(out))
                    return false;
            }
        }

        // The escape after an '&': the five names (in either case), a character by its number, or, of a name that is none
        // of them, the name.
        bool escape(std::string& out)
        {
            static constexpr struct { std::string_view text; char c; } kNamed[] = {
                { "amp;", '&' }, { "quot;", '"' }, { "apos;", '\'' }, { "lt;", '<' }, { "gt;", '>' }
            };
            for (const auto& n : kNamed)
            {
                const std::string_view next = t_.substr(std::min(at_, t_.size()), n.text.size());
                if (std::equal(next.begin(), next.end(), n.text.begin(), n.text.end(),
                               [](char a, char b) { return a == b || (a >= 'A' && a <= 'Z' && a - 'A' + 'a' == b); }))
                {
                    at_ += n.text.size();
                    out += n.c;
                    return true;
                }
            }
            if (peek() != '#')
            {
                const std::size_t end = t_.find(';', at_);
                if (end == std::string_view::npos)
                    return false;
                out.append(t_, at_, end - at_);
                at_ = end + 1;
                return true;
            }
            const bool hex = peek(1) == 'x' || peek(1) == 'X';
            const std::string_view digits = t_.substr(std::min(at_ + (hex ? 2u : 1u), t_.size()), 12);
            std::uint32_t code = 0;
            std::size_t n = 0;
            for (; n < digits.size() && digits[n] != ';'; ++n)
            {
                const char c = digits[n];
                const int digit = c >= '0' && c <= '9'          ? c - '0'
                                : hex && c >= 'a' && c <= 'f' ? c - 'a' + 10
                                : hex && c >= 'A' && c <= 'F' ? c - 'A' + 10
                                                              : -1;
                if (digit < 0)
                    break;
                code = std::min<std::uint32_t>(code, 0x110000u) * (hex ? 16u : 10u) + static_cast<std::uint32_t>(digit);
            }
            if (n == 0 || n == digits.size() || digits[n] != ';')
            {
                out += '&';                                      // (damaged: as it stands)
                return true;
            }
            at_ += (hex ? 2u : 1u) + n + 1u;
            append(out, code);
            return true;
        }

        // The character in UTF-8 (none for 0; one there is none of, U+FFFD).
        static void append(std::string& out, std::uint32_t code)
        {
            if (code == 0)
                return;
            if (code > 0x10FFFFu || (code >= 0xD800u && code <= 0xDFFFu))
                code = 0xFFFDu;
            const auto byte = [&](std::uint32_t b) { out += static_cast<char>(b); };
            const auto rest = [&](int shift) { byte(0x80u | ((code >> shift) & 0x3Fu)); };
            if (code < 0x80u)
                byte(code);
            else if (code < 0x800u)
            {
                byte(0xC0u | (code >> 6));
                rest(0);
            }
            else if (code < 0x10000u)
            {
                byte(0xE0u | (code >> 12));
                rest(6);
                rest(0);
            }
            else
            {
                byte(0xF0u | (code >> 18));
                rest(12);
                rest(6);
                rest(0);
            }
        }

        std::string_view t_;
        std::size_t at_ = 0;
        int names_ = 0;
    };

    // The state in `data`, a host's block; an invalid tree for one that is none, or is refused.
    inline juce::ValueTree read(const void* data, int size)
    {
        constexpr juce::uint32 kMagic = 0x21324356;              // copyXmlToBinary's
        if (data == nullptr || size <= 8 || juce::ByteOrder::littleEndianInt(data) != kMagic)
            return {};
        const char* bytes = static_cast<const char*>(data);
        const int length = static_cast<int>(juce::ByteOrder::littleEndianInt(bytes + 4));
        if (length <= 0)
            return {};
        return Reader({ bytes + 8, static_cast<std::size_t>(std::min(size - 8, length)) }).read();
    }
}
