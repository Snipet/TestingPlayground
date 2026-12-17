# cmake/EditorBench.cmake: the editor bench (Tools/editor-bench/main.cpp), a developer's tool: outside `all`, never
# installed, never run by a test. fp_add_editor_bench(<key>), after the products: the target <key>-editor-bench,
# <build>/<Name>EditorBench, which makes N instances of the product's processor, each with its real editor, and prints
# what opening them cost as JSON (README, "Measuring a build").
#
# It links the plugin's own shared code (the static library <Name> that JUCE's format wrappers link) with that
# library's include folders and definitions, as JUCE gives a wrapper (JUCEUtils.cmake's _juce_link_plugin_wrapper): the
# editor it opens is the one a host gets, FunkGui's EditorHost (gpu/CreateEditorGpu.cpp), or the CPU host with
# FP_WITH_GPU off, built exactly as the plugin's. It needs nothing of the product but products/<key>.cmake and that
# target, so .github/workflows/measure.yml can put the same bench into a tree from before it (this file, the bench's
# folder, and the include and the loop at the end of CMakeLists.txt) and measure both sides with one tool.
include_guard(GLOBAL)

function(fp_add_editor_bench key)
  unset(PRODUCT_NAME)
  include(${PROJECT_SOURCE_DIR}/products/${key}.cmake)
  if(NOT TARGET ${PRODUCT_NAME})
    message(FATAL_ERROR "fp_add_editor_bench(${key}): no target ${PRODUCT_NAME} (call it after the products)")
  endif()
  set(_bench ${key}-editor-bench)
  set(_src ${PROJECT_SOURCE_DIR}/Tools/editor-bench/main.cpp)
  add_executable(${_bench} EXCLUDE_FROM_ALL ${_src})
  fp_warn_sources(${_src})
  set_target_properties(${_bench} PROPERTIES OUTPUT_NAME ${PRODUCT_NAME}EditorBench
                                             RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  target_include_directories(${_bench} PRIVATE $<TARGET_PROPERTY:${PRODUCT_NAME},INCLUDE_DIRECTORIES>)
  target_compile_definitions(${_bench} PRIVATE $<TARGET_PROPERTY:${PRODUCT_NAME},COMPILE_DEFINITIONS>
                                               FP_BENCH_GPU=$<BOOL:${FP_WITH_GPU}>)
  if(FP_SHADERC)
    # where a .gui file's shaders are built, as the probes have it (<PREFIX>SHADERC), unless the caller sets it
    target_compile_definitions(${_bench} PRIVATE "FP_BENCH_SHADERC=\"${FP_SHADERC}\"")
  endif()
  target_link_libraries(${_bench} PRIVATE ${PRODUCT_NAME} fp_flags)
  if(FP_WINDOWS)
    target_link_libraries(${_bench} PRIVATE psapi)      # GetProcessMemoryInfo
  endif()
endfunction()
