# Childlock control SW - build entry point (CLAUDE.md "4. 개발 환경").
#
# Product build (all of src/, warnings as errors):
#   cmake -S . -B build/product -G Ninja && cmake --build build/product
# Test builds are driven by .claude/skills/aspice-sw-unit-test/tools/run_tests.py,
# which configures one build tree per test kind:
#   build/tdd, build/unit, build/integration, build/system
cmake_minimum_required(VERSION 3.28)
project(ChildLock LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang" OR CMAKE_C_COMPILER_VERSION VERSION_LESS 18)
    message(FATAL_ERROR "Clang 18 or newer is required (found ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}). Build inside the claudecodeclang image.")
endif()

option(ENABLE_COVERAGE "Instrument code under test for LLVM coverage incl. MC/DC" OFF)
set(TEST_KIND "" CACHE STRING "Test kind to build: tdd | unit | integration | system (empty = product only)")

include(cmake/SwTest.cmake)

# Product library: every C file under src/ (not instrumented)
file(GLOB_RECURSE SW_ALL_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.c)
if(SW_ALL_SOURCES)
    add_library(childlock STATIC ${SW_ALL_SOURCES})
    target_include_directories(childlock PUBLIC ${SW_SRC_INCLUDE_DIRS})
    target_compile_options(childlock PRIVATE ${SW_WARNINGS})
endif()

if(TEST_KIND)
    if(NOT TEST_KIND MATCHES "^(tdd|unit|integration|system)$")
        message(FATAL_ERROR "TEST_KIND must be tdd, unit, integration or system")
    endif()
    enable_testing()
    find_package(GTest REQUIRED)
    if(EXISTS ${PROJECT_SOURCE_DIR}/test/${TEST_KIND}/CMakeLists.txt)
        add_subdirectory(test/${TEST_KIND})
    else()
        message(WARNING "test/${TEST_KIND}/CMakeLists.txt not found: no ${TEST_KIND} tests registered")
    endif()
endif()
