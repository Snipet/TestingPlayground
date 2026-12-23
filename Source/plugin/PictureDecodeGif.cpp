// Source/plugin/PictureDecodeGif.cpp: see PictureDecode.h.
#include "plugin/PictureDecode.h"

#include "plugin/ChatImages.h"

#include <algorithm>
#include <array>
#include <cstring>

namespace playground::picturedecode
{
    namespace
    {
        constexpr std::size_t kScreenEnd = 13;           // the header's and the logical screen's bytes; its palette follows

        uint32_t le16(const std::vector<uint8_t>& b, std::size_t at) { return uint32_t{ b[at] } | (uint32_t{ b[at + 1] } << 8); }

        // A palette's colours, as its flags count them.
        std::size_t coloursOf(uint8_t flags) { return (flags & 0x80) != 0 ? std::size_t{ 2 } << (flags & 7) : 0; }

        using Palette = std::array<juce::PixelARGB, 256>;

        // `count` colours from `at` on, as many of them as the bytes hold.
        void readPalette(const std::vector<uint8_t>& b, std::size_t at, std::size_t count, Palette& palette)
        {
            for (std::size_t i = 0; i < count && at + 3 <= b.size(); ++i, at += 3)
                palette[i] = juce::PixelARGB(0xff, b[at], b[at + 1], b[at + 2]);
        }

        // The frame's codes, the least bit first, out of its data blocks: each a length and as many bytes, up to a
        // length of 0 or the end of the bytes.
        class Codes
        {
        public:
            Codes(const std::vector<uint8_t>& bytes, std::size_t at) : b(bytes), next(at) {}

            // The next code, of `size` bits (12 at most), or -1 when no more are there.
            int take(int size)
            {
                for (; held < size; held += 8, --left)
                {
                    if (left == 0)
                    {
                        if (next >= b.size() || b[next] == 0)
                            return -1;
                        left = b[next++];
                    }
                    if (next >= b.size())
                        return -1;
                    bits |= uint32_t{ b[next++] } << held;
                }
                const int code = static_cast<int>(bits & ((1u << size) - 1u));
                bits >>= size;
                held -= size;
                return code;
            }

        private:
            const std::vector<uint8_t>& b;
            std::size_t next;
            int left = 0;                                // the block's bytes not taken yet
            uint32_t bits = 0;
            int held = 0;                                // bits not given yet
        };

        // The picture's pixels in the order the codes give them: row by row, or in an interlaced one's four passes.
        class Pixels
        {
        public:
            Pixels(juce::Image& image, const Palette& colours, bool inPasses)
                : data(image, juce::Image::BitmapData::writeOnly), palette(colours), pass(inPasses ? 0 : kWhole)
            {
            }

            // False once the picture is full.
            bool put(uint8_t index)
            {
                uint8_t* const p = data.getPixelPointer(x, y);
                if (data.pixelFormat == juce::Image::ARGB)
                    reinterpret_cast<juce::PixelARGB*>(p)->set(palette[index]);
                else
                    reinterpret_cast<juce::PixelRGB*>(p)->set(palette[index]);
                if (++x < data.width)
                    return true;
                x = 0;
                y += kStep[pass];
                while (y >= data.height && pass < 3)
                    y = kFirst[++pass];
                return y < data.height;
            }

        private:
            static constexpr std::size_t kWhole = 4;
            static constexpr int kFirst[] = { 0, 4, 2, 1, 0 };
            static constexpr int kStep[] = { 8, 8, 4, 2, 1 };

            juce::Image::BitmapData data;
            const Palette& palette;
            std::size_t pass;
            int x = 0, y = 0;
        };
    }

    // The header and the logical screen, its palette, then the blocks up to the first image descriptor, read as JUCE's
    // GIFLoader reads them over its MemoryInputStream (a read takes what is left, at most what it asks): ';' ends them,
    // '!' is an extension, ',' the descriptor, any other byte is passed over. A graphic control extension (0xf9) is one
    // data block whatever its size, 0 included, then data blocks until one of size 0, as every other extension.
    bool gifFrame(const std::vector<uint8_t>& b, GifFrame& frame)
    {
        frame = {};
        std::size_t at = 0;
        const auto read = [&](std::size_t k) {
            const std::size_t n = std::min(k, b.size() - at);
            at += n;
            return n;
        };
        const auto readDataBlock = [&]() -> int {
            if (read(1) != 1)
                return -1;
            const std::size_t n = b[at - 1];
            if (n == 0 || read(n) == n)
                return static_cast<int>(n);
            return -1;
        };
        const auto readExtension = [&]() -> bool {
            if (read(1) != 1)
                return false;
            if (b[at - 1] == 0xf9)
            {
                const int n = readDataBlock();
                if (n < 0)
                    return true;
                if (n >= 4 && (b[at - static_cast<std::size_t>(n)] & 1) != 0)
                    frame.transparent = b[at - static_cast<std::size_t>(n) + 3];
            }
            int n = 0;
            do
                n = readDataBlock();
            while (n > 0);
            return n >= 0;
        };
        if (read(6) != 6 || (std::memcmp(b.data(), "GIF87a", 6) != 0 && std::memcmp(b.data(), "GIF89a", 6) != 0)
            || read(4) != 4)
            return false;
        frame.screenWidth = le16(b, 6);
        frame.screenHeight = le16(b, 8);
        if (frame.screenWidth == 0 || frame.screenHeight == 0 || read(3) != 3)
            return false;
        (void)read(3 * coloursOf(b[10]));                // the global palette, one cut short passed over
        for (;;)
        {
            if (read(1) != 1 || b[at - 1] == ';')
                return false;
            const uint8_t c = b[at - 1];
            if (c == '!')
            {
                if (readExtension())
                    continue;
                return false;
            }
            if (c != ',')
                continue;
            if (read(9) != 9)
                return false;
            frame.width = le16(b, at - 9 + 4);
            frame.height = le16(b, at - 9 + 6);
            frame.flags = b[at - 1];
            frame.at = at;
            return frame.width > 0 && frame.height > 0;
        }
    }

    juce::Image gif(const std::vector<uint8_t>& b)
    {
        GifFrame f;
        if (!gifFrame(b, f) || uint64_t{ f.width } * f.height > chatimages::kMaxPixels)
            return {};
        Palette palette{};
        readPalette(b, kScreenEnd, coloursOf(b[10]), palette);
        const std::size_t own = coloursOf(f.flags);      // the frame's own colours, in the first of the screen's places
        readPalette(b, f.at, own, palette);
        const std::size_t at = f.at + 3 * own;
        const int least = at < b.size() ? b[at] : 8;     // bits a colour takes in the codes
        if (least < 1 || least > 8)
            return {};
        const bool clear = f.transparent >= 0;
        if (clear)
            palette[static_cast<std::size_t>(f.transparent)] = juce::PixelARGB(0, 0, 0, 0);
        juce::Image image(clear ? juce::Image::ARGB : juce::Image::RGB, static_cast<int>(f.width), static_cast<int>(f.height), true);
        Pixels pixels(image, palette, (f.flags & 0x40) != 0);
        Codes codes(b, at + 1);

        // LZW: a code under `restart` is a colour; one from end + 1 on is a string the table holds, the string of
        // before[code] and then the colour last[code]. A string's before is always a lower code (the code read before
        // it, when the table held less), so following it ends, within the table's size.
        constexpr int kTable = 1 << 12;
        const int restart = 1 << least, end = restart + 1;
        std::array<uint16_t, kTable> before{};
        std::array<uint8_t, kTable> last{};
        std::array<uint8_t, kTable> string{};            // a code's colours, the last first
        int size = least + 1, held = end + 1;            // a code's bits now; the codes the table holds
        int previous = -1;                               // the code before, -1 after a restart
        uint8_t first = 0;                               // its string's first colour
        for (;;)
        {
            const int code = codes.take(size);
            if (code == restart)
            {
                size = least + 1;
                held = end + 1;
                previous = -1;
                continue;
            }
            // No code left or the end of them; or one that is no code here, from where nothing can be read.
            if (code < 0 || code == end || code > held || (previous < 0 && code > end))
                break;
            std::size_t n = 0;
            int c = code;
            if (code == held)                            // the string this very code adds: the one before, and its first
            {
                string[n++] = first;
                c = previous;
            }
            for (; c > end; c = before[static_cast<std::size_t>(c)])
                string[n++] = last[static_cast<std::size_t>(c)];
            string[n++] = first = static_cast<uint8_t>(c);
            bool room = true;
            while (room && n > 0)
                room = pixels.put(string[--n]);
            if (!room)
                break;
            if (previous >= 0 && held < kTable)
            {
                before[static_cast<std::size_t>(held)] = static_cast<uint16_t>(previous);
                last[static_cast<std::size_t>(held)] = first;
                if (++held >= (1 << size) && size < 12)
                    ++size;
            }
            previous = code;
        }
        return image;
    }
}
