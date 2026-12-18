# FunkGui v0.29.0 in the playgrounds: findings

Phase 0 of the move from FunkGui v0.27.0 to v0.29.0: the pin alone, on the branch `funkgui/0.29`, unmerged until
FunkGui is tagged. This file is for FunkGui's owner and for whoever takes the tag in: what was found, how it was
settled here, and where each workaround is so that it can be removed.

## What was tested

- **FunkGui:** `4195214fdea23a00636704f474797ace1d3a8481`, the head of Snipet/FunkGui#39 (branch
  `claude/cool-galileo-k5bkqe`), version 0.29.0, untagged. Against v0.27.0 (`b7bc1cd`). bgfx and JUCE pins
  unchanged (`cmake/FunkGuiDeps.cmake` adds only SDL3, for `FunkGui::desktop`, which a consumer's configure does not
  fetch).
- **Where, in short:**
  - GitHub's runners (macOS arm64 with Metal, Windows x64 with Direct3D 11 on WARP, Linux x86-64 in an Arch container
    with lavapipe): the suite on all three at the branch; every probe picture of macOS and Windows compared with two
    builds of `main`; the sizes, the build times and the editor's timings; pluginval (the VST3s on all three, the
    Audio Units on macOS) and `auval -strict`; two runs under the debugger (the editor bench, and pluginval on the
    Audio Units).
  - This cloud container (Ubuntu 24.04): the suite at `main` twice and at the branch once, every Linux probe picture
    compared, the build without the GPU layer, the Release sizes and a cold build.
  - Not run by anyone:
    - a DAW session on any platform (the checklist is in the pull request's description, for a person);
    - a real GPU on Windows or Linux (WARP and lavapipe drew every picture there);
    - eight instances in a host (the bench opens eight editors in one process; no host did);
    - two plug-ins in one host;
    - anything under the picture mask (section 1).

    pluginval hit a SIGSEGV at the v0.27.0 baseline in the tools session's Ubuntu container; GitHub's Arch runner did
    not reproduce it, and it is unexplained.

### This container

- **Platform:** Linux x86-64, Ubuntu 24.04, 4 cores, clang 18.1.3 and lld, Xvfb with openbox, Mesa 25.2.8's lavapipe
  (Vulkan), JUCE 8.0.4. Both products (TestingPlayground, the effect; TestingPlaygroundSynth, the instrument): VST3,
  Standalone, the MCP server and its extension, the GUI sandbox's helper, the headless renderer, every probe. The
  editor was driven by FunkGui's `HeadlessHost` (the probes), never `EditorHost` on screen.
- **The proof:** `linux-verify` at `main` twice and at the branch once on the same machine, and every one of the 886
  pictures the probes write compared (section 1).
- **Without the GPU layer** (`FP_WITH_GPU=OFF`, Linux): builds clean; 4 tests fail, and they fail at `main` too, so
  they are not the pin's and are left as they are. No CI builds that configuration, and the probes decide on the
  platform having GPU pictures, not on the build having the GPU layer. Row by row (expected; got at `main`, at the
  branch):
  - `effect:gui.preview` `pointer.pixels_off`: <= 2350.08; 2374, 2374. `pointer.largest`: <= 40; 80, 80. The synth's:
    2395 and 84 at both. POINTER holds the Projects card's preview to view_panel's picture outside the shader cells'
    masks and their placeholders' edge rows; without bgfx the example's 96 x 96 shader is never built, so the two
    paths draw its cell differently by more than the masks allow (read from the probe, not traced).
  - `plugin.sandbox` `shader.declared` and `shader.header_read` (both products): want 1; 0, 0. Both want the report's
    "Shaders: 1 of 1 built"; a build without the GPU layer carries no shaderc, so the sandbox builds no shader.
  - `plugin.sandbox` `shader.placeholder` (both products): >= 43545; 0, 0. It wants FunkGui's striped placeholder in
    the shader's cell; a shader never built draws none there, only the cell's note.
  - `plugin.sandbox` `mcpb.licences` (both products): want 5 at `main`, 7 at the branch; got 1 at `main`, 3 at the
    branch. The row lists bgfx's four licences and the font's (and stb's and nanosvg's at the branch); an extension
    built without the GPU layer has no bgfx licences (`main`: the OFL; the branch: the OFL, stb's and nanosvg's), which
    is right for it: the row assumes the GPU build.
- **Measurements in Ubuntu containers** (this one and the tools session's, apart from GitHub's below):
  - The tools session's machine, both builds back to back, the median of runs 2 to 5:
    - the effect's first editor on lavapipe 261 -> 272 ms, each later editor of eight 67 -> 78 ms;
    - the synth's 258 -> 279 ms and 67 -> 73 ms;
    - the CPU host (`FP_WITH_GPU=OFF`): the effect's first 189 -> 189 ms, later 140 -> 136 ms;
    - memory unchanged (effect 226 / 391 -> 227 / 391 MB with one and eight editors; synth 231 / 414 -> 230 / 413 MB).
  - Sizes, this container, Release with LTO, as built (stripped in brackets):
    - the effect's VST3 `.so` 96,127,880 -> 96,027,536 bytes (81,216,976 -> 81,109,840);
    - its Standalone 96,580,360 -> 96,479,952;
    - the GUI sandbox's helper 6,143,040 -> 6,190,696 (5,389,992 -> 5,432,712);
    - the effect's `.mcpb` 30,279,624 -> 30,311,268.
  - A cold Release build, one run each: here 975 -> 958 s, on the tools session's machine 1,096 -> 1,284 s.
- **This container's own workarounds** (none committed): the proxy refuses GitHub's archive URLs, so FMinus's pinned
  PFFFT (marton78/pffft at `aa16fd3d`) was put in FMinus's deps cache by a git clone of that commit, its marker
  holding FMinus's pinned SHA-256 (the archive `git archive` makes of that commit has exactly that SHA-256, 184,640
  bytes); FMinus's prebuilt Bison needs `libtextstyle.so.0`, which Ubuntu 24.04 lacks, so the system's Bison 3.8.2
  ran in its place; the builds ran as a user of their own, as GitHub's Linux job does.

### GitHub's runners

- **The suite:** green on all three platforms, with no warning from `Source/`, `Tools/` or FunkGui.
  - Build run 50118275174 at `59d9e87`: macOS 176/176 (tests 1,241 s; the first build of v0.29.0's JUCE code on macOS,
    the installer and its FKEYS rows included), Linux 175/175, Windows 170/170 (the first build there too, the
    installer included).
  - Green again at `d6dee01`, the branch's head before this file's last edit.
- **The pictures:** macOS's 903 (Metal pictures included) and Windows' 869 (Direct3D 11 on WARP), each compared with two
  builds of `main` (section 1).
- **Sizes, build time and the editor's timings**, `main` -> the pin (the Measure workflow). Memory is unchanged on
  every platform.
  - **macOS:** both refs were built and run in turn on one runner (paired, run 50161161501).
    - Sizes: the effect's VST3 binary 66,082,832 -> 66,090,144 bytes (+7,312); its bundle 85,339,330 -> 85,350,626
      (+11,296; the shader compiler built on both sides so the bundles compare); the GUI sandbox's helper 4,147,416 ->
      4,219,608; the `.mcpb` +38,223; the installer app +209,305.
    - A cold Release build: 1,333 -> 1,465 s, one run each.
    - The effect's first editor: 205 (179-242) -> 226 (177-285) ms, a paired difference of +26 (-40 to +71). With eight
      editors, the first 256 -> 193 ms and each later 35 -> 32 ms.
    - The synth's first editor 198 -> 180 ms; with eight, the first 242 -> 232 ms and each later 36 -> 38 ms.
    - No slowdown is shown: the paired difference spans zero. An earlier 203 -> 344 ms came from two different
      runners, not from the pin.
  - **Windows (WARP):**
    - Sizes: the effect's VST3 binary 72,545,792 -> 72,941,568 bytes (+0.5 %); the helper 11,169,280 -> 12,241,408
      (+9.6 %); the `.mcpb` 25,331,416 -> 25,797,803.
    - A build: 1,488 -> 1,870 s, one run each on different runners.
    - The first editor 1,082 -> 989 ms, each later editor 37 -> 37 ms.
  - **Linux (the Arch container, lavapipe):**
    - Sizes: the effect's VST3 binary 96,505,616 -> 96,756,656 (+0.3 %; this container's Ubuntu clang gave about
      100 KB less instead); the helper 6,196,384 -> 6,280,672; the `.mcpb` 30,540,126 -> 30,584,102.
    - A build: 1,053 -> 1,065 s.
    - The first editor 210 -> 204 ms, each later editor 65 -> 67 ms; memory 235 / 395 -> 234 / 396 MB.
- **Validators** (pluginval 1.0.4, strictness 5, GUI tests on):
  - The VST3s passed every run on all three platforms at both refs, including 40 of 40 at each on macOS.
  - The Audio Units die in some runs at both refs: they are the crash after section 3.
  - `auval -strict` passed both Audio Units in every run.
- **Objective-C classes:** no class is in more than one plug-in bundle. The two Standalones share `PGMenuTarget` and
  `PGTitleBarKeeper`; they are apps, never in one process, so this is information only.
- **Two runs under the debugger:** the editor bench (`crash_hunt`) and pluginval on the Audio Units (`pluginval_lldb`).
  Both are in the section after section 3.

## 1. Regressions against v0.27.0

**Nothing found.** The suite is green on macOS, Linux and Windows. Every picture the probes write was compared on all
three platforms, by one method. Two builds of `main` give the pixels that change from run to run, a mask grown by
4 px. The pin is compared with `main` outside that mask. Every region that differed was looked at, and none is a
rendering difference.

- **The limit:** nothing under the mask is judged. A rendering change confined to a region that also changes from run
  to run would not be seen.
- **Linux** (this container, SoftRaster's pictures): 886 probe pictures, both products.
  - 252 were the same bytes as both baselines and 41 the same as one of the two.
  - 298 were the same outside the mask, and 295 differed there, in 161 distinct regions.
  - Nearly all were volatile text or state that the two `main` runs happened to agree on:
    - the status line's "compiled in N ms" and the top bar's CPU %;
    - a temporary folder's time-stamped name;
    - the checkout's path in GIT and PROJECTS (the baseline was built in another folder);
    - git commit hashes and RANDOM's seed;
    - "Checking..." caught mid-check, and the Usage page's "Reading...";
    - another probe's instance listed under CLAUDE DESKTOP's ALSO OPEN;
    - two projects saved in one millisecond.
  - The rest were the two changes this branch makes on purpose: Settings, About's licences line; Debug's commit and
    FunkGui version.
  - Two were run again to be sure: `synth:gui.chat`'s check card (a 1 px column of a sound picture's thumbnail) and
    `synth:gui.explorer`'s project order both flip between runs of `main` too.
- **macOS** (GitHub, Metal pictures included): 903 pictures.
  - 289 were the same bytes as both baselines, 30 the same as one, and 313 the same outside the mask.
  - 271 differed outside it, in 157 regions:
    - 148 regions of run-to-run text or state (261 pictures: times, sizes, ids and versions that a run prints);
    - 9 regions of the two deliberate changes (10 pictures).
- **Windows** (GitHub, Direct3D 11 on WARP included): 869 pictures.
  - 262 were the same bytes as both baselines, 27 the same as one, and 235 the same outside the mask.
  - 345 differed outside it, in 182 regions:
    - 173 regions of run-to-run text or state (335 pictures);
    - 9 regions of the two deliberate changes (10 pictures).
- **The runs:** the baselines are Build 50150808453 and 50159515767 (`main` at 1caa50c); the pin is 50160083625 (at
  4337fe3).
- **Refused Canvas calls:** none in any Panel frame the probes drew (2,344 frames in 77 probes, `PrimList::rejected`
  0: `Source/editor/DrawChecks.h`, checked by `Tools/probes/common/ProbeMain.cpp` at each probe's end).
- **Not compared:** the JUCE-drawn menus' pixels beyond what `gui.menus` draws, and on Linux the GPU's own pixels
  (FunkGui reads no frame back from Vulkan, so every Linux picture is SoftRaster's, each custom shader its
  placeholder).

## 2. Defects in something new

**Nothing found.** One documented behaviour needed work here:

- **A Canvas call with one value that is not finite records nothing at all** (v0.29.0's "the recorder as the last
  line of defence"). For a polyline or an area that is the whole line, where before only a point was wrong.
  - Shown by: `gui.finite` STATE (`Tools/probes/gui/finite.cpp`), a picture's state (`Panel::showState`, view_panel's
    way in) with a NaN field drawn as a trace, and NaN or infinite scope samples (the scope, and the spectrum's FFT
    of them): before the workaround each frame refused one call and the line was gone. No live source does this:
    the Engine makes a field, a scope sample and a probe sample that is not finite 0 before the editor sees it.
  - Expected: a value that is not finite drawn as 0, as every source here makes it.
  - Workaround: a NaN is 0 at the drawing's inputs (an infinity is clamped as before; every finite input draws as
    before): `Source/editor/Looks.cpp` (`knobAngle`, `fader`, `vu`'s needle, `scope`), `Source/editor/GuiItems.cpp`
    (`drawSpectrum`: the floor, -inf dB's place) and `Source/editor/SchematicDraw.cpp` (`trace`). These are not to
    be removed: they are where the editor should have guarded all along.

## 3. Missing pieces a plug-in needs that only FunkGui's desktop host has

- **`HeadlessHost::keys()` cannot send F1 to F12 or Insert** (they are counted in `log.keysIgnored`), so a plug-in
  cannot test what its Panel does with keys `EditorHost` now delivers through the harness's own grammar.
  Workaround: `gui.keys` and `installer.gui` FKEYS call `Panel::key` with a `KeyEvent` directly
  (`Tools/probes/gui/keys.cpp`, `Tools/probes/installer/gui.cpp`). Remove when `keys()` takes `f1`..`f12`, `insert`.
- **EditorHost's key rules cannot be reused by another JUCE host.** The CPU editor (`Source/editor/nogpu/
  SoftEditorHost`, a build with `FP_WITH_GPU` off) must keep `EditorHost`'s rules, and v0.29.0's (F-keys, Insert,
  `repeat`, `keyUp` by the held keys, `keyStateChanged`, `focusLost`) live in `EditorHost.cpp`'s anonymous namespace
  and members; they are copied by hand (`isFunctionKey`, `functionKey`, `sendsKeyUp`, `HeldKey`,
  `SoftEditorHost::keyStateChanged`). A JUCE-side helper in FunkGui (a KeyPress to a `KeyEvent`, and the held-key
  bookkeeping) would let them be one code. Remove the copy when there is one.
- **`sameDrawing` compares the frame's clock whenever a frame has a shader draw**, which is right for the GPU (a shader
  may animate with `u_time`) but makes every frame of a host whose shaders are still placeholders (SoftRaster) look
  changed. Workaround: `SoftEditorHost::sameAsLast` copies the new frame's `seconds` into the one it compares with.
  A flag on `sameDrawing` (or a SoftRaster-aware variant) would remove it.
- Known, not rediscovered: no input method under `EditorHost`, no `setWindowTitle()` there, every frame drawn on Linux.

## Found during the move, present at v0.27.0 too: macOS crashes when an editor is closed inside a frame, or closed or opened inside bgfx's shutdown

This is not one of the three kinds above, so sections 1 and 2 stay "nothing found". It is not a regression: the same
stacks come at comparable rates at v0.27.0 (below), and the code involved is the same text at both versions. It is not
a defect in something new either. Nothing is patched in FunkGui from here, nothing was attempted on the plug-in's
side, and the plug-in has no workaround (below).

**What it means for users.**
- Every stack is on the message thread, at an editor's close or open, on macOS with Metal.
- The editor bench shows it for a single editor closed from a timer.
- pluginval's Audio Unit runs died in 11 of 40 runs at the pin and 17 of 40 at `main` on GitHub's runners, and 7 of 12
  on each side under the debugger.
- Whether a DAW hits it is not known from here: no DAW was run. The first place to look is an AU host that closes an
  editor from an autorelease pool's pop, as pluginval's stack shows JUCE's AU wrapper doing.

### One gap, two ways in

FunkGui runs bgfx single-threaded, so bgfx renders on the message thread, inside `bgfx::frame()`. On macOS, bx's
`Semaphore::wait` (bx at the pinned commit 0b001f5, `src/semaphore.cpp`, the `0 > _msecs` branch, lines 109-125) waits
300 ms on a dispatch semaphore. Each time that times out, it runs the main run loop
(`CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0, true)`) and waits again. Metal's back end waits on it in two places:
- when it submits a frame, for the GPU to finish an earlier one;
- when it shuts down, for its command queue.

So when the GPU is slow, the run loop delivers whatever is queued while a bgfx frame or a bgfx shutdown is still on the
stack, including a timer or an autorelease pool's pop that closes or opens an editor. Nothing in FunkGui expects that.

**1. An editor closed inside a frame** (the editor bench).
- The stack: Measure run 50161161501, macOS arm64, Metal, the branch at 4337fe3, the synth's editor bench with one
  editor under lldb, run 3 of 40. EXC_BAD_ACCESS at address 0x0 on the message thread, innermost first:

  ```
  bgfx::Context::flip() + 44
  bgfx::Context::renderFrame(int)
  bgfx::Context::swap()
  bgfx::Context::frame(unsigned char)
  bgfx::Context::shutdown()
  bgfx::shutdown()
  funkgui::BgfxContext::release(void*)
  funkgui::EditorHost::parentHierarchyChanged()
  juce::Component::internalHierarchyChanged() / removeChildComponent / juce::ResizableWindow::clearContentComponent()
  (the bench) Run::finish() <- Run::timerCallback() <- juce::Timer ... juce::MessageQueue::runLoopSourceCallback
  CoreFoundation __CFRunLoopRun <- _CFRunLoopRunSpecificWithOptions
  bx::Semaphore::wait(int) + 148
  bgfx::mtl::RendererContextMtl::submit(...) + 108
  bgfx::Context::renderFrame(int)
  bgfx::Context::swap()
  bgfx::Context::frame(unsigned char)
  funkgui::FramePump::tick(double)
  funkgui::objc::DisplayLinkTargetClass ... (the CADisplayLink's callback) <- AppKit ... -[NSApplication run]
  ```

- What happens: a JUCE timer closed the window while `FramePump::tick`'s frame waited in Metal's submit.
  `EditorHost::parentHierarchyChanged` (no peer) called `detachSurface`, then `BgfxContext::release` for the last
  window, so `bgfx::shutdown()` ran inside the frame still on the stack. The nested shutdown's own frame dereferenced
  null in `flip()`.
- A host that closes or deletes the editor from an event delivered there would take the same path: `~EditorHost` calls
  `detachSurface` too.

**2. An editor closed or opened inside a shutdown** (pluginval on the Audio Units).
- Two signatures, each with one sequence of functions at both refs. The two sides' stacks were compared with offsets and
  the product's name stripped:
  - **A** (SIGABRT, malloc "pointer being freed was not allocated"; "Audio processing" the last test begun) is one
    sequence of 59 frames.
  - **B** (EXC_BAD_ACCESS, address 0x200; "Editor Automation" the last test begun) is one of 26 frames.
- **Stack A**, the message thread, innermost first:

  ```
  abort <- malloc_report <- ___BUG_IN_CLIENT_OF_LIBMALLOC_POINTER_BEING_FREED_WAS_NOT_ALLOCATED
  bgfx::AllocatorStub::realloc
  bgfx::Context::destroyTransientVertexBuffer(bgfx::TransientVertexBuffer*)
  bgfx::Context::shutdown()
  bgfx::shutdown()
  funkgui::BgfxContext::release(void*)
  funkgui::EditorHost::parentHierarchyChanged()
  juce::Component::internalHierarchyChanged() <- juce::Component::removeChildComponent
  JuceAU::JuceUIViewClass::deleteEditor(objc_object*) <- the JuceUIViewClass dealloc lambda
  objc AutoreleasePoolPage::releaseUntil <- objc_autoreleasePoolPop
  pluginval's juce::MessageQueue::runLoopCallback()
  CoreFoundation __CFRunLoopDoSource0 ... _CFRunLoopRunSpecificWithOptions
  bx::Semaphore::wait(int)
  bgfx::mtl::CommandQueueMtl::shutdown()
  bgfx::mtl::RendererContextMtl::shutdown()
  bgfx::mtl::rendererDestroy()
  bgfx::Context::rendererExecCommands(bgfx::CommandBuffer&)
  bgfx::Context::renderFrame(int) <- swap() <- frame()
  bgfx::Context::shutdown()
  bgfx::shutdown()
  funkgui::BgfxContext::release(void*)
  funkgui::EditorHost::parentHierarchyChanged()
  juce::Component::internalHierarchyChanged() <- removeChildComponent
  JuceAU::JuceUIViewClass::deleteEditor <- the dealloc lambda <- objc_autoreleasePoolPop
  pluginval's juce::MessageQueue::runLoopCallback() <- CoreFoundation ... -[NSApplication run]
  ```

  `bgfx::shutdown()` is on the stack twice. An AU editor view, deallocated from the host's autorelease pool, released
  the last window and shut bgfx down. Metal's shutdown waited on bx's semaphore, which ran the run loop. A second pool
  pop deallocated another AU editor view, whose EditorHost released again and shut bgfx down a second time, inside the
  first.
- **Stack B**, the message thread, innermost first:

  ```
  pthread_mutex_lock
  bgfx::Context::destroyFrameBuffer(bgfx::FrameBufferHandle) + 44
  funkgui::BgfxContext::release(void*) + 160
  funkgui::EditorHost::submitFrame(float) + 1172
  funkgui::FramePump::tick(double) + 1260
  funkgui::objc::DisplayLinkTargetClass ... (the CADisplayLink's callback) <- AppKit _NSDisplayLinkForwarder ... -[NSApplication run]
  ```

  There is no nesting on this stack. A display-link frame's `EditorHost::submitFrame` released its window, and bgfx's
  `destroyFrameBuffer` found no bgfx context: a null `Context`, its mutex at offset 0x200.

### What the code says, at both versions

The lines below are read from FunkGui's code: `b7bc1cd` is v0.27.0, `4195214` is the pin, and each pair is "v0.27.0 /
the pin". Every line on these paths is the same text at both versions. `src/gpu/FramePump.cpp` is the same bytes at
both. bgfx, bx and bimg are the same commits with either pin (`cmake/Deps.cmake`).

- **`BgfxContext::release`** (`src/gpu/BgfxContext.cpp` 408 / 434) takes the window out of its list before it shuts
  bgfx down:
  - it finds the window (an unknown one returns at 413 / 439), destroys its framebuffer, frees its view, and shifts
    the list (`--windowCount_` at 421 / 447);
  - "the last window" is `windowCount_ == 0` (424 / 450), which calls `destroyResources()` and `bgfx::shutdown()`
    (427 / 453);
  - `initialised_ = false`, which is all `valid()` reads (`BgfxContext.h`), comes only after the shutdown returns
    (428 / 454);
  - so for the whole wait inside the shutdown, the context still reads as initialised.

  The branch for "the primary window closed, others remain" (433 / 459) is the same. It destroys the others'
  framebuffers and shuts down (457 / 483), but the others stay in the list until `windowCount_ = 0` (467 / 493), after
  the shutdown.
- **`release` and `acquire`** (279 / 305) check for neither a shutdown nor a frame on the stack. `release` calls
  `bgfx::destroy` whenever a listed window has a valid framebuffer, without checking `initialised_`.
- **`EditorHost::detachSurface`** (`src/gpu/EditorHost.cpp` 426 / 460) calls `release(renderView_)` (435 / 469). It
  clears `renderView_` (437 / 471) and `surfaceOk_` (439 / 473) only after `release` returns. It is reached from:
  - `parentHierarchyChanged` with no peer (443 / 477; the pin adds only `heldKeys_.clear()`);
  - `~EditorHost` (297 / 330);
  - `submitFrame`'s step 3, `if (!ctx.owns(renderView_) || !ctx.valid())` (586 / 621).
- **`FramePump::tick`** has a re-entrancy guard, `inTick_` (lines 226, 247 and 278). It guards only the clients'
  `submitFrame` calls: `inTick_` is false again before `bgfx::frame()` (line 308), and nothing reads it on these paths.

**What follows from that reading:**
- A second `release` of the same window finds nothing and returns. A's second shutdown therefore needs a second
  editor's window, and there are two ways to get one:
  1. The outer release took the primary-window branch, whose survivors are still listed during the shutdown. A
     survivor's dealloc then takes the count to 0 and shuts down again.
  2. The outer release was the last window's, and an editor that attached during the wait registered on the dying
     context, because `initialised_` was still true. Its dealloc in the same wait shut down again.
- B's state is a listed window with a valid framebuffer handle, `initialised_` false and no bgfx context. No single
  call leaves that state: every path that clears `initialised_` leaves the list empty. It follows from the second way
  above. An editor attaches during a last-window shutdown, and the shutdown then returns and clears `initialised_` with
  that window still listed. The editor's next display-link frame then sees `!valid()` and releases, which is stack B.
  So by reading, B is A's sibling: an open nested in a shutdown, where A is a close nested in one. "Editor Automation"
  is a test that opens an editor right after closing one.

**What neither the stacks nor the reading shows:** which of the two ways A's second editor comes about. That depends on
how many editors pluginval holds at once, and the stacks do not tell them apart.

### The counts

All on GitHub's Mac runners, Metal. They show no difference between the versions.

- **The editor bench, one editor, 200 runs per product under lldb** (`crash_hunt`):
  - `main` (run 50176587300): 6 of 400 stopped (effect 5, synth 1);
  - the pin (run 50176599795): 6 of 400 (effect 3, synth 3);
  - all 12 have the stack of way 1. The same rate and the same stack: not a regression.
  - Earlier, at the pin alone: 3 of 10 single-editor runs on one machine (no stack), then 0 of 20 and 1 of 80 under
    lldb on another.
- **pluginval on the Audio Units without a debugger** (strictness 5, the AUs registered first, in-process validation,
  20 runs per plug-in); a count is of pluginval runs that died:
  - the pin (run 50185369251): the effect 7 of 20 (runs 2, 7, 12, 13, 14, 15 and 17), the synth 4 of 20 (3, 9, 10
    and 16), so 11 of 40;
  - `main` (run 50185358191): the effect 9 of 20 (2, 3, 12, 15, 16, 17, 18, 19 and 20), the synth 8 of 20 (1, 3, 9,
    13, 14, 18, 19 and 20), so 17 of 40;
  - both on different runner machines. The pin is not worse, and the counts are too close to say it is better.
  - The VST3s passed 40 of 40 at each ref, and `auval -strict` passed both AUs.
  - There were two kinds of death at both refs:
    - "Abort trap: 6", with "Audio processing..." the last test begun (6 of the pin's 11 and 6 of `main`'s 17);
    - "Segmentation fault: 11", with "Editor Automation..." the last (the pin 5, `main` 11).
  - At the pin each died 2 to 3 s into its run, where a passing AU run takes 8 to 11 s (`main`'s were not timed).
    pluginval catches the signal and exits, so these runs leave no crash report and no stack.
  - Earlier single runs: `main` 5 of 6 AU runs died, the pin 1 of 4. The VST3 never died, in any run at either ref.
- **pluginval under lldb** (`pluginval_lldb`, 6 runs per AU, the workflow at c929131):
  - `main` (run 50192038825): 7 of 12 stopped. The effect 4 of 6 (runs 2 and 3 stack A; 5 and 6 stack B); the synth
    3 of 6 (6: A; 2 and 5: B).
  - the pin (run 50192048615): 7 of 12 stopped. The effect 3 of 6 (4: B; 5 and 6: A); the synth 4 of 6 (1, 2 and 6: B;
    3: A).
  - So each side had 3 A and 4 B, with the same sequences of functions on both sides.

### How to reproduce it

- The editor bench with one editor on a slow GPU: `<Name>EditorBench --sandbox <dir> --editors 1`
  (`Tools/editor-bench/`, README "Measuring a build"). It crashes after its first frame and its JSON, as the window
  closes, in about 1 run in 70 on GitHub's Mac runners (6 of 400 under lldb at each ref).
- pluginval on an Audio Unit: `--strictness-level 5`, in process, with the AU registered. On GitHub's Mac
  runners 11 of 40 runs died at the pin and 17 of 40 at `main`.

### What FunkGui could do (for its owner to decide)

FunkGui would have to guarantee that `BgfxContext` is never re-entered while bgfx starts or stops, and that bgfx is
never shut down while a `bgfx::frame()` is on the stack. Either of the first two options below closes both ways in;
the third is a safeguard beside them:
- Mark a shutdown in progress before `destroyResources()` and `bgfx::shutdown()`. While it is set, `release` only takes
  a window off the list (its own shutdown is skipped, since one is already running), and `acquire` refuses (the editor's
  own retry, `kRetryHopefulSec`, attaches it afterwards).
- Defer the last window's shutdown until `FramePump::tick`'s `bgfx::frame()` has returned, or until the stack has
  unwound.
- Check `release`, and every `bgfx::destroy` it makes, against `initialised_`.

### Why the plug-in has no workaround

The plug-in's editor (`ui::Editor`) is an `EditorHost` subclass, and nothing it owns can make a second release
harmless:
- The state it would need is private. `valid()` stays true through a shutdown, and `FramePump`'s `inTick_` is private
  and false around `bgfx::frame()` anyway.
- Overriding `parentHierarchyChanged` to skip or defer the release only moves it into `~EditorHost`. An AU host's
  dealloc deletes the editor in the same call (`JuceUIViewClass::deleteEditor`), so for stack A and for a host's close
  nothing changes. It would also leave the render view inside a window that is going, and a re-parenting host without
  its re-attach.
- B's half, the attach during the wait, is `attachSurfaceIfPossible`, which `submitFrame` calls and a subclass cannot
  override.
- A headless hold (`acquire(nullptr)`, as the plug-in's pictures take one) does not stop the shutdown either. Closing a
  primary window with only headless holds left rebuilds and shuts bgfx down, and a hold taken first gives way to the
  window.
- The one structural way out would be an editor that is a thin wrapper, with the `EditorHost` handed to a deferred
  deleter. That reshapes the editor and its lifetime, and is not for this phase.

A host deletes the editor when it chooses, so the fix has to be FunkGui's.

### Smaller things seen, each present at v0.27.0 too

- pluginval warns "Current program is -1" on both Audio Units at both refs (not on the VST3s).
- A build with `FP_WITH_GPU` off fails four probe rows at `main` as at the pin (`gui.preview`'s pointer rows,
  `plugin.sandbox`'s shader rows and `mcpb.licences`; "What was tested" has them row by row).

## What a later phase may use

Two workarounds for the missing key release, which `Panel::keyUp` (now called by `EditorHost` and here by
`SoftEditorHost`) could replace; left as they are in phase 0:

- `PointerSink::kKeyHold` (`Source/editor/GuiItems.h`): Space and Return hold a pointer element's down for 0.3 s, a
  repeat keeping it down.
- The installer's Return latch (`AppPort::returnHeld`, `Source/installer/Panel.h`): a held Return's repeats press
  nothing (`KeyEvent::repeat` says the same now).
