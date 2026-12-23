# cmake/LintLayers.cmake: the layer rules, as the CTest test lint.layers (cmake -DFP_SOURCE_DIR=<root> -P <this>).
#
# Source/dsp/**, Source/fsdsp/** and Source/fminus/** are plain C++: std and the SIMD intrinsics only (and FMinus's
# public API, fminus/FMinus.h). They include nothing from JUCE, FunkGui, Source/plugin or Source/editor, so the
# algorithms build and run in any host (a probe, a benchmark, another plugin) and the audio code cannot reach the GUI.
# The DSP library has no JUCE include path, so such an include already fails to compile; this test names the line.
#
# FMinus's internals ("frontend/...", "ir/...", "jit/...", "support/...", "runtime/...", its circuit compiler's
# "circuit/...") and LLVM's headers appear nowhere in Source/: FMinus's public headers, fminus/FMinus.h and
# fminus/Circuit.h (the circuit compiler's: Source/fminus/Circuits.cpp and Source/dsp/SelfTester.cpp), are the way in
# (FMinus::FMinus gives no other include path, so such an include already fails to compile; this test names the line).
if(NOT FP_SOURCE_DIR)
  message(FATAL_ERROR "LintLayers.cmake: pass -DFP_SOURCE_DIR=<project root>")
endif()
file(GLOB_RECURSE _files ${FP_SOURCE_DIR}/Source/dsp/* ${FP_SOURCE_DIR}/Source/fsdsp/* ${FP_SOURCE_DIR}/Source/fminus/*)
set(_bad "")
foreach(_f IN LISTS _files)
  if(NOT _f MATCHES "\\.(h|hpp|cpp|cc|inl|def)$")
    continue()
  endif()
  # <juce_...>, <funkgui/...>, "plugin/..." or "editor/..." (after any ../), or a path through a plugin/ or editor/
  # directory ("../../Source/plugin/Processor.h").
  set(_re "^[ \t]*#[ \t]*include[ \t]*[<\"]")
  string(APPEND _re "((\\.\\./)*(juce_|funkgui/|plugin/|editor/|JuceHeader)|[^>\"]*/(plugin|editor)/)")
  file(STRINGS ${_f} _lines REGEX "${_re}")
  foreach(_l IN LISTS _lines)
    file(RELATIVE_PATH _rel ${FP_SOURCE_DIR} ${_f})
    string(STRIP "${_l}" _l)
    list(APPEND _bad "${_rel}: ${_l}")
  endforeach()
endforeach()
if(_bad)
  list(JOIN _bad "\n  " _msg)
  message(FATAL_ERROR "lint.layers: Source/dsp, Source/fsdsp and Source/fminus must not include JUCE, FunkGui, plugin/ "
                      "or editor/:\n  ${_msg}")
endif()

# Source/sandbox/** (the GUI sandbox's helper, CMakeLists.txt's FP_SANDBOX_SHARED) draws a .gui file with the editor's
# .gui code and reads programs without compiling them: it includes nothing of the plugin (Source/plugin), of the audio
# side (dsp/Engine.h, Compiler.h, Measure.h) or of what compiles a program (fminus/Patch.h, FMinus and its circuit
# compiler, fminus/Circuit.h, and the netlists' generator, fminus/Circuits.h), nor the editor's Panel, which holds all
# of those.
file(GLOB_RECURSE _sandbox ${FP_SOURCE_DIR}/Source/sandbox/*)
set(_inPlugin "")
foreach(_f IN LISTS _sandbox)
  if(NOT _f MATCHES "\\.(h|hpp|cpp|cc|mm|inl)$")
    continue()
  endif()
  file(STRINGS ${_f} _lines REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"]((\\.\\./)*plugin/|fminus/Patch\\.h|fminus/FMinus\\.h|fminus/Circuits?\\.h|dsp/(Engine|Compiler|Measure)\\.h|editor/Panel\\.h)")
  foreach(_l IN LISTS _lines)
    file(RELATIVE_PATH _rel ${FP_SOURCE_DIR} ${_f})
    string(STRIP "${_l}" _l)
    list(APPEND _inPlugin "${_rel}: ${_l}")
  endforeach()
endforeach()
if(_inPlugin)
  list(JOIN _inPlugin "\n  " _msg)
  message(FATAL_ERROR "lint.layers: Source/sandbox holds no plugin, audio or compiler code (the GUI sandbox's helper "
                      "links none):\n  ${_msg}")
endif()

file(GLOB_RECURSE _all ${FP_SOURCE_DIR}/Source/*)
set(_inside "")
foreach(_f IN LISTS _all)
  if(NOT _f MATCHES "\\.(h|hpp|cpp|cc|mm|inl|def)$")
    continue()
  endif()
  file(STRINGS ${_f} _lines REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"](llvm/|llvm-c/|frontend/|ir/|jit/|support/|runtime/|circuit/)")
  foreach(_l IN LISTS _lines)
    file(RELATIVE_PATH _rel ${FP_SOURCE_DIR} ${_f})
    string(STRIP "${_l}" _l)
    list(APPEND _inside "${_rel}: ${_l}")
  endforeach()
endforeach()
if(_inside)
  list(JOIN _inside "\n  " _msg)
  message(FATAL_ERROR "lint.layers: FMinus's internals, its circuit compiler's and LLVM stay inside FMinus (include "
                      "fminus/FMinus.h and fminus/Circuit.h, its public API):\n  ${_msg}")
endif()

# The schematic's model, Source/fminus/CirDoc.* and CirLayout.*, is FMinus-free as well, so that every layer may use it
# (the editor's view, the chat's tools, a probe without a compiler): of the project it includes only fminus/CirDoc.h,
# fminus/CirLayout.h, fminus/Lang.h and dsp/Sources.h (none of which reaches FMinus), else the standard library's
# headers.
file(GLOB _cir ${FP_SOURCE_DIR}/Source/fminus/CirDoc.* ${FP_SOURCE_DIR}/Source/fminus/CirLayout.*)
set(_cirBad "")
foreach(_f IN LISTS _cir)
  file(STRINGS ${_f} _lines REGEX "^[ \t]*#[ \t]*include")
  foreach(_l IN LISTS _lines)
    if(_l MATCHES "^[ \t]*#[ \t]*include[ \t]*\"(fminus/(CirDoc|CirLayout|Lang)\\.h|dsp/Sources\\.h)\""
       OR _l MATCHES "^[ \t]*#[ \t]*include[ \t]*<[a-z_]+>")
      continue()
    endif()
    file(RELATIVE_PATH _rel ${FP_SOURCE_DIR} ${_f})
    string(STRIP "${_l}" _l)
    list(APPEND _cirBad "${_rel}: ${_l}")
  endforeach()
endforeach()
if(_cirBad)
  list(JOIN _cirBad "\n  " _msg)
  message(FATAL_ERROR "lint.layers: the schematic's model (Source/fminus/CirDoc, CirLayout) is FMinus-free: it includes "
                      "only fminus/CirDoc.h, fminus/CirLayout.h, fminus/Lang.h, dsp/Sources.h and the standard "
                      "library:\n  ${_msg}")
endif()
# Source/render/** (the headless renderer, CMakeLists.txt's FP_RENDER_SHARED) renders with the DSP library and reads the
# tools' JSON with Source/plugin/ChatScenario.cpp, which it compiles too: of the plugin it includes
# plugin/ChatScenario.h alone, of JUCE juce_core alone, nothing of the editor or of FunkGui. ChatScenario.cpp in turn
# includes of the plugin its own header, plugin/ClaudeApi.h (for its inline JSON helper) and plugin/Json.h (all inline,
# juce_core) alone, so what reaches the processor (the host's rate, the recording) stays in ChatCaptured.cpp; a link that
# needed more would fail anyway, and this names the line.
file(GLOB_RECURSE _render ${FP_SOURCE_DIR}/Source/render/*)
list(APPEND _render ${FP_SOURCE_DIR}/Source/plugin/ChatScenario.cpp)
set(_renderBad "")
foreach(_f IN LISTS _render)
  if(NOT _f MATCHES "\\.(h|hpp|cpp|cc|mm|inl)$")
    continue()
  endif()
  if(_f MATCHES "/plugin/ChatScenario\\.cpp$")
    set(_allowed "plugin/(ChatScenario|ClaudeApi|Json)\\.h")
  else()
    set(_allowed "plugin/ChatScenario\\.h")
  endif()
  file(STRINGS ${_f} _lines REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"]((\\.\\./)*(plugin|editor)/|funkgui/|juce_|JuceHeader)")
  foreach(_l IN LISTS _lines)
    if(_l MATCHES "[<\"](${_allowed}|juce_core/juce_core\\.h)[>\"]")
      continue()
    endif()
    file(RELATIVE_PATH _rel ${FP_SOURCE_DIR} ${_f})
    string(STRIP "${_l}" _l)
    list(APPEND _renderBad "${_rel}: ${_l}")
  endforeach()
endforeach()
if(_renderBad)
  list(JOIN _renderBad "\n  " _msg)
  message(FATAL_ERROR "lint.layers: the headless renderer (Source/render, and the plugin/ChatScenario.cpp it compiles) "
                      "holds no processor, editor or FunkGui code, and of JUCE juce_core alone:\n  ${_msg}")
endif()

# A std::string's bytes become a juce::String through juceText alone (Source/text/JuceText.h, which says why):
# juce::String::fromUTF8 only with a literal beside it.
set(_unsized "")
foreach(_f IN LISTS _all)
  if(NOT _f MATCHES "\\.(h|hpp|cpp|cc|mm|inl)$" OR _f MATCHES "/text/JuceText\\.h$")
    continue()
  endif()
  file(STRINGS ${_f} _lines REGEX "fromUTF8[ \t]*\\((\\)|[^\")]|$)")
  foreach(_l IN LISTS _lines)
    file(RELATIVE_PATH _rel ${FP_SOURCE_DIR} ${_f})
    string(REPLACE ";" "" _l "${_l}")
    string(STRIP "${_l}" _l)
    list(APPEND _unsized "${_rel}: ${_l}")
  endforeach()
endforeach()
if(_unsized)
  list(JOIN _unsized "\n  " _msg)
  message(FATAL_ERROR "lint.layers: juce::String::fromUTF8 with no size writes past its buffer when the bytes are no "
                      "UTF-8: juceText (text/JuceText.h) takes them:\n  ${_msg}")
endif()

list(LENGTH _files _n)
list(LENGTH _sandbox _ns)
list(LENGTH _cir _nc)
list(LENGTH _render _nr)
message(STATUS "lint.layers: ${_n} files under Source/dsp, Source/fsdsp and Source/fminus, no JUCE/FunkGui/plugin/"
               "editor include; ${_ns} under Source/sandbox, no plugin, audio or compiler include; FMinus through "
               "fminus/FMinus.h and fminus/Circuit.h only; ${_nc} of the schematic's model, FMinus-free; ${_nr} of the "
               "renderer's, no processor, editor or FunkGui include")
