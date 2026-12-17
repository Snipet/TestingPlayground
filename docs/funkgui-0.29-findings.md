# FunkGui v0.29.0 in the playgrounds: findings

Phase 0 of the move from FunkGui v0.27.0 to v0.29.0: the pin alone, on the branch `funkgui/0.29`, unmerged until
FunkGui is tagged. This file is for FunkGui's owner and for whoever takes the tag in: what was found, how it was
settled here, and where each workaround is so that it can be removed.

## What was tested

- **FunkGui:** `4195214fdea23a00636704f474797ace1d3a8481`, the head of Snipet/FunkGui#39 (branch
  `claude/cool-galileo-k5bkqe`), version 0.29.0, untagged. Against v0.27.0 (`b7bc1cd`). bgfx and JUCE pins
  unchanged (`cmake/FunkGuiDeps.cmake` adds only SDL3, for `FunkGui::desktop`, which a consumer's configure does not
  fetch).
- **Platform:** Linux x86-64, Ubuntu 24.04 in a cloud container, 4 cores, clang 18.1.3 and lld, Xvfb with openbox,
  Mesa 25.2.8's lavapipe (Vulkan), JUCE 8.0.4. Both products (TestingPlayground, the effect; TestingPlaygroundSynth,
  the instrument): VST3, Standalone, the MCP server and its extension, the GUI sandbox's helper, the headless
  renderer, every probe. No DAW: the editor was driven by FunkGui's `HeadlessHost` (the probes), never `EditorHost`
  on screen. macOS and Windows: only through GitHub's Build workflow (the draft pull request), not here.
- **The proof:** `linux-verify` at `main` twice and at the branch once on the same machine, and every one of the 886
  pictures the probes write compared (below).
- **GitHub's Build run** on the draft pull request (#86, run 50118275174 at `59d9e87`): green on all three
  platforms, with no warning from `Source/`, `Tools/` or FunkGui: macOS 176/176 (tests 1,241 s; the first build of
  v0.29.0's JUCE code on macOS, the installer and its FKEYS rows included), Linux 175/175, Windows 170/170 (the first
  build there too, the installer included).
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
- **Measurements** (Linux; the tools session's, on its own machine, both builds back to back, the median of runs 2 to
  5): the effect's first editor on lavapipe 261 -> 272 ms, each later editor of eight 67 -> 78 ms; the synth's 258 ->
  279 ms and 67 -> 73 ms; the CPU host (`FP_WITH_GPU=OFF`) effect's first 189 -> 189 ms, later 140 -> 136 ms; memory
  unchanged (effect 226 / 391 -> 227 / 391 MB with one and eight editors; synth 231 / 414 -> 230 / 413 MB). Sizes
  (here, Release with LTO, as built; stripped in brackets): the effect's VST3 `.so` 96,127,880 -> 96,027,536 bytes
  (81,216,976 -> 81,109,840), its Standalone 96,580,360 -> 96,479,952, the GUI sandbox's helper 6,143,040 ->
  6,190,696 (5,389,992 -> 5,432,712), the effect's `.mcpb` 30,279,624 -> 30,311,268. A cold Release build: here 975
  -> 958 s, on the tools session's machine 1,096 -> 1,284 s, one run each, so the build's time is unsettled.
- **GitHub's runners at the pin** (the Measure workflow, on `main` since 1caa50c):
  - pluginval 1.0.4 (strictness 5, GUI tests on) passed both VST3s on Windows, Linux and macOS, and both Audio Units
    on macOS (Measure run 50161161501, once the workflow installed the component before pluginval looked for it; an
    earlier run's AU rows did not run); `auval -strict` passed both Audio Units; no Objective-C class is shared by the
    two products' plug-in bundles.
  - The effect's VST3 binary, `main` -> pin: 72,545,792 -> 72,941,568 bytes (Windows), 96,505,616 -> 96,756,656
    (Linux, GitHub's Arch runner; this container's Ubuntu clang gave about 100 KB less instead), 66,082,832 ->
    66,090,144 (macOS). The GUI sandbox's helper: 11,169,280 -> 12,241,408 (Windows), 6,196,384 -> 6,280,672
    (Linux), 4,147,416 -> 4,219,608 (macOS).
  - The editor's first frame, the later runs' median: Windows (WARP) 1,082 -> 989 ms, Linux (lavapipe) 210 -> 204 ms;
    each later editor of eight 37 -> 37 ms (Windows) and 65 -> 67 ms (Linux); memory unchanged. macOS (Metal), `main`
    and the pin built and run in turn on one runner (run 50161161501): the effect's first editor 205 (179-242) -> 226
    (177-285) ms, the paired difference +26 (-40 to +71); with eight, the first 256 -> 193 ms and each later 35 -> 32
    ms; the synth's 198 -> 180 and 242 -> 232 ms, each later 36 -> 38 ms; memory unchanged. No slowdown: an earlier
    203 -> 344 ms was two runners, not the pin.
  - The same run, with the shader compiler built on both sides so the bundles compare: the effect's VST3 bundle
    85,339,330 -> 85,350,626 bytes (+11,296), its binary +7,312, the installer app +209,305; a cold Release build on
    that runner 1,333 -> 1,465 s (+10 %, one run each).
- **Not done yet:** no DAW session has been run (the owner's to do); macOS's and Windows' probe pictures and the
  GPU-drawn pixels are not compared yet (a comparison on GitHub's Mac and Windows runners is under way).

- **This container's own workarounds** (none committed): the proxy refuses GitHub's archive URLs, so FMinus's pinned
  PFFFT (marton78/pffft at `aa16fd3d`) was put in FMinus's deps cache by a git clone of that commit, its marker
  holding FMinus's pinned SHA-256 (the archive `git archive` makes of that commit has exactly that SHA-256, 184,640
  bytes); FMinus's prebuilt Bison needs `libtextstyle.so.0`, which Ubuntu 24.04 lacks, so the system's Bison 3.8.2
  ran in its place; the builds ran as a user of their own, as GitHub's Linux job does.

## 1. Regressions against v0.27.0

**Nothing found.** The suite is green on macOS, Linux and Windows. The pictures were compared on Linux alone, as
SoftRaster draws them: macOS's and Windows' probe pictures, and every GPU-drawn pixel, were not compared.

- 886 probe pictures (both products), each compared with the same picture of two runs at `main`: 252 the same bytes,
  41 the same bytes as one of the two, 298 the same outside the pixels the two `main` runs differed in (grown 4 px),
  295 different there. Every one of the 295 was looked at (161 distinct regions): all volatile text or state the two
  `main` runs happened to agree on (the status line's "compiled in N ms", the top bar's CPU %, a temporary folder's
  time-stamped name, the checkout's path in GIT and PROJECTS (the baseline was built in another folder), git commit
  hashes, RANDOM's seed, "Checking..." caught mid-check, the Usage page's "Reading...", another probe's instance
  listed under CLAUDE DESKTOP's ALSO OPEN, two projects saved in one millisecond), and the two changes this branch
  makes on purpose (Settings, About's licences line; Debug's commit and FunkGui version). Two were run again to be
  sure: `synth:gui.chat`'s check card (a 1 px column of a sound picture's thumbnail) and `synth:gui.explorer`'s
  project order both flip between runs of `main` too.
- Every Panel frame the probes drew (2,344 frames in 77 probes) recorded no refused Canvas call (`PrimList::rejected`
  0: `Source/editor/DrawChecks.h`, checked by `Tools/probes/common/ProbeMain.cpp` at each probe's end).
- Not compared: GPU-drawn pictures (FunkGui reads no frame back from Vulkan, so every picture here is SoftRaster's,
  each custom shader its placeholder), the JUCE-drawn menus' pixels beyond what `gui.menus` draws, and macOS's and
  Windows' pictures (their probes passed there, but no baseline was taken to compare with).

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

## Found during the move, present at v0.27.0 too: macOS crashes when the editor is closed from a message delivered inside a frame

Not one of the three kinds above: by reading, the code involved is the same at v0.27.0 and at the pin, so this is no
regression unless the counts below come to say so. Nothing is patched in FunkGui from here, and the plug-in has no
workaround: a host deletes or re-parents the editor when it chooses.

- **The stack** (Measure run 50161161501, macOS arm64, Metal, the branch at 4337fe3; the synth's editor bench with one
  editor under lldb, run 3 of 40; EXC_BAD_ACCESS at address 0x0 on the message thread), innermost first:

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

- **The mechanism: re-entrancy.** FunkGui runs bgfx single-threaded, so `bgfx::frame()` renders on the message thread.
  The Metal back end's submit waits on its frames semaphore, and bx's `Semaphore::wait` on macOS (bx at the pinned
  commit 0b001f5, `src/semaphore.cpp`, the `0 > _msecs` branch, lines 109-125) waits 300 ms on the dispatch
  semaphore. Each time that times out, it runs `CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0, true)` and waits again.
  So when the GPU has not finished an earlier frame within 300 ms, the main run loop runs inside `bgfx::frame()` and
  delivers whatever is queued. Here a JUCE timer closed the window:
  - `EditorHost::parentHierarchyChanged` (no peer) called `detachSurface` -> `BgfxContext::release`, the last window,
    so `bgfx::shutdown()` ran inside the frame still on the stack;
  - the nested shutdown's own frame dereferenced null in `flip()`.

  A host that closes or deletes the editor from an event delivered there takes the same path: `~EditorHost` calls
  `detachSurface` too.
- **The same at both versions, by reading** (FunkGui `b7bc1cd` = v0.27.0, `4195214` = the pin):
  - `EditorHost::parentHierarchyChanged` with no peer calls `detachSurface()` (`src/gpu/EditorHost.cpp` 443 at
    v0.27.0, 477 at the pin; the pin adds only `heldKeys_.clear()`). So does `~EditorHost` (297, 330).
  - `detachSurface()` calls `BgfxContext::get().release(renderView_)` while the surface is up (426/435 at v0.27.0,
    460/469 at the pin).
  - `BgfxContext::release` calls `destroyResources()` and `bgfx::shutdown()` when the last window goes, with no check
    of a frame in flight (`src/gpu/BgfxContext.cpp` 408/427 at v0.27.0, 434/453 at the pin; the function's body is the
    same text).
  - `src/gpu/FramePump.cpp` is the same bytes at both. `FramePump::tick` has a re-entrancy guard, `inTick_` (lines
    226, 247, 278), but it guards only the clients' `submitFrame` calls: `inTick_` is false again before
    `bgfx::frame()` (line 308), and nothing looks at it on the release path. Neither version has a guard against
    `release` (or a second `bgfx::frame()`) while `FramePump::tick`'s `bgfx::frame()` is on the stack.
  - bgfx, bx and bimg are the same commits with either pin (`cmake/Deps.cmake`).
- **The counts, and what they do not prove.**
  - At the pin, on GitHub's Mac runners: 3 of 10 single-editor bench runs on one machine (no stack), then 0 of 20
    bench runs and 1 of 80 lldb runs on another.
  - At `main` (v0.27.0): 0 of 40 bench runs (20 of them single-editor); no lldb hunt at `main` yet.
  - The hazard exists at v0.27.0 by reading. Whether v0.29.0 makes it likelier (a longer first second of GPU work, say)
    is not established: the paired timings above show no slowdown, and the counts are too few to tell the versions
    apart. Two 200-run hunts, at `main` and at the pin, are under way.
- **The smallest reproduction:** the editor bench with one editor on a slow GPU, `<Name>EditorBench --sandbox <dir>
  --editors 1` (`Tools/editor-bench/`, README "Measuring a build"). It crashes after its first frame and its JSON, as
  the window closes, in about 1 run in 25 on GitHub's Mac runners.
- **What FunkGui could do** (for its owner to decide):
  - never shut bgfx down while a frame is on the stack: `BgfxContext::release` notes that a frame is in flight and
    defers the last window's shutdown until `FramePump::tick`'s `bgfx::frame()` returns; or
  - not let the editor be torn down re-entrantly from inside a frame.

  Either fixes a host's close and the bench alike. The plug-in cannot: the editor's deletion is the host's.

## What a later phase may use

Two workarounds for the missing key release, which `Panel::keyUp` (now called by `EditorHost` and here by
`SoftEditorHost`) could replace; left as they are in phase 0:

- `PointerSink::kKeyHold` (`Source/editor/GuiItems.h`): Space and Return hold a pointer element's down for 0.3 s, a
  repeat keeping it down.
- The installer's Return latch (`AppPort::returnHeld`, `Source/installer/Panel.h`): a held Return's repeats press
  nothing (`KeyEvent::repeat` says the same now).
