// Source/plugin/ChatImages.h: the pictures the user adds to a message for Claude (a synth's panel to take after, a
// sketch, a screenshot), read on macOS with ImageIO (PNG, JPEG, GIF, WebP, HEIC, TIFF, BMP; a photo's EXIF orientation
// applied, scaled as it decodes), elsewhere a PNG with JUCE, a JPEG and a GIF with PictureDecode.h's decoders, which take
// a damaged file.
// Each is scaled to at most kMaxEdge on its long side (the API's advice: a larger one is scaled down there anyway, at
// the same cost), and sent as the file's own bytes when it is a PNG or a JPEG that needs no scaling and fits kMaxBytes;
// else encoded again, PNG when it has transparency (and fits), JPEG otherwise. A thumbnail goes with it for the chat
// (kThumbEdge on its long side: RGBA8 to draw, and encoded, for the session).
#pragma once

#include "plugin/ChatPort.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace playground::chatimages
{
    inline constexpr int kMaxEdge = 1568;                    // px, the long side of a picture as sent
    inline constexpr int kThumbEdge = 320;                   // px, the thumbnail's
    inline constexpr uint64_t kThumbMost = 1024;             // px, the most a side of a saved one says (a sound's is 480)
    inline constexpr std::size_t kMaxBytes = 3'750'000;      // a picture as sent (5 MB once in base64)
    inline constexpr std::size_t kMaxFileBytes = 64u << 20;  // a file larger is not read
    // A picture of more pixels is not decoded: its header's size is read first (a PNG's, a JPEG's or a GIF's in
    // portable code, any other's from ImageIO's properties), since a decoder allocates the whole picture before it reads
    // a row, and a file of a few hundred bytes may say 65,535 x 65,535 (17 GB). 100 megapixels is past a camera's and a
    // screenshot's (a 24-megapixel photo, an 8K screen's 33) and bounds a decode at 400 MB of 8-bit RGBA.
    inline constexpr uint64_t kMaxPixels = 100'000'000;
    inline constexpr int kMaxPerMessage = 6;
    inline constexpr int kMaxInChat = 20;                    // in the history: a request carries them all
    // The formats this build reads, as its notes name them: ImageIO's on macOS (BMP too).
#if defined(__APPLE__)
    inline constexpr const char* kFormats = "PNG, JPEG, GIF, WebP, HEIC or TIFF";
#else
    inline constexpr const char* kFormats = "PNG, JPEG or GIF";
#endif

    struct Prepared
    {
        std::string why;                                     // why it could not be added ("" when it could)
        std::string mediaType;                               // image/png or image/jpeg
        std::vector<uint8_t> data;                           // the picture as sent
        std::shared_ptr<ChatPicture> picture;                // its size, name and thumbnail, for the chat
    };

    Prepared fromFile(const std::string& path);
    Prepared fromBytes(const std::vector<uint8_t>& bytes, const std::string& name);

    // How many pictures this process has decoded from bytes (the probes: a picture refused by its header decodes none).
    std::size_t decodes();

    // The thumbnail's pixels from its encoded bytes (a session's): false when they do not decode, or when their header
    // says no size or one past kThumbMost (nothing is decoded then, and the bytes go).
    bool decodeThumb(ChatPicture& picture);

    // A picture (PNG or JPEG bytes) made to fit `maxBytes` (an MCP tool result's picture, ChatAgent::mcpCall): as it is
    // when it fits (or does not decode); else the largest that fits of a JPEG (whole, else smaller until it fits) and a
    // PNG scaled down, each sized from its own bytes.
    struct Fitted
    {
        std::vector<uint8_t> data;
        std::string mediaType;                               // image/png or image/jpeg
        int width = 0, height = 0;                           // as sent
        int fromWidth = 0, fromHeight = 0;                   // as it was
        bool changed = false;                                // scaled or encoded again
    };
    Fitted fit(const std::vector<uint8_t>& picture, std::size_t maxBytes);

    // An id no other picture of this process has (the editor draws a thumbnail by it).
    uint32_t nextId();
}
