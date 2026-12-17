// Tools/editor-bench/main.cpp: <Name>EditorBench, a developer's tool (never installed, never run by a test, outside
// `all`: cmake/EditorBench.cmake makes the target <key>-editor-bench). It measures what opening the plug-in's editor
// costs: one process makes N instances of the processor, each with its real editor (createPluginFilter(), then
// createEditorIfNeeded(): the path a host takes, so the editor is the one the VST3 and the AU make, FunkGui's
// EditorHost on the GPU, or the CPU host in a build with FP_WITH_GPU off), puts each in a window of its own, one after
// another in JUCE's message loop, lets each draw for a while, and prints one JSON object on stdout:
//
//   <Name>EditorBench --sandbox <dir> [--editors N] [--settle-ms MS] [--timeout-ms MS]
//
//   --sandbox <dir>  required: the folder every store of the plug-in uses instead of the user's (below); made when
//                    missing, refused when it holds anything but what an earlier bench left there
//   --editors N      the instances, 1 to 32 (default 1)
//   --settle-ms MS   how long each editor draws after its first frame before the next opens (default 1000)
//   --timeout-ms MS  how long an editor may take to show its first frame (default 30000)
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
    };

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
        enum class Phase { opening, settling };

        void next()
        {
            if (static_cast<int>(instances_.size()) == gOptions.editors)
            {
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
            if (now - in.firstAt >= gOptions.settleMs)
            {
                stopTimer();
                in.framesSettled = framesOf(in) - in.framesAtFirst;
                in.memory = memoryNow();
                if (in.index == 1)
                    afterFirst_ = in.memory;
                next();
            }
        }

        void finish()
        {
            stopTimer();
            const Memory last = memoryNow();
            bool ok = static_cast<int>(instances_.size()) == gOptions.editors;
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

        Phase phase_ = Phase::opening;
        std::vector<std::unique_ptr<Instance>> instances_;
        Memory start_, afterFirst_;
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
                     "  --sandbox <dir>  required: the folder the plug-in's stores use instead of the user's\n"
                     "                   (made when missing; refused when it holds anything but an earlier bench's)\n"
                     "  --editors N      instances, each with its editor, opened one after another (1 to 32; 1)\n"
                     "  --settle-ms MS   how long each editor draws after its first frame (1000)\n"
                     "  --timeout-ms MS  how long an editor may take to show its first frame (30000)\n",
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
            else
            {
                const std::string value = hasValue ? " " + std::string(argv[i + 1]) : std::string();
                const std::string what = "not understood: " + a + value;
                return usage(what.c_str());
            }
        }
        if (gOptions.sandbox.empty())
            return usage("--sandbox is required: the bench never runs with the user's folders");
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
