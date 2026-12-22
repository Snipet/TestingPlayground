# cmake/Probes.cmake: the probe executables, their self-registered CTest tests and the lints (modelled on FSynth's
# cmake/FsynProbes.cmake, simplified: no goldens, no Mode scopes).
#
# A probe is one file under Tools/probes/<layer>/ whose first matching line registers it:
#
#   // PROBE name=<layer>.<name> timeout=<seconds>
#
# and whose body is PROBE(<layer>, <name>) { ... } (Tools/probes/common/Probe.h). Every probe runs for every product:
# fp_add_probes(<key>), which fp_add_product calls with that product's variables, compiles them all into one
# executable, <Name>_probes (a JUCE console app: the processor and the editor's Panel run headless in it, as that
# product's), and each registered probe becomes the CTest test <key>:<layer>.<name> (effect:dsp.swap,
# synth:dsp.swap), labelled `probe`, `<layer>` and `<key>`. Files without the line (rigs, helpers) register nothing.
# Tools/probes/common/ holds the main() and the helpers.
#
# A probe test passes on exit 0 (FunkGui's Harness: 1 = a spec row failed, 4 = a harness error). Probes use spec rows
# only (P.near, P.le, P.ge, P.in, P.eq), judged at once with their tolerance; there are no golden files, so a golden
# row (P.num, P.hash, ...) would report golden_missing (exit 3) and fail. A product's outputs (WAVs, PNGs) go to
# <build>/probe-out/<key>/, its results JSON to <build>/probe-results/<key>/, and the FunkGui preferences of a probe
# to <build>/sandbox/<key>/<probe>/ (never the user's ~/Library). <prefix>FACTORY=off: no probe's processor fetches the
# factory projects from the website (plugin.factorystore makes its own stores, over a scripted transport).
# <prefix>UPDATES=off: none checks for a new version, and no probe's editor meets the website's offer (plugin.updates and
# gui.updates make their own checks over a scripted transport, and turn it on for themselves). <prefix>WHATSNEW=off: no
# probe's editor meets What's new (gui.updates turns it on for its own rows). <prefix>GIT is
# CMake's GIT_EXECUTABLE (cmake/Deps.cmake's find_package(Git)): the git plugin.git runs (plugin/Git.h's find()).
#
# fp_add_lints(), once after every product: lint.exports (macOS and Linux) and lint.signature (macOS) over every
# product's bundles, lint.layers over the sources and lint.changelog over docs/changelog/'s entries, labelled `lint`.
include_guard(GLOBAL)

set(FP_PROBE_ROOT ${PROJECT_SOURCE_DIR}/Tools/probes)
file(GLOB_RECURSE FP_PROBE_SOURCES CONFIGURE_DEPENDS ${FP_PROBE_ROOT}/*.cpp)
# Tools/probes/installer/ is the installer's (cmake/Installer.cmake: one executable, no product's): never a product's.
list(FILTER FP_PROBE_SOURCES EXCLUDE REGEX "/Tools/probes/installer/")
# Windows: the probes that run the MCP server and the sandbox's helper as POSIX child processes are left out, and,
# with FP_WITH_GPU off, the one that needs FunkGui's GPU layer (its shaders and GPU pictures); plugin.linux (Linux's own
# folders, keyring, MCP folder, racing wheel and install script) runs on Linux alone. FP_PROBES_SKIPPED names them (the
# summary prints it).
set(FP_PROBES_SKIPPED "")
set(_fp_skip "")
if(FP_WINDOWS)
  list(APPEND _fp_skip plugin/mcp plugin/sandbox)
endif()
if(NOT FP_LINUX)
  list(APPEND _fp_skip plugin/linux)
endif()
if(NOT FP_WITH_GPU)
  list(APPEND _fp_skip gui/shaders)
endif()
if(_fp_skip)
  foreach(_p IN LISTS _fp_skip)
    list(FIND FP_PROBE_SOURCES "${FP_PROBE_ROOT}/${_p}.cpp" _i)
    if(_i GREATER_EQUAL 0)
      list(REMOVE_AT FP_PROBE_SOURCES ${_i})
      string(REPLACE "/" "." _n "${_p}")
      list(APPEND FP_PROBES_SKIPPED ${_n})
    endif()
  endforeach()
endif()

# fp_read_probes(<names-var> <file>...): the probes registered by these files' first `// PROBE` lines: <names-var> gets
# their <layer>.<name>s, in file order, and FP_PROBE_TIMEOUT_<name> each one's timeout (in the caller's scope).
macro(fp_read_probes _fp_out)
  set(${_fp_out} "")
  foreach(_f IN ITEMS ${ARGN})
    file(STRINGS ${_f} _hdr LIMIT_COUNT 1 REGEX "^// PROBE ")
    if(NOT _hdr)
      continue()
    endif()
    if(NOT _hdr MATCHES "^// PROBE name=([a-z][a-z0-9_]*)\\.([a-z][a-z0-9_]*) timeout=([0-9]+)$")
      message(FATAL_ERROR "${_f}: malformed probe line '${_hdr}' (wanted '// PROBE name=<layer>.<name> timeout=<s>')")
    endif()
    set(_layer ${CMAKE_MATCH_1})
    set(_name ${CMAKE_MATCH_1}.${CMAKE_MATCH_2})
    set(_timeout ${CMAKE_MATCH_3})
    get_filename_component(_dir ${_f} DIRECTORY)
    get_filename_component(_dir ${_dir} NAME)
    if(NOT _dir STREQUAL _layer)
      message(FATAL_ERROR "${_f}: probe ${_name} belongs in Tools/probes/${_layer}/")
    endif()
    if(_name IN_LIST ${_fp_out})
      message(FATAL_ERROR "${_f}: probe ${_name} is registered twice")
    endif()
    list(APPEND ${_fp_out} ${_name})
    set(FP_PROBE_TIMEOUT_${_name} ${_timeout})
  endforeach()
endmacro()

# The registered probes, read once: FP_PROBE_NAMES (<layer>.<name>, in file order) and FP_PROBE_TIMEOUT_<name>.
fp_read_probes(FP_PROBE_NAMES ${FP_PROBE_SOURCES})
list(LENGTH FP_PROBE_NAMES _fp_n)
message(STATUS "${PROJECT_NAME}: ${_fp_n} probes, each run for every product: ${FP_PROBE_NAMES}")
if(FP_PROBES_SKIPPED)
  message(STATUS "${PROJECT_NAME}: on this platform without: ${FP_PROBES_SKIPPED}")
endif()

# Each probe's timeout is its own line's, times FP_PROBE_TIMEOUT_SCALE: 2 on Windows, whose machines (and the LLVM a
# dev build of FMinus makes there, with assertions) compile and draw slower than the Macs the timeouts were set on.
if(FP_WINDOWS)
  set(_fp_scale 2)
else()
  set(_fp_scale 1)
endif()
set(FP_PROBE_TIMEOUT_SCALE ${_fp_scale} CACHE STRING "Each probe's timeout is its line's times this")
if(NOT FP_PROBE_TIMEOUT_SCALE MATCHES "^[1-9][0-9]*$")
  message(FATAL_ERROR "FP_PROBE_TIMEOUT_SCALE is '${FP_PROBE_TIMEOUT_SCALE}': a whole number from 1")
endif()

# fp_add_probes(<key>): the product's probe executable and its tests (from the caller's PRODUCT_* and FP_* variables).
function(fp_add_probes key)
  set(FP_PROBES ${PRODUCT_NAME}_probes)
  juce_add_console_app(${FP_PROBES} PRODUCT_NAME "${FP_PROBES}" VERSION ${PRODUCT_VERSION})
  set(_fp_probe_own ${FP_PLUGIN_SOURCES} ${FP_EDITOR_SOURCES} ${FP_CREATE_EDITOR_GENERIC} ${FP_PROBE_SOURCES}
                    ${FP_NOGPU_SHARED})
  if(FP_LINUX AND FP_WITH_GPU)
    # The code window, which plugin.linux opens on the X display (the editor's factory stays the generic one).
    list(APPEND _fp_probe_own ${FP_SOURCE_ROOT}/editor/gpu/CodeWindow.cpp)
  endif()
  target_sources(${FP_PROBES} PRIVATE ${_fp_probe_own})
  fp_warn_sources(${_fp_probe_own})
  target_include_directories(${FP_PROBES} PRIVATE ${FP_SOURCE_ROOT} ${FP_GENERATED_DIR} ${FP_PROBE_ROOT}/common
                             ${FP_BUILD_COMMIT_DIR})
  add_dependencies(${FP_PROBES} fp_build_commit)
  if(FP_WINDOWS)
    # <unistd.h>'s few calls over the C runtime (Tools/probes/common/win/): a probe that calls getpid or setenv, as on
    # macOS, includes it, and Windows has none.
    target_include_directories(${FP_PROBES} PRIVATE ${FP_PROBE_ROOT}/common/win)
  endif()
  # PROBE_SOURCE_DIR: the source tree, where plugin.factory finds scripts/import-factory.py and products/, and the
  # probes their fixtures (the made-up factory set: Tools/probes/fixtures/factory-set/).
  # FP_PROBES: the plugin's sources as the probes compile them, with their test seams (FactoryStore.h's
  # useConfigForTests: the fixtures' keys; Factory.h's publishForTests: a made-up set); the plugin itself is compiled
  # without, so it has no such call.
  target_compile_definitions(${FP_PROBES} PRIVATE FP_PROBES=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
                                                 PROBE_DEFAULT_OUT_DIR="${CMAKE_BINARY_DIR}/probe-out/${key}"
                                                 PROBE_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
  # juce_audio_formats: the samples' readers (plugin/AssetFiles.cpp), as the plugin has them through juce_audio_utils.
  target_link_libraries(${FP_PROBES} PRIVATE
      ${PRODUCT_NAME}_dsp fp_flags fp_xz FunkGui::core FunkGui::harness
      juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)
  if(FP_WITH_GPU)
    target_link_libraries(${FP_PROBES} PRIVATE FunkGui::gpu)
  endif()
  if(APPLE)
    target_link_libraries(${FP_PROBES} PRIVATE "-framework ImageIO" "-framework CoreGraphics")   # ChatImages.cpp
    target_link_libraries(${FP_PROBES} PRIVATE "-framework CoreServices")   # FolderWatch.cpp: FSEvents
    target_link_libraries(${FP_PROBES} PRIVATE compression)   # ProjectExport.cpp
    target_link_libraries(${FP_PROBES} PRIVATE "-framework Security" "-framework CoreFoundation")   # Verify.cpp
  elseif(FP_WINDOWS)
    target_link_libraries(${FP_PROBES} PRIVATE ${FP_WINDOWS_LIBS} dbghelp)   # dbghelp: ProbeMain.cpp's crash report
    # The main thread's stack as macOS and Linux give theirs, 8 MB, not Windows' 1 MB: a probe's function keeps several
    # Processors (185 KB each) on it at once, up to 960 KB, with the calls below them. (The threads a probe starts take
    # it too, as their default; in a host the plugin's threads have the host's.)
    target_link_options(${FP_PROBES} PRIVATE /STACK:8388608)
  elseif(FP_LINUX)
    target_link_libraries(${FP_PROBES} PRIVATE ${FP_LINUX_LIBS})
  endif()
  if(FP_LTO)
    target_link_options(${FP_PROBES} PRIVATE $<$<CONFIG:Release>:-flto>)  # the DSP library holds bitcode there
  endif()
  funkgui_configure_product(${FP_PROBES} PRODUCT ${PRODUCT_NAME} OBJC_PREFIX ${PRODUCT_OBJC_PREFIX}
                            ENV_PREFIX ${PRODUCT_ENV_PREFIX} PREFS_FOLDER ${PRODUCT_NAME})
  funkgui_compile_shaders(${FP_PROBES})                   # FunkGui::gpu's embedded shaders (the shaders' registry)
  # At the top of the build tree (build-dev/<Name>_probes), not in JUCE's artefacts folder.
  set_target_properties(${FP_PROBES} PROPERTIES EXCLUDE_FROM_ALL TRUE RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  add_dependencies(probes ${FP_PROBES})                    # `probes` builds every product's (the presets name it)
  add_dependencies(${FP_PROBES} ${FP_MCP} ${FP_SANDBOX} ${FP_RENDER} ${FP_MCP}_mcpb)
                                                          # plugin.mcp and plugin.sandbox run the product's MCP server and
                                                          # the sandbox's helper beside it, plugin.render the renderer
                                                          # (and looks in the extension)

  set(_p ${PRODUCT_ENV_PREFIX})
  foreach(_name IN LISTS FP_PROBE_NAMES)
    string(REGEX MATCH "^[^.]+" _layer ${_name})
    set(_test ${key}:${_name})
    set(_sb ${CMAKE_BINARY_DIR}/sandbox/${key}/${_name})
    add_test(NAME ${_test}
             COMMAND $<TARGET_FILE:${FP_PROBES}> ${_name}
                     --golden-root ${PROJECT_SOURCE_DIR}/tests/golden --arch ${FP_ARCH}
                     --bless-to ${CMAKE_BINARY_DIR}/golden-candidates/${key}
                     --results ${CMAKE_BINARY_DIR}/probe-results/${key})
    math(EXPR _timeout "${FP_PROBE_TIMEOUT_${_name}} * ${FP_PROBE_TIMEOUT_SCALE}")
    set_tests_properties(${_test} PROPERTIES
        LABELS "probe;${_layer};${key}"
        TIMEOUT ${_timeout}
        ENVIRONMENT "PROBE_OUT_DIR=${CMAKE_BINARY_DIR}/probe-out/${key};${_p}PREFS_DIR=${_sb};${_p}FACTORY=off;${_p}UPDATES=off;${_p}WHATSNEW=off;${_p}SHADERC=${FP_SHADERC};${_p}MCP_DIR=${_sb}/mcp;${_p}MCP_SERVER=$<TARGET_FILE:${FP_MCP}>;${_p}RENDER=$<TARGET_FILE:${FP_RENDER}>;${_p}GIT=${GIT_EXECUTABLE}")
  endforeach()
endfunction()

# fp_add_lints(): the lints, once, over what every product built.
function(fp_add_lints)
  if(APPLE OR FP_LINUX)
  # ---- the export lint: each built bundle exports its entry points only (CMakeLists.txt says why) ------------------
  get_property(_fp_bundles GLOBAL PROPERTY FP_EXPORT_BUNDLES)
  add_test(NAME lint.exports COMMAND ${CMAKE_COMMAND} "-DFP_BUNDLES=${_fp_bundles}"
                                     -P ${PROJECT_SOURCE_DIR}/cmake/LintExports.cmake)
  set_tests_properties(lint.exports PROPERTIES LABELS "lint" TIMEOUT 120)
  endif()   # a Windows DLL exports only what is marked

  if(APPLE)
  # ---- the signature lint: each built bundle's signature holds (a host refuses one whose seal does not) -----------
  get_property(_fp_signed GLOBAL PROPERTY FP_SIGNED_BUNDLES)
  add_test(NAME lint.signature COMMAND ${CMAKE_COMMAND} "-DFP_BUNDLES=${_fp_signed}"
                                       -P ${PROJECT_SOURCE_DIR}/cmake/LintSignature.cmake)
  set_tests_properties(lint.signature PROPERTIES LABELS "lint" TIMEOUT 120)
  endif()   # APPLE: nothing is signed on Windows or Linux

  # ---- the layer lint: Source/dsp and Source/fsdsp are JUCE-free and FunkGui-free ------------------------------------
  add_test(NAME lint.layers COMMAND ${CMAKE_COMMAND} -DFP_SOURCE_DIR=${PROJECT_SOURCE_DIR}
                                    -P ${PROJECT_SOURCE_DIR}/cmake/LintLayers.cmake)
  set_tests_properties(lint.layers PROPERTIES LABELS "lint" TIMEOUT 60)

  # ---- the changelog lint: docs/changelog/'s entries well formed, CHANGELOG.md's Unreleased heading there ------------
  add_test(NAME lint.changelog COMMAND ${CMAKE_COMMAND} -DFP_SOURCE_DIR=${PROJECT_SOURCE_DIR}
                                       -P ${PROJECT_SOURCE_DIR}/cmake/LintChangelog.cmake)
  set_tests_properties(lint.changelog PROPERTIES LABELS "lint" TIMEOUT 60)
endfunction()
