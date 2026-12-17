#pragma once

// What every Panel's frame handed the Canvas that it refused, counted for the probes (FP_PROBES alone).
//
// Since FunkGui v0.29.0 a Canvas call that would record a number that is not finite (NaN, an infinity, a float overflow
// near FLT_MAX, text at px 0) records nothing and counts one in PrimList::rejected (Canvas::rejected() during the
// frame). An editor frame that has one has lost something it meant to draw, so none may: each Panel's draw() (the
// editor's ui::Panel, the GUI sandbox's View, view_panel's SchematicPicture, the preview's rows, the installer's Panel)
// adds its frame's count here as it returns (FP_COUNT_REJECTED), and Tools/probes/common/ProbeMain.cpp fails a probe
// whose frames refused any, after its own rows, naming the count. Nothing here is compiled into a product.
//
// JUCE-free and product-free: the installer includes it too.

#if defined(FP_PROBES)
#include <funkgui/canvas/Canvas.h>

#include <atomic>
#include <cstdint>

namespace playground::drawchecks
{
    inline std::atomic<uint64_t> frames{ 0 };            // Panel frames drawn in this process
    inline std::atomic<uint64_t> rejected{ 0 };          // the Canvas calls they had refused, in all
    inline std::atomic<uint64_t> framesRejecting{ 0 };   // the frames with at least one

    // Adds the Canvas's count for the frame as the draw() that holds it returns, whichever way it returns.
    struct Count
    {
        const funkgui::Canvas& canvas;
        ~Count()
        {
            const uint32_t n = canvas.rejected();
            frames.fetch_add(1, std::memory_order_relaxed);
            if (n > 0)
            {
                rejected.fetch_add(n, std::memory_order_relaxed);
                framesRejecting.fetch_add(1, std::memory_order_relaxed);
            }
        }
    };
}

#define FP_COUNT_REJECTED(canvas) const ::playground::drawchecks::Count fpCountRejected_{ canvas }
#else
#define FP_COUNT_REJECTED(canvas) ((void) 0)
#endif
