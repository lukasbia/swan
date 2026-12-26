cmake_minimum_required(VERSION 3.16)
project(e VERSION 1.0.0 LANGUAGES C CXX)

set(ELANG_VERSION "${PROJECT_VERSION}" CACHE STRING "e compiler version")

# Discover the LLVM development files independently from clang.exe.
# Self-hosted runners may install the compiler and LLVM SDK in different roots.
# No LLVMConfig.cmake or llvm-config executable is required.
set(ELANG_LLVM_ROOT "" CACHE PATH "LLVM installation root")
set(ELANG_LLVM_INCLUDE_HINT "" CACHE PATH "Directory containing llvm/IR/Module.h")
set(ELANG_LLVM_LIBRARY_HINT "" CACHE PATH "Directory containing the LLVM import library")

find_program(ELANG_CLANG_EXECUTABLE NAMES clang clang.exe)
if(NOT ELANG_LLVM_ROOT AND ELANG_CLANG_EXECUTABLE)
    get_filename_component(ELANG_CLANG_BIN "${ELANG_CLANG_EXECUTABLE}" DIRECTORY)
    get_filename_component(ELANG_LLVM_ROOT "${ELANG_CLANG_BIN}" DIRECTORY)
endif()

set(_elang_llvm_roots
    "${ELANG_LLVM_ROOT}"
    "$ENV{LLVM_ROOT}"
    "$ENV{LLVM_HOME}"
    "$ENV{LLVM_PATH}"
    "$ENV{LLVM_INSTALL_DIR}"
    "$ENV{LLVM_DIR}"
    ${CMAKE_PREFIX_PATH}
)
set(_elang_llvm_include_hints
    "${ELANG_LLVM_INCLUDE_HINT}"
    "$ENV{LLVM_INCLUDE_DIR}"
    "$ENV{LLVM_INCLUDE_DIRS}"
)
set(_elang_llvm_library_hints
    "${ELANG_LLVM_LIBRARY_HINT}"
    "$ENV{LLVM_LIBRARY_DIR}"
    "$ENV{LLVM_LIBRARY_DIRS}"
)
foreach(_root IN LISTS _elang_llvm_roots)
    if(_root)
        list(APPEND _elang_llvm_include_hints "${_root}/include")
        list(APPEND _elang_llvm_library_hints "${_root}/lib" "${_root}/lib64")
    endif()
endforeach()

find_path(LLVM_INCLUDE_DIR
    NAMES llvm/IR/Module.h
    HINTS ${_elang_llvm_include_hints}
    PATH_SUFFIXES include
)
if(NOT LLVM_INCLUDE_DIR)
    message(FATAL_ERROR
        "LLVM headers were not found (expected llvm/IR/Module.h). "
        "Set LLVM_INCLUDE_DIR or ELANG_LLVM_INCLUDE_HINT to the LLVM SDK include directory. "
        "Searched roots: ${_elang_llvm_roots}"
    )
endif()

find_library(ELANG_LLVM_LIBRARY
    NAMES LLVM LLVM-23 LLVM-22 LLVM-21 LLVM-20 LLVM-19 LLVM-18
    HINTS ${_elang_llvm_library_hints}
    PATH_SUFFIXES lib lib64
)
if(NOT ELANG_LLVM_LIBRARY)
    message(FATAL_ERROR
        "LLVM import library was not found. Set LLVM_LIBRARY_DIR or ELANG_LLVM_LIBRARY_HINT "
        "to the directory containing the LLVM library."
    )
endif()
message(STATUS "e LLVM headers: ${LLVM_INCLUDE_DIR}")
message(STATUS "e LLVM library: ${ELANG_LLVM_LIBRARY}")
set(ELANG_LLVM_LIBS "${ELANG_LLVM_LIBRARY}")

# The compiler implementation is C++17. Use the host toolchain to build elang;
# e source compilation will use LLVM APIs directly, not a compiler driver.

message(STATUS "e version: ${ELANG_VERSION}")
message(STATUS "e host C compiler: ${CMAKE_C_COMPILER}")
message(STATUS "e host C++ compiler: ${CMAKE_CXX_COMPILER}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
find_package(Threads REQUIRED)

enable_testing()

add_library(e_runtime STATIC runtime/src/memory.cpp runtime/src/event_log.cpp runtime/src/runtime_context.cpp runtime/src/channel.cpp runtime/Runtime.cpp)
target_include_directories(e_runtime PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/runtime/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
set_target_properties(e_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(e_runtime PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(e_runtime PUBLIC Threads::Threads)
install(DIRECTORY runtime/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

add_library(e_ui_runtime runtime/src/ui.cpp runtime/src/ui_animation.cpp)
target_include_directories(e_ui_runtime PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/runtime/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_options(e_ui_runtime PRIVATE -Wall -Wextra -Wpedantic)
set_target_properties(e_ui_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(e_ui_runtime PUBLIC e_runtime)

add_executable(e_ui_runtime_tests tests/runtime_ui_tests.cpp)
target_link_libraries(e_ui_runtime_tests PRIVATE e_ui_runtime)
target_compile_options(e_ui_runtime_tests PRIVATE -UNDEBUG)
add_test(NAME e_ui_runtime_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_ui_runtime_tests>)

add_executable(e_ui_animation_tests tests/runtime_ui_animation_tests.cpp)
target_link_libraries(e_ui_animation_tests PRIVATE e_ui_runtime)
target_compile_options(e_ui_animation_tests PRIVATE -UNDEBUG)
add_test(NAME e_ui_animation_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_ui_animation_tests>)

add_executable(e_runtime_memory_tests tests/runtime_memory_tests.cpp)
target_link_libraries(e_runtime_memory_tests PRIVATE e_runtime)
target_compile_options(e_runtime_memory_tests PRIVATE -UNDEBUG)
add_test(NAME e_runtime_memory_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_runtime_memory_tests>)

add_executable(e_runtime_api_tests tests/runtime_api_tests.cpp)
target_link_libraries(e_runtime_api_tests PRIVATE e_runtime)
target_compile_options(e_runtime_api_tests PRIVATE -UNDEBUG)
add_test(NAME e_runtime_api_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_runtime_api_tests>)

add_executable(e_runtime_event_log_tests tests/runtime_event_log_tests.cpp)
target_link_libraries(e_runtime_event_log_tests PRIVATE e_runtime)
target_compile_options(e_runtime_event_log_tests PRIVATE -UNDEBUG)
add_test(NAME e_runtime_event_log_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_runtime_event_log_tests>)

add_executable(e_runtime_context_tests tests/runtime_context_tests.cpp)
target_link_libraries(e_runtime_context_tests PRIVATE e_runtime)
target_compile_options(e_runtime_context_tests PRIVATE -UNDEBUG)
add_test(NAME e_runtime_context_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_runtime_context_tests>)
set_tests_properties(e_runtime_context_tests PROPERTIES TIMEOUT 30)

add_library(elang_lexer
    elang/src/Lexer.cpp
)
target_include_directories(elang_lexer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_options(elang_lexer PRIVATE -Wall -Wextra -Wpedantic)

add_library(e_macro_expansion elang/src/MacroExpansion.cpp)
target_include_directories(e_macro_expansion PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(e_macro_expansion PUBLIC elang_lexer)
target_compile_options(e_macro_expansion PRIVATE -Wall -Wextra -Wpedantic)

add_library(elang_parser elang/src/Parser.cpp)
target_include_directories(elang_parser PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(elang_parser PUBLIC elang_lexer)
target_compile_options(elang_parser PRIVATE -Wall -Wextra -Wpedantic)

add_library(elang_semantic elang/src/SemanticAnalyzer.cpp elang/src/TraitResolution.cpp)
target_include_directories(elang_semantic PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(elang_semantic PUBLIC elang_parser)
target_compile_options(elang_semantic PRIVATE -Wall -Wextra -Wpedantic)

add_library(elang_ir
    elang/src/IR.cpp
)

target_include_directories(elang_ir PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(elang_ir PUBLIC elang_semantic)

target_compile_options(elang_ir PRIVATE -Wall -Wextra -Wpedantic)

add_library(elang_optimizer elang/src/Optimizer.cpp)
target_include_directories(elang_optimizer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(elang_optimizer PUBLIC elang_ir)
target_compile_options(elang_optimizer PRIVATE -Wall -Wextra -Wpedantic)

# Native code generation is implemented exclusively by the LLVM backend.

add_executable(elang_ir_optimizer_tests tests/ir_optimizer_tests.cpp)
target_link_libraries(elang_ir_optimizer_tests PRIVATE elang_optimizer)
target_compile_options(elang_ir_optimizer_tests PRIVATE -UNDEBUG)
add_test(NAME elang_ir_optimizer_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang_ir_optimizer_tests>)

add_library(elang_compiler elang/src/Compiler.cpp)
target_include_directories(elang_compiler PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(elang_compiler PUBLIC elang_optimizer e_macro_expansion)
target_compile_options(elang_compiler PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(elang_compiler PRIVATE
    ELANG_STDLIB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/stdlib"
    ELANG_INSTALL_STDLIB_DIR="${CMAKE_INSTALL_FULL_DATADIR}/e/stdlib"
)

add_executable(elang-lex elang/tools/elang-lex.cpp)
target_link_libraries(elang-lex PRIVATE elang_lexer)
target_compile_definitions(elang-lex PRIVATE ELANG_VERSION="${ELANG_VERSION}")

add_executable(elang elang/tools/elang.cpp)
target_link_libraries(elang PRIVATE elang_compiler)
target_compile_definitions(elang PRIVATE ELANG_VERSION="${ELANG_VERSION}")
add_dependencies(elang e_runtime e_ui_runtime)
target_compile_definitions(elang PRIVATE
    ELANG_RUNTIME_LIBRARY_PATH="$<TARGET_FILE:e_runtime>"
    ELANG_INSTALL_RUNTIME_LIBRARY_PATH="${CMAKE_INSTALL_FULL_LIBDIR}/${CMAKE_STATIC_LIBRARY_PREFIX}e_runtime${CMAKE_STATIC_LIBRARY_SUFFIX}"
    ELANG_RUNTIME_LIBRARY_FILENAME="$<TARGET_FILE_NAME:e_runtime>"
    ELANG_UI_RUNTIME_LIBRARY_PATH="$<TARGET_FILE:e_ui_runtime>"
    ELANG_UI_RUNTIME_LIBRARY_FILENAME="$<TARGET_FILE_NAME:e_ui_runtime>"
    ELANG_INSTALL_LIBDIR="${CMAKE_INSTALL_LIBDIR}"
)

add_executable(elang_compiler_tests tests/compiler_tests.cpp)
target_link_libraries(elang_compiler_tests PRIVATE elang_compiler)
target_compile_options(elang_compiler_tests PRIVATE -UNDEBUG)
target_compile_definitions(elang_compiler_tests PRIVATE
    ELANG_TEST_STDLIB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/stdlib"
)
add_test(NAME elang_compiler_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang_compiler_tests>)

add_executable(elang_lexer_tests tests/lexer_tests.cpp)
target_link_libraries(elang_lexer_tests PRIVATE elang_lexer)
target_compile_options(elang_lexer_tests PRIVATE -UNDEBUG)
add_test(NAME elang_lexer_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang_lexer_tests>)

add_executable(elang_semantic_tests tests/semantic_tests.cpp)
target_link_libraries(elang_semantic_tests PRIVATE elang_semantic)
target_compile_options(elang_semantic_tests PRIVATE -UNDEBUG)
add_test(NAME elang_semantic_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang_semantic_tests>)

add_executable(elang_ir_tests tests/ir_tests.cpp)

target_link_libraries(elang_ir_tests PRIVATE elang_ir)

target_compile_options(elang_ir_tests PRIVATE -UNDEBUG)

add_test(NAME elang_ir_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang_ir_tests>)

add_executable(elang_parser_smoke tests/parser_smoke.cpp)
target_link_libraries(elang_parser_smoke PRIVATE elang_parser)
target_compile_options(elang_parser_smoke PRIVATE -UNDEBUG)
add_test(NAME elang_parser_smoke COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang_parser_smoke>)

# Exercise the actual command-line programs, not only their underlying libraries.
add_test(NAME elang_valid_source
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1
        -Program $<TARGET_FILE:elang>
        -ArgumentList ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.e
)
add_test(NAME elang_eui_import
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/eui_smoke_test.ps1
        -Program $<TARGET_FILE:elang>
        -Source ${CMAKE_CURRENT_SOURCE_DIR}/examples/eui_smoke.e
        -Output ${CMAKE_CURRENT_BINARY_DIR}/eui_smoke_test.exe
        -Stdlib ${CMAKE_CURRENT_SOURCE_DIR}/stdlib
)
add_test(NAME elang_std_sort
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/std_sort_test.ps1
        -Program $<TARGET_FILE:elang>
        -Source ${CMAKE_CURRENT_SOURCE_DIR}/examples/std_sort.e
        -Output ${CMAKE_CURRENT_BINARY_DIR}/std_sort_test.exe
)
add_test(NAME elang_multiple_sources
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1
        -Program $<TARGET_FILE:elang>
        -ArgumentList ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.e ${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.e
)
add_test(NAME elang_invalid_source
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.ps1
        -Program $<TARGET_FILE:elang>
        -Source ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/invalid.e
        -ExpectedExit 1
)
add_test(NAME elang_missing_file
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.ps1
        -Program $<TARGET_FILE:elang>
        -Source ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/does-not-exist.e
        -ExpectedExit 2
)
add_test(NAME elang_rejects_c_emission
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.ps1
        -Program $<TARGET_FILE:elang>
        -Source --emit-c
        -ExpectedExit 2
)
add_test(NAME elang_version COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang> -ArgumentList --version)
set_tests_properties(elang_version PROPERTIES PASS_REGULAR_EXPRESSION "elang ${ELANG_VERSION}")
add_test(NAME elang_help COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang> -ArgumentList --help)
set_tests_properties(elang_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: elang")
add_test(NAME e_lex_version COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang-lex> -ArgumentList --version)
set_tests_properties(e_lex_version PROPERTIES PASS_REGULAR_EXPRESSION "elang-lex ${ELANG_VERSION}")
add_test(NAME e_lex_help COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:elang-lex> -ArgumentList --help)
set_tests_properties(e_lex_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: elang-lex")
add_test(NAME e_lex_unknown_option
    COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.ps1
        -Program $<TARGET_FILE:elang-lex>
        -Source --unknown
        -ExpectedExit 2
)


option(ELANG_ENABLE_FUZZING "Build the libFuzzer lexer and parser targets" OFF)
if(ELANG_ENABLE_FUZZING)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "ELANG_ENABLE_FUZZING requires Clang with libFuzzer support.")
    endif()

    target_compile_options(elang_lexer PRIVATE -fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
    target_compile_options(elang_parser PRIVATE -fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)

    add_executable(elang_lexer_fuzz tests/lexer_fuzz.cpp)
    target_link_libraries(elang_lexer_fuzz PRIVATE elang_lexer)
    target_compile_options(elang_lexer_fuzz PRIVATE
        -fsanitize=fuzzer,address,undefined
        -fno-omit-frame-pointer
        -Wall -Wextra -Wpedantic
    )
    target_link_options(elang_lexer_fuzz PRIVATE
        -fsanitize=fuzzer,address,undefined
    )

    add_executable(elang_parser_fuzz tests/parser_fuzz.cpp)
    target_link_libraries(elang_parser_fuzz PRIVATE elang_parser elang_lexer)
    target_compile_options(elang_parser_fuzz PRIVATE
        -fsanitize=fuzzer,address,undefined
        -fno-omit-frame-pointer
        -Wall -Wextra -Wpedantic
    )
    target_link_options(elang_parser_fuzz PRIVATE
        -fsanitize=fuzzer,address,undefined
    )
endif()

install(TARGETS e_ui_runtime elang_lexer e_macro_expansion elang_parser elang_semantic elang_ir elang_optimizer elang_compiler e_runtime elang-lex elang
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY elang/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY runtime/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY stdlib/ DESTINATION ${CMAKE_INSTALL_DATADIR}/e/stdlib)
install(FILES LICENSE DESTINATION .)
install(FILES README.md LEARNING_GUIDE.md docs/binary-releases.md runtime/README.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/e
)

# Relocatable runtime lookup for extracted release archives.
if(APPLE)
    set_target_properties(elang PROPERTIES INSTALL_RPATH "@loader_path/../${CMAKE_INSTALL_LIBDIR}")
elseif(UNIX)
    set_target_properties(elang PROPERTIES INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
endif()

# SIL optimizer is independently buildable and testable.
add_library(e_sil_optimizer
    elang/src/SIL.cpp
    elang/src/PipelineStage.cpp
)
target_include_directories(e_sil_optimizer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_options(e_sil_optimizer PRIVATE -Wall -Wextra -Wpedantic)

# Modular compiler pipeline stages. Each input-bearing API performs the corresponding
# lowering, analysis, verification, optimization, or backend operation.
add_library(e_compiler_pipeline
    elang/src/SourceManagerAndModuleResolver.cpp
    elang/src/HIR.cpp
    elang/src/THIR.cpp
    elang/src/THIROptimizer.cpp
    elang/src/MIR.cpp
    elang/src/CMMSourcePipeline.cpp
    elang/src/CMMAnalysis.cpp
    elang/src/CMMStoragePlanner.cpp
    elang/src/CMMOperations.cpp
    elang/src/CMMVerifier.cpp
    elang/src/Monomorphization.cpp
    elang/src/LLVMIR.cpp
    elang/src/LLVMBackend.cpp
    elang/src/Linker.cpp
    elang/src/Emitter.cpp
    elang/src/PassManager.cpp
)
target_include_directories(e_compiler_pipeline PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/elang/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_include_directories(e_compiler_pipeline SYSTEM PUBLIC ${LLVM_INCLUDE_DIR})
target_compile_options(e_compiler_pipeline PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(e_compiler_pipeline PRIVATE ELANG_HAS_LLVM=1)
target_link_libraries(e_compiler_pipeline PUBLIC ${ELANG_LLVM_LIBS} e_sil_optimizer elang_ir)
target_link_libraries(elang_compiler PUBLIC e_compiler_pipeline)

add_executable(e_llvm_ir_tests tests/llvm_ir_tests.cpp)
target_link_libraries(e_llvm_ir_tests PRIVATE e_compiler_pipeline)
target_compile_options(e_llvm_ir_tests PRIVATE -UNDEBUG)
add_test(NAME e_llvm_ir_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_llvm_ir_tests>)


add_executable(e_macro_expansion_tests tests/macro_expansion_tests.cpp)
target_link_libraries(e_macro_expansion_tests PRIVATE e_macro_expansion elang_parser)
target_compile_options(e_macro_expansion_tests PRIVATE -UNDEBUG)
add_test(NAME e_macro_expansion_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_macro_expansion_tests>)

add_executable(e_source_manager_tests tests/source_manager_tests.cpp)
target_link_libraries(e_source_manager_tests PRIVATE e_compiler_pipeline)
target_compile_options(e_source_manager_tests PRIVATE -UNDEBUG)
add_test(NAME e_source_manager_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_source_manager_tests>)

add_executable(e_module_resolver_tests tests/module_resolver_tests.cpp)
target_link_libraries(e_module_resolver_tests PRIVATE e_compiler_pipeline)
target_compile_options(e_module_resolver_tests PRIVATE -UNDEBUG)
add_test(NAME e_module_resolver_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_module_resolver_tests>)

add_executable(e_monomorphization_tests tests/monomorphization_tests.cpp)
target_link_libraries(e_monomorphization_tests PRIVATE e_compiler_pipeline)
target_compile_options(e_monomorphization_tests PRIVATE -UNDEBUG)
add_test(NAME e_monomorphization_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_monomorphization_tests>)

add_executable(e_sil_optimizer_tests tests/sil_optimizer_tests.cpp)
target_link_libraries(e_sil_optimizer_tests PRIVATE e_sil_optimizer)
target_compile_options(e_sil_optimizer_tests PRIVATE -UNDEBUG)
add_test(NAME e_sil_optimizer_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_sil_optimizer_tests>)

add_executable(e_mir_tests tests/mir_tests.cpp)
target_link_libraries(e_mir_tests PRIVATE e_compiler_pipeline)
target_compile_options(e_mir_tests PRIVATE -UNDEBUG)
add_test(NAME e_mir_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_mir_tests>)

add_executable(e_compiler_pipeline_tests tests/pipeline_skeleton_tests.cpp)
target_link_libraries(e_compiler_pipeline_tests PRIVATE e_compiler_pipeline elang_semantic)
target_compile_options(e_compiler_pipeline_tests PRIVATE -UNDEBUG)
add_test(NAME e_compiler_pipeline_tests COMMAND pwsh -NoProfile -File ${CMAKE_CURRENT_SOURCE_DIR}/tests/run-executable.ps1 -Program $<TARGET_FILE:e_compiler_pipeline_tests>)

install(TARGETS e_sil_optimizer e_compiler_pipeline
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)


option(ELANG_ENABLE_RUNTIME_SANITIZERS
    "Build the e runtime and its tests with AddressSanitizer and UndefinedBehaviorSanitizer"
    OFF
)
if(ELANG_ENABLE_RUNTIME_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        message(FATAL_ERROR "Runtime sanitizers require Clang or GCC.")
    endif()
    foreach(target e_runtime e_runtime_memory_tests e_runtime_api_tests e_runtime_event_log_tests e_runtime_context_tests e_ui_runtime e_ui_runtime_tests e_ui_animation_tests)
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-sanitize-recover=all
        )
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endforeach()
endif()
