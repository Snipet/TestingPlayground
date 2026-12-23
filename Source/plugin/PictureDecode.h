// Source/plugin/PictureDecode.h: the chat's JPEGs and GIFs decoded where the system has no decoder of its own for them
// (ChatImages.cpp, off macOS). A picture is anyone's bytes, and JUCE's own loaders of these two formats trust them: its
// JPEG loader notes an error and lets the decoder run on, its GIF loader follows a code whatever it is, so a damaged
// file can end the host. These take any bytes and give a picture or none (an invalid image). A whole file gives the
// pixels JUCE's loader gives. One cut short opens with what was read of it, the rest grey (a JPEG) or black (a GIF;
// clear where it has a transparent colour), never memory as it was.
//   jpeg   libjpeg as JUCE carries it (its jpglib), compiled once more in PictureDecodeJpeg.cpp with an error that
//          leaves the decoder
//   gif    the first frame by itself (its own size, not the screen's)
#pragma once

#include <juce_graphics/juce_graphics.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace playground::picturedecode
{
    // A GIF's first frame, as its headers say it. ChatImages.cpp takes its size from here, on every platform, before
    // anything decodes the picture, and gif() decodes this frame.
    struct GifFrame
    {
        uint32_t screenWidth = 0, screenHeight = 0;
        uint32_t width = 0, height = 0;
        int transparent = -1;                            // the palette's entry that is clear, or -1
        uint8_t flags = 0;                               // whether it has a palette of its own, and is interlaced
        std::size_t at = 0;                              // the first byte after its descriptor
    };
    // False when the bytes hold none.
    bool gifFrame(const std::vector<uint8_t>& bytes, GifFrame& frame);

    juce::Image gif(const std::vector<uint8_t>& bytes);
#if ! defined(__APPLE__)
    juce::Image jpeg(const std::vector<uint8_t>& bytes);
#endif
}
