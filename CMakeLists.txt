cmake_minimum_required(VERSION 3.20)

project(touchstone
    VERSION 1.1.0
    DESCRIPTION "A C++20 pricing-and-risk library for European vanilla options"
    HOMEPAGE_URL "https://github.com/GarethCooke/Touchstone"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

# The test suite is native: under Emscripten the build is the WebAssembly
# artifact, and its test is the Node smoke test in wasm/.
if(EMSCRIPTEN)
    option(TOUCHSTONE_BUILD_TESTS "Build the test suite" OFF)
else()
    option(TOUCHSTONE_BUILD_TESTS "Build the test suite" ON)
endif()

# How much of the statistical sweeps to run: 1 is all of it, and CI's two
# compiler jobs use that. The sanitizer job sets it higher, because ASan and
# UBSan are looking for memory and undefined-behaviour errors, which every row
# of a sweep exercises equally — there is nothing to be found in the seven
# thousandth that was not in the first, and the build is nine times slower.
# Every statistical bound in the suite is computed from the sample actually
# taken, so a scaled run is a smaller valid test rather than a weaker one; the
# single assertion that needs the full sample says so and stands aside.
set(TOUCHSTONE_SWEEP_SCALE 1 CACHE STRING "Divide the statistical sweeps by this")
option(TOUCHSTONE_WARNINGS_AS_ERRORS "Fail the build on any warning" ON)

# --- Warnings ---------------------------------------------------------------
# GCC and Clang both green, warnings as errors. Those two are what CI runs and
# what this project claims. The MSVC branch is here so the
# owner's Windows checkout configures rather than dying on unknown flags; it is
# not exercised by CI and nothing claims it is.
add_library(touchstone_warnings INTERFACE)
if(MSVC)
    target_compile_options(touchstone_warnings INTERFACE /W4 /permissive-)
    if(TOUCHSTONE_WARNINGS_AS_ERRORS)
        target_compile_options(touchstone_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(touchstone_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wold-style-cast
        -Wcast-qual
        -Wdouble-promotion
        -Wformat=2
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wnull-dereference
        -Wunused)
    if(TOUCHSTONE_WARNINGS_AS_ERRORS)
        target_compile_options(touchstone_warnings INTERFACE -Werror)
    endif()
endif()

# --- Exceptions under Emscripten ---------------------------------------------
# The library reports a refused input by throwing, and Emscripten does not catch
# C++ exceptions unless told to: with catching off, a throw ends the module. On,
# by WebAssembly's own exception handling, every translation unit is compiled
# and linked with it, the library's included. Off is built only to measure what
# catching costs in size.
if(EMSCRIPTEN)
    option(TOUCHSTONE_WASM_EXCEPTIONS "Catch C++ exceptions in the WebAssembly build" ON)
    if(TOUCHSTONE_WASM_EXCEPTIONS)
        add_compile_options(-fwasm-exceptions)
        add_link_options(-fwasm-exceptions)
    endif()
endif()

# --- The library ------------------------------------------------------------
add_library(touchstone STATIC
    src/black_scholes.cpp
    src/monte_carlo.cpp
    src/paths.cpp
    src/bump_greeks.cpp
    src/implied_vol.cpp
    src/pde.cpp
    src/svi.cpp
    src/svi_fit.cpp
    src/svi_surface.cpp
    src/tridiagonal.cpp)
add_library(touchstone::touchstone ALIAS touchstone)

target_include_directories(touchstone
    PUBLIC $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)
target_link_libraries(touchstone PRIVATE touchstone_warnings)

# --- Header self-containment ------------------------------------------------
# One generated translation unit per header under include/, the internal ones in
# detail/ included, each including only that header. A header that quietly
# depends on something its includer happened to pull in first fails here rather
# than in the first consumer that includes it alone — which is the WebAssembly
# binding, the least convenient place to find out.
set(TOUCHSTONE_HEADERS
    black_scholes.hpp
    bump_greeks.hpp
    contract.hpp
    implied_vol.hpp
    minimise.hpp
    monte_carlo.hpp
    normal.hpp
    paths.hpp
    pde.hpp
    rng.hpp
    root_finding.hpp
    svi.hpp
    svi_fit.hpp
    svi_surface.hpp
    tridiagonal.hpp
    detail/callable.hpp
    detail/checks.hpp
    detail/differences.hpp
    detail/grid_solver.hpp
    detail/path_generator.hpp
    detail/scales.hpp
    detail/svi_scan.hpp)

set(touchstone_header_check_sources "")
foreach(header IN LISTS TOUCHSTONE_HEADERS)
    string(MAKE_C_IDENTIFIER "${header}" header_stem)
    set(generated "${CMAKE_CURRENT_BINARY_DIR}/header_check/${header_stem}.cpp")
    file(CONFIGURE OUTPUT "${generated}" CONTENT "#include <touchstone/${header}>\n")
    list(APPEND touchstone_header_check_sources "${generated}")
endforeach()

add_library(touchstone_header_check OBJECT ${touchstone_header_check_sources})
target_link_libraries(touchstone_header_check PRIVATE touchstone touchstone_warnings)

# --- The WebAssembly artifact -----------------------------------------------
if(EMSCRIPTEN)
    add_subdirectory(wasm)
endif()

# --- Tests, and the timing harness ------------------------------------------
if(TOUCHSTONE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(third_party)
    add_subdirectory(tests)
    add_subdirectory(bench)
endif()
