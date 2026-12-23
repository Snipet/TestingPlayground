// Source/plugin/PictureDecodeJpeg.cpp: see PictureDecode.h. JUCE's copy of libjpeg 6b, its decoder's files alone, once
// more in a namespace of its own, as juce_JPEGLoader.cpp compiles it for JUCE: the code and its options are the same, so
// a picture's pixels are too. What differs is what a file's faults do. libjpeg calls error_exit for a fault it cannot go
// on from and never expects it back: here it throws, past libjpeg's frames (C++ here, nothing in them to destroy), and
// the decoder is destroyed. The library's memory starts as zeros, so a picture holds nothing a damaged file left
// unwritten. Its warnings (bits that are no code, a restart marker out of its place) go unsaid.
#if ! defined(__APPLE__)
#include "plugin/PictureDecode.h"

#include "plugin/ChatImages.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
// libjpeg's own includes, before the namespace it is compiled in.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace playground::picturedecode
{
    namespace
    {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
// It takes a table's address by the number a file gives, then refuses a number past the tables: nothing is read there,
// and UBSan would report the address.
#pragma clang attribute push(__attribute__((no_sanitize("bounds"))), apply_to = function)
        namespace jpeglib
        {
#define JPEG_INTERNALS
#undef FAR
#include <juce_graphics/image_formats/jpglib/jpeglib.h>

#include <juce_graphics/image_formats/jpglib/jcomapi.c>
#include <juce_graphics/image_formats/jpglib/jdapimin.c>
#include <juce_graphics/image_formats/jpglib/jdapistd.c>
#include <juce_graphics/image_formats/jpglib/jdcoefct.c>
#undef FIX
#include <juce_graphics/image_formats/jpglib/jdcolor.c>
#undef FIX
#include <juce_graphics/image_formats/jpglib/jddctmgr.c>
#undef CONST_BITS
#undef ASSIGN_STATE
#include <juce_graphics/image_formats/jpglib/jdhuff.c>
#include <juce_graphics/image_formats/jpglib/jdinput.c>
#include <juce_graphics/image_formats/jpglib/jdmainct.c>
#include <juce_graphics/image_formats/jpglib/jdmarker.c>
#include <juce_graphics/image_formats/jpglib/jdmaster.c>
#undef FIX
#include <juce_graphics/image_formats/jpglib/jdmerge.c>
#undef ASSIGN_STATE
#include <juce_graphics/image_formats/jpglib/jdphuff.c>
#include <juce_graphics/image_formats/jpglib/jdpostct.c>
#undef FIX
#include <juce_graphics/image_formats/jpglib/jdsample.c>
#include <juce_graphics/image_formats/jpglib/jidctflt.c>
#undef CONST_BITS
#undef FIX_1_847759065
#undef MULTIPLY
#undef DEQUANTIZE
#undef DESCALE
#include <juce_graphics/image_formats/jpglib/jidctfst.c>
#undef CONST_BITS
#undef FIX_1_847759065
#undef MULTIPLY
#undef DEQUANTIZE
#include <juce_graphics/image_formats/jpglib/jidctint.c>
#include <juce_graphics/image_formats/jpglib/jidctred.c>
#include <juce_graphics/image_formats/jpglib/jmemmgr.c>
#define malloc(bytes) calloc(1, bytes)
#include <juce_graphics/image_formats/jpglib/jmemnobs.c>
#undef malloc
#include <juce_graphics/image_formats/jpglib/jquant1.c>
#include <juce_graphics/image_formats/jpglib/jquant2.c>
#include <juce_graphics/image_formats/jpglib/jutils.c>
        }
#pragma clang attribute pop
#pragma clang diagnostic pop

        // What error_exit throws: the file is no JPEG this reads, or no more of it can be read.
        struct Fault
        {
        };

        // A file may hold any number of scans, each a pass over the whole picture, in a few bytes a scan: past this many
        // (an encoder makes about ten) it is refused, or a file of a few MB would take hours.
        constexpr int kMaxScans = 500;

        // The bytes as libjpeg's source: all of them at once, then, for a file that ends without its end marker, that
        // marker as often as it is asked for, as libjpeg's own sources do. What is missing is then grey, and the scans of
        // a progressive picture that are there make it, less sharp.
        struct Source : jpeglib::jpeg_source_mgr
        {
            explicit Source(const std::vector<uint8_t>& b)
            {
                next_input_byte = b.data();
                bytes_in_buffer = b.size();
                init_source = term_source = [](jpeglib::j_decompress_ptr) {};
                fill_input_buffer = [](jpeglib::j_decompress_ptr d) -> jpeglib::boolean {
                    static constexpr uint8_t kEnd[] = { 0xff, JPEG_EOI };
                    d->src->next_input_byte = kEnd;
                    d->src->bytes_in_buffer = sizeof(kEnd);
                    return TRUE;
                };
                skip_input_data = [](jpeglib::j_decompress_ptr d, long count) {
                    const std::size_t n = std::min(static_cast<std::size_t>(std::max(0L, count)), d->src->bytes_in_buffer);
                    d->src->next_input_byte += n;
                    d->src->bytes_in_buffer -= n;
                };
                resync_to_restart = jpeglib::jpeg_resync_to_restart;
            }
        };

        struct Decoder
        {
            jpeglib::jpeg_decompress_struct d{};
            jpeglib::jpeg_error_mgr errors{};
            jpeglib::jpeg_progress_mgr progress{};

            Decoder()
            {
                errors.error_exit = [](jpeglib::j_common_ptr) { throw Fault{}; };
                errors.emit_message = [](jpeglib::j_common_ptr, int) {};
                errors.output_message = errors.reset_error_mgr = [](jpeglib::j_common_ptr) {};
                errors.format_message = [](jpeglib::j_common_ptr, char*) {};
                progress.progress_monitor = [](jpeglib::j_common_ptr c) {
                    if (reinterpret_cast<jpeglib::j_decompress_ptr>(c)->input_scan_number > kMaxScans)
                        throw Fault{};
                };
                d.err = &errors;
            }
            ~Decoder() { jpeglib::jpeg_destroy_decompress(&d); }
            Decoder(const Decoder&) = delete;
            Decoder& operator=(const Decoder&) = delete;
        };

        // Throws a Fault.
        juce::Image decoded(const std::vector<uint8_t>& bytes)
        {
            Source source(bytes);
            Decoder decoder;
            jpeglib::jpeg_decompress_struct& d = decoder.d;
            jpeglib::jpeg_CreateDecompress(&d, JPEG_LIB_VERSION, sizeof(d));
            d.src = &source;
            d.progress = &decoder.progress;
            jpeglib::jpeg_read_header(&d, TRUE);
            if (uint64_t{ d.image_width } * d.image_height > chatimages::kMaxPixels)
                return {};
            d.out_color_space = jpeglib::JCS_RGB;
            jpeglib::jpeg_start_decompress(&d);              // of several scans, reads them all
            const int width = static_cast<int>(d.output_width), height = static_cast<int>(d.output_height);
            juce::Image image(juce::Image::RGB, width, height, false);
            const juce::Image::BitmapData out(image, juce::Image::BitmapData::writeOnly);
            std::vector<uint8_t> row(static_cast<std::size_t>(width) * 3u);
            jpeglib::JSAMPROW rows[] = { row.data() };
            bool more = true;
            for (int y = 0; y < height; ++y)
            {
                try
                {
                    if (more)
                        jpeglib::jpeg_read_scanlines(&d, rows, 1);
                }
                catch (const Fault&)
                {
                    more = false;                            // from here on the last row that was read, again
                }
                const uint8_t* from = row.data();
                uint8_t* to = out.getLinePointer(y);
                for (int x = 0; x < width; ++x, from += 3, to += out.pixelStride)
                    if (out.pixelFormat == juce::Image::ARGB)
                        reinterpret_cast<juce::PixelARGB*>(to)->setARGB(0xff, from[0], from[1], from[2]);
                    else
                        reinterpret_cast<juce::PixelRGB*>(to)->setARGB(0xff, from[0], from[1], from[2]);
            }
            return image;
        }
    }

    juce::Image jpeg(const std::vector<uint8_t>& bytes)
    {
        try
        {
            return decoded(bytes);
        }
        catch (const Fault&)
        {
            return {};
        }
    }
}
#endif
