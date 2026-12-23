// Source/text/JuceText.h: a std::string's bytes made a juce::String, for every part of the source that uses JUCE (the
// plugin, the editor, the MCP server, the sandbox's helper, the renderer, the installer). juce::String::fromUTF8 given no
// size sizes its buffer by the characters it decodes, up to the first that decodes to 0, then copies the bytes whole: a
// byte that is no UTF-8 (a proxy's page in Latin-1, a damaged file, a name from another system) makes the two differ, and
// the copy runs past the buffer. juceText takes any bytes. Each byte that is part of no character becomes U+FFFD, and
// the text ends at its first NUL. lint.layers refuses juce::String::fromUTF8 in Source/ with anything but a literal.
#pragma once

#include <juce_core/juce_core.h>

#include <cstddef>
#include <string>
#include <string_view>

namespace playground
{
    // The bytes of the UTF-8 character that starts at s[at], as Unicode has them (no longer form than it needs, no
    // surrogate, none past U+10FFFF), or 0 when none starts there.
    inline std::size_t utf8CharacterAt(std::string_view s, std::size_t at)
    {
        const auto byte = [&](std::size_t k) { return k < s.size() ? static_cast<unsigned char>(s[k]) : 0u; };
        const auto follows = [&](std::size_t k, unsigned least = 0x80u, unsigned most = 0xBFu)
        { return byte(k) >= least && byte(k) <= most; };
        const unsigned b = byte(at);
        if (b < 0x80u)
            return at < s.size() ? 1 : 0;
        if (b >= 0xC2u && b <= 0xDFu)
            return follows(at + 1) ? 2 : 0;
        if (b >= 0xE0u && b <= 0xEFu)
            return follows(at + 1, b == 0xE0u ? 0xA0u : 0x80u, b == 0xEDu ? 0x9Fu : 0xBFu) && follows(at + 2) ? 3 : 0;
        if (b >= 0xF0u && b <= 0xF4u)
            return follows(at + 1, b == 0xF0u ? 0x90u : 0x80u, b == 0xF4u ? 0x8Fu : 0xBFu) && follows(at + 2) && follows(at + 3)
                       ? 4
                       : 0;
        return 0;
    }

    inline bool isUtf8(std::string_view s)
    {
        for (std::size_t at = 0; at < s.size();)
        {
            const std::size_t n = utf8CharacterAt(s, at);
            if (n == 0)
                return false;
            at += n;
        }
        return true;
    }

    // `s` with each byte that is part of no character as U+FFFD.
    inline std::string mendedUtf8(std::string_view s)
    {
        std::string out;
        out.reserve(s.size() + 16);
        for (std::size_t at = 0; at < s.size();)
        {
            const std::size_t n = utf8CharacterAt(s, at);
            if (n == 0)
                out += "\xEF\xBF\xBD";
            else
                out.append(s, at, n);
            at += n == 0 ? 1 : n;
        }
        return out;
    }

    inline juce::String juceText(std::string_view s)
    {
        s = s.substr(0, s.find('\0'));
        return juce::String(isUtf8(s) ? std::string(s) : mendedUtf8(s));   // a std::string's bytes are copied by its size
    }
}
