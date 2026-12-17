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
- **GitHub's Build run** on the draft pull request (#86, at `bc1eace`): Linux and Windows built and passed every test
  (Windows: the first build of v0.29.0's JUCE code there, the installer and its probes included); macOS was never
  built, its job not taken by a runner (GitHub's capacity for macOS arm64), so it is still to come.
- **Without the GPU layer** (`FP_WITH_GPU=OFF`, Linux): builds clean; 4 tests fail (`gui.preview` POINTER's pixel
  rows, `plugin.sandbox` SHADER's rows, which need a shaderc that build does not carry, and its MCPB licence count,
  held to the GPU build's), and the same 4 fail at `main` on the same rows with the same numbers: not the pin's,
  left as they are.

- **This container's own workarounds** (none committed): the proxy refuses GitHub's archive URLs, so FMinus's pinned
  PFFFT (marton78/pffft at `aa16fd3d`) was put in FMinus's deps cache by a git clone of that commit, its marker
  holding FMinus's pinned SHA-256 (the archive `git archive` makes of that commit has exactly that SHA-256, 184,640
  bytes); FMinus's prebuilt Bison needs `libtextstyle.so.0`, which Ubuntu 24.04 lacks, so the system's Bison 3.8.2
  ran in its place; the builds ran as a user of their own, as GitHub's Linux job does.

## 1. Regressions against v0.27.0

**Nothing found** on Linux.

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
  each custom shader its placeholder), the JUCE-drawn menus' pixels beyond what `gui.menus` draws, and macOS and
  Windows (their Build run is the first time v0.29.0's JUCE code is compiled there).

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

## What a later phase may use

Two workarounds for the missing key release, which `Panel::keyUp` (now called by `EditorHost` and here by
`SoftEditorHost`) could replace; left as they are in phase 0:

- `PointerSink::kKeyHold` (`Source/editor/GuiItems.h`): Space and Return hold a pointer element's down for 0.3 s, a
  repeat keeping it down.
- The installer's Return latch (`AppPort::returnHeld`, `Source/installer/Panel.h`): a held Return's repeats press
  nothing (`KeyEvent::repeat` says the same now).
