// Tools/editor-bench/main.cpp: <Name>EditorBench, a developer's tool (never installed, never run by a test, outside
// `all`: cmake/EditorBench.cmake makes the target <key>-editor-bench). It measures what opening the plug-in's editor
// costs: one process makes N instances of the processor, each with its real editor (createPluginFilter(), then
// createEditorIfNeeded(): the path a host takes, so the editor is the one the VST3 and the AU make, FunkGui's
// EditorHost on the GPU, or the CPU host in a build with FP_WITH_GPU off), puts each in a window of its own, one after
// another in JUCE's message loop, lets each draw for a while, and prints one JSON object on stdout:
//
//   <Name>EditorBench --sandbox <dir> [--editors N] [--settle-ms MS] [--timeout-ms MS]
//                     [--resize ROUNDS [--code-window] [--resize-timeout-ms MS]]
//
//   --sandbox <dir>  required: the folder every store of the plug-in uses instead of the user's (below); made when
//                    missing, refused when it holds anything but what an earlier bench left there
//   --editors N      the instances, 1 to 32 (default 1)
//   --settle-ms MS   how long each editor draws after its first frame before the next opens (default 1000)
//   --timeout-ms MS  how long an editor may take to show its first frame (default 30000)
//   --resize ROUNDS  after every editor settled, that many rounds of resizes (0 to 50; default 0: none, the JSON as
//                    without it): below, "The resize pass"
//   --code-window    with --resize: the second editor's code window opened first and held through the rounds
//   --resize-timeout-ms MS  how long a resized editor may take to show a new frame (default 10000)
//
// Per editor: the processor's construction (it compiles the default program), createEditorIfNeeded(), the time from
// the call to createEditorIfNeeded() to the first frame shown, and the frames drawn while it settled. "Shown": on the
// GPU, the first frame FunkGui's EditorHost drew and submitted (Diagnostics::frames, which bgfx presents in the frame
// that draws it since FunkGui v0.25.1); on the CPU, the first paint of the window after the host's first tick, the
// picture it rasterised blitted to the window. The process's memory: before the first processor, after the first
// editor settled and after the last: the resident size everywhere (Linux /proc/self/status's VmRSS, macOS's
// task_info, Windows' working set), macOS's physical footprint (TASK_VM_INFO, what Activity Monitor shows) and
// Windows' private bytes beside it. Progress goes to stderr; stdout holds the JSON alone. Exit 0 when every editor
// showed a frame, 1 when one did not (its entry says so), 2 for a usage error or a refusal.
//
// The resize pass (--resize): what a host does when a user drags an editor's corner, with several editors open in one
// process (FunkGui's EditorHost rebuilds the resized editor's framebuffer; on Direct3D 11 a second editor's). Each
// round resizes the second editor (the only one with one editor), and from round 2 on one other editor too, in turn, to
// the next of four sizes about its own (larger and smaller, within its constrainer's limits, as a host's checkBounds
// keeps them), through setSize; then it waits for the editors it resized to show new frames (kNewFrames;
// Diagnostics::frames on the GPU, the paints on the CPU): until each has shown them, or each has shown one and
// kSettleMs passed, or --resize-timeout-ms. Only the editors a round resized are judged ("judged": true): one that
// shows no new frame in time fails the run (exit 1; its round, the editor and the size in the JSON), fewer than
// kNewFrames is a note, and a size after the round other than the size asked is a note naming both. Every other editor
// open, and the code window, is recorded and not judged ("judged": false): an editor whose picture did not change draws
// nothing (FunkGui leaves unchanged frames undrawn; on Windows an idle editor shows no frame at all). The JSON's
// "resize" holds each round: the sizes asked and the sizes the editors have after it, each editor's frames before and
// after and the time to its first new frame. With --code-window the second editor's code window is opened first as a
// host's session load opens it (the processor's state, read with getStateInformation, its EDITOR element's
// codeWindow="out", given back with setStateInformation: the public calls a host makes, nothing of the plug-in's own),
// found as a top-level window that is no bench window and holds an EditorHost, recorded in every round, and closed the
// same way (codeWindow taken out) before the editors close; one that does not open, or does not close, fails the run;
// the GPU host only (the CPU host has none). On Windows, after the last round, each top-level window of the bench's
// (and the code window) is captured (PrintWindow, PW_RENDERFULLCONTENT) to <sandbox>/captures/*.png, so that a person
// can see what the editors drew after their resizes; a capture that fails is a note, never a failure. The pass runs
// after every editor settled, so it moves none of the opening's numbers; "after_last" is still the memory before it.
//
// The sandbox is the probes' (cmake/Probes.cmake, what CTest gives each probe): before JUCE starts it sets
// <PREFIX>PREFS_DIR to the folder (every store of the plug-in, FunkGui's preferences, the projects, the chats, the
// shaders' cache, the factory store's and the update check's files, the exports and renders go there; no keyring is
// touched and nothing is launched), <PREFIX>FACTORY=off, <PREFIX>UPDATES=off and <PREFIX>WHATSNEW=off (no request to
// the website, no offer and no What's new over the editor), <PREFIX>MCP_DIR=<dir>/mcp (the MCP link's socket), and on
// Linux XDG_CONFIG_HOME, XDG_DATA_HOME and XDG_CACHE_HOME under it (so Mesa's shader cache starts cold each run, the
// same for every run). Nothing else reaches the network: the chat sends nothing until a user does. On Linux it needs an
// X display with a window manager (CLAUDE.md, "Linux"): it refuses to start with $DISPLAY unset, where JUCE would end
// the process.
#include "Product.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#if FP_BENCH_GPU
#include <funkgui/core/Version.h>
#include <funkgui/gpu/EditorHost.h>
#include <funkgui/gpu/GpuInfo.h>
#else
#include "editor/nogpu/SoftEditorHost.h"
#include <funkgui/core/Version.h>
#endif

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#if defined(__APPLE__)
#include <mach/mach.h>
#elif defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#undef near
#undef far
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();   // the plug-in's (Source/plugin/Processor.cpp)

namespace
{
    namespace product = playground::product;

    struct Options
    {
        std::string sandbox;
        int editors = 1;
        double settleMs = 1000.0;
        double timeoutMs = 30000.0;
        int resizeRounds = 0;
        bool codeWindow = false;
        double resizeTimeoutMs = 10000.0;
    };

    std::string gSandboxPath;                            // the sandbox, absolute (makeSandbox)
    constexpr uint32_t kNewFrames = 3;                   // the frames every editor shows after a resize

    Options gOptions;

    // ---- the process's memory --------------------------------------------------------------------------------------
    struct Memory
    {
        long long rss = -1;                              // resident bytes
        long long footprint = -1;                        // macOS: physical footprint; Windows: private bytes
    };

    Memory memoryNow()
    {
        Memory m;
#if defined(__APPLE__)
        mach_task_basic_info_data_t basic{};
        mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
        if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&basic), &n)
            == KERN_SUCCESS)
            m.rss = static_cast<long long>(basic.resident_size);
        task_vm_info_data_t vm{};
        n = TASK_VM_INFO_COUNT;
        if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&vm), &n) == KERN_SUCCESS)
            m.footprint = static_cast<long long>(vm.phys_footprint);
#elif defined(_WIN32)
        PROCESS_MEMORY_COUNTERS_EX pmc{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
                                 static_cast<DWORD>(sizeof pmc)))
        {
            m.rss = static_cast<long long>(pmc.WorkingSetSize);
            m.footprint = static_cast<long long>(pmc.PrivateUsage);
        }
#else
        std::ifstream in("/proc/self/status");
        std::string line;
        while (std::getline(in, line))
        {
            if (line.rfind("VmRSS:", 0) == 0)
            {
                m.rss = std::atoll(line.c_str() + 6) * 1024;   // "VmRSS:   123456 kB"
                break;
            }
        }
#endif
        return m;
    }

    std::string memoryJson(const Memory& m)
    {
        std::string s = "{\"rss_bytes\": " + std::to_string(m.rss);
#if defined(__APPLE__)
        s += ", \"footprint_bytes\": " + std::to_string(m.footprint);
#elif defined(_WIN32)
        s += ", \"private_bytes\": " + std::to_string(m.footprint);
#endif
        return s + "}";
    }

    std::string jsonString(const std::string& s)
    {
        std::string o = "\"";
        for (const char c : s)
        {
            if (c == '"' || c == '\\')
            {
                o += '\\';
                o += c;
            }
            else if (static_cast<unsigned char>(c) < 0x20)
            {
                char b[8];
                std::snprintf(b, sizeof b, "\\u%04x", static_cast<unsigned>(static_cast<unsigned char>(c)));
                o += b;
            }
            else
                o += c;
        }
        return o + "\"";
    }

    std::string number(double v)
    {
        char b[32];
        std::snprintf(b, sizeof b, "%.3f", v);
        return b;
    }

    double nowMs() { return juce::Time::getMillisecondCounterHiRes(); }

    const char* platformName()
    {
#if defined(__APPLE__)
        return "macos-arm64";
#elif defined(_WIN32)
        return "windows-x64";
#else
        return "linux-x64";
#endif
    }

    // ---- one instance: its processor, its editor in a window -------------------------------------------------------
    // The window's content: the editor alone, the holder following its size. Its paintOverChildren runs after the
    // editor painted in the same pass: the CPU host's picture reaches the window there.
    class Holder final : public juce::Component
    {
    public:
        explicit Holder(juce::AudioProcessorEditor& e) : editor_(e)
        {
            addAndMakeVisible(editor_);
            setSize(editor_.getWidth(), editor_.getHeight());
        }
        void childBoundsChanged(juce::Component* c) override
        {
            if (c == &editor_)
                setSize(editor_.getWidth(), editor_.getHeight());
        }
        void paintOverChildren(juce::Graphics&) override
        {
            if (onPainted)
                onPainted();
        }
        std::function<void()> onPainted;

    private:
        juce::AudioProcessorEditor& editor_;
    };

    class BenchWindow final : public juce::DocumentWindow
    {
    public:
        explicit BenchWindow(const juce::String& caption)
            : juce::DocumentWindow(caption, juce::Colours::black, juce::DocumentWindow::closeButton, true)
        {
            setUsingNativeTitleBar(true);
        }
        void closeButtonPressed() override {}             // the bench closes them
    };

    struct Instance
    {
        int index = 0;
        std::unique_ptr<juce::AudioProcessor> processor;
        juce::AudioProcessorEditor* editor = nullptr;    // the processor's (deleted before it)
        std::unique_ptr<Holder> holder;
        std::unique_ptr<BenchWindow> window;

        double processorMs = -1.0;                       // createPluginFilter() and prepareToPlay()
        double createEditorMs = -1.0;                    // createEditorIfNeeded()
        double shownAt = -1.0;                           // the window made visible (ms since the editor's creation)
        double firstFrameMs = -1.0;                      // the editor's creation to its first frame shown
        double begun = 0.0;                              // nowMs() before createEditorIfNeeded()
        double firstAt = 0.0;                            // nowMs() at the first frame
        uint32_t framesAtFirst = 0;
        uint32_t paints = 0;                             // the CPU host's: the window's paints after its first tick
        uint32_t framesSettled = 0;                      // frames drawn while it settled
        Memory memory;                                   // after it settled
        std::string error;
        int width0 = 0, height0 = 0;                     // its size once it settled (the resize pass's base)
    };

    // Frames the editor drew so far, by its host: FunkGui's EditorHost counts them; the CPU host's are the window's
    // paints once the host has ticked.
    uint32_t framesOf(Instance& in)
    {
#if FP_BENCH_GPU
        if (auto* host = dynamic_cast<funkgui::EditorHost*>(in.editor))
            return host->diagnostics().frames;
        return 0;
#else
        return in.paints;
#endif
    }

    const char* hostName()
    {
#if FP_BENCH_GPU
        return "gpu";
#else
        return "cpu";
#endif
    }

    // ---- the resize pass's helpers ---------------------------------------------------------------------------------
    // Frames of an EditorHost found in a window that is not an instance's (the code window); 0 when it has none.
    uint32_t framesOfHost(juce::Component* c)
    {
#if FP_BENCH_GPU
        if (auto* host = dynamic_cast<funkgui::EditorHost*>(c))
            return host->diagnostics().frames;
#else
        (void)c;
#endif
        return 0;
    }

    juce::Component* findEditorHost(juce::Component& c)
    {
#if FP_BENCH_GPU
        if (dynamic_cast<funkgui::EditorHost*>(&c) != nullptr)
            return &c;
        for (int i = 0; i < c.getNumChildComponents(); ++i)
            if (juce::Component* found = findEditorHost(*c.getChildComponent(i)))
                return found;
#else
        (void)c;
#endif
        return nullptr;
    }

    // The size a host would give an editor whose corner was dragged: its own about (w0, h0) by the round's step, within
    // the editor's constrainer's limits (none: within 200 px of nothing and 4096).
    void sizeFor(juce::AudioProcessorEditor& e, int w0, int h0, int step, int& w, int& h)
    {
        static const double kSteps[4][2] = { { 1.25, 1.20 }, { 0.80, 0.85 }, { 1.10, 0.90 }, { 0.90, 1.15 } };
        const double* f = kSteps[step % 4];
        w = static_cast<int>(w0 * f[0] + 0.5);
        h = static_cast<int>(h0 * f[1] + 0.5);
        int minW = 200, minH = 200, maxW = 4096, maxH = 4096;
        if (auto* c = e.getConstrainer())
        {
            minW = std::max(1, c->getMinimumWidth());
            minH = std::max(1, c->getMinimumHeight());
            maxW = std::max(minW, c->getMaximumWidth());
            maxH = std::max(minH, c->getMaximumHeight());
        }
        w = std::clamp(w, minW, maxW);
        h = std::clamp(h, minH, maxH);
    }

    // The session's code window out or in, as a host's session load sets it: the processor's state with its EDITOR
    // element's codeWindow attribute, through the public calls a host makes.
    bool setCodeWindowOut(juce::AudioProcessor& p, bool out, std::string& why)
    {
        juce::MemoryBlock block;
        p.getStateInformation(block);
        std::unique_ptr<juce::XmlElement> xml =
            juce::AudioProcessor::getXmlFromBinary(block.getData(), static_cast<int>(block.getSize()));
        if (xml == nullptr)
        {
            why = "the processor's state is no XML this bench reads";
            return false;
        }
        juce::XmlElement* editor = xml->getChildByName("EDITOR");
        if (editor == nullptr)
            editor = xml->createNewChildElement("EDITOR");
        if (out)
            editor->setAttribute("codeWindow", "out");
        else
            editor->removeAttribute("codeWindow");
        juce::MemoryBlock next;
        juce::AudioProcessor::copyXmlToBinary(*xml, next);
        p.setStateInformation(next.getData(), static_cast<int>(next.getSize()));
        return true;
    }

#if defined(_WIN32)
    // A top-level window's picture as Windows composes it (PrintWindow, PW_RENDERFULLCONTENT: a GPU child window's
    // content too, where the compositor gives it), written as a PNG.
    bool captureWindow(juce::Component& top, const std::filesystem::path& file, std::string& why)
    {
        juce::ComponentPeer* peer = top.getPeer();
        if (peer == nullptr)
        {
            why = "no native window";
            return false;
        }
        const HWND hwnd = static_cast<HWND>(peer->getNativeHandle());
        RECT r{};
        if (hwnd == nullptr || !GetWindowRect(hwnd, &r) || r.right <= r.left || r.bottom <= r.top)
        {
            why = "no window rectangle";
            return false;
        }
        const int w = r.right - r.left, h = r.bottom - r.top;
        HDC screen = GetDC(nullptr);
        HDC dc = CreateCompatibleDC(screen);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;                      // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        bool ok = false;
        if (bmp != nullptr && bits != nullptr)
        {
            HGDIOBJ old = SelectObject(dc, bmp);
            ok = PrintWindow(hwnd, dc, 2 /* PW_RENDERFULLCONTENT */) != 0;
            GdiFlush();
            if (ok)
            {
                juce::Image image(juce::Image::RGB, w, h, false);
                const auto* px = static_cast<const uint8_t*>(bits);
                bool any = false;
                {
                    juce::Image::BitmapData data(image, juce::Image::BitmapData::writeOnly);
                    for (int y = 0; y < h; ++y)
                        for (int x = 0; x < w; ++x)
                        {
                            const uint8_t* p = px + (static_cast<std::size_t>(y) * static_cast<std::size_t>(w)
                                                     + static_cast<std::size_t>(x)) * 4u;   // B G R x
                            any = any || p[0] != 0 || p[1] != 0 || p[2] != 0;
                            data.setPixelColour(x, y, juce::Colour(p[2], p[1], p[0]));
                        }
                }
                juce::File out(juce::String(file.string()));
                out.deleteFile();
                juce::FileOutputStream stream(out);
                juce::PNGImageFormat png;
                ok = stream.openedOk() && png.writeImageToStream(image, stream);
                if (!ok)
                    why = "the PNG could not be written";
                else if (!any)
                    why = "written, but every pixel is black (the compositor gave PrintWindow no content)";
            }
            else
                why = "PrintWindow failed (error " + std::to_string(GetLastError()) + ")";
            SelectObject(dc, old);
            DeleteObject(bmp);
        }
        else
            why = "no bitmap for the capture";
        DeleteDC(dc);
        ReleaseDC(nullptr, screen);
        return ok;
    }
#endif

    // ---- the run: one instance after another on the message thread -------------------------------------------------
    class Run final : private juce::Timer
    {
    public:
        void start()
        {
            start_ = memoryNow();
            next();
        }

    private:
        enum class Phase { opening, settling, codeOpening, resizing, codeClosing };

        // The resize pass's record (the header's "The resize pass").
        struct Frames
        {
            std::string who;                             // "editor 2", "code window"
            juce::Component::SafePointer<juce::Component> host;   // the code window's EditorHost
            Instance* instance = nullptr;
            bool judged = false;                         // resized this round: it must show a new frame
            uint32_t before = 0, after = 0;
            double firstNewMs = -1.0;                    // the resize to its first new frame
        };
        struct Resized
        {
            int editor = 0;
            int askedW = 0, askedH = 0, gotW = 0, gotH = 0;
        };
        struct Round
        {
            int round = 0;
            std::vector<Resized> resized;
            std::vector<Frames> frames;
            std::vector<std::string> errors, notes;
            double at = 0.0;
        };
        struct CodeWindow
        {
            bool asked = false, opened = false, closed = false;
            double openMs = -1.0, closeMs = -1.0;
            uint32_t framesAtOpen = 0;
            std::string error, note;
        };

        void next()
        {
            if (static_cast<int>(instances_.size()) == gOptions.editors)
            {
                if (gOptions.resizeRounds > 0)
                    beginResize();
                else
                    finish();
                return;
            }
            auto in = std::make_unique<Instance>();
            in->index = static_cast<int>(instances_.size()) + 1;
            std::fprintf(stderr, "editor-bench: instance %d of %d\n", in->index, gOptions.editors);

            double t = nowMs();
            in->processor.reset(createPluginFilter());
            if (in->processor == nullptr)
            {
                in->error = "createPluginFilter() made no processor";
                instances_.push_back(std::move(in));
                finish();
                return;
            }
            in->processor->setRateAndBufferSizeDetails(48000.0, 512);
            in->processor->prepareToPlay(48000.0, 512);
            in->processorMs = nowMs() - t;

            in->begun = nowMs();
            in->editor = in->processor->createEditorIfNeeded();
            in->createEditorMs = nowMs() - in->begun;
            if (in->editor == nullptr)
            {
                in->error = "createEditorIfNeeded() made no editor";
                instances_.push_back(std::move(in));
                finish();
                return;
            }
            in->holder = std::make_unique<Holder>(*in->editor);
            Instance* raw = in.get();
            in->holder->onPainted = [raw] {
#if !FP_BENCH_GPU
                auto* host = dynamic_cast<playground::ui::SoftEditorHost*>(raw->editor);
                if (host != nullptr && host->ticks() > 0)
                    ++raw->paints;
#else
                (void)raw;
#endif
            };
            in->window = std::make_unique<BenchWindow>(juce::String(product::kName) + " " + juce::String(in->index));
            in->window->setContentNonOwned(in->holder.get(), true);
            const int offset = 24 * (in->index - 1);
            in->window->setTopLeftPosition(40 + offset, 40 + offset);
            in->window->setVisible(true);
            in->window->toFront(true);
            in->shownAt = nowMs() - in->begun;
            instances_.push_back(std::move(in));
            phase_ = Phase::opening;
            startTimer(1);                               // the first frame looked for every millisecond
        }

        void timerCallback() override
        {
            Instance& in = *instances_.back();
            const double now = nowMs();
            if (phase_ == Phase::opening)
            {
                const uint32_t frames = framesOf(in);
                if (frames > 0)
                {
                    in.firstAt = now;
                    in.firstFrameMs = now - in.begun;
                    in.framesAtFirst = frames;
                    std::fprintf(stderr, "editor-bench: instance %d: first frame after %.1f ms\n", in.index,
                                 in.firstFrameMs);
                    phase_ = Phase::settling;
                    startTimer(50);                      // a light look while it settles: the first frame is timed
                }
                else if (now - in.begun > gOptions.timeoutMs)
                {
                    stopTimer();
                    in.error = "no frame shown within " + number(gOptions.timeoutMs) + " ms";
#if FP_BENCH_GPU
                    if (auto* host = dynamic_cast<funkgui::EditorHost*>(in.editor))
                    {
                        if (host->showingFallback())
                            in.error += " (the GPU did not start: FunkGui's fallback screen)";
                        else if (!host->surfaceAttached())
                            in.error += " (no surface attached)";
                    }
#endif
                    std::fprintf(stderr, "editor-bench: instance %d: %s\n", in.index, in.error.c_str());
                    in.memory = memoryNow();
                    if (in.index == 1)
                        afterFirst_ = in.memory;
                    next();
                }
                return;
            }
            if (phase_ == Phase::codeOpening || phase_ == Phase::resizing || phase_ == Phase::codeClosing)
            {
                resizeTick(now);
                return;
            }
            if (now - in.firstAt >= gOptions.settleMs)
            {
                stopTimer();
                in.framesSettled = framesOf(in) - in.framesAtFirst;
                if (in.editor != nullptr)
                {
                    in.width0 = in.editor->getWidth();
                    in.height0 = in.editor->getHeight();
                }
                in.memory = memoryNow();
                if (in.index == 1)
                    afterFirst_ = in.memory;
                next();
            }
        }

        // ---- the resize pass ---------------------------------------------------------------------------------------
        void beginResize()
        {
            lastBeforeResize_ = memoryNow();
            resizing_ = true;
            for (const auto& in : instances_)
                if (!in->error.empty() || in->editor == nullptr)
                {
                    resizeNote_ = "not run: an editor did not open";
                    finish();
                    return;
                }
            target_ = instances_.size() >= 2 ? 1 : 0;
            if (gOptions.codeWindow)
            {
                code_.asked = true;
#if FP_BENCH_GPU
                std::string why;
                std::fprintf(stderr, "editor-bench: the code window of editor %d asked out\n",
                             static_cast<int>(target_) + 1);
                if (!setCodeWindowOut(*instances_[target_]->processor, true, why))
                    code_.error = why;
                else
                {
                    phase_ = Phase::codeOpening;
                    phaseAt_ = nowMs();
                    startTimer(1);
                    return;
                }
#else
                code_.note = "the CPU host opens no code window";
#endif
            }
            startRound(1);
        }

        bool isBenchWindow(juce::Component* c) const
        {
            for (const auto& in : instances_)
                if (in->window.get() == c)
                    return true;
            return false;
        }

        // The code window: a top-level window that is none of the bench's, holding an EditorHost.
        juce::Component* findCodeHost(juce::Component*& top) const
        {
            for (int i = 0; i < juce::TopLevelWindow::getNumTopLevelWindows(); ++i)
            {
                juce::TopLevelWindow* w = juce::TopLevelWindow::getTopLevelWindow(i);
                if (w == nullptr || isBenchWindow(w) || !w->isVisible())
                    continue;
                if (juce::Component* host = findEditorHost(*w))
                {
                    top = w;
                    return host;
                }
            }
            return nullptr;
        }

        void startRound(int r)
        {
            Round round;
            round.round = r;
            const int n = static_cast<int>(instances_.size());
            std::vector<int> who{ static_cast<int>(target_) };
            if (r >= 2 && n >= 2)
            {
                // the others in turn, one a round
                std::vector<int> others;
                for (int i = 0; i < n; ++i)
                    if (i != static_cast<int>(target_))
                        others.push_back(i);
                who.push_back(others[static_cast<std::size_t>(r - 2) % others.size()]);
            }
            for (const auto& in : instances_)
            {
                Frames f;
                f.who = "editor " + std::to_string(in->index);
                f.instance = in.get();
                f.before = framesOf(*in);
                round.frames.push_back(f);
            }
            if (codeHost_ != nullptr)
            {
                Frames f;
                f.who = "code window";
                f.host = codeHost_;
                f.before = framesOfHost(codeHost_.getComponent());
                round.frames.push_back(f);
            }
            for (const int i : who)
                round.frames[static_cast<std::size_t>(i)].judged = true;
            round.at = nowMs();
            for (const int i : who)
            {
                Instance& in = *instances_[static_cast<std::size_t>(i)];
                Resized z;
                z.editor = in.index;
                sizeFor(*in.editor, in.width0, in.height0, r - 1 + i, z.askedW, z.askedH);
                std::fprintf(stderr, "editor-bench: round %d: editor %d to %d x %d\n", r, in.index, z.askedW, z.askedH);
                in.editor->setSize(z.askedW, z.askedH);
                round.resized.push_back(z);
            }
            rounds_.push_back(std::move(round));
            phase_ = Phase::resizing;
            phaseAt_ = nowMs();
            startTimer(1);
        }

        uint32_t framesNow(const Frames& f) const
        {
            if (f.instance != nullptr)
                return framesOf(*f.instance);
            return framesOfHost(f.host.getComponent());
        }

        void resizeTick(double now)
        {
            if (phase_ == Phase::codeOpening)
            {
                juce::Component* top = nullptr;
                juce::Component* host = findCodeHost(top);
                if (host != nullptr && framesOfHost(host) > 0)
                {
                    stopTimer();
                    codeHost_ = host;
                    codeTop_ = top;
                    code_.opened = true;
                    code_.openMs = now - phaseAt_;
                    code_.framesAtOpen = framesOfHost(host);
                    std::fprintf(stderr, "editor-bench: the code window shown after %.1f ms\n", code_.openMs);
                    startRound(1);
                }
                else if (now - phaseAt_ > gOptions.resizeTimeoutMs)
                {
                    stopTimer();
                    code_.error = host == nullptr ? "no code window opened within " + number(gOptions.resizeTimeoutMs)
                                                        + " ms"
                                                  : "the code window showed no frame within "
                                                        + number(gOptions.resizeTimeoutMs) + " ms";
                    std::fprintf(stderr, "editor-bench: %s\n", code_.error.c_str());
                    startRound(1);
                }
                return;
            }
            if (phase_ == Phase::codeClosing)
            {
                if (codeTop_ == nullptr || !codeTop_->isVisible())
                {
                    stopTimer();
                    code_.closed = true;
                    code_.closeMs = now - phaseAt_;
                    std::fprintf(stderr, "editor-bench: the code window closed after %.1f ms\n", code_.closeMs);
                    finish();
                }
                else if (now - phaseAt_ > gOptions.resizeTimeoutMs)
                {
                    stopTimer();
                    code_.error = "the code window did not close within " + number(gOptions.resizeTimeoutMs) + " ms";
                    std::fprintf(stderr, "editor-bench: %s\n", code_.error.c_str());
                    finish();
                }
                return;
            }
            Round& round = rounds_.back();
            bool all = true, each = true;                // the judged ones: all their frames; each a first one
            for (Frames& f : round.frames)
            {
                const uint32_t cur = framesNow(f);
                if (f.firstNewMs < 0.0 && cur > f.before)
                    f.firstNewMs = now - round.at;
                if (!f.judged)
                    continue;
                if (cur < f.before + kNewFrames)
                    all = false;
                if (f.firstNewMs < 0.0)
                    each = false;
            }
            // done when every resized editor showed its frames, or showed one and kSettleMs passed (an editor draws
            // only what changed: one frame may be all a resize makes), or the time is up
            const double kSettleMs = 2000.0;
            const bool late = now - round.at > gOptions.resizeTimeoutMs;
            if (!all && !(each && now - round.at >= kSettleMs) && !late)
                return;
            stopTimer();
            for (Frames& f : round.frames)
            {
                f.after = framesNow(f);
                if (!f.judged)
                    continue;                            // recorded, not judged: an idle editor need not draw
                if (f.firstNewMs < 0.0)
                {
                    std::string e = f.who + ": no new frame within " + number(gOptions.resizeTimeoutMs)
                                  + " ms of round " + std::to_string(round.round) + "'s resize (";
                    for (std::size_t k = 0; k < round.resized.size(); ++k)
                        e += (k ? ", " : "") + std::string("editor ") + std::to_string(round.resized[k].editor) + " to "
                           + std::to_string(round.resized[k].askedW) + " x " + std::to_string(round.resized[k].askedH);
                    round.errors.push_back(e + ")");
                    std::fprintf(stderr, "editor-bench: %s\n", round.errors.back().c_str());
                }
                else if (f.after < f.before + kNewFrames)
                    round.notes.push_back(f.who + ": " + std::to_string(f.after - f.before)
                                          + " new frame(s), fewer than " + std::to_string(kNewFrames));
            }
            for (Resized& z : round.resized)
                for (const auto& in : instances_)
                    if (in->index == z.editor && in->editor != nullptr)
                    {
                        z.gotW = in->editor->getWidth();
                        z.gotH = in->editor->getHeight();
                        if (z.gotW != z.askedW || z.gotH != z.askedH)
                            round.notes.push_back("editor " + std::to_string(z.editor) + ": asked "
                                                  + std::to_string(z.askedW) + " x " + std::to_string(z.askedH)
                                                  + ", has " + std::to_string(z.gotW) + " x "
                                                  + std::to_string(z.gotH));
                    }
            if (round.round < gOptions.resizeRounds)
            {
                startRound(round.round + 1);
                return;
            }
            captureAll();
            if (codeTop_ != nullptr)
            {
                std::string why;
                std::fprintf(stderr, "editor-bench: the code window asked in\n");
                if (!setCodeWindowOut(*instances_[target_]->processor, false, why))
                {
                    code_.error = why;
                    finish();
                    return;
                }
                phase_ = Phase::codeClosing;
                phaseAt_ = nowMs();
                startTimer(1);
                return;
            }
            finish();
        }

        // Windows: each bench window (and the code window) as the compositor shows it, to <sandbox>/captures.
        void captureAll()
        {
#if defined(_WIN32)
            namespace fs = std::filesystem;
            std::error_code ec;
            const fs::path dir = fs::path(gSandboxPath) / "captures";
            fs::create_directories(dir, ec);
            std::vector<std::pair<std::string, juce::Component*>> windows;
            for (const auto& in : instances_)
                if (in->window != nullptr)
                    windows.emplace_back("editor-" + std::to_string(in->index), in->window.get());
            if (codeTop_ != nullptr)
                windows.emplace_back("code-window", codeTop_.getComponent());
            for (const auto& [name, w] : windows)
            {
                const fs::path file = dir / (std::string(product::kName) + "-" + std::to_string(gOptions.editors)
                                             + "-editors-" + name + ".png");
                std::string why;
                const bool ok = captureWindow(*w, file, why);
                captures_.push_back({ name, ok ? file.string() : std::string(), why });
            }
#endif
        }

        std::string resizeJson() const
        {
            std::string o = "  \"resize\": {\"rounds\": " + std::to_string(gOptions.resizeRounds)
                          + ", \"new_frames\": " + std::to_string(kNewFrames)
                          + ", \"timeout_ms\": " + number(gOptions.resizeTimeoutMs);
            if (!resizeNote_.empty())
                o += ", \"note\": " + jsonString(resizeNote_);
            o += ",\n";
            if (code_.asked)
            {
                o += "    \"code_window\": {\"opened\": " + std::string(code_.opened ? "true" : "false")
                   + ", \"open_ms\": " + (code_.openMs >= 0.0 ? number(code_.openMs) : std::string("null"))
                   + ", \"closed\": " + (code_.closed ? "true" : "false")
                   + ", \"close_ms\": " + (code_.closeMs >= 0.0 ? number(code_.closeMs) : std::string("null"));
                if (!code_.error.empty())
                    o += ", \"error\": " + jsonString(code_.error);
                if (!code_.note.empty())
                    o += ", \"note\": " + jsonString(code_.note);
                o += "},\n";
            }
            o += "    \"rounds_run\": [\n";
            for (std::size_t r = 0; r < rounds_.size(); ++r)
            {
                const Round& round = rounds_[r];
                o += "      {\"round\": " + std::to_string(round.round) + ", \"resized\": [";
                for (std::size_t k = 0; k < round.resized.size(); ++k)
                {
                    const Resized& z = round.resized[k];
                    o += (k ? ", " : "") + std::string("{\"editor\": ") + std::to_string(z.editor) + ", \"asked\": ["
                       + std::to_string(z.askedW) + ", " + std::to_string(z.askedH) + "], \"got\": ["
                       + std::to_string(z.gotW) + ", " + std::to_string(z.gotH) + "]}";
                }
                o += "],\n        \"frames\": [";
                for (std::size_t k = 0; k < round.frames.size(); ++k)
                {
                    const Frames& f = round.frames[k];
                    o += (k ? ",\n                   " : "") + std::string("{\"who\": ") + jsonString(f.who)
                       + ", \"judged\": " + (f.judged ? "true" : "false")
                       + ", \"before\": " + std::to_string(f.before) + ", \"after\": " + std::to_string(f.after)
                       + ", \"first_new_ms\": " + (f.firstNewMs >= 0.0 ? number(f.firstNewMs) : std::string("null"))
                       + "}";
                }
                o += "]";
                auto list = [&](const char* key, const std::vector<std::string>& v) {
                    if (v.empty())
                        return;
                    o += std::string(",\n        \"") + key + "\": [";
                    for (std::size_t k = 0; k < v.size(); ++k)
                        o += (k ? ", " : "") + jsonString(v[k]);
                    o += "]";
                };
                list("errors", round.errors);
                list("notes", round.notes);
                o += r + 1 < rounds_.size() ? "},\n" : "}\n";
            }
            o += "    ],\n";
            o += "    \"captures\": [";
            for (std::size_t k = 0; k < captures_.size(); ++k)
            {
                const Capture& c = captures_[k];
                o += (k ? ", " : "") + std::string("{\"window\": ") + jsonString(c.window) + ", \"path\": "
                   + (c.path.empty() ? std::string("null") : jsonString(c.path));
                if (!c.note.empty())
                    o += ", \"note\": " + jsonString(c.note);
                o += "}";
            }
            o += "],\n";
            o += std::string("    \"ok\": ") + (resizeOk() ? "true" : "false") + "\n  },\n";
            return o;
        }

        bool resizeOk() const
        {
            if (!resizeNote_.empty() || !code_.error.empty())
                return false;
            if (static_cast<int>(rounds_.size()) != gOptions.resizeRounds)
                return false;
            for (const Round& round : rounds_)
                if (!round.errors.empty())
                    return false;
            return true;
        }

        void finish()
        {
            stopTimer();
            const Memory last = resizing_ ? lastBeforeResize_ : memoryNow();
            bool ok = static_cast<int>(instances_.size()) == gOptions.editors;
            if (resizing_ && !resizeOk())
                ok = false;
            std::vector<double> firsts;
            for (const auto& in : instances_)
            {
                if (!in->error.empty() || in->firstFrameMs < 0.0)
                    ok = false;
                else
                    firsts.push_back(in->firstFrameMs);
            }

            std::string o = "{\n";
            o += "  \"bench\": \"editor\",\n";
            o += "  \"product\": " + jsonString(product::kName) + ",\n";
            o += "  \"kind\": " + jsonString(product::kKind) + ",\n";
            o += "  \"version\": " + jsonString(product::kVersion) + ",\n";
            o += "  \"funkgui_pin\": " + jsonString(product::kFunkGuiVersion) + ",\n";
            o += "  \"funkgui\": " + jsonString(funkgui::version()) + ",\n";
            o += "  \"juce\": " + jsonString(product::kJuceVersion) + ",\n";
            o += "  \"build_type\": " + jsonString(product::kBuildType) + ",\n";
            o += "  \"platform\": " + jsonString(platformName()) + ",\n";
            o += "  \"host\": " + jsonString(hostName()) + ",\n";
#if FP_BENCH_GPU
            o += "  \"renderer\": " + jsonString(funkgui::gpuInfo().renderer) + ",\n";
#endif
            o += "  \"editors\": " + std::to_string(gOptions.editors) + ",\n";
            o += "  \"settle_ms\": " + number(gOptions.settleMs) + ",\n";
            o += "  \"memory\": {\n";
            o += "    \"start\": " + memoryJson(start_) + ",\n";
            o += "    \"after_first\": " + memoryJson(afterFirst_) + ",\n";
            o += "    \"after_last\": " + memoryJson(last) + "\n";
            o += "  },\n";
            if (!firsts.empty())
            {
                std::vector<double> sorted = firsts;
                std::sort(sorted.begin(), sorted.end());
                const std::size_t mid = sorted.size() / 2;
                const double median = sorted.size() % 2 == 1 ? sorted[mid] : 0.5 * (sorted[mid - 1] + sorted[mid]);
                o += "  \"first_frame_ms\": {\"first\": " + number(firsts.front()) + ", \"median\": " + number(median)
                   + ", \"max\": " + number(sorted.back()) + "},\n";
            }
            o += "  \"instances\": [\n";
            for (std::size_t i = 0; i < instances_.size(); ++i)
            {
                const Instance& in = *instances_[i];
                o += "    {\"index\": " + std::to_string(in.index) + ", \"processor_ms\": " + number(in.processorMs)
                   + ", \"create_editor_ms\": " + number(in.createEditorMs) + ", \"shown_ms\": " + number(in.shownAt)
                   + ", \"first_frame_ms\": " + (in.firstFrameMs >= 0.0 ? number(in.firstFrameMs) : std::string("null"))
                   + ", \"frames_settled\": " + std::to_string(in.framesSettled)
                   + ", \"memory\": " + memoryJson(in.memory);
                if (!in.error.empty())
                    o += ", \"error\": " + jsonString(in.error);
                o += i + 1 < instances_.size() ? "},\n" : "}\n";
            }
            o += "  ],\n";
            if (resizing_)
                o += resizeJson();
            o += std::string("  \"ok\": ") + (ok ? "true" : "false") + "\n}\n";
            std::fputs(o.c_str(), stdout);
            std::fflush(stdout);

            // The windows first, then each editor (before its processor), the last opened first.
            for (auto it = instances_.rbegin(); it != instances_.rend(); ++it)
            {
                Instance& in = **it;
                if (in.window != nullptr)
                    in.window->clearContentComponent();
                in.window.reset();
                in.holder.reset();
                if (in.processor != nullptr && in.editor != nullptr)
                    delete in.editor;                    // the processor's editorBeingDeleted(), as a host closes it
                in.editor = nullptr;
                if (in.processor != nullptr)
                    in.processor->releaseResources();
                in.processor.reset();
            }
            instances_.clear();
            exitCode_ = ok ? 0 : 1;
            juce::JUCEApplicationBase::getInstance()->setApplicationReturnValue(exitCode_);
            juce::JUCEApplicationBase::quit();
        }

        struct Capture
        {
            std::string window, path, note;
        };

        Phase phase_ = Phase::opening;
        std::vector<std::unique_ptr<Instance>> instances_;
        Memory start_, afterFirst_;
        bool resizing_ = false;
        Memory lastBeforeResize_;
        std::size_t target_ = 0;                         // the editor the rounds resize (its code window's too)
        double phaseAt_ = 0.0;
        std::vector<Round> rounds_;
        CodeWindow code_;
        juce::Component::SafePointer<juce::Component> codeHost_, codeTop_;
        std::vector<Capture> captures_;
        std::string resizeNote_;
        int exitCode_ = 0;
    };

    class App final : public juce::JUCEApplicationBase
    {
    public:
        const juce::String getApplicationName() override { return juce::String(product::kName) + "EditorBench"; }
        const juce::String getApplicationVersion() override { return product::kVersion; }
        bool moreThanOneInstanceAllowed() override { return true; }
        void initialise(const juce::String&) override
        {
            juce::Process::makeForegroundProcess();
            run_ = std::make_unique<Run>();
            run_->start();
        }
        void shutdown() override { run_.reset(); }
        void anotherInstanceStarted(const juce::String&) override {}
        void systemRequestedQuit() override {}
        void suspended() override {}
        void resumed() override {}
        void unhandledException(const std::exception*, const juce::String&, int) override {}

    private:
        std::unique_ptr<Run> run_;
    };

    juce::JUCEApplicationBase* createApp() { return new App(); }

    // ---- the command line and the sandbox --------------------------------------------------------------------------
    int usage(const char* why)
    {
        if (why != nullptr)
            std::fprintf(stderr, "%sEditorBench: %s\n", product::kName, why);
        std::fprintf(stderr,
                     "usage: %sEditorBench --sandbox <dir> [--editors N] [--settle-ms MS] [--timeout-ms MS]\n"
                     "         [--resize ROUNDS [--code-window] [--resize-timeout-ms MS]]\n"
                     "  --sandbox <dir>  required: the folder the plug-in's stores use instead of the user's\n"
                     "                   (made when missing; refused when it holds anything but an earlier bench's)\n"
                     "  --editors N      instances, each with its editor, opened one after another (1 to 32; 1)\n"
                     "  --settle-ms MS   how long each editor draws after its first frame (1000)\n"
                     "  --timeout-ms MS  how long an editor may take to show its first frame (30000)\n"
                     "  --resize ROUNDS  after every editor settled, rounds of resizes, each resized editor held to\n"
                     "                   new frames (0 to 50; 0: none)\n"
                     "  --code-window    with --resize: the second editor's code window open through the rounds\n"
                     "  --resize-timeout-ms MS\n"
                     "                   how long a resized editor may take to show a new frame (10000)\n",
                     product::kName);
        return 2;
    }

    void setVar(const std::string& name, const std::string& value)
    {
#if defined(_WIN32)
        _putenv_s(name.c_str(), value.c_str());
#else
        setenv(name.c_str(), value.c_str(), 1);
#endif
    }

    constexpr const char* kMarker = ".editor-bench";

    // The folder is made when missing; one that exists must be empty or hold an earlier bench's marker, so that the
    // bench never runs over a folder that is someone's.
    bool makeSandbox(const std::string& dir, std::string& why)
    {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path p = fs::absolute(fs::path(dir), ec);
        if (ec || p.empty())
        {
            why = "--sandbox: not a path";
            return false;
        }
        if (fs::exists(p, ec))
        {
            if (!fs::is_directory(p, ec) || fs::is_symlink(p, ec))
            {
                why = "--sandbox: " + p.string() + " is not a folder";
                return false;
            }
            const bool marked = fs::exists(p / kMarker, ec);
            if (!marked && !fs::is_empty(p, ec))
            {
                why = "--sandbox: " + p.string() + " holds files no bench made: give an empty or a new folder";
                return false;
            }
        }
        fs::create_directories(p, ec);
        if (ec)
        {
            why = "--sandbox: " + p.string() + " cannot be made: " + ec.message();
            return false;
        }
        std::ofstream(p / kMarker) << "a folder of the editor bench's (Tools/editor-bench/main.cpp)\n";
        const std::string prefix = product::kEnvPrefix;
        const std::string root = p.string();
        gSandboxPath = root;
        setVar(prefix + "PREFS_DIR", root);
        setVar(prefix + "FACTORY", "off");
        setVar(prefix + "UPDATES", "off");
        setVar(prefix + "WHATSNEW", "off");
        setVar(prefix + "MCP_DIR", (p / "mcp").string());
#if defined(FP_BENCH_SHADERC)
        if (const char* s = std::getenv((prefix + "SHADERC").c_str()); s == nullptr || *s == '\0')
            setVar(prefix + "SHADERC", FP_BENCH_SHADERC);
#endif
#if !defined(__APPLE__) && !defined(_WIN32)
        for (const char* v : { "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME" })
        {
            const fs::path d = p / "xdg" / std::string(v);
            fs::create_directories(d, ec);
            setVar(v, d.string());
        }
#endif
        return true;
    }

    bool wholeNumber(const char* s, double lo, double hi, double& out)
    {
        char* end = nullptr;
        errno = 0;
        const double v = std::strtod(s, &end);
        if (errno != 0 || end == s || *end != '\0' || v < lo || v > hi
            || v != static_cast<double>(static_cast<long long>(v)))
            return false;
        out = v;
        return true;
    }

    int parse(int argc, char* argv[])
    {
        for (int i = 1; i < argc; ++i)
        {
            const std::string a = argv[i];
            const bool hasValue = i + 1 < argc;
            double v = 0.0;
            if (a == "--help" || a == "-h")
                return usage(nullptr);
            if (a == "--sandbox" && hasValue)
                gOptions.sandbox = argv[++i];
            else if (a == "--editors" && hasValue && wholeNumber(argv[i + 1], 1, 32, v))
            {
                gOptions.editors = static_cast<int>(v);
                ++i;
            }
            else if (a == "--settle-ms" && hasValue && wholeNumber(argv[i + 1], 0, 600000, v))
            {
                gOptions.settleMs = v;
                ++i;
            }
            else if (a == "--timeout-ms" && hasValue && wholeNumber(argv[i + 1], 100, 600000, v))
            {
                gOptions.timeoutMs = v;
                ++i;
            }
            else if (a == "--resize" && hasValue && wholeNumber(argv[i + 1], 0, 50, v))
            {
                gOptions.resizeRounds = static_cast<int>(v);
                ++i;
            }
            else if (a == "--resize-timeout-ms" && hasValue && wholeNumber(argv[i + 1], 100, 600000, v))
            {
                gOptions.resizeTimeoutMs = v;
                ++i;
            }
            else if (a == "--code-window")
                gOptions.codeWindow = true;
            else
            {
                const std::string value = hasValue ? " " + std::string(argv[i + 1]) : std::string();
                const std::string what = "not understood: " + a + value;
                return usage(what.c_str());
            }
        }
        if (gOptions.sandbox.empty())
            return usage("--sandbox is required: the bench never runs with the user's folders");
        if (gOptions.codeWindow && gOptions.resizeRounds == 0)
            return usage("--code-window goes with --resize: the code window is held through the resize rounds");
#if !defined(__APPLE__) && !defined(_WIN32)
        if (const char* d = std::getenv("DISPLAY"); d == nullptr || *d == '\0')
            return usage("no X display ($DISPLAY unset): an editor's window needs one (a desktop, or Xvfb "
                         "with a window manager)");
#endif
        std::string why;
        if (!makeSandbox(gOptions.sandbox, why))
            return usage(why.c_str());
        return 0;
    }
}

int main(int argc, char* argv[])
{
    if (const int refused = parse(argc, argv); refused != 0)
        return refused;
    juce::JUCEApplicationBase::createInstance = &createApp;
#if defined(_WIN32)
    return juce::JUCEApplicationBase::main();
#else
    return juce::JUCEApplicationBase::main(argc, const_cast<const char**>(argv));
#endif
}
