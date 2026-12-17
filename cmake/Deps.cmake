# cmake/Deps.cmake: the dependencies, pinned and checked (modelled on FSynth's cmake/FsynDeps.cmake, simplified).
#
#   JUCE 8.0.4            from the machine cache ${FP_DEPS_DIR}/JUCE-8.0.4 when it is there, else GitHub
#   bgfx.cmake            from ${FP_DEPS_DIR}/bgfx.cmake-<tag> when it is there, else GitHub (FunkGui's GPU layer);
#                         its commit and those of its submodules bgfx, bx and bimg are asserted
#   shaderc               the prebuilt ${FP_DEPS_DIR}/tools/shaderc-<tag>/shaderc (shaderc.exe on Windows) when its
#                         stamp names the pinned bgfx.cmake commit, else built from bgfx.cmake (slow: about 2,000
#                         CPU-seconds)
#   FunkGui v0.29.0       FetchContent at the pinned tag (for now a commit: the pins below) from FP_FUNKGUI_REPO: this machine's local
#                         repository (~/audio/libraries/FunkGui, or ~/audio/FunkGui) when it exists, else GitHub; the
#                         commit is asserted. v0.17.0 brought the TextEditor, v0.18.0 resizable Panels, v0.19.0 custom
#                         shaders, v0.20.0 images, v0.22.0 the TextEditor's code-editor hooks, v0.23.0 GPU pictures
#                         (view_panel's), v0.23.1 their hold keeping no editor's slot, v0.24.0 Windows (the GPU layer
#                         on Direct3D 11; the core and the harness without stand-ins), v0.25.0 unchanged frames left
#                         undrawn (Panel::needsDraw), each editor its own cadence, the TextEditor's kept spans
#                         (rehighlight), shaders::check off the message thread, custom-shader textures, menus in the
#                         canvas's style, v0.25.1 each frame shown as soon as it is drawn and input frames at full rate,
#                         v0.26.0 primitives drawn as instances (a fifth of the bytes uploaded a frame, the same pixels),
#                         v0.26.1 custom shaders taken under Direct3D 11 (a uniform that is no array counted 0),
#                         v0.27.0 a press's button and a trackpad's pinch for a Panel, the TextEditor's scrolling
#                         constants public (funkgui::scroll), version() and gpuInfo(), v0.28.0 FunkGui on the desktop
#                         without JUCE (SDL3; not used here), v0.29.0 a UI layer for applications, fonts, pictures,
#                         gradients (none used here yet), and for a plug-in: F1 to F12 and Insert delivered, key
#                         releases (Panel::keyUp), six more cursors, HostServices::dpi() and setWindowTitle(), a Canvas
#                         that refuses numbers that are not finite (PrimList::rejected), stb's and nanosvg's licences
#                         bundled by funkgui_add_font, with or without the GPU layer
#   FMinus                FetchContent at the pinned commit from FP_FMINUS_REPO (~/audio/libraries/FMinus, else
#                         GitHub): the JIT compiler, its library and runtime only. Its LLVM, Bison and Flex are the
#                         ones FMinus's own builds put in its deps cache (FP_FMINUS_DEPS_DIR), read, never built here.
#                         0ce818e (its main: ir-text merged) brought Program::Options::keepIr (a program's LLVM IR as
#                         text: the editor's IR view); 36a6404 (its main: circuit1 merged) the analog circuit
#                         compiler, Phase 1 (fminus/Circuit.h: a .cir netlist to an FMinus module, and the self-test
#                         that chooses its configuration); c88be40 (its main: probes merged) Options::probes:
#                         fields through which a host watches four node voltages as the module plays, the same output
#                         bits; Result::nodes, each node's readability and DC volts; 11edb8a (its main: lang merged) C's
#                         bitwise operators on int (& | ^ ~ << >> and their assignments), the builtins hash and randf
#                         (white noise from a counter), const tables of constants stored once (local, and at the top
#                         level, shared by the functions after them), switch with case and default, and enum, whose
#                         constants size arrays: switch, case, default and enum are keywords from it on; 28b2e47 (its
#                         main: safety merged) C's conditionals (#if, #ifdef, #ifndef, #elif, #else, #endif, #define,
#                         #undef: macros read in conditions only, never substituted in code) with the host's own
#                         (Options::defines), warnings beside the errors (Program::warnings: -Wswitch, a switch on an
#                         enumerated value missing some of its constants), one error a mistake, the loop budget and
#                         bounds checks (Options::loopBudget, boundsCheck), and the x86-64 math wrapper's fix; 3ed1ba6
#                         (its main) double (8-byte fields, float-first constants), 2-D arrays, field attributes in the
#                         field list (Module::Field::attributes), calls by signature (Program::callable, call) and the
#                         JIT's code ranges (Program::codeRanges)
#
# Windows (FP_WINDOWS, CMakeLists.txt): FunkGui's GPU layer draws on Direct3D 11 there, its shaders and the plugin's
# compiled by a shaderc.exe built from bgfx.cmake (it compiles HLSL with the system's d3dcompiler_47.dll); with
# FP_WITH_GPU off neither bgfx nor shaderc is fetched or built, and the editor runs on the CPU (Source/editor/nogpu/).
# FMinus's parser tools there are WinFlexBison, in the same deps cache.
#
# ~/audio/.deps is a read-only cache written by FCompressor's Scripts/deps.sh: this build reads it and never writes it.
# FETCHCONTENT_SOURCE_DIR_<NAME> bypasses GIT_TAG, which is why every dependency's version and commit are checked after
# population, whatever its source. To move a pin, change the tag, the commit and (FunkGui) the version, or (bgfx) the
# API and the submodule commits, together. <build>/deps.txt records what this configuration used.
include_guard(GLOBAL)
include(FetchContent)
find_package(Git REQUIRED)

# ---- pins ------------------------------------------------------------------------------------------------------------
set(FP_JUCE_TAG          8.0.4)
set(FP_JUCE_SHA          51d11a2be6d5c97ccf12b4e5e827006e19f0555a)
set(FP_BGFX_TAG          v1.153.9385-561)
set(FP_BGFX_SHA          99752df38e40179cf998bb880fe4c16c0b3d60ca)
set(FP_BGFX_API          153)
# bgfx.cmake's submodules (the sources compiled): their commits, as FSynth's FsynDeps.cmake and DEPS.lock have them.
set(FP_BGFX_SUB_SHAS     bgfx=c7684e20da1e385edc439ef39cdb42b8c661016f
                         bx=0b001f5f36579e8aea07efa5af139ca18dad9505
                         bimg=3b4baab0128ac499c5c3bc37202781bf54084049)
# A trial pin, not to be merged: FunkGui v0.29.0 has no tag yet, so this is the head commit of its draft pull request
# (Snipet/FunkGui#39, branch claude/cool-galileo-k5bkqe). When the tag v0.29.0 exists, FP_FUNKGUI_TAG becomes v0.29.0
# and FP_FUNKGUI_SHA that tag's commit (FetchContent's GIT_TAG takes a commit as well as a tag: GIT_SHALLOW is FALSE).
set(FP_FUNKGUI_TAG       4195214fdea23a00636704f474797ace1d3a8481)
set(FP_FUNKGUI_SHA       4195214fdea23a00636704f474797ace1d3a8481)
set(FP_FUNKGUI_VERSION   0.29.0)
set(FP_FMINUS_SHA        3ed1ba62b01f31b4e5d29aded72d06face71d8b6)   # no tags: a commit (double, 2-D arrays, field attributes, calls by name, code ranges)
set(FP_FMINUS_LLVM       23.1.3)                                     # the LLVM that commit pins (cmake/FMinusPins.cmake)

# ---- helpers ---------------------------------------------------------------------------------------------------------
# fp_git(<out> <dir> <args>...): read-only git in <dir>; <out> = stripped stdout, <out>_RESULT = exit code.
function(fp_git out dir)
  execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=GIT_DIR --unset=GIT_WORK_TREE --unset=GIT_INDEX_FILE
                          ${GIT_EXECUTABLE} --no-optional-locks -C "${dir}" ${ARGN}
                  RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
  set(${out} "${_o}" PARENT_SCOPE)
  set(${out}_RESULT "${_rc}" PARENT_SCOPE)
endfunction()

# fp_assert_commit(<dir> <sha> <name>): FATAL when <dir>'s HEAD is not commit <sha>. A <dir> that is not the root of its
# own git checkout (a source tarball) only warns: its version checks still apply.
function(fp_assert_commit dir sha name)
  fp_git(_top "${dir}" rev-parse --show-toplevel)
  if(NOT _top_RESULT EQUAL 0)
    message(WARNING "${PROJECT_NAME}: ${name} at ${dir} is not a git checkout; its commit cannot be checked")
    return()
  endif()
  file(REAL_PATH "${dir}" _d)
  file(REAL_PATH "${_top}" _t)
  if(NOT _d STREQUAL _t)
    message(WARNING "${PROJECT_NAME}: ${name} at ${dir} is not a git checkout; its commit cannot be checked")
    return()
  endif()
  fp_git(_head "${dir}" rev-parse -q --verify "HEAD^{commit}")
  if(NOT _head STREQUAL "${sha}")
    message(FATAL_ERROR "${PROJECT_NAME}: ${name} at ${dir} is at ${_head}, the pin is ${sha}. A stale cache, or a "
                        "populated <build>/_deps/<name>-src from an older pin? Delete that build directory.")
  endif()
endfunction()

# Default JUCE and bgfx.cmake to the machine cache (normal variables, never cached), unless the user gave a
# FETCHCONTENT_SOURCE_DIR_<NAME> of their own.
macro(fp_default_source_dir NAME SUBDIR)
  if(NOT FETCHCONTENT_SOURCE_DIR_${NAME} AND EXISTS "${FP_DEPS_DIR}/${SUBDIR}/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_${NAME} "${FP_DEPS_DIR}/${SUBDIR}")
  endif()
endmacro()
fp_default_source_dir(JUCE JUCE-${FP_JUCE_TAG})
fp_default_source_dir(BGFX bgfx.cmake-${FP_BGFX_TAG})

# bgfx is declared here, before FunkGui declares its own, so this declaration wins: SYSTEM (its headers are system
# headers to our -Werror sources) and EXCLUDE_FROM_ALL (only what FunkGui::gpu links is built).
FetchContent_Declare(JUCE    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git  GIT_TAG ${FP_JUCE_TAG} GIT_SHALLOW TRUE)
FetchContent_Declare(bgfx    GIT_REPOSITORY https://github.com/bkaradzic/bgfx.cmake.git GIT_TAG ${FP_BGFX_TAG} GIT_SHALLOW TRUE
                             SYSTEM EXCLUDE_FROM_ALL)
FetchContent_Declare(FunkGui GIT_REPOSITORY ${FP_FUNKGUI_REPO}                       GIT_TAG ${FP_FUNKGUI_TAG} GIT_SHALLOW FALSE)

set(_fp_deps_txt "# name\ttag\tcommit\tsource\n")

# ---- JUCE ------------------------------------------------------------------------------------------------------------
FetchContent_MakeAvailable(JUCE)
file(STRINGS "${juce_SOURCE_DIR}/modules/juce_core/system/juce_StandardHeader.h" _v
     REGEX "^#define JUCE_(MAJOR_VERSION|MINOR_VERSION|BUILDNUMBER) +[0-9]+")
set(_jv "")
foreach(_k MAJOR_VERSION MINOR_VERSION BUILDNUMBER)
  string(REGEX MATCH "#define JUCE_${_k} +([0-9]+)" _m "${_v}")
  list(APPEND _jv "${CMAKE_MATCH_1}")
endforeach()
list(JOIN _jv "." _jv)
if(NOT _jv STREQUAL FP_JUCE_TAG)
  message(FATAL_ERROR "${PROJECT_NAME}: JUCE at ${juce_SOURCE_DIR} is ${_jv}, the pin is ${FP_JUCE_TAG}")
endif()
fp_assert_commit("${juce_SOURCE_DIR}" ${FP_JUCE_SHA} JUCE)
string(APPEND _fp_deps_txt "JUCE\t${FP_JUCE_TAG}\t${FP_JUCE_SHA}\t${juce_SOURCE_DIR}\n")
# AppleClang 21 warns -Wnontrivial-memcall inside JUCE 8.0.4's bundled HarfBuzz (and FSynth found it in the VST3 SDK).
# Third-party code, compiled inside our targets: silenced on JUCE's module translation units only, where the compiler
# has the warning. Our sources keep it.
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-Wnontrivial-memcall FP_CXX_HAS_WNONTRIVIAL_MEMCALL)
if(FP_CXX_HAS_WNONTRIVIAL_MEMCALL)
  file(GLOB _fp_juce_module_tus "${juce_SOURCE_DIR}/modules/juce_*/juce_*.cpp" "${juce_SOURCE_DIR}/modules/juce_*/juce_*.mm")
  set_source_files_properties(${_fp_juce_module_tus} DIRECTORY ${PROJECT_SOURCE_DIR}
                              PROPERTIES COMPILE_OPTIONS -Wno-nontrivial-memcall)
endif()
# Upstream Clang on Linux also warns -Warray-bounds in the HarfBuzz that JUCE 8.0.4 bundles (one-element arrays read
# past their declared end, as HarfBuzz means them to): silenced on that translation unit alone.
if(FP_LINUX)
  set_property(SOURCE "${juce_SOURCE_DIR}/modules/juce_graphics/juce_graphics_Harfbuzz.cpp"
               DIRECTORY ${PROJECT_SOURCE_DIR} APPEND PROPERTY COMPILE_OPTIONS -Wno-array-bounds)
endif()

# ---- shaderc, then bgfx (FunkGui's GPU layer: Metal on macOS, Direct3D 11 on Windows) --------------------------------
if(NOT FP_WITH_GPU)
  set(FUNKGUI_WITH_BGFX OFF)                              # a normal variable, before FunkGui is made available
  set(FP_SHADERC "")
  set(_fp_shaderc "none (FP_WITH_GPU off)")
  string(APPEND _fp_deps_txt "bgfx.cmake\t-\t-\tnot used on this platform\n")
else()
set(_sc_dir "${FP_DEPS_DIR}/tools/shaderc-${FP_BGFX_TAG}")
set(_sc_stamp "")
if(EXISTS "${_sc_dir}/shaderc.stamp")
  file(STRINGS "${_sc_dir}/shaderc.stamp" _sc_stamp LIMIT_COUNT 1)
endif()
if(IS_EXECUTABLE "${_sc_dir}/shaderc${CMAKE_EXECUTABLE_SUFFIX}" AND _sc_stamp STREQUAL "bgfx.cmake ${FP_BGFX_SHA}")
  set(BGFX_BUILD_TOOLS OFF)                               # normal variables: CMP0077
  set(FUNKGUI_SHADERC "${_sc_dir}/shaderc${CMAKE_EXECUTABLE_SUFFIX}")
  set(_fp_shaderc "${FUNKGUI_SHADERC}")
  set(FP_SHADERC "${FUNKGUI_SHADERC}")                    # the one the plugin carries (CMakeLists.txt)
else()
  set(BGFX_BUILD_TOOLS ON)
  set(BGFX_BUILD_TOOLS_SHADER ON)
  set(BGFX_BUILD_TOOLS_TEXTURE OFF)
  set(BGFX_BUILD_TOOLS_GEOMETRY OFF)
  set(BGFX_BUILD_TOOLS_BIN2C OFF)
  unset(FUNKGUI_SHADERC)
  set(_fp_shaderc "built from bgfx.cmake")
  set(FP_SHADERC "$<TARGET_FILE:shaderc>")
  message(STATUS "${PROJECT_NAME}: no prebuilt shaderc stamped 'bgfx.cmake ${FP_BGFX_SHA}' in ${_sc_dir}: building "
                 "it from bgfx.cmake (about 2,000 CPU-seconds)")
endif()
set(BGFX_BUILD_EXAMPLES OFF)
set(BGFX_INSTALL OFF)
FetchContent_MakeAvailable(bgfx)
foreach(_t bgfx bx bimg bimg_decode bimg_encode)
  if(TARGET ${_t})
    # A plugin binary exports only its entry points.
    set_target_properties(${_t} PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    # Windows and Linux: bgfx's own sources warn under clang-cl and upstream clang (miniz's #pragma message, the GL
    # renderer's constant compares); third-party code, quiet as FunkGui keeps it (-w is cl's /w).
    if(NOT APPLE)
      target_compile_options(${_t} PRIVATE -w)
    endif()
  endif()
endforeach()
# shaderc's HLSL compiler (tools/shaderc/shaderc_hlsl.cpp) defines COM_NO_WINDOWS_H before the Direct3D headers and
# counts on the windows.h included before them to have brought COM's `interface`; the WIN32_LEAN_AND_MEAN every target
# here is given (CMakeLists.txt) leaves COM out, and the newer Windows SDKs' headers then fail. shaderc is a build tool,
# not part of a product: it is compiled without it.
if(WIN32 AND TARGET shaderc)
  target_compile_options(shaderc PRIVATE /UWIN32_LEAN_AND_MEAN)
endif()
# metal-cpp's implementation inside bgfx marks its symbols visibility("default") unless this is defined.
target_compile_definitions(bgfx PRIVATE METALCPP_SYMBOL_VISIBILITY_HIDDEN)
file(STRINGS "${bgfx_SOURCE_DIR}/bgfx/include/bgfx/defines.h" _api
     REGEX "^#define BGFX_API_VERSION UINT32_C\\(${FP_BGFX_API}\\)")
if(NOT _api)
  message(FATAL_ERROR "${PROJECT_NAME}: bgfx at ${bgfx_SOURCE_DIR} is not API ${FP_BGFX_API} (bgfx.cmake ${FP_BGFX_TAG})")
endif()
fp_assert_commit("${bgfx_SOURCE_DIR}" ${FP_BGFX_SHA} bgfx.cmake)
string(APPEND _fp_deps_txt "bgfx.cmake\t${FP_BGFX_TAG}\t${FP_BGFX_SHA}\t${bgfx_SOURCE_DIR}\n")
foreach(_kv IN LISTS FP_BGFX_SUB_SHAS)
  string(REPLACE "=" ";" _kv "${_kv}")
  list(GET _kv 0 _sub)
  list(GET _kv 1 _sha)
  fp_assert_commit("${bgfx_SOURCE_DIR}/${_sub}" ${_sha} bgfx.cmake/${_sub})
  string(APPEND _fp_deps_txt "bgfx.cmake/${_sub}\t${FP_BGFX_TAG}\t${_sha}\t${bgfx_SOURCE_DIR}/${_sub}\n")
endforeach()
string(APPEND _fp_deps_txt "shaderc\t${FP_BGFX_TAG}\t${FP_BGFX_SHA}\t${_fp_shaderc}\n")
endif()

# ---- FunkGui ---------------------------------------------------------------------------------------------------------
# Its options, as normal variables before it is made available (CMP0077).
set(FUNKGUI_WITH_JUCE ON)
if(FP_WITH_GPU)
  set(FUNKGUI_WITH_BGFX ON)
endif()
set(FUNKGUI_WITH_PRESETS OFF)                             # no preset store here (it would link SQLite)
set(FUNKGUI_BUILD_TOOLS OFF)
set(FUNKGUI_BUILD_TESTS OFF)
FetchContent_MakeAvailable(FunkGui)
FetchContent_GetProperties(FunkGui SOURCE_DIR _fp_funkgui_dir)
fp_assert_commit("${_fp_funkgui_dir}" ${FP_FUNKGUI_SHA} FunkGui)
if(NOT FUNKGUI_VERSION STREQUAL FP_FUNKGUI_VERSION)
  message(FATAL_ERROR "${PROJECT_NAME}: FunkGui ${FP_FUNKGUI_TAG} reports version '${FUNKGUI_VERSION}', the pin says "
                      "${FP_FUNKGUI_VERSION}")
endif()
set(_fp_funkgui_targets FunkGui::harness FunkGui::core)
if(FP_WITH_GPU)
  list(APPEND _fp_funkgui_targets FunkGui::gpu)
endif()
foreach(_t IN LISTS _fp_funkgui_targets)
  if(NOT TARGET ${_t})
    message(FATAL_ERROR "${PROJECT_NAME}: FunkGui ${FUNKGUI_VERSION} at ${_fp_funkgui_dir} defines no ${_t}")
  endif()
endforeach()
string(APPEND _fp_deps_txt "FunkGui\t${FP_FUNKGUI_TAG}\t${FP_FUNKGUI_SHA}\t${FP_FUNKGUI_REPO}\n")

# ---- FMinus ----------------------------------------------------------------------------------------------------------
# A subproject (SYSTEM: its headers are system headers to our -Werror sources; EXCLUDE_FROM_ALL: only what
# <name>_fminus links is built), without its tests, tools and examples, which it leaves out when it is not the top
# level. -DFETCHCONTENT_SOURCE_DIR_FMINUS=$HOME/audio/libraries/FMinus builds the working tree as it is instead, to try
# a change to FMinus before it is committed; the commit is not checked then.
#
# LLVM comes in FMinus's "system" mode, from the install FMinus's own build made in its deps cache: a Release build of
# this plugin takes the flavor without assertions when there is one (FMinus's release preset makes it), any other the
# one with them (its dev preset's), and FP_FMINUS_LLVM_DIR names one by hand. FMinus's default "cache" mode would build
# LLVM here (half an hour) whenever this tree's settings differ from the ones it was built with, as
# CMAKE_OSX_ARCHITECTURES does.
# FMinus's checkout on this machine (~/audio/libraries/FMinus, else ~/audio/FMinus: fp_local_checkout), whose .deps its
# own builds filled.
fp_local_checkout(_fp_fminus_local FMinus)
if(_fp_fminus_local)
  set(_fp_fminus_deps_default "${_fp_fminus_local}/.deps")
else()
  set(_fp_fminus_deps_default "${FP_HOME}/audio/libraries/FMinus/.deps")
endif()
set(FP_FMINUS_DEPS_DIR "${_fp_fminus_deps_default}" CACHE PATH
    "FMinus's deps cache, where its LLVM, Bison and Flex are installed (read only here)")
set(FP_FMINUS_LLVM_DIR "" CACHE PATH "The LLVM install FMinus uses (empty: chosen from FP_FMINUS_DEPS_DIR)")
set(_fp_llvm "${FP_FMINUS_LLVM_DIR}")
if(NOT _fp_llvm)
  file(GLOB _fp_llvm_plain LIST_DIRECTORIES true "${FP_FMINUS_DEPS_DIR}/install/llvm-${FP_FMINUS_LLVM}-Release-[0-9a-f]*")
  file(GLOB _fp_llvm_assert LIST_DIRECTORIES true "${FP_FMINUS_DEPS_DIR}/install/llvm-${FP_FMINUS_LLVM}-Release-assert-*")
  list(FILTER _fp_llvm_plain EXCLUDE REGEX "(-assert-|\\.lock$)")
  list(FILTER _fp_llvm_assert EXCLUDE REGEX "\\.lock$")
  if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(_fp_llvm_order ${_fp_llvm_plain} ${_fp_llvm_assert})
  else()
    set(_fp_llvm_order ${_fp_llvm_assert} ${_fp_llvm_plain})
  endif()
  foreach(_d IN LISTS _fp_llvm_order)
    if(EXISTS "${_d}/fminus-flavor.cmake")                  # FMinus writes it once an install is whole
      set(_fp_llvm "${_d}")
      break()
    endif()
  endforeach()
endif()
if(NOT EXISTS "${_fp_llvm}/lib/cmake/llvm/LLVMConfig.cmake")
  message(FATAL_ERROR "${PROJECT_NAME}: no LLVM ${FP_FMINUS_LLVM} for FMinus in ${FP_FMINUS_DEPS_DIR}/install. Build "
                      "FMinus once (cd ~/audio/libraries/FMinus && cmake --workflow --preset dev), or set "
                      "FP_FMINUS_LLVM_DIR to an LLVM ${FP_FMINUS_LLVM} install.")
endif()
if(FP_WINDOWS)
  # WinFlexBison, in place of Bison and Flex (FMinus's cmake/FMinusParserTools.cmake), at the version FMinus pins.
  file(GLOB _fp_wfb LIST_DIRECTORIES true "${FP_FMINUS_DEPS_DIR}/install/winflexbison-*")
  list(FILTER _fp_wfb EXCLUDE REGEX "\\.lock$")
  set(_fp_parser_tools "")
  foreach(_d IN LISTS _fp_wfb)
    if(EXISTS "${_d}/.fminus-installed")
      get_filename_component(_n "${_d}" NAME)
      list(APPEND _fp_parser_tools ${_n})
    endif()
  endforeach()
  if(NOT _fp_parser_tools)
    message(FATAL_ERROR "${PROJECT_NAME}: FMinus's WinFlexBison is not in ${FP_FMINUS_DEPS_DIR}/install: build FMinus "
                        "once (its configure is enough: cmake --preset dev in FMinus's folder, from an x64 Native Tools "
                        "Command Prompt), or set FP_FMINUS_DEPS_DIR to its .deps folder")
  endif()
else()
  set(_fp_parser_tools bison-3.8.2 flex-2.6.4)
endif()
foreach(_tool IN LISTS _fp_parser_tools)
  if(NOT EXISTS "${FP_FMINUS_DEPS_DIR}/install/${_tool}/.fminus-installed")
    message(FATAL_ERROR "${PROJECT_NAME}: FMinus's ${_tool} is not in ${FP_FMINUS_DEPS_DIR}/install: build FMinus once "
                        "(cd ~/audio/libraries/FMinus && cmake --workflow --preset dev)")
  endif()
endforeach()

if(_fp_fminus_local)
  set(_fp_fminus_repo "${_fp_fminus_local}")
else()
  set(_fp_fminus_repo "https://github.com/Snipet/FMinus.git")
endif()
set(FP_FMINUS_REPO "${_fp_fminus_repo}" CACHE STRING
    "FMinus's repository: the local one when this machine has it, else GitHub (the commit is FP_FMINUS_SHA)")
FetchContent_Declare(FMinus GIT_REPOSITORY ${FP_FMINUS_REPO} GIT_TAG ${FP_FMINUS_SHA} GIT_SHALLOW FALSE
                            SYSTEM EXCLUDE_FROM_ALL)

# Its options, as normal variables (CMP0077, and CMP0126 for the cache variables it declares).
set(FMINUS_LLVM_MODE system)
set(LLVM_DIR "${_fp_llvm}/lib/cmake/llvm")
set(FMINUS_DEPS_DIR "${FP_FMINUS_DEPS_DIR}")
set(FMINUS_PARSER_TOOLS_MODE fetch)                       # Bison and Flex from FMINUS_DEPS_DIR, installed
set(FMINUS_BUILD_TESTS OFF)
set(FMINUS_BUILD_TOOLS OFF)
set(FMINUS_BUILD_EXAMPLES OFF)
set(FMINUS_WERROR OFF)                                    # third-party code never gets our -Werror
FetchContent_MakeAvailable(FMinus)
FetchContent_GetProperties(FMinus SOURCE_DIR _fp_fminus_dir)
if(FETCHCONTENT_SOURCE_DIR_FMINUS)
  fp_git(_fp_fminus_head "${_fp_fminus_dir}" rev-parse -q --verify "HEAD^{commit}")
  message(STATUS "${PROJECT_NAME}: FMinus from ${_fp_fminus_dir} as it is (HEAD ${_fp_fminus_head}), not the pin")
  set(_fp_fminus_commit "${_fp_fminus_head}+worktree")
else()
  fp_assert_commit("${_fp_fminus_dir}" ${FP_FMINUS_SHA} FMinus)
  set(_fp_fminus_commit "${FP_FMINUS_SHA}")
endif()
file(STRINGS "${_fp_fminus_dir}/cmake/FMinusPins.cmake" _fp_fminus_llvm_pin REGEX "^set\\(FMINUS_LLVM_VERSION ")
string(REPLACE "." "\\." _fp_llvm_re "${FP_FMINUS_LLVM}")
if(NOT _fp_fminus_llvm_pin MATCHES "[ \"]${_fp_llvm_re}\"?\\)")
  message(FATAL_ERROR "${PROJECT_NAME}: FMinus at ${_fp_fminus_dir} pins '${_fp_fminus_llvm_pin}', but FP_FMINUS_LLVM "
                      "is ${FP_FMINUS_LLVM}: move them together")
endif()
foreach(_t FMinus::FMinus FMinus::Runtime)
  if(NOT TARGET ${_t})
    message(FATAL_ERROR "${PROJECT_NAME}: FMinus at ${_fp_fminus_dir} defines no ${_t}")
  endif()
endforeach()
string(APPEND _fp_deps_txt "FMinus\t-\t${_fp_fminus_commit}\t${_fp_fminus_dir}\n")
string(APPEND _fp_deps_txt "FMinus/LLVM\t${FP_FMINUS_LLVM}\t-\t${_fp_llvm}\n")

file(WRITE "${CMAKE_BINARY_DIR}/deps.txt" "${_fp_deps_txt}")
message(STATUS "${PROJECT_NAME}: JUCE ${FP_JUCE_TAG}, bgfx.cmake ${FP_BGFX_TAG} (shaderc: ${_fp_shaderc}), "
               "FunkGui ${FP_FUNKGUI_TAG} from ${FP_FUNKGUI_REPO}, FMinus ${_fp_fminus_commit} on ${_fp_llvm}")

# ---- JUCE 8.0.4 under upstream Clang (Windows' clang-cl) -------------------------------------------------------------
# JUCE 8.0.4's AudioPluginInstance layout constructor is refused by upstream Clang (FunkGui's cmake/FunkGuiPlatform.cmake
# says why); AppleClang takes it. A consumer applies FunkGui's workaround in its own scope, before its targets: where the
# compiler refuses the pattern, -fdelayed-template-parsing (clang-cl takes it as it is).
if(NOT APPLE)
  include(CheckCXXSourceCompiles)
  check_cxx_source_compiles([=[
#include <cstddef>
#include <initializer_list>
struct B { B(); B(const std::initializer_list<const short[2]>&); };
struct D : B { template <std::size_t n> D(const short l[n][2]) : B(l) {} };
int main() { return 0; }
]=] FP_CXX_ACCEPTS_JUCE804_LAYOUT_CTOR)
  if(NOT FP_CXX_ACCEPTS_JUCE804_LAYOUT_CTOR)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-fdelayed-template-parsing>
                        $<$<COMPILE_LANGUAGE:CXX>:-Wno-delayed-template-parsing-in-cxx20>)
    message(STATUS "${PROJECT_NAME}: ${CMAKE_CXX_COMPILER_ID} refuses JUCE 8.0.4's AudioPluginInstance layout "
                   "constructor: -fdelayed-template-parsing")
  endif()
endif()
