# Helpers for registering Google Test executables (used by test/<kind>/CMakeLists.txt).
#
#   add_sw_test(NAME <name>
#               SOURCES  <C files under test>        # instrumented for coverage
#               TESTS    <test .cpp files>           # Google Test / Mock, not instrumented
#               [FAKES   <fake .c/.cpp files>]       # replacements for dependencies, not instrumented
#               [INCLUDES <extra include dirs>])
#
# Paths are relative to the project root. Each call creates the executable
# <TEST_KIND>_<name>, registers it with CTest, and writes a manifest that
# run_tests.py uses to build the coverage report (executable + sources under test).
include_guard(GLOBAL)

# Include directories: every directory under src/ that holds a header
file(GLOB_RECURSE _sw_headers CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.h)
set(SW_SRC_INCLUDE_DIRS "")
foreach(_h IN LISTS _sw_headers)
    get_filename_component(_d ${_h} DIRECTORY)
    list(APPEND SW_SRC_INCLUDE_DIRS ${_d})
endforeach()
list(REMOVE_DUPLICATES SW_SRC_INCLUDE_DIRS)

set(SW_WARNINGS -Wall -Wextra -Wpedantic -Werror)
set(SW_COVERAGE_FLAGS -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc)

# Manifests are rewritten on every configure so removed tests do not linger
file(REMOVE_RECURSE ${CMAKE_BINARY_DIR}/manifest)

function(_sw_abs out_var)
    set(_res "")
    foreach(_p IN LISTS ARGN)
        cmake_path(ABSOLUTE_PATH _p BASE_DIRECTORY ${PROJECT_SOURCE_DIR} NORMALIZE OUTPUT_VARIABLE _a)
        list(APPEND _res ${_a})
    endforeach()
    set(${out_var} ${_res} PARENT_SCOPE)
endfunction()

function(add_sw_test)
    cmake_parse_arguments(T "" "NAME" "SOURCES;TESTS;FAKES;INCLUDES" ${ARGN})
    if(NOT T_NAME OR NOT T_SOURCES OR NOT T_TESTS)
        message(FATAL_ERROR "add_sw_test needs NAME, SOURCES and TESTS")
    endif()
    _sw_abs(_src ${T_SOURCES})
    _sw_abs(_tst ${T_TESTS})
    _sw_abs(_fak ${T_FAKES})
    _sw_abs(_inc ${T_INCLUDES})
    set(_exe ${TEST_KIND}_${T_NAME})

    # Code under test: warnings as errors, coverage instrumentation
    add_library(${_exe}_cut OBJECT ${_src})
    target_include_directories(${_exe}_cut PRIVATE ${SW_SRC_INCLUDE_DIRS} ${_inc})
    target_compile_options(${_exe}_cut PRIVATE ${SW_WARNINGS})
    if(ENABLE_COVERAGE)
        target_compile_options(${_exe}_cut PRIVATE ${SW_COVERAGE_FLAGS})
    endif()

    # Test executable: tests + fakes + code under test
    add_executable(${_exe} ${_tst} ${_fak} $<TARGET_OBJECTS:${_exe}_cut>)
    target_include_directories(${_exe} PRIVATE
        ${SW_SRC_INCLUDE_DIRS} ${PROJECT_SOURCE_DIR}/test/fakes ${_inc})
    target_link_libraries(${_exe} PRIVATE GTest::gmock GTest::gtest_main)
    if(ENABLE_COVERAGE)
        target_link_options(${_exe} PRIVATE -fprofile-instr-generate)
    endif()

    add_test(NAME ${_exe}
             COMMAND ${_exe} --gtest_output=xml:${CMAKE_BINARY_DIR}/results/${_exe}.xml)
    set_tests_properties(${_exe} PROPERTIES
        ENVIRONMENT "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/profiles/${_exe}.profraw")

    list(JOIN _src "\n" _src_lines)
    file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/manifest/${_exe}.txt
         CONTENT "$<TARGET_FILE:${_exe}>\n${_src_lines}\n")
endfunction()
