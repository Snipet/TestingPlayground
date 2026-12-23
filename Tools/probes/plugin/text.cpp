// PROBE name=plugin.text timeout=60
//
// plugin.text: bytes from outside made a juce::String (text/JuceText.h). juce::String::fromUTF8 given no size writes past
// its buffer when they are no UTF-8; juceText takes any, and what it gives is UTF-8 that JUCE copies whole.
//   VALID    UTF-8 text comes through as it is: ASCII, two, three and four byte characters, the last code point, none
//   MALFORMED  a byte of no character is one U+FFFD and the text after it stays: a Latin-1 page, the overlong NUL (C0 80)
//            with 200 KB after it, a surrogate, a code point past the last, a character cut at the end; a NUL ends the text
//   ANY      100,000 strings of random bytes: what comes out is UTF-8, the same twice, and every ASCII byte is there in
//            its order; a copy JUCE makes by the characters is as long
#include "Probe.h"

#include "text/JuceText.h"

#include <cstdint>
#include <random>
#include <string>

namespace pg = playground;

namespace
{
    std::string through(const std::string& s) { return pg::juceText(s).toStdString(); }
    const std::string kMark = "\xEF\xBF\xBD";   // U+FFFD
}

PROBE(plugin, text)
{
    int changed = 0;
    for (const std::string& s : { std::string(), std::string("plain"), std::string("caf\xC3\xA9 \xE2\x82\xAC \xF0\x9F\x8E\xB9"),
                                  std::string("\xF4\x8F\xBF\xBF"), std::string("\xED\x9F\xBF\xEE\x80\x80"), std::string("line\r\nline\t") })
        changed += through(s) == s ? 0 : 1;
    P.eq("valid.same", changed, 0);

    P.eq("latin1.page", through("Acc\xE8s refus\xE9 \xE0 cette page") == "Acc" + kMark + "s refus" + kMark + " " + kMark + " cette page", true);
    const std::string tail(200000, 'x');
    P.eq("overlong.tail_stays", through("a\xC0\x80" + tail) == "a" + kMark + kMark + tail, true);
    P.eq("surrogate", through("a\xED\xA0\x80z") == "a" + kMark + kMark + kMark + "z", true);
    P.eq("past_the_last", through("\xF4\x90\x80\x80z") == kMark + kMark + kMark + kMark + "z", true);
    P.eq("cut.two", through("a\xC3") == "a" + kMark, true);
    P.eq("cut.three", through("a\xE1\xBA") == "a" + kMark + kMark, true);
    P.eq("cut.four", through("a\xF0\x9F\x8E") == "a" + kMark + kMark + kMark, true);
    P.eq("nul.ends", through(std::string("ab\0cd", 5)) == "ab", true);

    std::mt19937 random(1);
    int broken = 0, twice = 0, lost = 0, copied = 0;
    for (int k = 0; k < 100000; ++k)
    {
        std::string s(random() % 24, '\0');
        for (char& c : s)
            c = static_cast<char>((random() & 1u) != 0u ? 0x20u + random() % 0x5Fu : 1u + random() % 255u);
        const juce::String made = pg::juceText(s);
        const std::string out = made.toStdString();
        broken += pg::isUtf8(out) ? 0 : 1;
        twice += through(out) == out ? 0 : 1;
        std::string in, kept;
        for (const char c : s)
            if (static_cast<unsigned char>(c) < 0x80u)
                in += c;
        for (const char c : out)
            if (static_cast<unsigned char>(c) < 0x80u)
                kept += c;
        lost += in == kept ? 0 : 1;
        copied += juce::String(made.getCharPointer()).getNumBytesAsUTF8() == out.size() ? 0 : 1;
    }
    P.eq("any.is_utf8", broken, 0);
    P.eq("any.the_same_twice", twice, 0);
    P.eq("any.ascii_stays", lost, 0);
    P.eq("any.copies_whole", copied, 0);
    return P.finish();
}
