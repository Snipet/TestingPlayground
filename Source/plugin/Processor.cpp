// Source/plugin/Processor.cpp: see Processor.h.
#include "plugin/Processor.h"

#include "plugin/ChatStore.h"
#include "plugin/Factory.h"
#include "plugin/GitProjects.h"
#include "plugin/Launch.h"
#include "plugin/ProjectExport.h"
#include "plugin/ProjectStore.h"
#include "plugin/StateXml.h"
#include "plugin/WheelMap.h"
#include "text/JuceText.h"

#include "editor/ProgramDials.h"

#include "Examples.h"
#include "Product.h"

#include "fminus/CirDoc.h"
#include "fminus/Failure.h"
#include "fminus/Circuits.h"
#include "fminus/GuiSpec.h"
#include "fminus/Utf8Path.h"
#include "fsdsp/core/Sanitize.h"

#include <funkgui/gpu/ShaderLibrary.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include <thread>
#include <utility>

namespace playground
{
    std::string bundledShaderc(bool standalone)
    {
        // The binary this code is in: the plug-in's (the VST3's Contents/x86_64-win/<Name>.vst3, its
        // Contents/x86_64-linux/<Name>.so, the AU's), or the Standalone's.
        juce::File exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
#if defined(__linux__)
        // JUCE's currentExecutableFile on Linux is dladdr's name for this code, which for a program (not a shared
        // object) is its argv[0] as typed, taken against the working folder: started by name through PATH (the
        // package's ~/.local/bin link), <cwd>/<Name>, no such file. The Standalone's own file is /proc/self/exe's; a
        // plug-in's (the VST3's .so) is dladdr's, the path the host loaded it by.
        if (standalone)
            if (const juce::File self("/proc/self/exe"); self.isSymbolicLink())
                exe = self.getLinkedTarget();
#else
        (void)standalone;
#endif
#if defined(_WIN32)
        juce::File bundled = exe.getParentDirectory().getSiblingFile("Resources").getChildFile("shaderc.exe");
        if (!bundled.existsAsFile())
            bundled = exe.getSiblingFile("shaderc.exe");
#elif !defined(__APPLE__)
        juce::File bundled = exe.getParentDirectory().getSiblingFile("Resources").getChildFile("shaderc");
        if (!bundled.existsAsFile())
            bundled = exe.getSiblingFile("shaderc");
#else
        const juce::File bundled = exe.getParentDirectory().getSiblingFile("Resources").getChildFile("shaderc");
#endif
        return bundled.existsAsFile() ? bundled.getFullPathName().toStdString() : std::string();
    }

    namespace
    {
        // The program in the plugin state, beside the parameters: <PROGRAM active=".."> with <RUN> (the files that
        // play) and <DRAFT> (the editor's), each of <FILE name=".." text=".."/>s, and <CIRCUITS> when its netlists
        // have the circuit self-test's answers (fminus/Circuits.h), each an <ANSWER key=".." text=".."/>: stored
        // before the program compiles on load, so it plays its refined configuration from its first block (a build
        // from before circuits reads past them). The version before files saved <PROGRAM source=".." draft=".."/>,
        // one file each.
        const juce::Identifier kProgramTag{ "PROGRAM" }, kRunTag{ "RUN" }, kDraftTag{ "DRAFT" }, kFileTag{ "FILE" };
        const juce::Identifier kCircuitsTag{ "CIRCUITS" }, kAnswerTag{ "ANSWER" }, kKey{ "key" };
        const juce::Identifier kActive{ "active" }, kName{ "name" }, kText{ "text" }, kPreset{ "preset" },
                               kProject{ "project" }, kProjectVersion{ "projectVersion" }, kProjectPreset{ "projectPreset" },
                               kProjectId{ "projectId" };
        const juce::Identifier kSource{ "source" }, kDraft{ "draft" };   // the version before files
        // The chat with Claude: which one it is, never what was said (ChatAgent.h, "The chats"; CLAUDE.md, "The chats: on
        // this Mac only"): <CHAT instance=".." owner=".." chat=".."/>, the instance's id (its chats while no project is
        // open), the chat's owner and id. A session from before kept the conversation itself (json=".."): it is kept on
        // this Mac when the session loads (ChatAgent::adoptChat), and the session's next save leaves it out.
        const juce::Identifier kChatTag{ "CHAT" }, kJson{ "json" }, kInstance{ "instance" }, kOwner{ "owner" }, kChatId{ "chat" };
        // MCP's marks (ChatAgent::mcpMarksToKeep, Live.h's KeptMark): <MCP><MARK token><FILE name hash netlist lines/>
        // </MARK></MCP>, the hashes in hex, so that get_status `since` with a token from before the plugin was opened
        // again still says which files changed (a state from before them has none).
        const juce::Identifier kMcpTag{ "MCP" }, kMarkTag{ "MARK" }, kToken{ "token" }, kHash{ "hash" }, kNetlist{ "netlist" },
                               kLines{ "lines" };
        // <MCP desktopName="Bass">: the user's name for the instance (McpLink::setName), when it has one; a state without
        // one leaves the name as it is.
        const juce::Identifier kDesktopName{ "desktopName" };
        const juce::Identifier kEditorTag{ "EDITOR" }, kWidth{ "w" }, kHeight{ "h" };   // the editor's size
        const juce::Identifier kView{ "view" };                                          // and its view: "panel"
        // its CODE view's panel under the code and under the interface's files: "hidden"
        const juce::Identifier kCodePanel{ "codePanel" }, kGuiPanel{ "guiPanel" };
        const juce::Identifier kChat{ "chat" };                                          // its chat: "closed"
        const juce::Identifier kExplorer{ "explorer" };                                  // its explorer: "closed"
        const juce::Identifier kExplorerW{ "explorerW" }, kChatW{ "chatW" };             // the widths its user set
        // its code window: "out" while the editor is in it; its size (logical px) and its place (screen points)
        const juce::Identifier kCodeWindow{ "codeWindow" }, kCodeW{ "codeW" }, kCodeH{ "codeH" }, kCodeX{ "codeX" },
                               kCodeY{ "codeY" };
        const juce::Identifier kPageTag{ "PAGE" }, kTitle{ "title" };                    // its interface's pages
        // its netlists' views: <FILE name view="schematic" zoom x y><PROBE node/></FILE> (EditorPort::fileViews)
        const juce::Identifier kFileViewTag{ "FILE" }, kZoom{ "zoom" }, kX{ "x" }, kY{ "y" }, kProbeTag{ "PROBE" }, kNode{ "node" };
        // The folder while it is on (FolderSync.h): <FOLDER name=".." run="1"/> (a state from before it has none)
        const juce::Identifier kFolderTag{ "FOLDER" }, kRunOnSave{ "run" };
        // The panel's own dials (Controls.h's isPanelDial), all 32 as the host's <PARAM>s are:
        // <PANEL><DIAL slot="32" value="0.5"/>...</PANEL>, normalised in the program's controls as those are (a state
        // from before them has none: their defaults).
        const juce::Identifier kPanelTag{ "PANEL" }, kDialTag{ "DIAL" }, kSlot{ "slot" };
        // MIDI learn's mappings (MidiLearn.h): <MIDI><MAP dial="cutoff" channel="1" cc="74" fine="1"/>...</MIDI> (a
        // state without it has none)
        const juce::Identifier kMidiTag{ "MIDI" }, kMapTag{ "MAP" }, kDial{ "dial" }, kChannel{ "channel" }, kCc{ "cc" },
            kFine{ "fine" };
        constexpr int kMaxEditorSide = 16384;

        // The instance ids this process's processors hold (their chats while no project is open: ChatAgent.h, "The
        // chats"): a state another live instance's id is in (a track duplicated, a default preset applied to a new
        // instance) gives this one an id of its own.
        std::mutex heldMutex;
        std::multiset<std::string> heldIds;

        void holdId(const std::string& id)
        {
            const std::lock_guard<std::mutex> lock(heldMutex);
            heldIds.insert(id);
        }

        void releaseId(const std::string& id)
        {
            const std::lock_guard<std::mutex> lock(heldMutex);
            if (const auto it = heldIds.find(id); it != heldIds.end())
                heldIds.erase(it);
        }

        // `mine` given up for `next` (one lock: two processors loading one state at once each find the other's);
        // false, and `mine` kept, when another processor holds `next`.
        bool takeId(const std::string& mine, const std::string& next)
        {
            const std::lock_guard<std::mutex> lock(heldMutex);
            if (next == mine)
                return true;
            if (heldIds.count(next) != 0)
                return false;
            if (const auto it = heldIds.find(mine); it != heldIds.end())
                heldIds.erase(it);
            heldIds.insert(next);
            return true;
        }

        // What building a .gui file's shaders needs (fminus/Shaders.h): shaderc, bundled in the plugin
        // (bundledShaderc), else where <prefix>SHADERC says (the probes'); FunkGui's prelude, varyings and
        // bgfx_shader.sh; the renderer's target and check; the disk cache's folder.
        ShaderTools shaderTools(bool standalone)
        {
            ShaderTools t;
            if (std::string bundled = bundledShaderc(standalone); !bundled.empty())
                t.shaderc = std::move(bundled);
            else
                t.shaderc = files::envUtf8(std::string(product::kEnvPrefix) + "SHADERC");
            t.prelude = funkgui::shaders::fragmentPrelude();
            t.varyingDef = funkgui::shaders::varyingDef();
            t.bgfxShaderSh = funkgui::shaders::bgfxShaderSh();
#if defined(__APPLE__)
            t.platform = "osx";
            t.profile = "metal";
#elif defined(_WIN32)
            t.platform = "windows";
            t.profile = "s_5_0";
#else
            t.platform = "linux";
            t.profile = "spirv";
#endif
            // The renderer's own check of a built shader (on macOS Metal's compiler), on the compiler's thread: the
            // message thread's shaders::set() then finds the code checked and compiles nothing (FunkGui v0.25.0).
            t.check = [](const std::vector<uint8_t>& binary, std::string& why) {
                return funkgui::shaders::check(binary.data(), static_cast<uint32_t>(binary.size()), why);
            };
            t.cacheDir = shaderCacheFolder();          // the builds kept between sessions (the user's caches)
            return t;
        }
        const juce::Identifier kParamId{ "id" }, kParamValue{ "value" };   // the APVTS's <PARAM id value> children

        constexpr int kMaxChannels = 8;                          // handed to the Engine (the layouts allow two)
        constexpr double kAlertMs = 2000.0;                      // how long an alert stays shown

        juce::String idOf(int c) { return "p" + juce::String(c + 1); }

        // A panel dial's port (Controls.h's isPanelDial): its value the processor's atomic, written through `write` (the
        // processor's writeDial, which tells the host its state changed), no host parameter behind it (native: none).
        class PanelDialPort final : public funkgui::ParamPort
        {
        public:
            PanelDialPort(int slot, const std::atomic<float>& value, std::function<void(int, float)> write)
                : slot_(slot), value_(value), write_(std::move(write)), id_("d" + std::to_string(slot + 1)) {}

            float value01() const override { return value_.load(std::memory_order_relaxed); }
            float default01() const override { return 0.5f; }               // as a host parameter's (ControlParameter)
            int numSteps() const override { return juce::AudioProcessor::getDefaultNumParameterSteps(); }
            void beginGesture() override {}
            void setValue01(float v) override { write_(slot_, v); }
            void endGesture() override {}
            const char* id() const override { return id_.c_str(); }
            void* native() const override { return nullptr; }

        private:
            int slot_;
            const std::atomic<float>& value_;
            std::function<void(int, float)> write_;
            std::string id_;
        };

        juce::ValueTree filesTree(const juce::Identifier& tag, const Sources& files)
        {
            juce::ValueTree tree{ tag };
            for (const SourceFile& f : files)
            {
                juce::ValueTree file{ kFileTag };
                file.setProperty(kName, juceText(f.name), nullptr);
                file.setProperty(kText, juceText(f.text), nullptr);
                tree.appendChild(file, nullptr);
            }
            return tree;
        }

        // A <RUN> or <DRAFT>'s files; or, from a session of the version before files, `oldText` as one file.
        Sources filesOf(const juce::ValueTree& tree, const juce::String& oldText)
        {
            Sources files;
            for (const juce::ValueTree& file : tree)
                if (file.hasType(kFileTag))
                    files.push_back({ file.getProperty(kName).toString().toStdString(),
                                      file.getProperty(kText).toString().toStdString() });
            if (files.empty() && oldText.isNotEmpty())
                files = singleFile(oldText.toStdString());
            return tidyFiles(std::move(files));
        }

        // The host's text for slot c's normalised value: the program's plain value, with a dash for a host's NaN.
        juce::String plainText(const Control& c, float v)
        {
            if (!std::isfinite(v))
                return juce::String::fromUTF8("\xE2\x80\x93");
            if (!c.used)
                return juce::String(static_cast<double>(v), 2);
            const float p = plainOf(c, v);
            switch (c.type)
            {
                case ControlType::toggle:  return p >= 0.5f ? "on" : "off";
                case ControlType::integer: return juce::String(static_cast<juce::int64>(wholeOf(p)));
                case ControlType::real:    break;
            }
            char buf[32];
            formatValue(c, p, buf, sizeof buf);      // its unit, decimals and scale (a .gui file's)
            return juce::String(buf);
        }

        // P1 to P32: a host parameter whose name and text are the running program's (Processor::control). P17 on came
        // with the plugin's second parameter version (the AU's version hint), so a host's automation of the first stays.
        class ControlParameter final : public juce::AudioParameterFloat
        {
        public:
            ControlParameter(int slot, const Processor& owner)
                : juce::AudioParameterFloat(juce::ParameterID{ idOf(slot), slot < kFirstControls ? 1 : 2 }, "P" + juce::String(slot + 1),
                                            juce::NormalisableRange<float>(0.0f, 1.0f), 0.5f),
                  slot_(slot), owner_(owner) {}

            juce::String getName(int maximumStringLength) const override
            {
                const Control c = owner_.control(slot_);
                juce::String name = juce::String(slot_ + 1);
                if (c.used)
                    name << " " << juce::String(c.name);
                return name.substring(0, maximumStringLength);
            }

            juce::String getText(float v, int maximumStringLength) const override
            {
                const Control c = owner_.control(slot_);
                // An int's or a bool's value by the name the program's panel gives it (#pragma panel options).
                if (c.used && c.type != ControlType::real && std::isfinite(v))
                {
                    const std::vector<std::string> names = owner_.controlOptions(slot_);
                    const long long k = wholeOf(plainOf(c, v)) - wholeOf(c.min);
                    if (k >= 0 && static_cast<std::size_t>(k) < names.size() && !names[static_cast<std::size_t>(k)].empty())
                        return juce::String(names[static_cast<std::size_t>(k)]).substring(0, maximumStringLength);
                }
                return plainText(c, v).substring(0, maximumStringLength);
            }

            float getValueForText(const juce::String& text) const override
            {
                const Control c = owner_.control(slot_);
                const juce::String t = text.trim().toLowerCase();
                if (!c.used)
                {
                    const float v = t.getFloatValue();           // ("nan" and "inf" are floats to JUCE)
                    return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f)
                                             : static_cast<const juce::AudioProcessorParameter*>(this)->getDefaultValue();
                }
                const std::vector<std::string> names = owner_.controlOptions(slot_);
                for (std::size_t k = 0; k < names.size(); ++k)
                    if (!names[k].empty() && t == juce::String(names[k]).toLowerCase())
                        return normOf(c, c.min + static_cast<float>(k));
                if (c.type == ControlType::toggle)
                    return t == "on" || t == "yes" || t == "true" || t.getFloatValue() >= 0.5f ? 1.0f : 0.0f;
                if (c.type == ControlType::integer)
                {
                    const float v = t.getFloatValue();
                    return normOf(c, std::isfinite(v) ? v : c.def);
                }
                const float plain = parseValue(c, t.toRawUTF8());
                return std::isfinite(plain) ? normOf(c, plain) : normOf(c, c.def);
            }

        private:
            int slot_;
            const Processor& owner_;
        };

        // The Event of a MIDI message an instrument plays, else false: note-on (at velocity 0, a note-off), note-off,
        // the controllers All Sound Off (120) and All Notes Off (123), both allNotesOff, the mod wheel, the sustain
        // pedal and a racing wheel's (wheelcc: 16 to 24, 48 to 51). The caller sets the offset. (An effect never
        // calls it: maybe_unused.)
        constexpr bool isWheelCc(uint8_t cc) noexcept
        {
            using namespace wheelcc;
            return (cc >= kSteering && cc < kButtons + kButtonCcs) || (cc >= kSteering + kLsb && cc < kSteering + kLsb + kAxes);
        }

        [[maybe_unused]] bool toEvent(const juce::MidiMessageMetadata& m, Event& e) noexcept
        {
            if (m.numBytes < 1)
                return false;
            const int status = m.data[0] & 0xf0;
            const uint8_t d1 = m.numBytes > 1 ? m.data[1] : 0;
            const uint8_t d2 = m.numBytes > 2 ? m.data[2] : 0;
            e.note = d1;
            if (status == 0x90 && d2 > 0)
            {
                e.kind = EventKind::noteOn;
                e.velocity = static_cast<float>(d2) / 127.0f;
            }
            else if (status == 0x80 || status == 0x90)
                e.kind = EventKind::noteOff;
            else if (status == 0xb0 && (d1 == 120 || d1 == 123))
                e.kind = EventKind::allNotesOff;
            else if (status == 0xb0 && (d1 == 1 || d1 == 64 || isWheelCc(d1)))   // the mod wheel, the sustain pedal
            {
                e.kind = EventKind::controller;
                e.velocity = static_cast<float>(d2) / 127.0f;
            }
            else if (status == 0xe0)                            // the pitch wheel: 14 bits, 8192 at rest
            {
                e.kind = EventKind::pitchBend;
                const int v = (static_cast<int>(d2) << 7) | static_cast<int>(d1);
                e.velocity = std::clamp(static_cast<float>(v - 8192) / 8191.0f, -1.0f, 1.0f);
                e.note = 0;
            }
            else if (status == 0xd0)                            // channel pressure
            {
                e.kind = EventKind::pressure;
                e.velocity = static_cast<float>(d1) / 127.0f;
                e.note = 0;
            }
            else
                return false;
            return true;
        }
    }

    juce::AudioProcessor::BusesProperties Processor::buses()
    {
        const auto stereo = juce::AudioChannelSet::stereo();
        if constexpr (product::kIsInstrument)
            return BusesProperties().withOutput("Output", stereo, true);
        else
            return BusesProperties().withInput("Input", stereo, true).withOutput("Output", stereo, true);
    }

    juce::AudioProcessorValueTreeState::ParameterLayout Processor::createLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
        for (int c = 0; c < kHostControls; ++c)                  // the panel's own dials are none (Controls.h)
            params.push_back(std::make_unique<ControlParameter>(c, *this));
        return { params.begin(), params.end() };
    }

    Processor::Processor()
        : juce::AudioProcessor(buses()),
          apvts_(*this, nullptr, "PARAMETERS", createLayout())
    {
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            if (isPanelDial(c))
            {
                std::atomic<float>& v = panelValues_[static_cast<std::size_t>(c - kHostControls)];
                v.store(dialDefault01(c));
                raw_[i] = &v;
                portStore_.push_back(std::make_unique<GesturePort>(std::make_unique<PanelDialPort>(
                    c, v, [this](int slot, float norm) { (void)writeDial(slot, norm); })));
            }
            else
            {
                raw_[i] = apvts_.getRawParameterValue(idOf(c));
                params_[i] = apvts_.getParameter(idOf(c));
                jassert(raw_[i] != nullptr && params_[i] != nullptr);
                portStore_.push_back(std::make_unique<GesturePort>(*params_[i]));
            }
            ports_.push_back(portStore_.back().get());
        }

        // The first example, Init, plays from the start (fminus.examples and fminus.init check it), its dials at their
        // defaults.
        draft_.files = singleFile(kExamples[0].source);
        projectFiles_ = draft_.files;                            // nothing to lose yet: no project's open asks first
        previewTools_ = shaderTools(wrapperType == wrapperType_Standalone);   // the previews' too (package 04)
        compiler_.setShaderTools(previewTools_);
        compiler_.setDialCarrier([this](const CompileStatus& compiled, uint64_t request) { return carryFor(compiled, request); });
        capture_.setOwnCode([this](bool on) { engine_.setOwnCode(on); });
        const CompileStatus s = compiler_.compileNow(draft_.files);
        jassert(s.ok);
        seen_ = s.revision;
        (void)apply(s, true, true, Given{}, loads_.load());
        syncDials();                                             // the journal's dials start here
        startTimerHz(20);
        // The chat's owner: this instance (no project is open yet).
        holdId(instanceId_);
        chat_.setOwner(chatstore::instanceOwner(instanceId_), {}, ChatAgent::OwnerChange::carry);
        mcp_ = std::make_unique<McpLink>(McpLink::Hooks{ [this] { return mcpInfo(); },
                                                         [this] {
                                                             std::pair<std::string, std::string> place;
                                                             {
                                                                 const std::lock_guard<std::mutex> lock(trackMutex_);
                                                                 place.first = trackName_;
                                                             }
                                                             const std::lock_guard<std::mutex> lock(programMutex_);
                                                             place.second = projectName_;
                                                             return place;
                                                         },
                                                         [this](const std::string& name, const juce::var& arguments, uint64_t call) {
                                                             return chat_.mcpCall(name, arguments, call);
                                                         },
                                                         [this](uint64_t call) { chat_.mcpCancel(call); } });
    }

    // Claude Desktop and this instance, as the explorer and the chat's header show it (any thread).
    DesktopState Processor::desktop() const
    {
        DesktopState d;
        if (mcp_ == nullptr || !mcp_->listening())
            return d;
        const McpLink::View v = mcp_->view();
        d.linked = true;
        d.id = mcp_->id();
        d.name = mcp_->name();
        d.number = mcp_->numberName();
        d.connected = mcp_->connected();
        d.chosen = v.chosen == d.id;
        d.target = d.chosen || (v.chosen.empty() && v.others.empty());   // chosen, else the only one open
        for (const McpLink::Peer& p : v.others)
        {
            d.others.push_back({ p.id, p.name, p.track, p.project, p.id == v.chosen });
            if (p.id == v.chosen)
                d.targetName = p.name;
        }
        d.doing = v.tool.empty() ? std::string() : ChatAgent::mcpTitle(v.tool);
        d.running = v.running;
        d.ago = v.ago;
        return d;
    }

    bool Processor::setDesktopName(const std::string& name, std::string& why)
    {
        if (mcp_ == nullptr || !mcp_->listening())
        {
            why = "Claude Desktop cannot reach this instance";
            return false;
        }
        const std::string before = mcp_->userName();
        if (!mcp_->setName(name, why))
            return false;
        // No parameter moved, but the session did (it keeps the name): a host that saves on change (VST3's dirty flag)
        // is told. The user's rename alone: a session's restore names it straight (setStateInformation).
        if (mcp_->userName() != before)
            updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
        return true;
    }

    void Processor::chooseDesktop(const std::string& id, bool on)
    {
        if (mcp_ != nullptr)
            mcp_->choose(id, on);
    }

    void Processor::updateTrackProperties(const TrackProperties& properties)
    {
        const std::lock_guard<std::mutex> lock(trackMutex_);
        trackName_ = properties.name.toStdString();
    }

    // What list_instances says of this one (the MCP socket's thread).
    juce::var Processor::mcpInfo() const
    {
        auto* o = new juce::DynamicObject();
        const juce::var out(o);
        o->setProperty("kind", product::kIsInstrument ? "instrument" : "effect");
        o->setProperty("plugin", product::kName);
        o->setProperty("host", juce::PluginHostType().getHostDescription());
        {
            const std::lock_guard<std::mutex> lock(trackMutex_);
            o->setProperty("track", juceText(trackName_));
        }
        juce::Array<juce::var> files;
        const Assets samples = assetsNow();
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            o->setProperty("project", juceText(projectName_));
            o->setProperty("version", projectVersion_);
            o->setProperty("preset", juceText(projectPreset_));
            o->setProperty("edited", !projectName_.empty()
                                         && (draft_.files != projectFiles_ || !assets::same(samples.get(), projectAssets_.get())));
            for (const SourceFile& f : draft_.files)
                files.add(juceText(f.name));
        }
        o->setProperty("files", files);
        o->setProperty("compiled", compiler_.status().ok);
        o->setProperty("busy", chat_.chatState().busy);
        return out;
    }

    Processor::~Processor()
    {
        finishExport();                                          // an export in flight cancelled, its thread joined
        finishGit();                                             // package 05: a git job cancelled, its thread joined
        finishPreviews();                                        // the previews' thread stopped and joined
        finishSave();                                            // a save in flight writes its file, then goes
        mcp_.reset();                                            // no call comes in while the rest goes
        stopTimer();
        midiTimer_.stopTimer();
        endMidiGestures();                                       // a touch of MIDI's still open, closed for the host
        const std::lock_guard<std::mutex> lock(programMutex_);
        releaseId(instanceId_);
    }

    const juce::String Processor::getName() const { return product::kName; }
    bool Processor::acceptsMidi() const { return product::kIsInstrument; }
    bool Processor::producesMidi() const { return false; }
    bool Processor::isMidiEffect() const { return false; }
    double Processor::getTailLengthSeconds() const { return engine_.tailSeconds(); }

    bool Processor::isBusesLayoutSupported(const BusesLayout& layouts) const
    {
        const juce::AudioChannelSet& in = layouts.getMainInputChannelSet();
        const juce::AudioChannelSet& out = layouts.getMainOutputChannelSet();
        const bool monoOrStereo = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
        if constexpr (product::kIsInstrument)
            return monoOrStereo && in.isDisabled();
        else
            return monoOrStereo && in == out;
    }

    void Processor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
    {
        journalPrepare(sampleRate, std::max(1, maximumExpectedSamplesPerBlock));
        maxBlock_ = std::max(1, maximumExpectedSamplesPerBlock);
        largestCall_ = 0;
        engine_.prepare(sampleRate, maxBlock_);                  // the program as new, no key held (Engine.h, "The host's stop")
        resetAsked_.store(false, std::memory_order_relaxed);     // so nothing sounds for a reset asked before
        learn_.endOffline();                                     // a render's MIDI controls: the next starts on the dials
        capture_.prepare(engine_.rate(), maxBlock_);             // a recording under way ends here
        wet_.prepare(engine_.rate());                            // fsdsp::kFadeMs, 20 ms
        wetSet_ = false;
        trimFade_.prepare(engine_.rate());
        trimSet_ = false;
        weight_.assign(static_cast<std::size_t>(maxBlock_), 0.0f);
        if constexpr (!product::kIsInstrument)
            dry_.assign(static_cast<std::size_t>(kMaxChannels) * static_cast<std::size_t>(maxBlock_), 0.0f);
        for (int c = 0; c < kMaxControls; ++c)                   // the first block starts on the dials as they are
        {
            const auto i = static_cast<std::size_t>(c);
            values_[i] = std::clamp(normNow(i), 0.0f, 1.0f);
        }
        prepared_ = true;
    }

    void Processor::releaseResources() {}

    // Any thread, blocks running or not: the next block's to do (play()), so nothing is waited for here or there.
    void Processor::reset() { resetAsked_.store(true, std::memory_order_release); }

    // ---- the audio thread --------------------------------------------------------------------------------------------
    void Processor::readParameters(bool offline) noexcept
    {
        // While a state's program is on its way, its values may be in already: the one that plays until then goes on with
        // those before them (Hold), but where one has moved since the load (the host's automation, a hand on the dial).
        if (uint64_t coming = hold_.program.load(std::memory_order_acquire); coming != 0)
        {
            if (engine_.playingProgram() < coming && engine_.pendingProgram() <= coming)
            {
                for (std::size_t c = 0; c < values_.size(); ++c)
                {
                    const float now = raw_[c]->load(std::memory_order_relaxed), was = hold_.norms[c].load(std::memory_order_relaxed);
                    const bool moved = std::isfinite(now) && now != was && now != loadNorms_[c].load(std::memory_order_relaxed);
                    if (const float v = moved ? now : was; std::isfinite(v))
                        values_[c] = std::clamp(v, 0.0f, 1.0f);
                }
                engine_.setControls(values_, hold_.meaning.load(std::memory_order_relaxed));
                return;
            }
            (void)hold_.program.compare_exchange_strong(coming, 0);
        }
        // Whose controls the values are in first (apply() stores it after its writes), then the values (Engine.h, "The
        // dials' carry"). A host can write a NaN (JUCE's ranges pass it through): such a value keeps the last good one.
        const uint64_t meaning = meaningProgram_.load(std::memory_order_acquire);
        for (std::size_t c = 0; c < raw_.size(); ++c)
            if (const float v = raw_[c]->load(std::memory_order_relaxed); std::isfinite(v))
                values_[c] = std::clamp(v, 0.0f, 1.0f);
        if (offline)                                             // MIDI learn's, as pollMidi plays them otherwise
            learn_.playOffline(values_);
        else
            learn_.endOffline();
        engine_.setControls(values_, meaning);
    }

    void Processor::play(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, bool bypassed) noexcept
    {
        const int n = buffer.getNumSamples();
        const int numOut = std::min(getTotalNumOutputChannels(), buffer.getNumChannels());
        for (int ch = getTotalNumInputChannels(); ch < numOut; ++ch)
            buffer.clear(ch, 0, n);
        const int numCh = std::min(numOut, kMaxChannels);         // any further channel stays as it is

        // The Engine from `done` to `end` (at most maxBlock_ samples) with the events collected so far, their offsets
        // counted from `done`. While processing (w steady at 1) the output is the Engine's, untouched; otherwise the
        // bypass fade, or the bypassed sound, follows.
        std::size_t numEvents = 0;
        int done = 0;
        const auto playTo = [&](int end) {
            const int len = end - done;
            std::array<float*, kMaxChannels> channels{};
            for (int c = 0; c < numCh; ++c)
                channels[static_cast<std::size_t>(c)] = buffer.getWritePointer(c) + done;
            const bool engineOnly = !wet_.moving() && wet_.lin.cur >= 1.0f;
            if (!engineOnly)
                keepDry(channels.data(), numCh, len);
            largestCall_ = std::max(largestCall_, len);
            capture_.input(channels.data(), numCh, len);
            trimGate();                                          // the A/B's: a lower program waits for the trim
            engine_.process(channels.data(), numCh, len, std::span<const Event>(events_.data(), numEvents));
            capture_.output(channels.data(), numCh, len);
            trimOutput(channels.data(), numCh, len);             // the A/B's matched loudness (ProcessorAb.cpp)
            if (!engineOnly)
                bypassMix(channels.data(), numCh, len);
            numEvents = 0;
            done = end;
        };

        const bool reset = resetAsked_.load(std::memory_order_relaxed) && resetAsked_.exchange(false, std::memory_order_acquire);
        if constexpr (product::kIsInstrument)
        {
            if (reset)                                           // the host's: what sounds ends, before anything new
            {
                Event e;
                e.kind = EventKind::reset;
                capture_.event(0, e);
                events_[numEvents++] = e;
            }
            // The panel's keyboard, at the block's start (at most kUiNotes: events_ holds far more).
            const uint32_t head = uiNoteHead_.load(std::memory_order_acquire);
            uint32_t tail = uiNoteTail_.load(std::memory_order_relaxed);
            for (; tail != head; ++tail)
            {
                const Event e = uiNotes_[tail % kUiNotes];
                if (bypassed && e.kind == EventKind::noteOn)
                    continue;
                capture_.event(0, e);
                events_[numEvents++] = e;
            }
            uiNoteTail_.store(tail, std::memory_order_release);
            for (const juce::MidiMessageMetadata m : midi)
            {
                if (m.numBytes >= 2 && m.data[0] == 0xc0)        // a program change on channel 1: poll() applies it
                {
                    const uint32_t before = midiProgram_.load(std::memory_order_relaxed);
                    midiProgram_.store((((before >> 8) + 1u) << 8) | (m.data[1] & 0x7fu), std::memory_order_release);
                    continue;
                }
                Event e;
                if (!toEvent(m, e) || (bypassed && e.kind == EventKind::noteOn))
                    continue;
                const int at = std::clamp(m.samplePosition, done, std::max(done, n - 1));
                while (at - done >= maxBlock_)                    // whole parts before the event's
                    playTo(done + maxBlock_);
                if (numEvents == events_.size())                // full: play up to this event, then carry on
                    playTo(at);
                e.offset = static_cast<uint32_t>(at - done);
                capture_.event(at, e);
                events_[numEvents++] = e;
            }
        }
        else
        {
            juce::ignoreUnused(midi, bypassed, reset);           // (an effect's memory is prepareToPlay's to clear)
        }
        while (n - done > maxBlock_)
            playTo(done + maxBlock_);
        playTo(n);                                               // also a block of 0 samples: its events apply
    }

    std::vector<std::string> Processor::guiPages() const
    {
        const std::lock_guard<std::mutex> lock(pagesMutex_);
        return guiPages_;
    }

    void Processor::setGuiPages(const std::vector<std::string>& titles)
    {
        const std::lock_guard<std::mutex> lock(pagesMutex_);
        guiPages_ = titles;
    }

    CodeWindow Processor::codeWindow() const
    {
        const std::lock_guard<std::mutex> lock(pagesMutex_);
        return codeWindow_;
    }

    void Processor::setCodeWindow(const CodeWindow& window)
    {
        // A size within the editor's sides (else none: the default), a place within a screen's reach.
        CodeWindow w = window;
        if (w.width <= 0 || w.height <= 0 || w.width > kMaxEditorSide || w.height > kMaxEditorSide)
            w.width = w.height = 0;
        if (!w.placed || std::abs(w.x) > 4 * kMaxEditorSide || std::abs(w.y) > 4 * kMaxEditorSide)
        {
            w.placed = false;
            w.x = w.y = 0;
        }
        const std::lock_guard<std::mutex> lock(pagesMutex_);
        codeWindow_ = w;
    }

    // ---- the folder (FolderSync.h; message thread) ------------------------------------------------------------------
    double Processor::seconds() { return juce::Time::getMillisecondCounterHiRes() / 1000.0; }

    // Under the projects' folder (a probe's sandbox under CTest), where a sandboxed host lets the plugin write.
    std::filesystem::path Processor::folderRoot() const
    {
        const juce::File root = projectstore::directory().getChildFile("Folders");
#if defined(_WIN32)
        return std::filesystem::path(root.getFullPathName().toWideCharPointer());
#else
        return std::filesystem::path(root.getFullPathName().toStdString());
#endif
    }

    void Processor::keepFolder()
    {
        folderKeptAt_ = folder_.revision();
        FolderKept k;
        k.on = folder_.on();
        k.name = folder_.name();
        k.run = folder_.runOnSave();
        const std::lock_guard<std::mutex> lock(folderMutex_);
        folderKept_ = std::move(k);
    }

    FolderState Processor::folder() const
    {
        std::string shown;
        if (folder_.on())
        {
            const std::u8string u = folder_.folder().u8string();
            const juce::String path = juceText({ reinterpret_cast<const char*>(u.data()), u.size() });
            const juce::String home = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName();
            shown = (path.startsWith(home + juce::File::getSeparatorString()) ? "~" + path.substring(home.length()) : path)
                        .toStdString();
        }
        return folder_.state(shown);
    }

    bool Processor::setFolderSync(bool on, std::string& why)
    {
        if (!on)
        {
            folder_.stop();
            keepFolder();
            return true;
        }
        if (folder_.on())
            return true;
        // The project open's name, else the instance's ("Synth 2"), else the plugin's.
        std::string name;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            name = ownName(projectName_);                        // a factory project's: its own name
        }
        if (name.empty())
            name = desktopName();
        if (name.empty())
            name = product::kName;
        const bool ok = folder_.start(folderRoot(), name, seconds(), why);
        keepFolder();
        return ok;
    }

    void Processor::setFolderRunOnSave(bool on)
    {
        folder_.setRunOnSave(on);
        keepFolder();
    }

    bool Processor::resolveFolderConflict(const std::string& file, bool keepPlugin, std::string& why)
    {
        return folder_.resolve(file, keepPlugin, seconds(), why);
    }

    bool Processor::openFolder(FolderApp app, std::string& why)
    {
        if (!folder_.on())
        {
            why = "the folder is off";
            return false;
        }
        const std::u8string u = folder_.folder().u8string();
        const std::string path(u.begin(), u.end());
        if (folderLauncher_)
            return folderLauncher_(app, path, why);
        // Never from a probe (CTest's sandbox): it launches nothing on the machine that runs it.
        if (const char* sandbox = std::getenv((std::string(product::kEnvPrefix) + "PREFS_DIR").c_str());
            sandbox != nullptr && *sandbox != '\0')
        {
            why = "nothing opens under a probe";
            return false;
        }
        if (app == FolderApp::files)
        {
#if defined(__linux__)
            // xdg-open given the path as its one argument (Launch.h): JUCE's startAsProcess goes through /bin/sh there,
            // where a project's name holding $(...) or a backtick would run.
            std::string launchWhy;
            if (launch::detached(launch::openerArgs(path), launchWhy))
                return true;
            why = "the folder did not open: " + launchWhy;
#else
            if (juce::File(juceText(path)).startAsProcess())
                return true;
            why = "the folder did not open";
#endif
            return false;
        }
        // VS Code by its URL scheme, vscode://file/<path>/ (a folder), which the system hands to VS Code when it is
        // installed: no process of ours, so it works in a sandboxed host too.
        std::string url = "vscode://file";
        if (!path.empty() && path.front() != '/' && path.front() != '\\')
            url += '/';                                  // Windows' "C:\..."
        static constexpr char kHex[] = "0123456789ABCDEF";
        for (const char c : path)
        {
            const auto b = static_cast<unsigned char>(c);
            if (std::isalnum(b) || c == '-' || c == '.' || c == '_' || c == '~' || c == '/' || c == ':')
                url += c;
            else if (c == '\\')
                url += '/';
            else
            {
                url += '%';
                url += kHex[b >> 4];
                url += kHex[b & 15];
            }
        }
        url += '/';
#if defined(__linux__)
        std::string launchWhy;                           // no shell, and no zombie left in the host
        if (launch::detached(launch::openerArgs(url), launchWhy))
            return true;
        why = "VS Code did not open: " + launchWhy;
#else
        if (juce::Process::openDocument(juceText(url), {}))
            return true;
        why = "VS Code did not open (is it installed?)";
#endif
        return false;
    }

    // A save in the folder, into the draft (FolderSync's hook): only while the draft is what the pass read, so a write
    // of Claude's or the editor's typing that came since is never overwritten; the editor merges it as one undo step.
    bool Processor::folderDraftIf(const Draft& now, const Draft& next)
    {
        Draft before;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (draft_ != now)
                return false;
            before = std::exchange(draft_, next);
            ++draftRevision_;                                    // the editor merges it into its tabs
        }
        journalDraft(before, next, Journal::Who::user);
        return true;
    }

    std::vector<FileView> Processor::fileViews() const
    {
        const std::lock_guard<std::mutex> lock(pagesMutex_);
        return fileViews_;
    }

    void Processor::setFileViews(const std::vector<FileView>& views)
    {
        std::vector<FileView> kept;
        for (const FileView& v : views)
        {
            if (kept.size() >= kMaxFileViews || !isCircuitFile(v.file) || !std::isfinite(v.zoom) || !std::isfinite(v.x)
                || !std::isfinite(v.y))
                continue;
            FileView k = v;
            if (k.probes.size() > kMaxFileProbes)
                k.probes.resize(kMaxFileProbes);
            kept.push_back(std::move(k));
        }
        const std::lock_guard<std::mutex> lock(pagesMutex_);
        fileViews_ = std::move(kept);
    }

    void Processor::setSchematicPins(const std::string& file, const std::string& lines)
    {
        const std::lock_guard<std::mutex> lock(pinsMutex_);
        if (lines.empty())
            schematicPins_.erase(file);
        else if (schematicPins_.size() < 4 * kMaxFiles || schematicPins_.count(file) != 0)
            schematicPins_[file] = lines;               // a file renamed or gone leaves a few entries behind: bounded
    }

    std::string Processor::schematicPins(const std::string& file) const
    {
        const std::lock_guard<std::mutex> lock(pinsMutex_);
        const auto it = schematicPins_.find(file);
        return it == schematicPins_.end() ? std::string() : it->second;
    }

    void Processor::setWindowHooks(WindowHooks hooks)
    {
        windowHooks_ = std::move(hooks);
        wheelKnown_ = false;                                     // the racing wheel read again from these (syncWheel)
        syncWheel();
    }

    void Processor::placeWindowButtons(float x, float middle)
    {
        if (windowHooks_.place)
            windowHooks_.place(x, middle);
    }

    void Processor::dragWindow(int clicks)
    {
        if (windowHooks_.drag)
            windowHooks_.drag(clicks);
    }

    void Processor::pushUiEvent(const Event& e)
    {
        const uint32_t head = uiNoteHead_.load(std::memory_order_relaxed);
        if (head - uiNoteTail_.load(std::memory_order_acquire) >= kUiNotes)
            return;                                              // full: dropped
        uiNotes_[head % kUiNotes] = e;
        uiNoteHead_.store(head + 1, std::memory_order_release);
    }

    void Processor::playNote(int note, float velocity)
    {
        if constexpr (product::kIsInstrument)
        {
            if (note < 0 || note > 127 || !std::isfinite(velocity))
                return;
            Event e;
            e.note = static_cast<uint8_t>(note);
            e.velocity = std::clamp(velocity, 0.0f, 1.0f);
            e.kind = e.velocity > 0.0f ? EventKind::noteOn : EventKind::noteOff;
            pushUiEvent(e);
        }
        else
            juce::ignoreUnused(note, velocity);
    }

    void Processor::playWheel(bool pitch, float value)
    {
        if constexpr (product::kIsInstrument)
        {
            if (!std::isfinite(value))
                return;
            Event e;
            if (pitch)
            {
                e.kind = EventKind::pitchBend;
                e.velocity = std::clamp(value, -1.0f, 1.0f);
            }
            else
            {
                e.kind = EventKind::controller;
                e.note = 1;
                e.velocity = std::clamp(value, 0.0f, 1.0f);
            }
            pushUiEvent(e);
        }
        else
            juce::ignoreUnused(pitch, value);
    }

    void Processor::keepDry(float* const* channels, int numChannels, int numSamples) noexcept
    {
        if constexpr (!product::kIsInstrument)
            for (int c = 0; c < numChannels; ++c)
                fsdsp::sanitize(channels[c], dry_.data() + static_cast<std::size_t>(c * maxBlock_), numSamples);
        else
            juce::ignoreUnused(channels, numChannels, numSamples);
    }

    void Processor::bypassMix(float* const* channels, int numChannels, int numSamples) noexcept
    {
        if (!wet_.moving())                                      // bypassed (processing never gets here)
        {
            for (int c = 0; c < numChannels; ++c)
            {
                if constexpr (product::kIsInstrument)
                    std::fill(channels[c], channels[c] + numSamples, 0.0f);
                else
                    std::copy_n(dry_.data() + static_cast<std::size_t>(c * maxBlock_), numSamples, channels[c]);
            }
            return;
        }
        // The fade: one tick per sample, whatever the channels. Where it has landed (w exactly 0 or 1, also for the
        // rest of the call) the output is exactly the bypassed sound or the Engine's.
        for (int i = 0; i < numSamples; ++i)
            weight_[static_cast<std::size_t>(i)] = wet_.tick();
        for (int c = 0; c < numChannels; ++c)
        {
            float* y = channels[c];
            if constexpr (product::kIsInstrument)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const float w = weight_[static_cast<std::size_t>(i)];
                    y[i] = w > 0.0f ? y[i] * w : 0.0f;
                }
            }
            else
            {
                const float* x = dry_.data() + static_cast<std::size_t>(c * maxBlock_);
                for (int i = 0; i < numSamples; ++i)
                {
                    const float w = weight_[static_cast<std::size_t>(i)];
                    if (w <= 0.0f)
                        y[i] = x[i];
                    else if (w < 1.0f)
                        y[i] = x[i] * (1.0f - w) + y[i] * w;     // equal-gain: the weights sum to 1
                }
            }
        }
    }

    void Processor::runUnprepared(juce::AudioBuffer<float>& buffer) noexcept
    {
        const int n = buffer.getNumSamples();
        const int numIn = product::kIsInstrument ? 0 : std::min(getTotalNumInputChannels(), buffer.getNumChannels());
        for (int ch = 0; ch < numIn; ++ch)
            fsdsp::sanitize(buffer.getReadPointer(ch), buffer.getWritePointer(ch), n);
        for (int ch = numIn; ch < buffer.getNumChannels(); ++ch)
            buffer.clear(ch, 0, n);
    }

    void Processor::hostBlock(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, bool bypassed) noexcept
    {
        const juce::ScopedNoDenormals noDenormals;              // the mode the programs are compiled for
        bypassed_.store(bypassed, std::memory_order_relaxed);    // what listen reads (ProcessorLive.cpp)
        hostBlocks_.store(hostBlocks_.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
        if (buffer.getNumSamples() > largestHostBlock_.load(std::memory_order_relaxed))
            largestHostBlock_.store(buffer.getNumSamples(), std::memory_order_relaxed);
        const bool offline = isNonRealtime();                    // the host renders: no message thread keeps up with it
        midiControls(midi, offline);                             // MIDI learn's (bypassed or not, as automation)
        if (!prepared_)
        {
            runUnprepared(buffer);
            return;
        }
        const float target = bypassed ? 0.0f : 1.0f;
        wet_.setTarget(target);
        if (!wetSet_)                                            // the first block after prepareToPlay: no fade
        {
            wet_.lin.cur = target;
            wetSet_ = true;
        }
        readParameters(offline);
        // The host's transport, for the program's Host block (host.fm): its tempo, position, signature, playing.
        Transport t;
        if (juce::AudioPlayHead* head = getPlayHead())
            if (const auto pos = head->getPosition())
            {
                t.known = true;
                t.bpm = pos->getBpm().orFallback(120.0);
                t.beat = pos->getPpqPosition().orFallback(0.0);
                t.barStart = pos->getPpqPositionOfLastBarStart().orFallback(0.0);
                if (const auto sig = pos->getTimeSignature())
                {
                    t.beatsPerBar = sig->numerator;
                    t.beatUnit = sig->denominator;
                }
                t.playing = pos->getIsPlaying();
            }
        engine_.setTransport(t);
        capture_.begin(buffer.getNumSamples(), bypassed, t, values_, engine_);
        play(buffer, midi, bypassed);
        capture_.end(engine_);
    }

    // The block's control changes to MIDI learn (MidiLearn.h), while it listens: a dial learning, or a mapping bound.
    void Processor::midiControls(const juce::MidiBuffer& midi, bool offline) noexcept
    {
        if (!learn_.listening())
            return;
        for (const juce::MidiMessageMetadata m : midi)
            if (m.numBytes >= 3 && (m.data[0] & 0xf0) == 0xb0)
                learn_.controlChange(m.data[0] & 0x0f, m.data[1] & 0x7f, m.data[2] & 0x7f, offline);
    }

    void Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        hostBlock(buffer, midi, false);
    }

    void Processor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        hostBlock(buffer, midi, true);
    }

    // ---- the message thread ------------------------------------------------------------------------------------------
    bool Processor::hasEditor() const { return true; }

    juce::AudioProcessorEditor* Processor::createEditor()
    {
        return playground::createEditor(*this);
    }

    // The host's programs: the project open's presets (refreshPresets keeps them; never a file read here).
    int Processor::getNumPrograms() { return programCount(); }
    int Processor::getCurrentProgram() { return std::clamp(hostCurrent_.load(), 0, programCount() - 1); }

    void Processor::setCurrentProgram(int index)
    {
        // A host may ask on another thread: the message thread applies it (poll), as it applies every preset.
        if (juce::MessageManager::existsAndIsCurrentThread())
            (void)choosePreset(index, "the host");
        else
            hostProgramAsked_.store(index);
    }

    const juce::String Processor::getProgramName(int index)
    {
        const std::lock_guard<std::mutex> lock(presetsMutex_);
        if (index >= 0 && index < static_cast<int>(heldPresets_.size()))
            return juceText(heldPresets_[static_cast<std::size_t>(index)].name);
        if (heldPresets_.empty() && index == 0)
            return heldProject_.empty() ? "(no project open)" : "(no presets)";
        return "-";
    }

    void Processor::changeProgramName(int, const juce::String&) {}

    Control Processor::control(int c) const
    {
        if (c < 0 || c >= kMaxControls)
            return {};
        const std::lock_guard<std::mutex> lock(programMutex_);
        return controls_[static_cast<std::size_t>(c)];
    }

    std::vector<std::string> Processor::controlOptions(int c) const
    {
        if (c < 0 || c >= kMaxControls)
            return {};
        const std::lock_guard<std::mutex> lock(programMutex_);
        return panel_.options[static_cast<std::size_t>(c)];
    }

    bool Processor::meters(Meters& out) const { return engine_.meters(out); }
    void Processor::scope(bool input, float* out, int n) const { engine_.scope(input, out, n); }

    bool Processor::apply(const CompileStatus& s, bool run, bool loaded, const Given& given, uint64_t loads, uint64_t gone)
    {
        DialWrites w;
        if (!s.ok && !s.restored.empty())
        {
            // A program that stopped as it played, and the one before it played again (Compiler.h, "A program that
            // stops"): its files, dials and panel, and the stopped one's files what played before them.
            capture_.noteProgram(s.program, s.restored, s.controls, s.circuits);
            if (run)
                w = planDials(s, s.controls, s.panel.options, given, gone);
            bool taken = false;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                if (s.program != program_ && loads_.load() == loads)
                {
                    taken = true;
                    controls_ = s.controls;
                    panel_ = s.panel;
                    program_ = s.program;
                    // (a refine of the program played again, its status the stop's: what stopped stays what played before)
                    if (!cir::sameProgram(running_, s.restored))
                    {
                        previous_ = running_;
                        previousAssets_ = runningAssets_;
                    }
                    running_ = s.restored;
                    runningAssets_ = s.assets;
                    runningSamples_ = s.samples;
                    runningPins_ = s.circuits;
                    if (run)
                        landing_ = w.norms;
                }
            }
            if (!taken)
                w.slots = 0;                                     // (its values, planned, go nowhere: writeDials ends it)
            else
                learn_.bind(s.controls);                         // MIDI learn's mappings follow the dials by name
            if (run)
                writeDials(w, s, s.controls, s.panel.options, loads);
            if (taken)
                updateHostDisplay(juce::AudioProcessor::ChangeDetails().withParameterInfoChanged(true));
            return !taken || w.mine;
        }
        if (!s.ok)
        {
            // The program that played plays on, unless a refine (Compiler.h, "The self-test") compiled it again since
            // this compile failed: a new program, the same files and dials (its carry their values as they are).
            if (!s.refined)
                return true;
            Sources files;
            Controls controls;
            DialOptions options;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                if (s.program == 0 || s.program == program_ || loads_.load() != loads)
                    return true;
                program_ = s.program;
                panel_.tapTable = 0;                             // it compiled the panel's files as they are, so its own
                                                                 // taps are the panel's, in place of a panel's edit's
                files = running_;
                runningPins_ = s.circuits;
                controls = controls_;
                options = panel_.options;
            }
            capture_.noteProgram(s.program, files, controls, s.circuits);
            if (run)
            {
                w = planDials(s, controls, options, given, gone);
                writeDials(w, s, controls, options, loads);
            }
            return !run || w.mine;
        }
        capture_.noteProgram(s.program, s.sources, s.controls, s.circuits);   // a recording's replay compiles these
        if (run)
            w = planDials(s, s.controls, s.panel.options, given, gone);
        bool taken = false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (loads_.load() == loads)
            {
                taken = true;
                // A panel's edit of the program applied plays the same program: no run's. One of a program this has not
                // applied (poll() saw the edit's status, not its compile's) is that compile's too: its run replaced what
                // played.
                const bool edit = s.panelOnly && s.program == program_;
                controls_ = s.controls;
                panel_ = s.panel;
                program_ = s.program;
                // compare's previous_run: what a run replaced (its files, or the samples it read). A state's program (a
                // host's recall, a project reopened) is no run's: nothing played before it, though Init played until then.
                if (loaded)
                {
                    previous_.clear();
                    previousAssets_ = nullptr;
                }
                else if (!edit && changesProgram(s))
                {
                    previous_ = running_;
                    previousAssets_ = runningAssets_;
                }
                running_ = s.sources;
                runningAssets_ = s.assets;
                runningSamples_ = s.samples;
                runningPins_ = s.circuits;
                if (run)
                    landing_ = w.norms;                          // until its dials are written: a session saved meanwhile
                                                                 // has them with its files
            }
        }
        if (!taken)
            w.slots = 0;
        else
            learn_.bind(s.controls);
        if (run)
            writeDials(w, s, s.controls, s.panel.options, loads);
        if (taken)
            updateHostDisplay(juce::AudioProcessor::ChangeDetails().withParameterInfoChanged(true));
        return !run || !taken || w.mine;
    }

    // The dials' carry (Controls.h, "a dial's value across a declaration change"): on the thread that offers the
    // program, just before (the compiler's, or compileNow's caller's).
    DialCarry Processor::carryFor(const CompileStatus& compiled, uint64_t request)
    {
        const Controls& controls = compiled.controls;
        const DialOptions& options = compiled.panel.options;
        // An A/B's same dials for both, as they are now, and whether the program is the one that plays already.
        std::optional<std::vector<projectstore::Dial>> shared;
        bool listening = false, same = false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            listening = abKept_.on;
            if (listening)
            {
                if (!abKept_.dials)
                    shared = abShared();
                same = cir::sameProgram(compiled.sources, running_);
            }
        }
        std::unique_lock<std::mutex> lock(meaningMutex_);
        waitForDials(lock);
        // What the request brings with it (poll()'s `given`, as it will write it).
        Given given;
        const Brings& b = brings_;
        if (request != 0 && b.request != 0 && (request == b.request || (b.later && request > b.request)))
            given = b.afresh ? givenDefaults(controls)
                             : givenByName(controls, options, b.shared && shared ? *shared : b.dials);
        else if (request != 0 && b.ab && request > b.after && std::find(b.own.begin(), b.own.end(), request) == b.own.end())
        {
            if (shared)
                given = givenByName(controls, options, *shared);
            else if (!same)
                given = givenByName(controls, options, b.over);
        }
        else if (request == 0 && b.ab && listening && !same)
        {
            // Played again after the one that took its place stopped: as poll() will write it (abOver, abStopped).
            const auto side = std::find_if(b.sides.begin(), b.sides.end(),
                                           [&](const Brings::Side& k) { return cir::sameProgram(k.files, compiled.sources); });
            given = givenByName(controls, options, shared ? *shared : side != b.sides.end() ? side->dials : b.over);
        }
        DialCarry k;
        k.ticket = ++carryTickets_;
        k.from = goingIn_ ? goingIn_->program : meaningProgram_.load(std::memory_order_relaxed);
        const Controls& means = goingIn_ ? goingIn_->controls : meaningControls_;
        const DialOptions& named = goingIn_ ? goingIn_->options : meaningOptions_;
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const Control& to = controls[i];
            if (!to.used)
                continue;
            // As readParameters gives it to the Engine.
            const float norm = std::clamp(goingIn_ ? goingIn_->norms[i] : normNow(i), 0.0f, 1.0f);
            const Control& from = means[i];
            k.fromNorm[i] = norm;
            k.plain[i] = (given.slots & slotBit(c)) != 0 ? given.plain[i]
                         : from.used && sameName(from, to)
                             ? carryValue(from, named[i], to, options[i], plainOf(from, norm))
                             : to.def;                           // a parameter new to the slot: its default
            k.slots |= slotBit(c);
        }
        constexpr std::size_t kOffers = 3;                       // (more than poll() can miss but for a stalled one)
        if (offers_.size() >= kOffers)
            offers_.erase(offers_.begin());
        offers_.push_back(compiled);
        offers_.back().request = request;
        offers_.back().carry = k;
        return k;
    }

    std::optional<CompileStatus> Processor::offered(uint64_t program) const
    {
        const std::lock_guard<std::mutex> lock(meaningMutex_);
        for (const CompileStatus& o : offers_)
            if (o.program == program && program != 0)
                return o;
        return std::nullopt;
    }

    // Its values are the host's once setStateInformation has put them in: no ticket, so that no one writes them again.
    DialCarry Processor::carryOfState(const CompileStatus& compiled, const std::array<float, kMaxControls>& norms, bool sounding)
    {
        std::unique_lock<std::mutex> lock(meaningMutex_);
        waitForDials(lock);
        // (A load before this one that the audio thread has not taken yet: it still plays what that one held.)
        const bool held = sounding && hold_.program.load() != 0;
        DialCarry k;
        k.from = held       ? hold_.meaning.load()
                 : goingIn_ ? goingIn_->program
                            : meaningProgram_.load(std::memory_order_relaxed);
        GoingIn in{ compiled.program, compiled.controls, compiled.panel.options, norms };
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const Control& to = compiled.controls[i];
            if (to.used && !std::isfinite(in.norms[i]))
                in.norms[i] = normOf(to, to.def);
            const float v = held ? hold_.norms[i].load() : goingIn_ ? goingIn_->norms[i] : normNow(i);
            hold_.norms[i].store(v, std::memory_order_relaxed);
            if (!to.used)
                continue;
            k.fromNorm[i] = std::clamp(v, 0.0f, 1.0f);
            k.plain[i] = plainOf(to, std::clamp(in.norms[i], 0.0f, 1.0f));
            k.slots |= slotBit(c);
        }
        goingIn_ = std::move(in);                                // until adoptMeaning
        hold_.meaning.store(k.from, std::memory_order_relaxed);
        hold_.program.store(sounding ? compiled.program : 0, std::memory_order_release);
        return k;
    }

    float Processor::normNow(std::size_t c) const
    {
        const float v = raw_[c]->load();
        return std::isfinite(v) ? v : polled_[c].load();
    }

    void Processor::waitForDials(std::unique_lock<std::mutex>& lock)
    {
        (void)wentIn_.wait_for(lock, std::chrono::milliseconds(kGoingInMs), [this] { return !goingIn_.has_value(); });
    }

    Processor::DialWrites Processor::planDials(const CompileStatus& s, const Controls& controls, const DialOptions& options,
                                               const Given& given, uint64_t gone)
    {
        const DialCarry& k = s.carry;
        DialWrites w;
        Controls shown;                                          // those the panel and MIDI learn write by, until now
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            shown = controls_;
        }
        const std::lock_guard<std::mutex> lock(meaningMutex_);
        // A carry made since (a later program on its way, or played already) writes instead: this one's values came
        // from the same host values, which still mean what they meant.
        w.mine = k.ticket == 0 || k.ticket == carryTickets_ || gone == carryTickets_;
        // And each carry writes once: its status applied again (a new revision of the same program: the self-test's
        // notes) leaves a value moved back since (an undo, the host's automation) where it is.
        const bool carrying = k.ticket != 0 && k.ticket != carryWritten_;
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const Control& to = controls[i];
            const float v = normNow(i);
            w.was[i] = w.norms[i] = v;
            if (!to.used)
                continue;
            const float norm = std::clamp(v, 0.0f, 1.0f);
            float plain = 0.0f;
            if ((given.slots & slotBit(c)) != 0)
            {
                plain = given.plain[i];
                w.given |= slotBit(c);
            }
            else if (carrying && (k.slots & slotBit(c)) != 0
                     && (norm == k.fromNorm[i] || (portStore_[i]->put(v) && !sameName(shown[i], to))))
                plain = k.plain[i];                              // (put there since by the panel or a MIDI control, which
                                                                 // still moved the dial the slot had before)
            else
                continue;                                        // moved since (the host's, the user's): theirs stands
            if (plainOf(to, norm) == plain && std::isfinite(raw_[i]->load()))
                continue;                                        // the host's value plays it already: no gesture
            w.norms[i] = normOf(to, plain);
            w.slots |= slotBit(c);
        }
        if (w.mine)
            goingIn_ = GoingIn{ s.program, controls, options, w.norms };
        return w;
    }

    void Processor::writeDials(const DialWrites& w, const CompileStatus& s, const Controls& controls, const DialOptions& options,
                               uint64_t loads)
    {
        if (!w.mine)
            return;                                              // (landing_ stays: these values are not the host's yet)
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            if ((w.slots & slotBit(c)) == 0 || ((w.given & slotBit(c)) == 0 && normNow(i) != w.was[i]))
                continue;
            if (!writeOwn(c, w.norms[i], loads))
                break;
        }
        {
            const std::lock_guard<std::mutex> lock(meaningMutex_);
            if (goingIn_ && goingIn_->program == s.program)
                goingIn_.reset();
            if (loads_.load() == loads)
            {
                if (s.carry.ticket != 0)
                {
                    carryWritten_ = s.carry.ticket;
                    meaningControls_ = controls;
                    meaningOptions_ = options;
                    meaningProgram_.store(s.program, std::memory_order_release);   // after the writes (readParameters)
                }
                if (s.request >= brings_.request)
                    brings_.request = 0;                         // taken: what follows carries these
            }
        }
        wentIn_.notify_all();
        const std::lock_guard<std::mutex> lock(programMutex_);
        landing_.reset();
    }

    bool Processor::writeOwn(int c, float norm, uint64_t loads)
    {
        if (loads_.load() != loads)
            return false;
        ownDials_.fetch_or(slotBit(c));                          // the plugin's: no move (syncOwnDials)
        (void)writeDial(c, norm);
        if (loads_.load() == loads)
            return true;
        // A state load came as this was written. Its values follow (they are published before the first goes in), or
        // this one went over its own: that is put back, whether the parameter says it is there already or not.
        if (loadNormsOf_.load() > loads)
        {
            const float back = loadNorms_[static_cast<std::size_t>(c)].load();
            if (isPanelDial(c))
                panelValues_[static_cast<std::size_t>(c - kHostControls)].store(back);
            else
                params_[static_cast<std::size_t>(c)]->setValueNotifyingHost(back);
        }
        return false;
    }

    void Processor::adoptMeaning(const CompileStatus& s)
    {
        Controls controls = s.controls;
        DialOptions options = s.panel.options;
        bool known = s.ok;
        if (!s.ok)
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            known = s.program != 0 && s.program == program_;
            controls = controls_;
            options = panel_.options;
        }
        {
            const std::lock_guard<std::mutex> lock(meaningMutex_);
            goingIn_.reset();
            offers_.clear();
            if (brings_.request <= s.request)
                brings_ = {};                                    // what a program asked for before it was to bring
            if (known)
            {
                ++carryTickets_;                                 // a carry made before the load writes nothing now
                meaningControls_ = std::move(controls);
                meaningOptions_ = std::move(options);
                meaningProgram_.store(s.program, std::memory_order_release);
            }
        }
        wentIn_.notify_all();
    }

    void Processor::bring()
    {
        // Nothing asked for before a state load that poll() has not seen yet (abSessionLoaded drops it).
        const uint64_t loaded = abStateLoaded_.load();
        const auto since = [loaded](uint64_t request) { return request > loaded ? request : 0; };
        const uint64_t dials = since(dialsRequest_), defaults = since(defaultsRequest_), side = since(abDialsRequest_);
        Brings b;
        b.ab = loaded == 0 && (ab_.st.on || abEnding_ != 0);
        b.request = std::max({ dials, defaults, side });
        b.later = !b.ab;
        if (b.request != 0 && b.request == dials)
            b.dials = projectDials_;
        else if (b.request != 0 && b.request == defaults)
            b.afresh = true;
        else if (b.request != 0)
        {
            b.shared = true;                                     // (while abKept_ says so)
            b.dials = abDials_;
        }
        if (b.ab)
        {
            b.after = ab_.st.on ? ab_.seenRequest : abEnding_;
            b.own = ab_.requests;
            b.over = ab_.st.on ? ab_.beforeDials : abEndingDials_;
            if (ab_.st.on && ab_.st.ownDials)
                for (std::size_t k = 0; k < 2; ++k)
                    b.sides.push_back({ ab_.st.sides[k].files, ab_.dials[k] });
        }
        const std::lock_guard<std::mutex> lock(meaningMutex_);
        brings_ = std::move(b);
    }

    // A render's "host" (ChatScenario.h): the Engine's rate, and the host's block as it announced it (the largest it
    // may send; JUCE's own value, set before prepareToPlay).
    double Processor::chatHostRate() const { return static_cast<double>(engine_.rate()); }
    int Processor::chatHostBlock() const
    {
        // The largest block the host has sent since it prepared the plugin (an atomic the audio thread keeps), else what
        // it announced.
        const int seen = largestHostBlock_.load(std::memory_order_relaxed);
        return seen > 0 ? seen : getBlockSize();
    }

    // run_function's "playing" (ChatAgent.h, Engine::Snapshot): asked of the audio thread, which copies at its next
    // block's end; taken back when no block comes in time (a host that has stopped the plugin's audio).
    bool Processor::chatSnapshot(Engine::Snapshot& s, std::string& why)
    {
        const auto waitFor = [&s](int ms) {
            const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
            while (!s.done.load(std::memory_order_acquire))
            {
                if (std::chrono::steady_clock::now() >= until)
                    return false;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            return true;
        };
        engine_.askSnapshot(&s);
        if (waitFor(kSnapshotWaitMs))
            return true;
        if (engine_.cancelSnapshot(&s))
        {
            why = "no audio went through the plugin for " + std::to_string(kSnapshotWaitMs) + " ms (its host has stopped "
                  "it, or nothing plays it), so nothing that plays could be copied";
            return false;
        }
        // Claimed as it was taken back: the copy ends within that block.
        if (waitFor(10000))
            return true;
        why = "the audio thread did not finish the copy";
        return false;
    }

    // The panel's fit (EditorPort.h's panelFitLine): laid out on this thread once the font is made, which is the message
    // thread's to make (poll() makes it once a program with a .gui file compiled): another thread waits for that a
    // little (a host polls 20 times a second), and says nothing when it is not made by then.
    void Processor::readyFit()
    {
        const PanelFitReady r = panelFitReady();
        fitChatWidth_.store(r.chatWidth);
        fitExplorerWidth_.store(r.explorerWidth);
        fitFonts_.store(r.fonts, std::memory_order_release);
    }

    std::string Processor::chatPanelFit(const PanelSpec& panel, const Controls& controls)
    {
        if (panel.gui.empty())
            return {};
        if (!fitFonts_.load(std::memory_order_acquire))
        {
            if (juce::MessageManager::existsAndIsCurrentThread())
                readyFit();
            else
                for (int k = 0; k < 50 && !fitFonts_.load(std::memory_order_acquire); ++k)
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
            if (!fitFonts_.load(std::memory_order_acquire))
                return {};
        }
        // The explorer as the CODE view has it (it can narrow the chat, which the PANEL view keeps), none while the
        // code is in its own window.
        const int chat = chatW_.load(), explorer = explorerW_.load();
        return panelFitLine(panel, controls, editorW_.load(), editorH_.load(), chatOpen_.load(),
                            chat > 0 ? chat : fitChatWidth_.load(), explorerOpen_.load() && !codeWindowOpen(),
                            explorer > 0 ? explorer : fitExplorerWidth_.load());
    }

    std::string Processor::chatProject() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return projectName_;
    }

    PanelPicture Processor::chatPicture(PictureView view, const std::string& name, const PictureState& state)
    {
        std::unique_lock<std::mutex> lock(pictureMutex_);
        const uint64_t ticket = ++pictureTicket_;
        pictureAsked_ = true;
        pictureView_ = view;
        picturePage_ = name;
        pictureState_ = state;
        // 10 s at most, and not past a stop: the message thread that draws it may be the one that stopped the turn and
        // waits for it to end (a project opened, a chat switched), which draws nothing until it has.
        using Clock = std::chrono::steady_clock;
        const Clock::time_point until = Clock::now() + std::chrono::seconds(10);
        while (pictureDrawn_ != ticket)
        {
            const bool stopped = chat_.stopping();
            if (stopped || Clock::now() >= until)
            {
                if (pictureTicket_ == ticket)
                    pictureAsked_ = false;
                PanelPicture none;
                none.why = stopped ? "stopped before the picture was drawn"
                                   : "the plugin's message thread did not draw the picture in time (the host may be busy); try again";
                return none;
            }
            pictureDone_.wait_until(lock, std::min(until, Clock::now() + std::chrono::milliseconds(20)));
        }
        return std::move(picture_);
    }

    void Processor::poll()
    {
        picturesIdle();                                          // the pictures' GPU context, let go when idle
        pollSave();                                              // the editor's save, its file written: it lands
        pollExport();                                            // an export that ended: its thread joined
        pollGit();                                               // package 05: a git job that ended, a pulled version
        pollFactoryWaiting();                                    // a session's factory project, once the set has it
        chat_.pollChoices();                                     // the chat's model and provider, while they are unread
        journalPoll();                                           // what moved since the last poll (ProcessorLive.cpp)
        // A state loading on another thread now is looked for before what one that ended left to say, so that no compile
        // is taken with the dials of a version opened before a load.
        const uint64_t loads = loads_.load();
        const bool loading = loading_.load() != 0;
        abSessionLoaded();                                       // a session loaded since ends the A/B (ProcessorAb.cpp)
        const std::optional<CompileStatus> landed = loading ? std::nullopt : untaken(loads);
        const auto take = [&](const CompileStatus& s, uint64_t gone) {
            // An A/B's same dials for both (ProcessorAb.cpp), read in the controls of the program that played until this.
            std::optional<std::vector<projectstore::Dial>> shared;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                if (abKept_.on && !abKept_.dials)
                {
                    shared = abKept_.shared = abShared();
                    abKept_.taking = true;                       // until abShare, below: a state saved meanwhile
                }                                                // (the host's, told of the dials) has them so
            }
            // A version's program (or a preset's): its dials, by name, once it compiled (an older request's result
            // waits for its own); a fresh start's (an example's, RANDOM's): every dial at its default, as in a new
            // instance. Those slots take them in place of the carry, each written once.
            // One run again before poll() saw it (RUN pressed at once, or Claude's run) gives them to the program that
            // landed in its place, which is that version or example as edited since.
            const bool later = s.ok && !ab_.st.on && abEnding_ == 0
                            && s.request > std::max({ dialsRequest_, defaultsRequest_, abDialsRequest_ });
            const bool opened = s.ok && dialsRequest_ != 0 && (s.request == dialsRequest_ || (later && dialsRequest_ > defaultsRequest_));
            const bool afresh = s.ok && defaultsRequest_ != 0 && (s.request == defaultsRequest_ || (later && defaultsRequest_ > dialsRequest_));
            Given given;
            if (opened)
                given = givenByName(s.controls, s.panel.options, projectDials_);
            else if (afresh)
                given = givenDefaults(s.controls);
            else if (s.ok && abDialsRequest_ != 0 && s.request == abDialsRequest_)
                given = givenByName(s.controls, s.panel.options, shared ? *shared : abDials_);   // an A/B side's
            else if (const std::optional<std::vector<projectstore::Dial>> over = abOver(s, shared))
                given = givenByName(s.controls, s.panel.options, *over);   // one that ends the A/B: as Close puts them
            // A panel's edit of a program apply() has not taken (this poll missed its compile's status, Compiler.h) is
            // that compile's too: apply() writes its carry and moves previous_run, and its run is journalled as one.
            const bool edit = s.panelOnly && s.program == program();
            const bool took = apply(s, true, false, given, loads, gone);
            unwritten_ = !took || (unwritten_ && !s.ok && s.restored.empty());   // left to the program after it, below
            if (shared)
                abShare(std::move(*shared));                     // as this program took them
            abLanded(s, loads);
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                if (s.ok && !ab_.st.on && s.request > unloaded_.request)
                    unloaded_ = {};                              // another program runs: a session keeps that one
                if (s.ok && !ab_.st.on && s.request >= unplayed_.request)
                    unplayed_ = {};                              // the dials in place are the program's that runs
                if (s.request >= coming_.request && loads_.load() == loads)
                    coming_ = {};                                // it plays, or it did not compile and what plays is the
                                                                 // session's
            }
            if (!s.panel.gui.empty() && !fitFonts_.load(std::memory_order_relaxed))
                readyFit();                                      // the panel's fit may be asked now (chatPanelFit)
            const bool ran = s.request == userRun_.load() && s.request != journaled_;
            if (ran && s.stopped)
                stopJournaled_ = s.stoppedProgram;               // said with the run (runWords)
            // A program that stopped as it played, after its run was journalled or beside a run that failed (Compiler.h, "A
            // program that stops").
            if (const uint64_t stopped = stoppedAsItPlayed(s);
                stopped != 0 && stopped != stopJournaled_ && stopped != chatStopJournaled_.load())
            {
                stopJournaled_ = stopped;
                const std::string first = stopMessageOf(s).substr(0, stopMessageOf(s).find('\n'));
                const std::size_t at = first.find(": error: ");
                journal_.note(Journal::Who::plugin, "the program stopped (" + (at == std::string::npos ? first : first.substr(at + 9))
                                                        + (s.restored.empty() ? "); nothing plays" : "); the program before plays again"));
            }
            if (ran)
            {
                journaled_ = s.request;                          // a refine's status answers it again (Compiler.h)
                if (s.ok && !s.panelOnly)
                    journal_.dialsNote(Journal::Who::user, runWords(s));   // a new dial at its default (apply)
                else if (s.ok && !edit)
                {
                    CompileStatus compiled = s;                  // (the compile it edits, whose run this answers too)
                    compiled.panelOnly = false;
                    journal_.dialsNote(Journal::Who::user, runWords(compiled));
                }
                else
                    journal_.runNote(Journal::Who::user, runWords(s));     // (a panel's edit sets no dial)
            }
            // (Not taken yet while the program after it has them on its way: that one is given them.)
            if (took && dialsRequest_ != 0 && s.request >= dialsRequest_)
            {
                projectDials_.clear();
                dialsRequest_ = 0;
            }
            if (took && defaultsRequest_ != 0 && s.request >= defaultsRequest_)
            {
                if (afresh)
                    setDialsToDefaults(s.controls, loads);       // the unused slots' too
                defaultsRequest_ = 0;
            }
            if (took && abDialsRequest_ != 0 && s.request >= abDialsRequest_)
            {
                abDials_.clear();
                abDialsRequest_ = 0;
            }
            bring();
        };
        if (landed)
        {
            // A compile that failed leaves the program before it playing, which may have landed since the last poll():
            // taken first (or its dials, left to this one).
            if (!landed->ok && landed->restored.empty())
                if (const std::optional<CompileStatus> plays = offered(landed->program); plays && (unwritten_ || plays->program != program()))
                    take(*plays, landed->carry.ticket);
            take(*landed, 0);
        }
        else if (unwritten_ && !loading)
        {
            // Its dials left to a program after it, and none is on its way any more.
            uint64_t tickets = 0;
            {
                const std::lock_guard<std::mutex> lock(meaningMutex_);
                tickets = carryTickets_;
            }
            if (!compiler_.busy() && compiler_.revision() == seen_)
                if (const std::optional<CompileStatus> plays = offered(program()))
                    take(*plays, tickets);
        }
        // The presets in turn: a program MIDI or the host asked for, the list read again, the host told of a change.
        if constexpr (product::kIsInstrument)
            if (const uint32_t m = midiProgram_.load(std::memory_order_acquire); (m >> 8) != (midiProgramSeen_ >> 8))
            {
                midiProgramSeen_ = m;
                if (m != midiProgramLoaded_.load())              // (one from before a state load is behind it)
                    (void)choosePreset(static_cast<int>(m & 0x7fu), "MIDI's program change");
            }
        if (const int asked = hostProgramAsked_.exchange(-1); asked >= 0)
            (void)choosePreset(asked, "the host");
        refreshPresets(false);
        {
            const int now = hostCurrent_.load();
            uint64_t names = 0;
            {
                const std::lock_guard<std::mutex> lock(presetsMutex_);
                names = heldNames_;
            }
            if (now != hostTold_ || names != namesTold_)
            {
                const bool first = hostTold_ < 0;
                hostTold_ = now;
                namesTold_ = names;
                if (!first)
                    updateHostDisplay(juce::AudioProcessor::ChangeDetails().withProgramChanged(true));
            }
        }
        abMatched();                                             // the A/B's loudness, once measured
        abFollowDials();                                         // and again once its dials moved and came to rest
        // Dials Claude set, after the compile that may have brought them: host gestures, on this thread. (Those set
        // before a state load are behind it: it drops them.)
        std::vector<std::pair<int, float>> dials;
        const uint64_t set = loads_.load();
        if (loading_.load() == 0)
        {
            const std::lock_guard<std::mutex> lock(dialMutex_);
            dials.swap(pendingDials_);
        }
        for (const auto& [slot, plain] : dials)
        {
            const Control c = control(slot);
            if (c.used)
                (void)writeOwn(slot, normOf(c, plain), set);     // journalled when Claude set it (chatSetDial)
        }
        runClaudeJob();                                          // Claude's projects tool: after its dials, as it set them
        // A picture for Claude (view_panel): after the compile it ran and the dials it set just before, which it shows.
        bool pictureDrawn = false;                               // Claude's comes first: no preview drawn this poll
        {
            std::unique_lock<std::mutex> lock(pictureMutex_);
            if (pictureAsked_)
            {
                pictureDrawn = true;
                pictureAsked_ = false;
                const uint64_t ticket = pictureTicket_;
                const PictureView view = pictureView_;
                const std::string page = picturePage_;
                const PictureState state = std::move(pictureState_);
                pictureState_ = {};
                lock.unlock();
                PanelPicture p = view == PictureView::schematic
                                     ? pictureSchematic(editorPort(), page)
                                     : picturePanel(ports(), editorPort(), editorW_.load(), editorH_.load(),
                                                    view == PictureView::window, page, state);
                lock.lock();
                if (ticket == pictureTicket_)                    // else given up meanwhile, and another asked for
                {
                    picture_ = std::move(p);
                    pictureDrawn_ = ticket;
                    pictureDone_.notify_all();
                }
            }
        }
        pollPreviews(pictureDrawn);                              // a Projects card's preview, one a poll (package 04)
        capture_.housekeep();                                    // frees what the audio thread handed back
        if ((learn_.listening() || midiGestures_ != 0) && !midiTimer_.isTimerRunning())
            midiTimer_.startTimerHz(kMidiHz);                    // MIDI learn's, while it has anything to do
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (const uint32_t a = engine_.takeAlerts(); a != 0)
        {
            alerts_.fetch_or(a);
            alertsAt_ = now;
            journal_.alert(a);
        }
        else if (alerts_.load() != 0 && now - alertsAt_ > kAlertMs)
            alerts_.store(0);
        syncOwnDials();                                          // what poll() itself set: a run's, a version's, Claude's
        // The folder: a loaded state's first, then a pass (FolderSync.h).
        std::optional<FolderKept> wanted;
        {
            const std::lock_guard<std::mutex> lock(folderMutex_);
            wanted.swap(folderWanted_);
        }
        if (wanted && wanted->on)
        {
            folder_.setRunOnSave(wanted->run);
            std::string why;
            if (!folder_.on() || folder_.name() != wanted->name)
                (void)folder_.start(folderRoot(), wanted->name, seconds(), why);
        }
        folder_.pass(seconds());
        if (folder_.revision() != folderKeptAt_)
            keepFolder();
    }

    std::optional<CompileStatus> Processor::untaken(uint64_t loads)
    {
        if (compiler_.revision() == seen_)
            return std::nullopt;
        CompileStatus s = compiler_.status();
        if (loads_.load() != loads)
            return std::nullopt;                                 // a load has begun: this may be its program's
        seen_ = s.revision;
        if (s.revision == loadTook_.load())
            return std::nullopt;                                 // the load took it: its program, its dials
        return s;
    }

    void Processor::setEditorSize(int w, int h) noexcept
    {
        const bool ok = w > 0 && h > 0 && w <= kMaxEditorSide && h <= kMaxEditorSide;
        editorW_.store(ok ? w : 0);
        editorH_.store(ok ? h : 0);
    }

    void Processor::settle()
    {
        abSessionLoaded();                                       // (a version a load played over asked for again)
        compiler_.wait();
        // The editor's save in flight ends first (its file written), unless a probe holds it (setSaveGate).
        bool shut = false;
        {
            const std::lock_guard<std::mutex> lock(saveGateMutex_);
            shut = saveGateShut_;
        }
        while (saveState_.busy && !shut && !saverDone_.load(std::memory_order_acquire))
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        poll();
    }

    void Processor::timerCallback()
    {
        poll();
    }

    void Processor::getStateInformation(juce::MemoryBlock& destData)
    {
        juce::ValueTree state = apvts_.copyState();
        juce::ValueTree program{ kProgramTag };
        Sources netlists;                                        // the program's and the draft's, each text once
        Assets samplesNow;
        std::vector<midilearn::Mapping> maps;
        {
            const std::lock_guard<std::mutex> whole(wholeMutex_);
            samplesNow = assetsNow();                            // outside programMutex_ (factoryWaitingHolds)
            maps = learn_.mappings();
            const std::lock_guard<std::mutex> lock(programMutex_);
            program.setProperty(kActive, draft_.active, nullptr);
            if (!projectName_.empty())
            {
                program.setProperty(kProject, juceText(projectName_), nullptr);
                if (!projectId_.empty())
                    program.setProperty(kProjectId, juce::String(projectId_), nullptr);
                program.setProperty(kProjectVersion, projectVersion_, nullptr);
                if (!projectPreset_.empty())
                    program.setProperty(kProjectPreset, juceText(projectPreset_), nullptr);
            }
            else if (factoryWaitingHolds(samplesNow))
            {
                // A session's factory project this machine's set still lacks: named as the session named it.
                program.setProperty(kProject, juceText(factoryWaiting_.name), nullptr);
                program.setProperty(kProjectVersion, factoryWaiting_.version, nullptr);
                if (!factoryWaiting_.preset.empty())
                    program.setProperty(kProjectPreset, juceText(factoryWaiting_.preset), nullptr);
            }
            // The program that plays, or the one on its way in its place (coming_: a version's just opened, a state's)
            // at the dials it brings. While an A/B is on (or its Close or Keep compiles), what played before it began,
            // at the dials Close puts back (stateNorms): a side never kept is not what the session plays. After a state
            // whose program did not compile, that state's program and its values: the one that plays is not the
            // session's.
            const Sources& run = coming_.on     ? coming_.run
                                 : unloaded_.on ? unloaded_.run
                                 : abKept_.on   ? abKept_.run
                                                : running_;
            program.appendChild(filesTree(kRunTag, run), nullptr);
            program.appendChild(filesTree(kDraftTag, draft_.files), nullptr);
            for (const Sources* files : { &run, static_cast<const Sources*>(&draft_.files) })
                for (const SourceFile& f : *files)
                    if (isCircuitFile(f.name) && std::find(netlists.begin(), netlists.end(), f) == netlists.end())
                        netlists.push_back(f);
            // The values with the program, read together: copyState's were read before it. A host's NaN is the last good
            // value, which plays.
            const std::array<float, kMaxControls> norms = stateNorms();
            for (int c = 0; c < kHostControls; ++c)
            {
                juce::ValueTree p = state.getChildWithProperty(kParamId, juce::var(idOf(c)));
                const auto i = static_cast<std::size_t>(c);
                const float norm = std::isfinite(norms[i]) ? norms[i] : polled_[i].load();
                if (p.isValid())
                    p.setProperty(kParamValue, static_cast<double>(std::clamp(norm, 0.0f, 1.0f)), nullptr);
            }
            // The panel's own dials, every one beside the host's as the APVTS keeps every <PARAM>: a slot the program
            // that plays leaves unused may be one of the program the session keeps.
            juce::ValueTree panel{ kPanelTag };
            for (int c = kHostControls; c < kMaxControls; ++c)
            {
                const float norm = std::clamp(norms[static_cast<std::size_t>(c)], 0.0f, 1.0f);
                if (std::isnan(norm))
                    continue;                                    // (its default, which the program on its way knows)
                juce::ValueTree dial{ kDialTag };
                dial.setProperty(kSlot, c, nullptr);
                dial.setProperty(kParamValue, static_cast<double>(norm), nullptr);
                panel.appendChild(dial, nullptr);
            }
            state.appendChild(panel, nullptr);
        }
        // The self-test's answers for the netlists of the program that plays and of the draft (Answers::of: each once). A
        // netlist no compile or check has seen is planned here, under no lock (circuits::keysOf).
        if (const std::vector<std::pair<std::string, std::string>> answers = circuits::answers().of(circuits::keysOf(netlists));
            !answers.empty())
        {
            juce::ValueTree tree{ kCircuitsTag };
            for (const auto& [key, text] : answers)
            {
                juce::ValueTree answer{ kAnswerTag };
                answer.setProperty(kKey, juceText(key), nullptr);
                answer.setProperty(kText, juceText(text), nullptr);
                tree.appendChild(answer, nullptr);
            }
            program.appendChild(tree, nullptr);
        }
        state.appendChild(program, nullptr);
        {
            // The chat stays on this Mac (written now, when it changed, unless a turn runs: its end writes it, and a
            // host may ask for the state at every change); the session names it only.
            chat_.keepIdle();
            const ChatAgent::ChatRef ref = chat_.chatRef();
            std::string instance;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                instance = instanceId_;
            }
            juce::ValueTree chat{ kChatTag };
            chat.setProperty(kInstance, juce::String(instance), nullptr);
            chat.setProperty(kOwner, juce::String(ref.owner), nullptr);
            if (!ref.id.empty())
                chat.setProperty(kChatId, juce::String(ref.id), nullptr);
            state.appendChild(chat, nullptr);
        }
        // The user's name, kept even while the link has no socket (its name() is "" then, and a name restored into such
        // an instance must survive its next save).
        const std::string desktopName = mcp_ != nullptr ? mcp_->userName() : std::string();
        if (const std::vector<KeptMark> marks = chat_.mcpMarksToKeep(); !marks.empty() || !desktopName.empty())
        {
            const auto hex = [](uint64_t h) { return juce::String::toHexString(h).paddedLeft('0', 16); };
            juce::ValueTree mcp{ kMcpTag };
            if (!desktopName.empty())
                mcp.setProperty(kDesktopName, juceText(desktopName), nullptr);
            for (const KeptMark& m : marks)
            {
                juce::ValueTree mark{ kMarkTag };
                mark.setProperty(kToken, juce::String(m.token), nullptr);
                for (const KeptMark::File& f : m.files)
                {
                    juce::ValueTree file{ kFileTag };
                    file.setProperty(kName, juceText(f.name), nullptr);
                    file.setProperty(kHash, hex(f.hash), nullptr);
                    if (f.netlist != 0)
                        file.setProperty(kNetlist, hex(f.netlist), nullptr);
                    file.setProperty(kLines, f.lines, nullptr);
                    mark.appendChild(file, nullptr);
                }
                mcp.appendChild(mark, nullptr);
            }
            state.appendChild(mcp, nullptr);
        }
        const std::vector<std::string> pages = guiPages();
        const std::vector<FileView> views = fileViews();
        const CodeWindow code = codeWindow();
        if ((editorW_.load() > 0 && editorH_.load() > 0) || panelView_.load() || codePanelHidden_.load()
            || guiPanelHidden_.load() || !chatOpen_.load() || !explorerOpen_.load() || explorerW_.load() > 0
            || chatW_.load() > 0 || !pages.empty() || !views.empty() || !(code == CodeWindow{}))
        {
            juce::ValueTree editor{ kEditorTag };
            if (editorW_.load() > 0 && editorH_.load() > 0)
            {
                editor.setProperty(kWidth, editorW_.load(), nullptr);
                editor.setProperty(kHeight, editorH_.load(), nullptr);
            }
            if (panelView_.load())
                editor.setProperty(kView, "panel", nullptr);
            if (codePanelHidden_.load())
                editor.setProperty(kCodePanel, "hidden", nullptr);
            if (guiPanelHidden_.load())
                editor.setProperty(kGuiPanel, "hidden", nullptr);
            if (!chatOpen_.load())
                editor.setProperty(kChat, "closed", nullptr);
            if (!explorerOpen_.load())
                editor.setProperty(kExplorer, "closed", nullptr);
            if (explorerW_.load() > 0)
                editor.setProperty(kExplorerW, explorerW_.load(), nullptr);
            if (chatW_.load() > 0)
                editor.setProperty(kChatW, chatW_.load(), nullptr);
            if (code.out)
                editor.setProperty(kCodeWindow, "out", nullptr);
            if (code.width > 0 && code.height > 0)
            {
                editor.setProperty(kCodeW, code.width, nullptr);
                editor.setProperty(kCodeH, code.height, nullptr);
            }
            if (code.placed)
            {
                editor.setProperty(kCodeX, code.x, nullptr);
                editor.setProperty(kCodeY, code.y, nullptr);
            }
            for (const std::string& title : pages)
            {
                juce::ValueTree page{ kPageTag };
                page.setProperty(kTitle, juceText(title), nullptr);
                editor.appendChild(page, nullptr);
            }
            for (const FileView& v : views)
            {
                juce::ValueTree file{ kFileViewTag };
                file.setProperty(kName, juceText(v.file), nullptr);
                file.setProperty(kView, v.schematic ? "schematic" : "netlist", nullptr);
                file.setProperty(kZoom, static_cast<double>(v.zoom), nullptr);
                file.setProperty(kX, static_cast<double>(v.x), nullptr);
                file.setProperty(kY, static_cast<double>(v.y), nullptr);
                for (const std::string& node : v.probes)
                {
                    juce::ValueTree probe{ kProbeTag };
                    probe.setProperty(kNode, juceText(node), nullptr);
                    file.appendChild(probe, nullptr);
                }
                editor.appendChild(file, nullptr);
            }
            state.appendChild(editor, nullptr);
        }
        {
            const std::lock_guard<std::mutex> lock(folderMutex_);
            if (folderKept_.on)
            {
                juce::ValueTree folder{ kFolderTag };
                folder.setProperty(kName, juceText(folderKept_.name), nullptr);
                if (folderKept_.run)
                    folder.setProperty(kRunOnSave, 1, nullptr);
                state.appendChild(folder, nullptr);
            }
        }
        if (!maps.empty())
        {
            juce::ValueTree midi{ kMidiTag };
            for (const midilearn::Mapping& m : maps)
            {
                juce::ValueTree map{ kMapTag };
                map.setProperty(kDial, juceText(m.dial), nullptr);
                map.setProperty(kChannel, m.channel, nullptr);
                map.setProperty(kCc, m.cc, nullptr);
                if (m.fine)
                    map.setProperty(kFine, 1, nullptr);
                midi.appendChild(map, nullptr);
            }
            state.appendChild(midi, nullptr);
        }
        // The samples, each file as it was added (ProcessorAssets.cpp).
        if (juce::ValueTree samples = assetsState(samplesNow); samples.getNumChildren() > 0)
            state.appendChild(samples, nullptr);
        if (const std::unique_ptr<juce::XmlElement> xml = state.createXml())
            copyXmlToBinary(*xml, destData);
    }

    // The program that plays has its dials where they are, or, while they are written for it, where they will be; what an
    // A/B keeps, its program's dials as Close puts them back; a program on its way and a state's program that did not
    // compile, the values it came with.
    std::array<float, kMaxControls> Processor::stateNorms() const
    {
        if (coming_.on)
            return coming_.norms;
        if (unloaded_.on)
            return unloaded_.norms;
        if (abKept_.on && abKept_.dials)
            return abKept_.norms;
        std::array<float, kMaxControls> out{};
        for (std::size_t i = 0; i < out.size(); ++i)
            out[i] = landing_ ? (*landing_)[i] : raw_[i]->load();
        if (!abKept_.on)
            return out;
        const std::vector<projectstore::Dial> dials = abShared();
        for (std::size_t i = 0; i < out.size(); ++i)
        {
            const Control& k = abKept_.controls[i];
            if (!k.used)
                continue;
            out[i] = abKept_.norms[i];
            const auto it = std::find_if(dials.begin(), dials.end(), [&](const projectstore::Dial& d) { return d.name == k.name; });
            if (it == dials.end())
                continue;
            if (const float v = projectstore::valueOf(*it, k, abKept_.options[i]); plainOf(k, out[i]) != v)
                out[i] = normOf(k, v);
        }
        return out;
    }

    void Processor::setStateInformation(const void* data, int sizeInBytes)
    {
        juce::ValueTree state = statexml::read(data, sizeInBytes);
        if (!state.isValid() || !state.hasType(apvts_.state.getType()))
            return;                                              // none of ours: the plugin stays as it is
        // From here to its dials' being in, poll() leaves the compiler alone (untaken), and what the message thread had
        // begun to write to the dials stops (writeOwn).
        struct Loading
        {
            explicit Loading(Processor& p) : owner(&p)
            {
                p.loading_.fetch_add(1);
                count = p.loads_.fetch_add(1) + 1;
            }
            ~Loading() { end(); }
            void end()
            {
                if (owner != nullptr)
                    owner->loading_.fetch_sub(1);
                owner = nullptr;
            }
            Processor* owner;
            uint64_t count = 0;
        } load(*this);
        // Whether a program sounds now, which goes on with its own dials until the state's plays (Hold): the audio thread
        // is in a block, or was half a second ago (or a few blocks).
        const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        const bool sounding = engine_.lastBlockStartNs() > engine_.lastBlockNs()
                           || static_cast<double>(now - engine_.lastBlockNs()) * 1e-9 < std::max(0.5, 3.0 * engine_.lastBlockSeconds());
        // A program the host (off the message thread) or MIDI chose before this state, still waiting for poll(), is
        // behind it: the state's dials stand. One chosen after it is applied over them.
        hostProgramAsked_.store(-1);
        midiProgramLoaded_.store(midiProgram_.load(std::memory_order_acquire));
        // The dials as the state has them. A value that is not a finite number (a damaged or crafted state, or one saved
        // after a host wrote a NaN) loads as the middle of the range: a parameter never holds a NaN from a state. A
        // parameter given twice has its last value (as the APVTS takes them), the one left in the tree; one not given,
        // its default. The panel's own dials follow, below (a NaN until then: none given).
        std::array<float, kMaxControls> norms;
        norms.fill(std::numeric_limits<float>::quiet_NaN());
        for (int c = 0; c < kHostControls; ++c)
        {
            const juce::String id = idOf(c);
            float& norm = norms[static_cast<std::size_t>(c)];
            norm = dialDefault01(c);
            bool given = false;
            for (int k = state.getNumChildren(); --k >= 0;)
            {
                juce::ValueTree p = state.getChild(k);
                if (p.getProperty(kParamId).toString() != id)
                    continue;
                if (given)
                {
                    state.removeChild(k, nullptr);
                    continue;
                }
                given = true;
                if (!p.hasProperty(kParamValue))
                    continue;
                if (!std::isfinite(static_cast<double>(p.getProperty(kParamValue))))
                    p.setProperty(kParamValue, 0.5, nullptr);
                norm = std::clamp(static_cast<float>(p.getProperty(kParamValue)), 0.0f, 1.0f);
            }
        }
        const juce::ValueTree program = state.getChildWithName(kProgramTag);
        Sources run = filesOf(program.getChildWithName(kRunTag), program.getProperty(kSource).toString());
        Draft draft;
        draft.files = filesOf(program.getChildWithName(kDraftTag), program.getProperty(kDraft).toString());
        if (run.empty())
            run = singleFile(kExamples[0].source);
        if (draft.files.empty())
            draft.files = run;
        draft.active = std::clamp(static_cast<int>(program.getProperty(kActive, 0)), 0,
                                  static_cast<int>(draft.files.size()) - 1);
        state.removeChild(program, nullptr);
        // The panel's own dials (a state from before them has none: each at its default, below).
        if (const juce::ValueTree panel = state.getChildWithName(kPanelTag); panel.isValid())
        {
            for (int k = 0; k < panel.getNumChildren() && k < 2 * kPanelControls; ++k)
                if (const juce::ValueTree dial = panel.getChild(k); dial.hasType(kDialTag))
                {
                    const int c = static_cast<int>(dial.getProperty(kSlot, -1));
                    const double v = static_cast<double>(dial.getProperty(kParamValue, 0.5));
                    if (isPanelDial(c))
                        norms[static_cast<std::size_t>(c)] =
                            std::isfinite(v) ? std::clamp(static_cast<float>(v), 0.0f, 1.0f) : 0.5f;   // as a PARAM's
                }
            state.removeChild(panel, nullptr);
        }
        // The chat: which one (applied once the project open is known, below), or a conversation from before.
        const juce::ValueTree chat = state.getChildWithName(kChatTag);
        if (chat.isValid())
            state.removeChild(chat, nullptr);
        {
            // MCP's marks, now of before the plugin was opened again (none in a state from before them).
            const juce::ValueTree mcp = state.getChildWithName(kMcpTag);
            const auto hash = [](const juce::var& v) { return static_cast<uint64_t>(v.toString().getHexValue64()); };
            std::vector<KeptMark> marks;
            for (int k = 0; mcp.isValid() && k < mcp.getNumChildren() && k < 64; ++k)
                if (const juce::ValueTree mark = mcp.getChild(k); mark.hasType(kMarkTag))
                {
                    KeptMark m;
                    m.token = mark.getProperty(kToken).toString().substring(0, 64).toStdString();
                    for (int j = 0; j < mark.getNumChildren() && j < 256; ++j)
                        if (const juce::ValueTree file = mark.getChild(j); file.hasType(kFileTag))
                            m.files.push_back({ file.getProperty(kName).toString().substring(0, 200).toStdString(),
                                                hash(file.getProperty(kHash)), hash(file.getProperty(kNetlist, "0")),
                                                std::max(0, static_cast<int>(file.getProperty(kLines, 0))) });
                    marks.push_back(std::move(m));
                }
            chat_.restoreMcpMarks(std::move(marks));
            if (mcp.isValid() && mcp.hasProperty(kDesktopName) && mcp_ != nullptr)
            {
                std::string why;
                (void)mcp_->setName(mcp.getProperty(kDesktopName).toString().toStdString(), why);   // one it cannot take: as it was
            }
            if (mcp.isValid())
                state.removeChild(mcp, nullptr);
        }
        // The folder, for poll() to start on the message thread (a state without one leaves it as it is: a preset or a
        // session from before folders knows nothing of it, and the folder follows the files it brings), asked for once
        // the session's draft is in, below: a host may call here on another thread, and a poll() meanwhile would sync
        // the folder with the draft of before.
        FolderKept folderKept;
        if (const juce::ValueTree folder = state.getChildWithName(kFolderTag); folder.isValid())
        {
            folderKept.name = FolderSync::tidyFolderName(folder.getProperty(kName).toString().substring(0, 200).toStdString());
            folderKept.run = static_cast<int>(folder.getProperty(kRunOnSave, 0)) != 0;
            folderKept.on = !folderKept.name.empty();
            state.removeChild(folder, nullptr);
        }
        // MIDI learn's mappings (a state from before them, or saved with none, has none): in with its files, below, bound
        // when its program applies.
        std::vector<midilearn::Mapping> maps;
        {
            const juce::ValueTree midi = state.getChildWithName(kMidiTag);
            for (int k = 0; midi.isValid() && k < midi.getNumChildren() && k < 4 * kMaxControls; ++k)
                if (const juce::ValueTree map = midi.getChild(k); map.hasType(kMapTag))
                    maps.push_back({ map.getProperty(kDial).toString().substring(0, 64).toStdString(),
                                     static_cast<int>(map.getProperty(kChannel, 0)), static_cast<int>(map.getProperty(kCc, -1)),
                                     static_cast<int>(map.getProperty(kFine, 0)) != 0 });
            if (midi.isValid())
                state.removeChild(midi, nullptr);
        }
        const juce::ValueTree editor = state.getChildWithName(kEditorTag);
        panelView_.store(editor.isValid() && editor.getProperty(kView).toString() == "panel");
        // The CODE view's panel (a state from before the choice has it shown under every file).
        codePanelHidden_.store(editor.isValid() && editor.getProperty(kCodePanel).toString() == "hidden");
        guiPanelHidden_.store(editor.isValid() && editor.getProperty(kGuiPanel).toString() == "hidden");
        chatOpen_.store(!(editor.isValid() && editor.getProperty(kChat).toString() == "closed"));
        explorerOpen_.store(!(editor.isValid() && editor.getProperty(kExplorer).toString() == "closed"));
        // The widths its user set (a state from before them has none: the editor's default).
        explorerW_.store(editor.isValid() ? std::clamp(static_cast<int>(editor.getProperty(kExplorerW, 0)), 0, kMaxEditorSide) : 0);
        chatW_.store(editor.isValid() ? std::clamp(static_cast<int>(editor.getProperty(kChatW, 0)), 0, kMaxEditorSide) : 0);
        // The code window (a state from before it has the editor in place, the window at its default size and place).
        {
            CodeWindow code;
            if (editor.isValid())
            {
                code.out = editor.getProperty(kCodeWindow).toString() == "out";
                code.width = static_cast<int>(editor.getProperty(kCodeW, 0));
                code.height = static_cast<int>(editor.getProperty(kCodeH, 0));
                code.placed = editor.hasProperty(kCodeX) && editor.hasProperty(kCodeY);
                code.x = static_cast<int>(editor.getProperty(kCodeX, 0));
                code.y = static_cast<int>(editor.getProperty(kCodeY, 0));
            }
            setCodeWindow(code);
        }
        {
            std::vector<std::string> pages;
            for (int k = 0; editor.isValid() && k < editor.getNumChildren() && k < 64; ++k)
                if (const juce::ValueTree page = editor.getChild(k); page.hasType(kPageTag))
                    pages.push_back(page.getProperty(kTitle).toString().substring(0, 200).toStdString());
            setGuiPages(pages);
            // The netlists' views (a state from before them has none): a file's name, its view, zoom and centre.
            std::vector<FileView> views;
            for (int k = 0; editor.isValid() && k < editor.getNumChildren() && k < 64; ++k)
                if (const juce::ValueTree file = editor.getChild(k); file.hasType(kFileViewTag))
                {
                    FileView v;
                    v.file = file.getProperty(kName).toString().substring(0, 200).toStdString();
                    v.schematic = file.getProperty(kView).toString() == "schematic";
                    v.zoom = static_cast<float>(static_cast<double>(file.getProperty(kZoom, 1.0)));
                    v.x = static_cast<float>(static_cast<double>(file.getProperty(kX, 0.0)));
                    v.y = static_cast<float>(static_cast<double>(file.getProperty(kY, 0.0)));
                    for (int j = 0; j < file.getNumChildren() && v.probes.size() < kMaxFileProbes; ++j)
                        if (const juce::ValueTree probe = file.getChild(j); probe.hasType(kProbeTag))
                            v.probes.push_back(probe.getProperty(kNode).toString().substring(0, 200).toStdString());
                    views.push_back(std::move(v));
                }
            setFileViews(views);
        }
        if (editor.isValid())
        {
            setEditorSize(static_cast<int>(editor.getProperty(kWidth, 0)), static_cast<int>(editor.getProperty(kHeight, 0)));
            state.removeChild(editor, nullptr);
        }
        // The samples (a state from before them, or saved with none, has none), decoded here, before its program
        // compiles with them.
        std::vector<std::string> samplesRefused;
        const Assets samples = assetsOfState(state, samplesRefused);
        state.removeChild(state.getChildWithName("ASSETS"), nullptr);
        // One of them given twice (a damaged state) leaves none behind among the parameters, where the next session would
        // be saved with it, ahead of its own.
        for (const juce::Identifier& tag : { kProgramTag, kPanelTag, kChatTag, kMcpTag, kFolderTag, kMidiTag, kEditorTag,
                                             juce::Identifier("ASSETS") })
            for (juce::ValueTree more = state.getChildWithName(tag); more.isValid(); more = state.getChildWithName(tag))
                state.removeChild(more, nullptr);
        if (!samplesRefused.empty())
            journal_.note(Journal::Who::host, "left out of the saved state's samples: " + samplesRefused.front()
                                                  + (samplesRefused.size() > 1 ? " (and " + std::to_string(samplesRefused.size() - 1) + " more)" : ""));
        uint64_t opens = 0;
        {
            const std::lock_guard<std::mutex> whole(wholeMutex_);    // its files, its samples and its mappings at once
            learn_.setMappings(std::move(maps));
            replaceAssets(samples, Journal::Who::host, "");
            const std::lock_guard<std::mutex> lock(programMutex_);
            projectAssets_ = samples;
            // The project open; a session from before projects names a preset, now a project of that name.
            if (program.hasProperty(kProject))
            {
                // A factory project's name as it is (tidyName would take its colon), while the factory set has it.
                const std::string named = program.getProperty(kProject).toString().toStdString();
                const std::shared_ptr<const projectstore::Project> factoryOne = isFactoryName(named) ? factory::find(named) : nullptr;
                projectName_ = !isFactoryName(named) ? projectstore::tidyName(named)
                             : factoryOne != nullptr ? factoryOne->name
                                                     : std::string();
                projectVersion_ = std::max(0, static_cast<int>(program.getProperty(kProjectVersion, 0)));
                projectPreset_ = projectstore::tidyName(program.getProperty(kProjectPreset).toString().toStdString());
                // One this machine's set lacks: its program plays with no project named, the name kept for when a set
                // that has it arrives (factoryWaiting_; opens set below, after the load's own).
                factoryWaiting_ = {};
                if (isFactoryName(named) && factoryOne == nullptr && projectstore::tidyName(ownName(named)) == ownName(named))
                {
                    factoryWaiting_.name = named;
                    factoryWaiting_.version = projectVersion_;
                    factoryWaiting_.preset = projectPreset_;
                    projectVersion_ = 0;
                    projectPreset_.clear();
                }
                projectId_ = program.getProperty(kProjectId).toString().toLowerCase().substring(0, 64).toStdString();
                projectIdName_.clear();                          // checked against the project's file (chatOwnerNow)
            }
            else
            {
                projectName_ = projectstore::tidyName(program.getProperty(kPreset).toString().toStdString());
                projectVersion_ = 0;
                projectPreset_.clear();
                projectId_.clear();
                projectIdName_.clear();
                factoryWaiting_ = {};
            }
            projectLatest_ = projectVersion_;
            opens = ++projectOpens_;                             // a save in flight lands as no project open now
            factoryWaiting_.opens = opens;
            factoryWaitingSeen_ = factory::generation();
            projectFiles_ = draft.files;                         // the session's own files (and samples), unless its
            baseDials_.clear();                                  // project keeps their version: restoreProjectBase's
            midiOpened_.reset();                                 // the session's mappings are its own
            draft_ = std::move(draft);
            ++draftRevision_;
            abKept_ = {};                                        // an A/B's: the session's program plays, as saved
            unloaded_ = {};
            unplayed_ = {};
            landing_.reset();
            coming_ = { true, 0, run, norms, opens };            // a session saved from now on is this one
        }
        // A RUN still waiting (the user's, Claude's, a version's, an A/B side's) was of what the session replaced: taken
        // back, or it would compile after the session's program and play over it. One asked from now on is of the
        // session's own files, and runs.
        (void)compiler_.withdraw();
        followRename();
        if (folderKept.on)
        {
            const std::lock_guard<std::mutex> lock(folderMutex_);
            folderWanted_ = folderKept;
        }
        restoreProjectBase();
        // An A/B (ProcessorAb.cpp) ends: the session's program plays untrimmed from its first block, and poll() ends it
        // once that is out.
        abLoading_.store(true);
        // The self-test's answers it kept (each read back as this FMinus's answer for its key, or left out), stored
        // before it compiles: the program plays its refined configuration from the first block.
        const juce::ValueTree kept = program.getChildWithName(kCircuitsTag);
        for (int k = 0; kept.isValid() && k < kept.getNumChildren() && k < static_cast<int>(circuits::Answers::kCapacity); ++k)
            if (const juce::ValueTree a = kept.getChild(k); a.hasType(kAnswerTag))
                circuits::restore(a.getProperty(kKey).toString().toStdString(), a.getProperty(kText).toString().toStdString());
        // The session's program, compiled now, its dials as the session has them, which it plays from its first block.
        const CompileStatus s = compiler_.compileNow(run, false, [&](const CompileStatus& compiled, uint64_t) {
            return carryOfState(compiled, norms, sounding);
        });
        // One that did not compile leaves the program before it playing, but a session saved from here is still this one
        // (Processor.h's Kept), and a project's version keeps its dials (Unplayed).
        Unplayed own;
        if (!s.ok)
        {
            hold_.program.store(0);                              // none of it comes
            Controls controls;
            DialOptions options;
            (void)comingOf(run, nullptr, &controls, &options);
            own = { true, s.request + 1, dialsOf(norms, controls, options) };
        }
        (void)apply(s, false, true, Given{}, load.count);
        {
            // Those Claude set before the state (set_dial, tune_dials) are behind it.
            const std::lock_guard<std::mutex> lock(dialMutex_);
            pendingDials_.clear();
        }
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const Control& d = s.controls[i];
            if (!std::isfinite(norms[i]))
                norms[i] = d.used ? normOf(d, d.def) : dialDefault01(c);
            loadNorms_[i].store(norms[i]);
        }
        loadNormsOf_.store(load.count);
        apvts_.replaceState(state);
        for (int c = kHostControls; c < kMaxControls; ++c)       // no gesture (writeDial): the values come with the
            panelValues_[static_cast<std::size_t>(c - kHostControls)].store(norms[static_cast<std::size_t>(c)]);   // session
        adoptMeaning(s);                                         // the values are the session's program's now
        abStateLoaded_.store(std::max<uint64_t>(1, s.request));  // before coming_ goes: a save meanwhile finds no dials of
        {                                                        // a version opened before it waiting (dialsWaiting)
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (coming_.opens == opens)                          // (else a version's, or an example's, opened since, whose
            {                                                    // program comes: abSessionLoaded)
                if (!s.ok)
                {
                    unloaded_ = { true, s.request, std::move(run), norms };
                    unplayed_ = std::move(own);
                }
                coming_ = {};
            }
        }
        journal_.dialsNote(Journal::Who::host, "loaded a saved state (the program, its files and its dials)");
        syncDials();
        loadTook_.store(s.revision);
        load.end();
        // The session's project's presets (restoreProjectBase read them into the cache), its preset the host's program.
        refreshPresets(true);

        // The chat (ChatAgent.h, "The chats"): this instance's id (its chats while no project is open), then the project
        // open's chat the session names, else that project's newest; a session from before keeps its conversation on this
        // Mac now; a state with no chat at all (a preset from before chats) shows the project's chats all the same.
        loadChat(chat);
    }

    // The chat a state names (setStateInformation). The instance's id: the state's own when it is this instance's, or
    // when its chats are there to find and no other live instance holds it; a new one when another does (a track
    // duplicated, a default preset applied: the chat the state names is shown as a copy of this instance's own), and
    // when there is nothing of it to find (a template's or a default preset's from an instance that kept no chat, a
    // state from another Mac): so copies of one state never share chats. A session from before has no id: one made from
    // its conversation when that is adoptable and kept with the instance (loaded again unsaved, the same instance finds
    // the chat it became), else a new one (every untouched instance's conversation was alike).
    void Processor::loadChat(const juce::ValueTree& chat)
    {
        if (!chat.isValid())
        {
            syncChatOwner(ChatAgent::OwnerChange::open);
            return;
        }
        const bool old = chat.hasProperty(kJson);
        const std::string json = old ? chat.getProperty(kJson).toString().toStdString() : std::string();
        const std::string sessionOwner = chat.getProperty(kOwner).toString().toStdString();
        const std::string sessionChat = chat.getProperty(kChatId).toString().toStdString();
        // The project's chats first (the owner when one is open): the instance's id matters only without one.
        ChatOf of = chatOwnerNow();
        const std::string mine = of.instance;
        const bool project = of.owner.rfind(chatstore::kInstancePrefix, 0) != 0;
        std::string wanted = old ? std::string() : chat.getProperty(kInstance).toString().toStdString();
        if (old && !project && ChatAgent::adoptable(json))
            wanted = ChatAgent::sessionChatId(json);
        if (!chatstore::validId(wanted))
            wanted.clear();
        else if (wanted != mine && !old && !chatstore::hasChats(chatstore::instanceOwner(wanted)))
            wanted.clear();                                      // nothing of it here to find
        std::string copyFrom;                                     // the instance whose chat this one shows a copy of
        std::string next = wanted.empty() ? chatstore::newId() : wanted;
        if (!takeId(mine, next))
        {
            if (!project && sessionOwner == chatstore::instanceOwner(next))
                copyFrom = sessionOwner;
            next = chatstore::newId();
            (void)takeId(mine, next);
        }
        bool same = false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            same = stands(of);
            instanceId_ = of.instance = next;
        }
        if (same)
        {
            if (!project)
                of.owner = chatstore::instanceOwner(next);
            if (old)
                chat_.adoptChat(json, of.owner, of.label);
            else if (!copyFrom.empty())
                chat_.restoreChat(of.owner, of.label, sessionChat, copyFrom);
            else
                chat_.restoreChat(of.owner, of.label, sessionOwner == of.owner ? sessionChat : std::string());
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (stands(of))
            {
                chatOpens_ = of.opens;
                return;
            }
        }
        syncChatOwner(ChatAgent::OwnerChange::open);             // the user opened (or saved) another meanwhile: its chats
    }

    // The chats' owner now (ChatAgent.h, "The chats"): the project open's id (made now when its file has none: a project
    // from before ids; found by the id the session kept when the project was renamed in the Finder since), its name the
    // label; else this instance's own. projectId_ follows. The files are read under no lock, so what they gave is taken
    // only while the project open is still the one it was read for: another opened, loaded or saved meanwhile (on another
    // thread) is looked up in its turn.
    Processor::ChatOf Processor::chatOwnerNow(const projectstore::Project* opened)
    {
        for (;;)
        {
            ChatOf of;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                of.opens = projectOpens_;
                of.name = projectName_;
                of.id = projectId_;
                of.idName = projectIdName_;
                of.instance = instanceId_;
            }
            std::string name = of.name, id;
            if (!name.empty() && !of.id.empty() && projectstore::sameName(name, of.idName) && opened == nullptr)
                id = of.id;                                      // the same project as before (a version saved): no read
            else if (opened != nullptr && projectstore::sameName(opened->name, name))
                id = projectstore::idOf(*opened);                // read already: not read again
            else if (!name.empty())
            {
                id = projectstore::idOf(name);
                if (id.empty() && projectstore::validProjectId(of.id))
                    if (const std::string renamed = projectstore::nameOfId(of.id); !renamed.empty())
                    {
                        name = renamed;                          // renamed in the Finder since the session named it
                        id = projectstore::idOf(name);
                    }
            }
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (!stands(of))
                continue;
            if (!id.empty() && !projectstore::sameName(projectName_, name))
                projectName_ = name;
            of.name = projectName_;
            of.id = projectId_ = id;
            of.idName = projectIdName_ = id.empty() ? std::string() : name;
            of.owner = id.empty() ? chatstore::instanceOwner(of.instance) : id;
            of.label = of.idName;
            return of;
        }
    }

    bool Processor::stands(const ChatOf& of) const
    {
        return projectOpens_ == of.opens && projectName_ == of.name && projectId_ == of.id && projectIdName_ == of.idName
            && instanceId_ == of.instance;
    }

    ChatAgent::OwnerChange Processor::savedChat() const
    {
        return chatOpens_ == projectOpens_ ? ChatAgent::OwnerChange::carry : ChatAgent::OwnerChange::open;
    }

    // No lock is held from the look at the project to the agent's change (which may stop a turn that waits for the message
    // thread): the project is looked at again once the agent has answered, and the owner told again until it stands. Who
    // changes the project tells the agent after it, so the last to be told is the project open, whichever thread that is.
    void Processor::syncChatOwner(ChatAgent::OwnerChange how, uint64_t opens, const projectstore::Project* opened)
    {
        using Change = ChatAgent::OwnerChange;
        for (;;)
        {
            const ChatOf of = chatOwnerNow(opened);
            if (of.opens != opens)
                how = Change::open;                              // another opened since: nothing goes along to it
            // A save carries the chat from a project that has no file any more (deleted since it was opened: the save made
            // a new project of its name): it moves, as nothing is left with that project. One renamed away keeps its own.
            const std::string from = chat_.chatOwner();
            const bool moves = how == Change::carry && from != of.owner && projectstore::validProjectId(from)
                            && projectstore::nameOfId(from).empty();
            bool told = true;
            chat_.setOwner(of.owner, of.label, moves ? Change::move : how, [&] {
                const bool shown = !moves || chat_.chatOwner() == from;
                const std::lock_guard<std::mutex> lock(programMutex_);
                return told = shown && stands(of);
            });
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (told && stands(of))
            {
                chatOpens_ = of.opens;
                return;
            }
        }
    }

    // ---- EditorPort ------------------------------------------------------------------------------------------------------
    Draft Processor::draft() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return draft_;
    }

    uint64_t Processor::draftRevision() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return draftRevision_;
    }

    void Processor::setDraft(const Draft& draft)
    {
        Draft before;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            before = std::exchange(draft_, draft);
        }
        journalDraft(before, draft, Journal::Who::user);
    }

    bool Processor::setDraftIf(const Draft& draft, uint64_t revision)
    {
        Draft before;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (draftRevision_ != revision)
                return false;                            // Claude's write (or a host's load) the editor has not merged
            before = std::exchange(draft_, draft);
        }
        journalDraft(before, draft, Journal::Who::user);
        return true;
    }

    void Processor::run(const Sources& files)
    {
        const uint64_t id = compiler_.request(files, panelEdits());
        userRun_.store(id);
    }

    // A RUN may be a panel's edit (Compiler.h, "A panel's edit") unless an A/B is on, whose sides are compiles of their
    // own (any thread: chatAb's line, "" while there is none).
    bool Processor::panelEdits() const { return chatAb().empty(); }

    bool Processor::compiling() const { return compiler_.busy(); }
    CompileStatus Processor::status() const { return compiler_.status(); }
    uint64_t Processor::statusRevision() const { return compiler_.revision(); }
    void Processor::check(const Sources& files) { compiler_.check(files); }
    CheckStatus Processor::checkStatus() const { return compiler_.checkStatus(); }

    // The probes' owners (EditorPort.h): the newest with a set armed reaches the Engine, only when that changes.
    int Processor::addProbeOwner()
    {
        probeOwners_.push_back({ ++probeOwnersMade_, ProbeSet{} });
        return probeOwnersMade_;
    }

    void Processor::setProbes(int owner, const ProbeSet& set)
    {
        for (ProbeOwner& o : probeOwners_)
            if (o.id == owner)
                o.set = set;
        sendProbes();
    }

    void Processor::removeProbeOwner(int owner)
    {
        probeOwners_.erase(std::remove_if(probeOwners_.begin(), probeOwners_.end(), [owner](const ProbeOwner& o) { return o.id == owner; }),
                           probeOwners_.end());
        sendProbes();
    }

    void Processor::sendProbes()
    {
        ProbeSet set;
        for (auto o = probeOwners_.rbegin(); o != probeOwners_.rend(); ++o)
            if (o->set.armed())
            {
                set = o->set;
                break;
            }
        if (probesSentOnce_ && set == probesSent_)
            return;
        probesSent_ = set;
        probesSentOnce_ = true;
        engine_.setProbes(set);
    }

    // The IR is kept only while someone looks (Compiler::setIrWanted): the first view opened asks for it, the last
    // closed lets it go.
    void Processor::addIrViewer()
    {
        if (irViewers_++ == 0)
            compiler_.setIrWanted(true);
    }

    void Processor::removeIrViewer()
    {
        if (irViewers_ > 0 && --irViewers_ == 0)
            compiler_.setIrWanted(false);
    }

    Sources Processor::running() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return running_;
    }

    Controls Processor::controls() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return controls_;
    }

    PanelSpec Processor::panel() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return panel_;
    }

    uint64_t Processor::program() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return program_;
    }

    float Processor::load() const { return engine_.load(); }
    bool Processor::frozen() const { return engine_.frozen(); }

    // The status bar's look at the recorder: never a wait for a call that copies a take (Recorder::glance).
    RecordingState Processor::recording() const
    {
        (void)capture_.glance(glanced_);
        RecordingState r;
        switch (glanced_.state)
        {
            case capture::State::waiting:   r.stage = RecordingState::Stage::waiting; break;
            case capture::State::recording: r.stage = RecordingState::Stage::recording; break;
            case capture::State::ended:     r.stage = RecordingState::Stage::ended; break;
            case capture::State::off:
            case capture::State::kept:      r.stage = RecordingState::Stage::off; break;
        }
        r.seconds = glanced_.seconds;
        r.marks = glanced_.marks;
        r.room = glanced_.room;
        return r;
    }

    int Processor::markRecording(std::string& why) { return capture_.mark(why); }
    uint32_t Processor::alerts() const { return alerts_.load(); }

    // ---- projects --------------------------------------------------------------------------------------------------------
    namespace
    {
        std::string whenOf(int64_t ms) { return juce::Time(static_cast<juce::int64>(ms)).formatted("%Y-%m-%d %H:%M").toStdString(); }
    }

    std::vector<projectstore::Dial> Processor::overlay(std::vector<projectstore::Dial> over, const std::vector<projectstore::Dial>& dials)
    {
        for (const projectstore::Dial& d : dials)
        {
            const auto it = std::find_if(over.begin(), over.end(), [&](const projectstore::Dial& o) { return o.name == d.name; });
            if (it != over.end())
            {
                it->value = d.value;
                it->label = d.label;
            }
            else
                over.push_back(d);
        }
        return over;
    }

    std::vector<ProjectEntry> Processor::projects() const
    {
        return entriesOf(projectstore::list());
    }

    std::vector<ProjectEntry> Processor::factoryProjects() const
    {
        std::vector<ProjectEntry> out;
        for (const projectstore::Entry& e : projectstore::factoryList())
            out.push_back({ e.name, whenOf(e.savedMs), e.latest, e.versions, static_cast<int>(e.presets.size()), true,
                            e.category, e.tags, e.description, e.savedMs, e.createdMs, e.bytes });
        return out;
    }

    std::vector<ProjectEntry> Processor::projectsPolled() const
    {
        std::vector<std::string> unread;
        std::vector<ProjectEntry> out = entriesOf(projectstore::listCached(unread));
        if (!unread.empty())
            reader_->request(unread);
        return out;
    }

    std::vector<PresetEntry> Processor::presetsPolled(const std::string& project) const
    {
        std::vector<std::string> unread;
        std::vector<PresetEntry> out;
        if (const auto ps = projectstore::presetsCached(project, unread))
            for (const projectstore::PresetSummary& pr : *ps)
                out.push_back({ pr.name, whenOf(pr.savedMs), pr.from, pr.category });
        if (!unread.empty())
            reader_->request(unread);
        return out;
    }

    ProjectDetail Processor::projectPolled(const std::string& project) const
    {
        std::vector<std::string> unread;
        ProjectDetail out;
        if (const auto d = projectstore::detailCached(project, unread))
        {
            out.exists = true;
            out.read = d->read;
            for (auto it = d->versions.rbegin(); it != d->versions.rend(); ++it)
                out.versions.push_back({ it->number, whenOf(it->savedMs), it->note });
            for (const projectstore::PresetSummary& pr : d->presets)
                out.presets.push_back({ pr.name, whenOf(pr.savedMs), pr.from, pr.category });
            out.info = { d->info.description, d->info.author, d->info.category, d->info.tags, d->info.genres };
        }
        if (!unread.empty())
            reader_->request(unread);
        return out;
    }

    // The factory set's generation is added in, so that what reads the lists again when this moves (PROJECTS, EXPORT)
    // does so when a set arrives too: both only ever go up, so the sum moves when either does.
    uint64_t Processor::projectsRead() const { return reader_->revision() + factory::generation(); }
    uint64_t Processor::factoryGeneration() const { return factory::generation(); }

    std::vector<ProjectEntry> Processor::entriesOf(const std::vector<projectstore::Entry>& list) const
    {
        std::vector<ProjectEntry> out;
        for (const projectstore::Entry& e : list)
            out.push_back({ e.name, whenOf(e.savedMs), e.latest, e.versions, static_cast<int>(e.presets.size()), false,
                            e.category, e.tags, e.description, e.savedMs, e.createdMs, e.bytes });
        // ---- Package 05: each project's git link, from the links file (no repository read) ----
        if (const std::vector<projectstore::Link> links = projectstore::links(); !links.empty())
            for (std::size_t i = 0; i < out.size() && i < list.size(); ++i)
                for (const projectstore::Link& l : links)
                    if (!list[i].id.empty() && l.id == list[i].id)
                    {
                        out[i].git = true;
                        out[i].remote = gitprojects::shortRemote(l.remote);
                        const int pending = std::clamp(list[i].latest - l.committed, 0, list[i].versions);
                        out[i].ahead = l.ahead < 0 ? (pending > 0 ? pending : -1) : l.ahead + pending;
                        out[i].behind = l.behind;
                    }
        const std::lock_guard<std::mutex> lock(programMutex_);
        for (const projectstore::Entry& e : list)
            if (projectstore::sameName(e.name, projectName_))
                projectLatest_ = e.latest;               // another instance may have saved one since
        return out;
    }

    std::string Processor::projectFolder() const
    {
        const juce::String path = projectstore::directory().getFullPathName();
        const juce::String home = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName();
        return (path.startsWith(home + juce::File::getSeparatorString()) ? "~" + path.substring(home.length()) : path)
            .toStdString();
    }

    ProjectState Processor::project() const
    {
        ProjectState st;
        std::vector<projectstore::Dial> base;
        Controls cs;
        std::array<std::vector<std::string>, kMaxControls> options;
        std::optional<bool> own;
        const Assets samples = assetsNow();
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            options = panel_.options;
            st.name = projectName_;
            st.version = projectVersion_;
            st.latest = std::max(projectLatest_, projectVersion_);
            st.preset = projectPreset_;
            st.changed = draft_.files != projectFiles_ || !assets::same(samples.get(), projectAssets_.get());
            st.edited = !projectName_.empty() && st.changed;
            base = baseDials_;
            cs = controls_;
            if (unplayed_.on)
                own = offBase(unplayed_.dials);
        }
        // The dials against the ones the version or the preset set (not while its compile is on its way): the editor's
        // files' own while those in place are another program's.
        if (dialsRequest_ == 0)
            st.dialsEdited = own ? *own : !dialsAgainst(cs, options, base).second;
        return st;
    }

    std::pair<int, bool> Processor::dialsAgainst(const Controls& cs, const std::array<std::vector<std::string>, kMaxControls>& options,
                                                 const std::vector<projectstore::Dial>& dials) const
    {
        int found = 0;
        for (int c = 0; c < kMaxControls; ++c)
        {
            const Control& k = cs[static_cast<std::size_t>(c)];
            if (!k.used)
                continue;
            const auto it = std::find_if(dials.begin(), dials.end(), [&](const projectstore::Dial& d) { return d.name == k.name; });
            if (it == dials.end())
                continue;
            ++found;
            const float plain = plainOf(k, normNow(static_cast<std::size_t>(c)));
            const float saved = projectstore::valueOf(*it, k, options[static_cast<std::size_t>(c)]);
            if (std::fabs(plain - saved) > 1.0e-4f * std::max(1.0e-6f, std::fabs(k.max - k.min)))
                return { found, false };
        }
        return { found, true };
    }

    std::vector<VersionEntry> Processor::versions(const std::string& project) const
    {
        std::vector<VersionEntry> out;
        if (const std::optional<projectstore::Project> p = projectstore::load(project))
            for (auto it = p->versions.rbegin(); it != p->versions.rend(); ++it)
                out.push_back({ it->number, whenOf(it->savedMs), it->note });
        return out;
    }

    std::vector<PresetEntry> Processor::presets(const std::string& project) const
    {
        std::vector<PresetEntry> out;
        if (const auto ps = projectstore::presetsOf(project))   // its file read only when it changed
            for (const projectstore::PresetSummary& pr : *ps)
                out.push_back({ pr.name, whenOf(pr.savedMs), pr.from, pr.category });
        return out;
    }

    bool Processor::offBase(const std::vector<projectstore::Dial>& dials) const
    {
        for (const projectstore::Dial& d : dials)
            for (const projectstore::Dial& b : baseDials_)
            {
                if (b.name != d.name)
                    continue;
                float now = d.value, base = b.value, range = std::max(std::fabs(now), std::fabs(base));
                for (std::size_t c = 0; c < controls_.size(); ++c)
                    if (const Control& k = controls_[c]; k.used && d.name == k.name)
                    {
                        now = projectstore::valueOf(d, k, panel_.options[c]);
                        base = projectstore::valueOf(b, k, panel_.options[c]);
                        range = std::fabs(k.max - k.min);
                        break;
                    }
                if (std::fabs(now - base) > 1.0e-4f * std::max(1.0e-6f, range))
                    return true;
            }
        return false;
    }

    std::vector<projectstore::Dial> Processor::dialsNow() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return dialsHeld();
    }

    std::vector<projectstore::Dial> Processor::dialsHeld() const
    {
        std::vector<projectstore::Dial> out;
        for (std::size_t c = 0; c < controls_.size(); ++c)
            if (const Control& k = controls_[c]; k.used)
            {
                const float plain = plainOf(k, normNow(c));
                out.push_back({ k.name, plain, optionAt(k, plain, panel_.options[c]) });
            }
        return out;
    }

    std::optional<std::vector<projectstore::Dial>> Processor::dialsWaiting() const
    {
        // Nothing asked for before a state load that poll() has not seen yet (as bring()).
        const uint64_t newest = std::max({ dialsRequest_, defaultsRequest_, abDialsRequest_ });
        if (newest <= abStateLoaded_.load())
            return std::nullopt;
        if (newest == dialsRequest_)
            return projectDials_;
        if (newest == defaultsRequest_)
            return std::vector<projectstore::Dial>{};
        const std::lock_guard<std::mutex> lock(programMutex_);
        return abKept_.on && !abKept_.dials ? abShared() : abDials_;
    }

    // The program not compiled yet, its dials are read from its declarations (editor/ProgramDials.h, as the Projects
    // card's preview reads them): each that waits by its name, the others at their defaults, as poll() will leave them.
    // A state's program while it loads has the state's, and one that did not compile here (a state's, a version's) its own:
    // those in place are the program's that plays.
    std::vector<projectstore::Dial> Processor::dialsDue(const Sources& files) const
    {
        bool loads = false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            loads = coming_.on && coming_.request == 0;          // (a version's has its compile's by now: this thread's)
        }
        const std::optional<std::vector<projectstore::Dial>> waiting = loads ? std::nullopt : dialsWaiting();
        if (!waiting)
        {
            Kept kept;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                if (!coming_.on)
                    return unplayed_.on ? unplayed_.dials : dialsHeld();
                kept = coming_;
            }
            Controls controls;
            DialOptions options;
            (void)comingOf(kept.run, nullptr, &controls, &options);
            return dialsOf(kept.norms, controls, options);
        }
        const sandbox::Declared declared = sandbox::readProgram(files, product::kIsInstrument);
        if (declared.module.empty())
            return *waiting;
        std::vector<projectstore::Dial> out;
        for (const Control& k : sandbox::controlsOf(declared.dials))
            if (k.used)
            {
                const auto it = std::find_if(waiting->begin(), waiting->end(), [&](const projectstore::Dial& d) { return d.name == k.name; });
                out.push_back(it != waiting->end() ? *it : projectstore::Dial{ k.name, k.def });
            }
        return out;
    }

    std::vector<projectstore::Dial> Processor::dialsOf(const std::array<float, kMaxControls>& norms, const Controls& controls,
                                                       const DialOptions& options)
    {
        std::vector<projectstore::Dial> out;
        for (std::size_t c = 0; c < controls.size(); ++c)
            if (const Control& k = controls[c]; k.used)
            {
                const float plain = std::isfinite(norms[c]) ? plainOf(k, std::clamp(norms[c], 0.0f, 1.0f)) : k.def;
                out.push_back({ k.name, plain, optionAt(k, plain, options[c]) });
            }
        return out;
    }

    // Read before it compiles, as dialsDue reads it: its .gui file's tapers too, which say what a normalised value means.
    Processor::Kept Processor::comingOf(const Sources& files, const std::vector<projectstore::Dial>* dials, Controls* declaredOut,
                                        DialOptions* named) const
    {
        Kept out;
        out.on = true;
        out.run = files;
        const sandbox::Declared declared = sandbox::readProgram(files, product::kIsInstrument);
        Controls controls = sandbox::controlsOf(declared.dials);
        DialOptions options;
        if (const auto gui = std::find_if(files.begin(), files.end(), [](const SourceFile& f) { return isGuiFile(f.name); });
            gui != files.end())
        {
            std::vector<std::string> names;
            for (const SourceFile& f : files)
                names.push_back(f.name);
            std::string notes;
            options = readGuiSpec(*gui, controls, declared.fields, product::kIsInstrument, names, notes).options;
        }
        const Given given = dials != nullptr ? givenByName(controls, options, *dials) : Given{};
        for (int c = 0; c < kMaxControls; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const Control& k = controls[i];
            out.norms[i] = k.used             ? normOf(k, (given.slots & slotBit(c)) != 0 ? given.plain[i] : k.def)
                           : dials != nullptr ? raw_[i]->load()
                                              : dialDefault01(c);
        }
        if (declaredOut != nullptr)
            *declaredOut = controls;
        if (named != nullptr)
            *named = std::move(options);
        return out;
    }

    Processor::Given Processor::givenDefaults(const Controls& cs)
    {
        Given out;
        for (int c = 0; c < kMaxControls; ++c)
            if (const Control& k = cs[static_cast<std::size_t>(c)]; k.used)
            {
                out.plain[static_cast<std::size_t>(c)] = k.def;
                out.slots |= slotBit(c);
            }
        return out;
    }

    Processor::Given Processor::givenByName(const Controls& cs, const DialOptions& options, const std::vector<projectstore::Dial>& dials)
    {
        Given out;
        for (const projectstore::Dial& d : dials)
            for (int c = 0; c < kMaxControls; ++c)
            {
                const Control& k = cs[static_cast<std::size_t>(c)];
                if (!k.used || d.name != k.name)
                    continue;
                out.plain[static_cast<std::size_t>(c)] = projectstore::valueOf(d, k, options[static_cast<std::size_t>(c)]);
                out.slots |= slotBit(c);
                break;
            }
        return out;
    }

    // Host gestures, on the message thread: each dial on the parameter of its name (a name the program lacks: none),
    // by its option's name first; a dial already there is not written.
    void Processor::setDialsByName(const Controls& cs, const std::array<std::vector<std::string>, kMaxControls>& options,
                                   const std::vector<projectstore::Dial>& dials, uint64_t loads)
    {
        const Given given = givenByName(cs, options, dials);
        for (int c = 0; c < kMaxControls; ++c)
        {
            if ((given.slots & slotBit(c)) == 0)
                continue;
            const Control& k = cs[static_cast<std::size_t>(c)];
            const float to = normOf(k, given.plain[static_cast<std::size_t>(c)]);
            if (raw_[static_cast<std::size_t>(c)]->load() == to)
                continue;
            if (!writeOwn(c, to, loads))                         // a version's or a preset's: its line says so
                return;
        }
    }

    // Every dial at its default: a used slot's the program's fminus::default, an unused one the parameter's own (as a
    // new instance has them). Only those that are elsewhere move, each a host gesture.
    void Processor::setDialsToDefaults(const Controls& cs, uint64_t loads)
    {
        for (int c = 0; c < kMaxControls; ++c)
        {
            const Control& k = cs[static_cast<std::size_t>(c)];
            const float to = k.used ? normOf(k, k.def) : dialDefault01(c);
            if (raw_[static_cast<std::size_t>(c)]->load() == to)
                continue;
            if (!writeOwn(c, to, loads))                         // the example's: its line says so
                return;
        }
    }

    bool Processor::writeDial(int c, float norm)
    {
        if (c < 0 || c >= kMaxControls || !std::isfinite(norm))
            return false;
        norm = std::clamp(norm, 0.0f, 1.0f);
        if (isPanelDial(c))
        {
            std::atomic<float>& v = panelValues_[static_cast<std::size_t>(c - kHostControls)];
            if (v.load() == norm)
                return false;
            v.store(norm);
            // No parameter moved, but the session did: a host that saves on change (VST3's dirty flag) is told.
            updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
            return true;
        }
        // A gesture of its own, through the dial's port: nested in one the editor's hand or a MIDI touch holds open (the
        // host sees that one go on, never ended under it, and its own end then the last), and not the editor's move in
        // the journal (GesturePort::beginOwnGesture).
        juce::RangedAudioParameter& p = *params_[static_cast<std::size_t>(c)];
        GesturePort& port = *portStore_[static_cast<std::size_t>(c)];
        const bool moved = p.getValue() != norm;
        port.beginOwnGesture();
        p.setValueNotifyingHost(norm);
        port.endGesture();
        return moved;
    }

    // ---- MIDI learn (MidiLearn.h) ------------------------------------------------------------------------------------
    bool Processor::midiLearnable() const { return product::kIsInstrument; }

    // The Standalone's racing wheel on or not (MidiLearn.h: its controls on channel 1 are not learned while it is), read
    // from its devices when they say something changed; none in a host. Message thread (the devices are its alone).
    void Processor::syncWheel()
    {
        DevicePort* d = windowHooks_.devices;
        if (d == nullptr)
        {
            learn_.setWheel(false);
            return;
        }
        const uint64_t serial = d->serial();
        if (wheelKnown_ && serial == wheelSerial_)
            return;
        wheelKnown_ = true;
        wheelSerial_ = serial;
        const DeviceSetup s = d->setup();
        learn_.setWheel(std::any_of(s.midi.begin(), s.midi.end(),
                                    [](const MidiInputDevice& m) { return m.on && m.identifier == wheel::kIdentifier; }));
    }

    void Processor::pollMidi(double nowMs)
    {
        if (learn_.learning())
            syncWheel();                                         // switched on or off while a dial learns
        midilearn::Learn::Tick t;
        learn_.tick(nowMs, t);
        if (isNonRealtime())                                     // an offline render plays its controls itself (MidiLearn.h),
            t.moves.clear();                                     // and a move from before it would end one of them
        if (t.learned)
            journal_.note(Journal::Who::user, "learned MIDI " + midilearn::describe(t.mapping) + " for " + t.mapping.dial);
        // The touches that ended close their gestures first, so a slot's next touch is a gesture of its own; then the
        // moves, through the dial's port as the editor's hand writes (an int's or a bool's on one of its values), a
        // gesture beginning with the first that moves it.
        for (int c = 0; c < kMaxControls; ++c)
            if ((t.ended & midiGestures_ & slotBit(c)) != 0)
            {
                ports_[static_cast<std::size_t>(c)]->endGesture();
                midiGestures_ &= ~slotBit(c);
            }
        for (const midilearn::Learn::Move& m : t.moves)
        {
            const Control k = control(m.slot);
            if (!k.used || !std::isfinite(m.value))
                continue;
            const float v = std::clamp(m.value, 0.0f, 1.0f);
            const float to = k.type == ControlType::real ? v : normOf(k, plainOf(k, v));
            funkgui::ParamPort& port = *ports_[static_cast<std::size_t>(m.slot)];
            if (port.value01() == to)
                continue;
            if ((midiGestures_ & slotBit(m.slot)) == 0)
            {
                port.beginGesture();
                midiGestures_ |= slotBit(m.slot);
            }
            port.setValue01(to);
        }
        if (!learn_.listening() && midiGestures_ == 0 && learn_.touching() == 0)
            midiTimer_.stopTimer();                              // poll() starts it again when there is something
    }

    void Processor::endMidiGestures()
    {
        for (int c = 0; c < kMaxControls; ++c)
            if ((midiGestures_ & slotBit(c)) != 0)
                ports_[static_cast<std::size_t>(c)]->endGesture();
        midiGestures_ = 0;
    }

    bool Processor::learnMidi(int slot)
    {
        if (!midiLearnable())
            return false;
        syncWheel();
        if (!learn_.arm(slot))
            return false;
        if (!midiTimer_.isTimerRunning())
            midiTimer_.startTimerHz(kMidiHz);
        return true;
    }

    void Processor::cancelMidiLearn() { learn_.cancel(); }

    bool Processor::forgetMidi(int slot)
    {
        const midilearn::View v = learn_.view();
        const std::string words = slot >= 0 && slot < kMaxControls ? v.words[static_cast<std::size_t>(slot)] : std::string();
        if (!learn_.forget(slot))
            return false;
        journal_.note(Journal::Who::user, "forgot the MIDI control of " + std::string(control(slot).name) + " (" + words + ")");
        return true;
    }

    int Processor::forgetAllMidi()
    {
        const int n = learn_.forgetAll();
        if (n > 0)
            journal_.note(Journal::Who::user, "forgot every MIDI control learned (" + std::to_string(n) + ")");
        return n;
    }

    float Processor::dialDefault01(int c) const
    {
        return isPanelDial(c) || c < 0 || c >= kHostControls ? 0.5f : params_[static_cast<std::size_t>(c)]->getDefaultValue();
    }

    bool Processor::openVersion(const projectstore::Project& p, const projectstore::Version& v, std::string& why,
                                ChatAgent::OwnerChange how, const projectstore::Preset* preset)
    {
        Draft d;
        d.files = tidyFiles(v.files);
        if (d.files.empty())
        {
            why = "\"" + p.name + "\" version " + std::to_string(v.number) + " has no program";
            return false;
        }
        d.active = std::clamp(v.active, 0, static_cast<int>(d.files.size()) - 1);
        // Its dials, the preset's over them.
        const std::vector<projectstore::Dial> dials = preset != nullptr ? overlay(v.dials, preset->dials) : v.dials;
        Kept coming = comingOf(d.files, &dials);
        uint64_t opens = 0;
        // Its samples (none: none), decoded before it compiles with them (ProcessorAssets.cpp).
        std::vector<std::string> refused;
        const Assets samples = assetsOfVersion(p, v, assetsNow(), refused);
        if (!refused.empty())
            journal_.note(Journal::Who::user, "left out of the version's samples: " + refused.front()
                                                  + (refused.size() > 1 ? " (and " + std::to_string(refused.size() - 1) + " more)" : ""));
        {
            const std::lock_guard<std::mutex> whole(wholeMutex_);    // its files, its samples and its mappings at once
            std::vector<midilearn::Mapping> left = learn_.mappings();
            if (!v.midi.empty())                                 // MIDI learn's, when it has some (a version with none
                learn_.setMappings(v.midi);                      // leaves those there are)
            replaceAssets(samples, Journal::Who::user, "");
            const std::lock_guard<std::mutex> lock(programMutex_);
            draft_ = d;
            ++draftRevision_;                                    // the editor shows the version's files
            projectAssets_ = samples;
            projectName_ = p.name;
            projectVersion_ = v.number;
            projectLatest_ = p.latest().number;
            opens = ++projectOpens_;                             // the same version again too (landSave)
            projectPreset_ = preset != nullptr ? preset->name : std::string();
            projectFiles_ = d.files;
            baseDials_ = dials;
            if (v.midi.empty())
                midiOpened_ = std::move(left);                   // what it leaves: no change of its own (saveVersion)
            else
                midiOpened_.reset();
            coming_ = std::move(coming);                         // a session saved from now on plays it
            coming_.opens = opens;
            unplayed_ = { true, 0, dials };                      // and a project's version keeps its dials, should its
        }                                                        // program not compile
        projectDials_ = dials;
        for (const projectstore::Answer& a : v.circuits)            // its netlists' answers, before it compiles
            circuits::restore(a.key, a.text);
        // The version as it was saved: compiled (its netlists' answers in, its program from its init), never a panel's
        // edit (Compiler.h).
        const uint64_t id = compiler_.request(d.files, false, [this](uint64_t asked) {
            dialsRequest_ = asked;
            bring();                                             // it plays its own dials from its first block
        });
        comesWith(id, opens);
        syncChatOwner(how, opens, &p);                           // another project: its chats (or the chat goes along)
        return true;
    }

    bool Processor::openProject(const std::string& name, int version, std::string& why)
    {
        return openProjectAs(name, version, Journal::Who::user, why);
    }

    bool Processor::openProjectAs(const std::string& name, int version, std::optional<Journal::Who> who, std::string& why)
    {
        const std::optional<projectstore::Project> p = projectstore::load(name, &why);
        if (!p)
            return false;
        const projectstore::Version* v = version <= 0 ? &p->latest() : p->version(version);
        if (v == nullptr)
        {
            why = "\"" + p->name + "\" keeps no version " + std::to_string(version);
            return false;
        }
        // The plugin's own chat asked for it in a turn: the conversation that asked goes on with the project (carry, as
        // a save), never left behind with the project before (CLAUDE.md, "The chats"). Claude Desktop's open is the
        // user's own chat's change of project, as PROJECTS' (open: at the call's end, ChatAgent's pendingOwner_).
        if (!openVersion(*p, *v, why, who == Journal::Who::chat ? ChatAgent::OwnerChange::carry : ChatAgent::OwnerChange::open))
            return false;
        if (who)
            journal_.dialsNote(*who, "opened project \"" + p->name + "\", version " + std::to_string(v->number));
        refreshPresets(true);
        return true;
    }

    void Processor::comesWith(uint64_t request, uint64_t opens)
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        if (coming_.opens != opens)
            return;                                              // a state loaded since: its own are in their place
        coming_.request = request;
        unplayed_.request = request;
    }

    void Processor::comesAt(const std::vector<projectstore::Dial>& dials)
    {
        bring();
        Kept now;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            now.on = coming_.on;
            now.run = coming_.run;
        }
        if (!now.on)
            return;
        now = comingOf(now.run, &dials);
        const std::lock_guard<std::mutex> lock(programMutex_);
        if (coming_.on && coming_.run == now.run)
            coming_.norms = now.norms;
    }

    // A state load: the project it names renamed in the Finder since, found by the id the session keeps, before its base,
    // its presets and its chats are looked up by its name (chatOwnerNow's lookup, made first).
    void Processor::followRename()
    {
        std::string name, id;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            name = projectName_;
            id = projectId_;
        }
        if (name.empty() || isFactoryName(name) || !projectstore::validProjectId(id) || projectstore::exists(name))
            return;
        const std::string renamed = projectstore::nameOfId(id);
        const std::lock_guard<std::mutex> lock(programMutex_);
        if (!renamed.empty() && projectName_ == name)
            projectName_ = renamed;
    }

    // A state load (not a host's program call): the session's project read whole, outside programMutex_. Its base is
    // as openVersion and applyPreset leave it: the version's files and samples (so a session saved with changes no
    // version holds opens with them, edited), its dials, the preset applied over them. A project gone, or a version no
    // more kept, leaves what is known (the session's own; no dials: nothing reads as edited). The read also puts its
    // presets in the store's cache, so refreshPresets has them at once, even in a host just started.
    void Processor::restoreProjectBase()
    {
        std::string name, preset;
        int version = 0;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            name = projectName_;
            preset = projectPreset_;
            version = projectVersion_;
        }
        if (name.empty())
            return;
        const std::optional<projectstore::Project> p = projectstore::load(name);
        if (!p)
            return;
        std::vector<projectstore::Dial> base;
        Sources files;
        Assets samples;
        if (const projectstore::Version* v = p->version(version))
        {
            base = v->dials;
            files = tidyFiles(v->files);
            std::vector<std::string> refused;                    // left out as openVersion leaves them out
            samples = assetsOfVersion(*p, *v, assetsNow(), refused);
        }
        if (const projectstore::Preset* pr = preset.empty() ? nullptr : p->preset(preset))
            base = overlay(std::move(base), pr->dials);
        const std::lock_guard<std::mutex> lock(programMutex_);
        if (projectName_ != name || projectPreset_ != preset || projectVersion_ != version)
            return;
        baseDials_ = std::move(base);
        if (!files.empty())
        {
            projectFiles_ = std::move(files);
            projectAssets_ = std::move(samples);
        }
    }

    bool Processor::factoryWaitingHolds(const Assets& samples) const
    {
        return !factoryWaiting_.name.empty() && projectName_.empty() && projectOpens_ == factoryWaiting_.opens
            && draft_.files == projectFiles_ && assets::same(samples.get(), projectAssets_.get());
    }

    // A session's factory project that this machine's set lacked when it loaded (factoryWaiting_): named once a set
    // that has it arrives, while the program is still the session's as loaded; given up once it is not (a project
    // opened, a fresh start, the files or the samples changed). Its texts stay the session's: a factory project open
    // keeps the text it was opened with until it is opened again.
    void Processor::pollFactoryWaiting()
    {
        const uint64_t generation = factory::generation();
        const Assets samples = assetsNow();                      // outside programMutex_, as project() takes it
        std::string name;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (factoryWaiting_.name.empty())
                return;
            if (!factoryWaitingHolds(samples))
            {
                factoryWaiting_ = {};
                return;
            }
            if (generation == factoryWaitingSeen_)
                return;
            factoryWaitingSeen_ = generation;
            name = factoryWaiting_.name;
        }
        const std::shared_ptr<const projectstore::Project> found = factory::find(name);
        if (found == nullptr)
            return;                                              // not in this set either: waits for the next
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (!factoryWaitingHolds(samples) || factoryWaiting_.name != name)
                return;
            projectName_ = found->name;
            projectVersion_ = projectLatest_ = factoryWaiting_.version;
            projectPreset_ = factoryWaiting_.preset;
            baseDials_.clear();
            factoryWaiting_ = {};
        }
        restoreProjectBase();                                    // its dials as the base, its presets in the cache
        journal_.note(Journal::Who::host, "the session's project, " + found->name + ", is named again: the factory set has it now");
        refreshPresets(true);
    }

    // EXAMPLES and RANDOM (EditorPort::startAfresh): `files` as a new instance plays Init. They are the whole draft, no
    // project is open, and the dials go to their defaults when they have compiled. A version's dials still on their
    // way are dropped.
    void Processor::startAfresh(const Sources& files, const std::string& what)
    {
        Draft d;
        d.files = tidyFiles(files);
        if (d.files.empty())
            return;
        Kept coming = comingOf(d.files, nullptr);
        uint64_t opens = 0;
        {
            const std::lock_guard<std::mutex> whole(wholeMutex_);
            Assets samples = assetsNow();                        // outside programMutex_, as project() takes it
            const std::lock_guard<std::mutex> lock(programMutex_);
            draft_ = d;
            ++draftRevision_;                                    // the editor shows the new files
            projectName_.clear();
            projectVersion_ = projectLatest_ = 0;
            opens = ++projectOpens_;
            projectPreset_.clear();
            projectFiles_ = d.files;                             // nothing to lose yet, as in a new instance
            projectAssets_ = std::move(samples);                 // the samples stay: the user's, for the next program
            baseDials_.clear();
            midiOpened_.reset();
            coming_ = std::move(coming);                         // a session saved from now on plays them
            coming_.opens = opens;
            unplayed_ = { true, 0, {} };
        }
        projectDials_.clear();
        dialsRequest_ = 0;
        setGuiPages({});
        syncChatOwner(ChatAgent::OwnerChange::open);             // no project: this instance's chats
        chat_.clearChecks();
        const uint64_t id = compiler_.request(d.files, false, [this](uint64_t asked) {   // compiled, whatever changed
            defaultsRequest_ = asked;
            bring();
        });
        comesWith(id, opens);
        userRun_.store(id);
        journal_.dialsNote(Journal::Who::user,
                           "started afresh from " + what + " (its files only, every dial at its default)");
        refreshPresets(true);
    }

    bool Processor::saveVersion(const std::string& name, SavedVersion& saved, std::string& why)
    {
        return saveVersionAs(name, {}, Journal::Who::user, saved, why);
    }

    bool Processor::saveVersionAs(const std::string& name, const std::string& lead, std::optional<Journal::Who> who,
                                  SavedVersion& saved, std::string& why)
    {
        SaveJob job = takeSave(name, lead, who);
        if (job.copy)
            return saveCopy(job.copyFrom, job.copyAs, job.files, job.active, job.dials, job.answers, job.midi.mappings,
                            job.samples, lead, who, job.opens, saved, why);
        runSave(job);
        return landSave(job, saved, why);
    }

    // What a save of `name` keeps, taken on the message thread as it is asked for: the draft, the dials, the answers,
    // the MIDI map and the samples (as they are now), and the project open with its version.
    Processor::SaveJob Processor::takeSave(const std::string& name, const std::string& lead, std::optional<Journal::Who> who)
    {
        abSessionLoaded();                                       // a state loaded since: no dials wait from before it
        SaveJob job;
        job.name = name;
        job.lead = lead;
        job.who = who;
        {
            const std::lock_guard<std::mutex> whole(wholeMutex_);    // (all of one state, one loading on another thread)
            // MIDI learn's mappings; those a version with none left as they were (opening it) are no change of their own.
            job.midi = projectstore::VersionMidi{ learn_.mappings() };
            job.samples = assetsNow();
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                job.files = draft_.files;
                job.active = draft_.active;
                job.open = projectName_;
                job.openVersion = projectVersion_;
                job.opens = projectOpens_;
                job.knownId = projectId_;
                job.knownIdName = projectIdName_;
                job.midi.inherited = midiOpened_ && *midiOpened_ == job.midi.mappings
                                  && projectstore::sameName(projectstore::tidyName(name), projectName_);
            }
            job.dials = dialsDue(job.files);
        }
        // The self-test's answers for its netlists (fminus/Circuits.h), kept with the version.
        for (auto& [key, text] : circuits::answers().of(circuits::keysOf(job.files)))
            job.answers.push_back({ std::move(key), std::move(text) });
        // A factory project is never written: its name, or a new project's while one is open, saves the user's own copy.
        if (isFactoryName(name) || (isFactoryName(job.open) && !projectstore::exists(name)))
        {
            job.copy = true;
            job.copyFrom = isFactoryName(name) ? name : job.open;
            job.copyAs = isFactoryName(name) ? std::string() : name;
        }
        return job;
    }

    // The store's part: the project's file read, the version added, the file written (any thread; the store keeps one
    // writer at a time). Then the project saved's id as the chats' owner (chatOwnerNow) when the one known is not its
    // (a version added to another project, a new project, one from before ids): its file read here, never at landing.
    void Processor::runSave(SaveJob& job)
    {
        // An exception (fminus/Failure.h; the saver's thread, or a caller's) fails the save in words, as the store's own
        // refusals do; once the version is written, it only leaves the chats' owner to be looked up again at landing.
        try
        {
            failure::at("save");
            job.result = projectstore::saveVersion(job.name, job.files, job.active, job.dials, job.answers, job.midi,
                                                   job.samples.get(), &job.why, job.lead);
        }
        catch (...)
        {
            job.result.reset();
            try
            {
                job.why = failure::sentence("saving the project");
            }
            catch (...)
            {
                job.why.clear();
            }
            return;
        }
        if (!job.result)
            return;
        try
        {
            const std::string tidy = projectstore::tidyName(job.name);
            if (job.result->id.empty() || job.result->id != job.knownId || !projectstore::sameName(tidy, job.knownIdName))
                job.ownerId = projectstore::idOf(tidy);
        }
        catch (...)
        {
            job.ownerId.clear();
        }
    }

    // The message thread's part once the file is written: the journal's note, and the project open made the one saved,
    // unless another project or version was opened since the save was taken (the version is saved all the same).
    bool Processor::landSave(SaveJob& job, SavedVersion& saved, std::string& why)
    {
        if (!job.result)
        {
            why = job.why;
            return false;
        }
        const projectstore::Saved& r = *job.result;
        const std::string tidy = projectstore::tidyName(job.name);
        saved = { r.number, r.unchanged, r.created, tidy, false, r.dropped, r.droppedFrom, r.droppedTo };
        if (!r.unchanged && job.who)
            journal_.note(*job.who, "saved version " + std::to_string(r.number) + " of \"" + tidy + "\"");
        std::unique_lock<std::mutex> lock(programMutex_);
        if (projectOpens_ != job.opens || projectName_ != job.open || projectVersion_ != job.openVersion)
            return true;                                         // another (or the same again) opened meanwhile: it stays open
        const std::vector<projectstore::Dial>& dials = job.dials;
        // The preset applied stays named while the dials are still its.
        if (!projectstore::sameName(tidy, projectName_) || offBase(dials))
            projectPreset_.clear();
        // The project's id as the save left its file: runSave's when the one known was not it (another project, a new
        // file made where the project open's was deleted or renamed away since it was opened), so chatOwnerNow reads
        // no file here; else one that moved since the save was taken is looked up again (chatOwnerNow).
        if (!job.ownerId.empty())
        {
            projectId_ = job.ownerId;
            projectIdName_ = tidy;
        }
        else if (r.id.empty() || r.id != projectId_ || !projectstore::sameName(tidy, projectIdName_))
            projectIdName_.clear();
        projectName_ = tidy;
        projectVersion_ = r.number;
        projectLatest_ = r.number;
        projectFiles_ = job.files;
        projectAssets_ = job.samples;
        baseDials_ = dials;
        presetsStale_.store(true);                               // the next poll reads its presets (refreshPresets)
        if (!r.unchanged)
            midiOpened_.reset();                                 // the version saved has these mappings
        const ChatAgent::OwnerChange how = savedChat();
        lock.unlock();
        syncChatOwner(how, job.opens);                           // the conversation goes on with what it made
        return true;
    }

    // ---- a save off the message thread (EditorPort::startSave) --------------------------------------------------------
    bool Processor::startSave(const std::string& name, std::string& why)
    {
        if (projectstore::tidyName(name).empty())
        {
            why = "a project needs a name";
            return false;
        }
        if (saveState_.busy)
        {
            saveAgain_ = name;                                   // once the one in flight ends: what the editor has then
            return true;
        }
        SaveJob job = takeSave(name, {}, Journal::Who::user);
        saveState_.name = projectstore::tidyName(name);
        if (job.copy)
        {
            // A factory project's copy: its one version, at once (the store's copy of what is compiled in).
            SavedVersion saved;
            std::string whyNot;
            const bool ok = saveCopy(job.copyFrom, job.copyAs, job.files, job.active, job.dials, job.answers, job.midi.mappings,
                                     job.samples, {}, job.who, job.opens, saved, whyNot);
            endSave(ok, saved, whyNot);
            return true;
        }
        saveState_.busy = true;
        saveJob_ = std::make_unique<SaveJob>(std::move(job));
        saverDone_.store(false);
        saver_ = std::thread([this, j = saveJob_.get()] {
            {
                std::unique_lock<std::mutex> lock(saveGateMutex_);
                saveGateOpen_.wait(lock, [this] { return !saveGateShut_; });
            }
            runSave(*j);
            saverDone_.store(true, std::memory_order_release);
        });
        return true;
    }

    SaveState Processor::saving() const { return saveState_; }

    void Processor::endSave(bool ok, const SavedVersion& saved, const std::string& why)
    {
        saveState_.busy = false;
        saveState_.ok = ok;
        saveState_.saved = saved;
        saveState_.why = why;
        if (ok && !saved.name.empty())
            saveState_.name = saved.name;
        ++saveState_.done;
    }

    // poll()'s: a save whose file is written lands (landSave), and one asked for meanwhile starts.
    void Processor::pollSave()
    {
        if (!saveState_.busy || !saverDone_.load(std::memory_order_acquire))
            return;
        saver_.join();
        const std::unique_ptr<SaveJob> job = std::move(saveJob_);
        SavedVersion saved;
        std::string why;
        const bool ok = landSave(*job, saved, why);
        endSave(ok, saved, why);
        if (const std::optional<std::string> again = std::exchange(saveAgain_, std::nullopt))
        {
            std::string whyNot;
            if (!startSave(*again, whyNot))
                endSave(false, {}, whyNot);
        }
    }

    // The destructor's (the message thread's, every member still there): the save in flight writes its file and lands as
    // poll() would land it, then the one asked for meanwhile saves, whole, with what the editor has now: the user asked
    // for both.
    void Processor::finishSave()
    {
        if (!saver_.joinable())
            return;
        setSaveGate(false);
        saver_.join();
        const std::unique_ptr<SaveJob> job = std::move(saveJob_);
        SavedVersion saved;
        std::string why;
        if (job != nullptr)
            (void)landSave(*job, saved, why);
        if (const std::optional<std::string> again = std::exchange(saveAgain_, std::nullopt))
            (void)saveVersionAs(*again, {}, Journal::Who::user, saved, why);
        saveState_.busy = false;
    }

    void Processor::setSaveGate(bool shut)
    {
        {
            const std::lock_guard<std::mutex> lock(saveGateMutex_);
            saveGateShut_ = shut;
        }
        saveGateOpen_.notify_all();
    }

    // The user's own copy of the factory project `from` (Factory.h): a new project named `as` (else the factory one's
    // own name), or "<name> 2", ... when one has it (projectstore::add), of one version, the editor's files and dials,
    // its note saying whose copy it is, with the factory project's presets and info. It is then the project open.
    bool Processor::saveCopy(const std::string& from, const std::string& as, const Sources& files, int active,
                             const std::vector<projectstore::Dial>& dials, const std::vector<projectstore::Answer>& answers,
                             const std::vector<midilearn::Mapping>& midi, const Assets& samples, const std::string& lead,
                             std::optional<Journal::Who> who, uint64_t opens, SavedVersion& saved, std::string& why)
    {
        if (files.empty())
        {
            why = "there is no program to save";
            return false;
        }
        const std::optional<projectstore::Project> origin = projectstore::load(from, &why);
        if (!origin)
            return false;
        projectstore::Project p;
        p.name = as.empty() ? ownName(origin->name) : projectstore::tidyName(as);
        if (p.name.empty())
        {
            why = "a project needs a name";
            return false;
        }
        projectstore::Version v;
        v.number = 1;
        v.savedMs = juce::Time::currentTimeMillis();
        v.midi = midilearn::tidy(midi);
        v.samples = projectstore::refsOf(samples.get());
        const std::string changed = projectstore::describeChange(&origin->latest(), files, dials, &v.midi, &v.samples);
        v.note = "a copy of the factory's \"" + ownName(origin->name) + "\"" + (changed == "the tab shown" ? "" : ", " + changed);
        if (const std::string l = projectstore::noteLead(lead); !l.empty())
            v.note = l + " (" + v.note + ")";
        v.files = files;
        v.active = active;
        v.dials = dials;
        v.circuits = answers;
        if (v.circuits.size() > projectstore::kMaxAnswers)
            v.circuits.resize(projectstore::kMaxAnswers);
        p.versions.push_back(std::move(v));
        p.presets = origin->presets;
        p.info = origin->info;
        if (samples != nullptr)                          // the copy's own sample files, as saveVersion keeps them
            for (const std::shared_ptr<const assets::Asset>& a : samples->items)
                if (std::none_of(p.samples.begin(), p.samples.end(), [&](const projectstore::SampleFile& f) { return f.hash == a->hash(); }))
                    p.samples.push_back({ a->hash(), a->bytes() });
        if (const std::string refused = projectstore::samplesRefusal(p); !refused.empty())
        {
            why = refused;
            return false;
        }
        const std::optional<std::string> added = projectstore::add(std::move(p), &why);
        if (!added)
            return false;
        saved = { 1, false, true, *added, true, 0, 0, 0 };
        if (who)
            journal_.note(*who, "saved \"" + *added + "\", a copy of the factory project \"" + ownName(origin->name)
                                    + "\" (its presets with it)");
        std::unique_lock<std::mutex> lock(programMutex_);
        if (projectOpens_ != opens)
            return true;                                         // a state loaded meanwhile: its project stays open
        projectName_ = *added;
        projectIdName_.clear();                                  // its new id is looked up (chatOwnerNow)
        projectVersion_ = projectLatest_ = 1;
        projectFiles_ = files;
        projectAssets_ = samples;
        midiOpened_.reset();                                     // the copy saved has these mappings
        // The preset applied stays named while the dials are still its: the copy has it too.
        if (offBase(dials))
            projectPreset_.clear();
        baseDials_ = dials;
        presetsStale_.store(true);
        const ChatAgent::OwnerChange how = savedChat();
        lock.unlock();
        syncChatOwner(how, opens);                               // the conversation goes on with the copy it made
        return true;
    }

    // A project deleted, its chats on this Mac with it (the Projects card says so); while it was open, this instance's
    // chats show after it.
    bool Processor::deleteProject(const std::string& name, std::string& why)
    {
        const std::optional<projectstore::Project> p = projectstore::load(name);
        const std::string id = p ? p->id : std::string();
        if (!projectstore::remove(name, &why))
            return false;
        bool open = false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            open = projectstore::sameName(projectName_, name);
            if (open)
            {
                projectName_.clear();
                projectVersion_ = projectLatest_ = 0;
                ++projectOpens_;
                projectPreset_.clear();
                baseDials_.clear();
            }
        }
        presetsStale_.store(true);
        if (open)
            syncChatOwner(ChatAgent::OwnerChange::open);
        // Its chats, unless another project's file still holds its id (a copy made in the Finder).
        if (projectstore::validProjectId(id) && projectstore::nameOfId(id).empty())
            chatstore::removeOwner(id);
        return true;
    }

    bool Processor::deleteVersion(const std::string& name, int version, std::string& why)
    {
        if (!projectstore::removeVersion(name, version, &why))
            return false;
        const std::lock_guard<std::mutex> lock(programMutex_);
        if (projectstore::sameName(projectName_, name) && projectVersion_ == version)
            projectVersion_ = 0;                                 // the files stay, as a version no more kept
        return true;
    }

    bool Processor::savePreset(const std::string& preset, std::string& why)
    {
        return savePresetAs(preset, Journal::Who::user, why);
    }

    bool Processor::savePresetAs(const std::string& preset, std::optional<Journal::Who> who, std::string& why)
    {
        abSessionLoaded();
        std::string project;
        int version = 0;
        uint64_t opens = 0;
        std::vector<projectstore::Dial> dials;
        {
            const std::lock_guard<std::mutex> whole(wholeMutex_);    // as takeSave takes them
            Sources files;
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                project = projectName_;
                version = projectVersion_;
                files = draft_.files;
                opens = projectOpens_;
            }
            dials = dialsDue(files);
        }
        if (project.empty())
        {
            why = "save the project first: a preset is kept in its project";
            return false;
        }
        if (isFactoryName(project))
        {
            why = "\"" + ownName(project) + "\" is a factory project, whose presets stay as they are: save the project first "
                  "(your own copy, its presets with it), then the preset";
            return false;
        }
        if (!projectstore::exists(project))
        {
            why = "\"" + project + "\" is not on " + kThisMachine + " any more: save it again first";
            return false;
        }
        if (!projectstore::savePreset(project, preset, dials, version, &why))
            return false;
        if (who)
            journal_.note(*who, "saved preset \"" + projectstore::tidyName(preset) + "\"");
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (projectOpens_ == opens)                          // (else a state loaded meanwhile: its project's own stand)
            {
                projectPreset_ = projectstore::tidyName(preset);
                baseDials_ = dials;
            }
        }
        refreshPresets(true);
        return true;
    }

    bool Processor::applyPreset(const std::string& project, const std::string& preset, std::string& why)
    {
        return applyPresetAs(project, preset, Journal::Who::user, why);
    }

    bool Processor::applyPresetAs(const std::string& project, const std::string& preset, std::optional<Journal::Who> who,
                                  std::string& why)
    {
        const std::optional<projectstore::Project> p = projectstore::load(project, &why);
        if (!p)
            return false;
        const projectstore::Preset* pr = p->preset(preset);
        if (pr == nullptr)
        {
            why = "\"" + p->name + "\" has no preset named \"" + preset + "\"";
            return false;
        }
        const uint64_t loads = loads_.load();
        abSessionLoaded();                                       // a state loaded since: no compile of before it is on
        bool open = false;                                       // its way for these dials to wait for
        uint64_t opens = 0;
        Controls cs;
        std::array<std::vector<std::string>, kMaxControls> options;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            opens = projectOpens_;
            open = projectstore::sameName(projectName_, p->name);
            cs = controls_;
            options = panel_.options;
        }
        if (!open)
        {
            // Its project's latest version, the preset's dials over the version's once it compiled.
            if (!openVersion(*p, p->latest(), why, ChatAgent::OwnerChange::open, pr))
                return false;
        }
        else if (dialsRequest_ != 0)
        {
            projectDials_ = overlay(projectDials_, pr->dials);   // a compile on its way: after it
            comesAt(projectDials_);
        }
        else
        {
            setDialsByName(cs, options, pr->dials, loads);
            abPreset(pr->dials);                                 // an A/B's as well: what plays next takes its own
        }
        syncOwnDials();                                          // the preset's dials: its line says so
        if (who)
            journal_.dialsNote(*who, "applied preset \"" + pr->name + "\" of \"" + p->name + "\"");
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (open && projectOpens_ == opens)                  // (else openVersion's part, or a state loaded meanwhile)
            {
                projectPreset_ = pr->name;
                baseDials_ = overlay(baseDials_, pr->dials);
                if (unplayed_.on)
                    unplayed_.dials = overlay(unplayed_.dials, pr->dials);
            }
        }
        refreshPresets(true);
        return true;
    }

    bool Processor::setPresetCategory(const std::string& project, const std::string& preset, const std::string& category,
                                      std::string& why)
    {
        if (!projectstore::setPresetCategory(project, preset, category, &why))
            return false;
        refreshPresets(true);
        return true;
    }

    // ---- the presets in turn (EditorPort::presetCycle; the host's programs; MIDI's program change) -------------------
    // The preset applied (by name, in `list`), else the first whose dials (at least one the program has) are all where
    // the dials are; -1: none. Any thread: the dials' values are atomics, the rest under programMutex_.
    int Processor::currentPreset(const std::vector<projectstore::PresetSummary>& list, bool& applied) const
    {
        applied = false;
        Controls cs;
        std::array<std::vector<std::string>, kMaxControls> options;
        std::string preset;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            preset = projectPreset_;
            if (preset.empty())
            {
                cs = controls_;
                options = panel_.options;
            }
        }
        if (!preset.empty())
        {
            for (std::size_t i = 0; i < list.size(); ++i)
                if (projectstore::sameName(list[i].name, preset))
                {
                    applied = true;
                    return static_cast<int>(i);
                }
            return -1;                                           // deleted since: none, not another that matches
        }
        for (std::size_t i = 0; i < list.size(); ++i)
            if (const auto [found, all] = dialsAgainst(cs, options, list[i].dials); found > 0 && all)
                return static_cast<int>(i);
        return -1;
    }

    // The project open's presets from the store's cache (never a file read whole: one it lacks goes to the Reader, and
    // the next read has it), when `force` or after kPresetsPollMs; and the program the host is told.
    void Processor::refreshPresets(bool force)
    {
        std::string project;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            project = projectName_;
        }
        const double now = juce::Time::getMillisecondCounterHiRes();
        bool read = false;
        {
            const std::lock_guard<std::mutex> lock(presetsMutex_);
            read = force || presetsStale_.exchange(false) || heldProject_ != project || now - heldAt_ >= kPresetsPollMs
                || reader_->revision() != heldRead_;
            if (read)
            {
                heldAt_ = now;
                heldRead_ = reader_->revision();
            }
        }
        if (read)
        {
            std::vector<projectstore::PresetSummary> list;
            if (!project.empty())
            {
                std::vector<std::string> unread;
                if (auto ps = projectstore::presetsCached(project, unread))
                    list = std::move(*ps);
                if (!unread.empty())
                    reader_->request(unread);
            }
            uint64_t names = 1469598103934665603ull;             // FNV-1a over the project's and the presets' names
            const auto mix = [&names](const std::string& t) {
                for (const char ch : t)
                    names = (names ^ static_cast<unsigned char>(ch)) * 1099511628211ull;
                names = (names ^ 0xffu) * 1099511628211ull;
            };
            mix(project);
            for (const projectstore::PresetSummary& pr : list)
                mix(pr.name);
            const std::lock_guard<std::mutex> lock(presetsMutex_);
            heldProject_ = project;
            heldPresets_ = std::move(list);
            heldNames_ = names;
        }
        std::vector<projectstore::PresetSummary> list;
        std::string held;
        {
            const std::lock_guard<std::mutex> lock(presetsMutex_);
            list = heldPresets_;
            held = heldProject_;
        }
        bool applied = false;
        const int at = currentPreset(list, applied);
        const int count = programCount();
        // None applied or matched: the "-" past the presets in the VST3 (its 128th at most), the first elsewhere.
        const int none = wrapperType == wrapperType_VST3 ? std::min(static_cast<int>(list.size()), count - 1) : 0;
        const std::lock_guard<std::mutex> lock(presetsMutex_);
        if (at >= 0 && at < count)
        {
            hostCurrent_.store(at);
            hostFor_ = held;
        }
        else if (list.empty() || hostFor_ != held)
        {
            // Another project's number names another preset here: a VST3 host told it would take it for the one
            // playing and never apply that preset when chosen (JUCE sets a program only when it is not the current).
            hostCurrent_.store(none);
            hostFor_ = list.empty() ? std::string() : held;
        }
        // else kept: the dials match none, in the project it was set in
    }

    PresetCycle Processor::presetCycle() const
    {
        PresetCycle out;
        std::vector<projectstore::PresetSummary> list;
        {
            const std::lock_guard<std::mutex> lock(presetsMutex_);
            out.project = heldProject_;
            list = heldPresets_;
        }
        if (out.project.empty())
            return out;
        for (const projectstore::PresetSummary& pr : list)
            out.presets.push_back({ pr.name, {}, pr.from, pr.category });
        out.current = currentPreset(list, out.applied);
        if (out.applied)
        {
            Controls cs;
            std::array<std::vector<std::string>, kMaxControls> options;
            std::vector<projectstore::Dial> base;
            std::optional<bool> own;                             // as project() says it
            {
                const std::lock_guard<std::mutex> lock(programMutex_);
                cs = controls_;
                options = panel_.options;
                base = baseDials_;
                if (unplayed_.on)
                    own = offBase(unplayed_.dials);
            }
            out.edited = dialsRequest_ == 0 && (own ? *own : !dialsAgainst(cs, options, base).second);
        }
        return out;
    }

    bool Processor::stepPreset(int step, std::string& why)
    {
        refreshPresets(false);
        const PresetCycle c = presetCycle();
        if (c.project.empty())
        {
            why = "open a project first: the arrows step through its presets";
            return false;
        }
        const int n = static_cast<int>(c.presets.size());
        if (n == 0)
        {
            why = "\"" + ownName(c.project) + "\" has no presets yet";
            return false;
        }
        const int at = c.current < 0 ? (step >= 0 ? 0 : n - 1) : ((c.current + step) % n + n) % n;
        return applyPreset(c.project, c.presets[static_cast<std::size_t>(at)].name, why);
    }

    // A program by number (the host's list, MIDI's program change): the project open's preset at that index.
    bool Processor::choosePreset(int index, const char* who)
    {
        refreshPresets(false);
        std::string project, name;
        {
            const std::lock_guard<std::mutex> lock(presetsMutex_);
            if (index < 0 || index >= static_cast<int>(heldPresets_.size()) || heldProject_.empty())
                return false;
            project = heldProject_;
            name = heldPresets_[static_cast<std::size_t>(index)].name;
        }
        std::string why;
        if (!applyPresetAs(project, name, Journal::Who::host, why))
        {
            journal_.note(Journal::Who::host, std::string(who) + " chose preset " + std::to_string(index + 1) + ", not applied: " + why);
            return false;
        }
        return true;
    }

    // The host's list: the project open's presets. A VST3 host reads how many when the plugin is made and never again
    // (JUCE's program parameter), so it is told kVst3Programs, those past the presets named "-".
    int Processor::programCount() const
    {
        if (wrapperType == wrapperType_VST3)
            return kVst3Programs;
        const std::lock_guard<std::mutex> lock(presetsMutex_);
        return std::max(1, static_cast<int>(heldPresets_.size()));
    }

    bool Processor::deletePreset(const std::string& project, const std::string& preset, std::string& why)
    {
        if (!projectstore::removePreset(project, preset, &why))
            return false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            if (projectstore::sameName(projectName_, project) && projectstore::sameName(projectPreset_, preset))
                projectPreset_.clear();
        }
        refreshPresets(true);
        return true;
    }

    ProjectInfo Processor::projectInfo(const std::string& project) const
    {
        ProjectInfo out;
        if (const std::optional<projectstore::Project> p = projectstore::load(project))
            out = { p->info.description, p->info.author, p->info.category, p->info.tags, p->info.genres };
        return out;
    }

    bool Processor::setProjectInfo(const std::string& project, const ProjectInfo& info, std::string& why)
    {
        return projectstore::setInfo(project, { info.description, info.author, info.category, info.tags, info.genres }, &why);
    }

    bool Processor::setProjectCategory(const std::string& project, const std::string& category, std::string& why)
    {
        return projectstore::setCategory(project, category, &why);
    }

    static_assert(static_cast<int>(ProjectOrder::name) == static_cast<int>(projectstore::Order::name)
                  && static_cast<int>(ProjectOrder::saved) == static_cast<int>(projectstore::Order::saved)
                  && static_cast<int>(ProjectOrder::created) == static_cast<int>(projectstore::Order::created)
                  && static_cast<int>(ProjectOrder::size) == static_cast<int>(projectstore::Order::size),
                  "EditorPort's ProjectOrder mirrors ProjectStore's Order");

    ProjectsView Processor::projectsView() const
    {
        const projectstore::View v = projectstore::view();
        return { v.favourites, v.folded, v.search, v.tag, static_cast<ProjectOrder>(v.order), v.reversed };
    }

    bool Processor::setProjectsView(const ProjectsView& view, std::string& why)
    {
        return projectstore::setView({ view.favourites, view.folded, view.search, view.tag,
                                       static_cast<projectstore::Order>(view.order), view.reversed },
                                     &why);
    }

    bool Processor::exportProject(const std::string& project, bool package, bool allVersions, const std::string& path,
                                  Exported& out, std::string& why)
    {
        const std::optional<projectstore::Project> p = projectstore::load(project, &why);
        if (!p)
            return false;
        const juce::File to(juceText(path));
        if (!juce::File::isAbsolutePath(to.getFullPathName()))
        {
            why = "the file needs a full path";
            return false;
        }
        projectexport::Result r;
        projectstore::Project q = *p;
        q.name = ownName(q.name);                                // a factory project's: its own name
        if (!(package ? projectexport::writePackage(q, allVersions, to, r, &why) : projectexport::writeSource(q, allVersions, to, r, &why)))
            return false;
        out.bytes = r.bytes;
        out.raw = r.raw;
        out.versions = r.versions;
        out.method = !package ? "zip" : r.method == projectexport::Method::xz ? "xz" : r.method == projectexport::Method::zlib ? "zlib" : "stored";
        return true;
    }

    bool Processor::importProject(const std::string& path, std::string& name, std::string& why)
    {
        Imported in;
        if (!importProjects(path, in, why))
            return false;
        name = in.names.back();
        return true;
    }

    // Each project the file brings (a bundle's every one: ProjectExport.h's readAll) added as a new project; one refused
    // (the other kind's, damaged) leaves the others. False, with why, when none came in.
    bool Processor::importProjects(const std::string& path, Imported& out, std::string& why)
    {
        out = {};
        std::string firstWhy;
        const auto take = [&](projectexport::Item& item) {
            std::string whyNot = item.why;
            if (item.project)
                if (const std::optional<std::string> added = projectstore::add(std::move(*item.project), &whyNot))
                {
                    out.names.push_back(*added);
                    if (!item.held.empty())
                        out.held.push_back(*added + ": " + item.held);
                    return;
                }
            if (firstWhy.empty())
                firstWhy = whyNot;
            out.refused.push_back(item.name + ": " + whyNot);
        };
        if (!projectexport::readAll(juce::File(juceText(path)), take, &why))
            return false;
        if (out.names.empty())
        {
            why = out.refused.size() == 1 ? firstWhy
                                          : "none of its " + std::to_string(out.refused.size()) + " projects came in (" + out.refused.front() + ")";
            return false;
        }
        return true;
    }

    // Where FunkGui's save chooser starts (the Documents folder: HostServicesJuce, SoftEditorHost), so the free name the
    // editor suggests is free where the chooser looks; a probe's sandbox's exports/ under CTest, never the user's folder.
    std::string Processor::exportFolder() const
    {
        const std::string sandbox = std::string(product::kEnvPrefix) + "PREFS_DIR";
        if (const char* dir = std::getenv(sandbox.c_str()); dir != nullptr && *dir != '\0')
        {
            const juce::File exports = juce::File(juceText(dir)).getChildFile("exports");
            (void)exports.createDirectory();
            return exports.getFullPathName().toStdString();
        }
        return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getFullPathName().toStdString();
    }

    // ---- ChatHost (the agent's thread) -----------------------------------------------------------------------------------
    Draft Processor::chatDraft() const
    {
        const std::lock_guard<std::mutex> lock(programMutex_);
        return draft_;
    }

    void Processor::chatSetDraft(const Draft& draft, const Draft& read)
    {
        if (draft.files.empty())
            return;
        const std::string shown = draft.active >= 0 && draft.active < static_cast<int>(draft.files.size())
                                      ? draft.files[static_cast<std::size_t>(draft.active)].name
                                      : std::string();
        Draft before, d;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            // Each file of the tool's draft comes from the file of its name in what it read, else (a rename) from the one
            // in its place there whose name it no longer has. One whose text the tool left takes its text now (typing
            // since the read), and goes if the user closed or renamed it since; a file the user added since stays.
            Sources files;
            for (std::size_t i = 0; i < draft.files.size(); ++i)
            {
                SourceFile f = draft.files[i];
                const SourceFile* from = findFile(read.files, f.name);
                if (from == nullptr && i < read.files.size() && findFile(draft.files, read.files[i].name) == nullptr)
                    from = &read.files[i];
                if (from != nullptr && from->text == f.text)
                {
                    const SourceFile* now = findFile(draft_.files, from->name);
                    if (now == nullptr)
                        continue;
                    f.text = now->text;
                }
                files.push_back(std::move(f));
            }
            for (const SourceFile& f : draft_.files)
                if (findFile(read.files, f.name) == nullptr && findFile(files, f.name) == nullptr)
                    files.push_back(f);
            d.files = tidyFiles(std::move(files));
            if (d.files.empty())
                return;
            const auto at = std::find_if(d.files.begin(), d.files.end(), [&](const SourceFile& f) { return f.name == shown; });
            d.active = at != d.files.end() ? static_cast<int>(at - d.files.begin())
                                           : std::clamp(draft.active, 0, static_cast<int>(d.files.size()) - 1);
            before = std::exchange(draft_, d);
            ++draftRevision_;                                    // the editor merges it into its tabs
        }
        if (!chat_.mcpWorking())                                 // the plugin's own chat (Claude Desktop knows its own)
            journalDraft(before, d, Journal::Who::chat);
    }

    bool Processor::chatSetDraftIf(const Draft& draft, const Sources& read)
    {
        if (read.empty())
            return false;
        for (const SourceFile& r : read)
            if (findFile(draft.files, r.name) == nullptr)
                return false;
        Draft before, d;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            for (const SourceFile& r : read)
                if (const SourceFile* now = findFile(draft_.files, r.name); now == nullptr || now->text != r.text)
                    return false;                        // a gesture or typing synced meanwhile: never overwritten
            // Only these files' texts are written (and the tab shown), all in one change: the others stay as they are
            // now, whatever the user typed in them since the tool read the draft.
            d = draft_;
            for (SourceFile& f : d.files)
                if (findFile(read, f.name) != nullptr)
                    f.text = findFile(draft.files, f.name)->text;
            const auto shown = draft.active >= 0 && draft.active < static_cast<int>(draft.files.size())
                                   ? std::find_if(d.files.begin(), d.files.end(), [&](const SourceFile& f) {
                                         return f.name == draft.files[static_cast<std::size_t>(draft.active)].name;
                                     })
                                   : d.files.end();
            if (shown != d.files.end())
                d.active = static_cast<int>(shown - d.files.begin());
            before = std::exchange(draft_, d);
            ++draftRevision_;                            // the editor merges it into its tabs
        }
        if (!chat_.mcpWorking())
            journalDraft(before, d, Journal::Who::chat);
        return true;
    }

    std::string Processor::chatSchematicPins(const std::string& file) const { return schematicPins(file); }

    CompileStatus Processor::chatRun(const Sources& files)
    {
        bool listening = false;
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            listening = abKept_.on;
        }
        const CompileStatus s = compiler_.answer(compiler_.request(files, panelEdits()));
        // A run that ends the user's A/B plays with the dials Close puts back, which poll() writes to the host once it takes
        // it (abOver): the run's result, its checks and the next tool read them from there, so after that (asked as
        // chatProjects asks for an open's).
        for (int k = 0; k < 5 && listening && s.request != 0 && s.ok && !chat_.stopping(); ++k)
        {
            bool taken = false;
            if (!onMessageThread([&] { taken = program() == s.program; }) || taken)
                break;
        }
        if (!chat_.mcpWorking() && s.request != 0)               // (0: a state the host loaded took its place)
        {
            if (s.stopped)
                chatStopJournaled_.store(s.stoppedProgram);     // said with the run: poll() says it no more
            if (s.ok && !s.panelOnly)
                journal_.dialsNote(Journal::Who::chat, runWords(s));
            else
                journal_.runNote(Journal::Who::chat, runWords(s));
        }
        return s;
    }

    CompileStatus Processor::chatLastStatus() const { return compiler_.status(); }

    Sources Processor::chatRunning() const
    {
        const CompileStatus s = compiler_.status();
        if (s.ok)
            return s.sources;                                    // poll() may not have taken it yet
        const std::lock_guard<std::mutex> lock(programMutex_);
        return running_;
    }

    Sources Processor::chatPlaying(Assets& samples, CircuitPins* pins) const
    {
        const CompileStatus s = compiler_.status();
        if (s.ok)
        {
            samples = s.assets;
            if (pins != nullptr)
                *pins = s.circuits;
            return s.sources;                                    // as chatRunning
        }
        const std::lock_guard<std::mutex> lock(programMutex_);
        samples = runningAssets_;
        if (pins != nullptr)
            *pins = runningPins_;
        return running_;
    }

    bool Processor::changesProgram(const CompileStatus& s) const
    {
        return !running_.empty() && (!cir::sameProgram(running_, s.sources) || runningSamples_ != s.samples);
    }

    Sources Processor::chatPrevious(Assets& samples) const
    {
        const CompileStatus s = compiler_.status();
        const std::lock_guard<std::mutex> lock(programMutex_);
        // poll() has not taken the newest yet: it comes after this (a panel's edit of a program it has not: its
        // compile).
        if (s.ok && !(s.panelOnly && s.program == program_) && changesProgram(s))
        {
            samples = runningAssets_;
            return running_;
        }
        samples = previousAssets_;
        return previous_;
    }

    Controls Processor::chatDials() const
    {
        const CompileStatus s = compiler_.status();
        if (s.ok)
            return s.controls;
        const std::lock_guard<std::mutex> lock(programMutex_);
        return controls_;
    }

    float Processor::chatDialValue(int slot) const
    {
        if (slot < 0 || slot >= kMaxControls)
            return 0.0f;
        const auto i = static_cast<std::size_t>(slot);
        // One status for the control and its carry (chatDials' rule: a failed compile's are the program's that plays).
        const CompileStatus s = compiler_.status();
        Control c;
        if (s.ok)
            c = s.controls[i];
        else
        {
            const std::lock_guard<std::mutex> lock(programMutex_);
            c = controls_[i];
        }
        {
            // A value Claude set that poll() has not applied yet is the dial's now: a measurement right after set_dial
            // renders it (as the parameter will hold it: through its range and steps).
            const std::lock_guard<std::mutex> lock(dialMutex_);
            for (auto it = pendingDials_.rbegin(); it != pendingDials_.rend(); ++it)
                if (it->first == slot)
                    return plainOf(c, normOf(c, it->second));
        }
        // Whose controls the value is in, then the value, as readParameters reads them (apply() stores the meaning after
        // its writes): under the old meaning the value is the one the carry was made from or the one apply() wrote, and
        // under the new one it is the written one.
        const uint64_t meaning = meaningProgram_.load(std::memory_order_acquire);
        const float norm = normNow(i);
        // A program compiled whose carry poll() has not written yet: the value it plays (Engine.h, "The dials' carry").
        if (s.ok && meaning != s.program && meaning == s.carry.from && (s.carry.slots & slotBit(slot)) != 0
            && std::clamp(norm, 0.0f, 1.0f) == s.carry.fromNorm[i])
            return s.carry.plain[i];
        return plainOf(c, norm);
    }

    void Processor::chatSetDial(int slot, float plain)
    {
        if (slot < 0 || slot >= kMaxControls)
            return;
        if (const Control c = control(slot); c.used && !chat_.mcpWorking())
            journal_.dial(Journal::Who::chat, slot, c.name, dialTextOf(slot, normOf(c, chatDialValue(slot))), dialTextOf(slot, normOf(c, plain)));
        const std::lock_guard<std::mutex> lock(dialMutex_);
        pendingDials_.emplace_back(slot, plain);
    }

    capture::Reply Processor::chatCapture(capture::Action action, const capture::Options& options)
    {
        // restart (next): the files that play compiled again first, so that the recording starts on the program's fresh
        // state (Capture.h); the editor's draft and the dials stay as they are.
        if (action == capture::Action::arm && options.restart && options.mode == capture::Mode::next
            && capture_.audio())
        {
            // A run on its way (the editor's, a version's, a preset's) lands first and is what starts afresh: a request
            // now would replace it, or follow it with the files before it (the agent's worker waits, as chatRun does).
            compiler_.wait();
            const Sources running = chatRunning();
            if (running.empty())
            {
                capture::Reply r;
                r.why = "nothing plays yet to start afresh (run_program plays the editor's files)";
                return r;
            }
            capture::Options o = options;
            o.freshFrom = compiler_.request(running, false);
            return capture_.act(action, o);
        }
        return capture_.act(action, options);
    }

    float Processor::chatLoad() const { return engine_.load(); }
    uint32_t Processor::chatAlerts() const { return alerts_.load(); }
}

// JUCE's entry point for every format.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new playground::Processor();
}
