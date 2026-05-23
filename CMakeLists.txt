cmake_minimum_required(VERSION 3.20)

project(gmods VERSION 0.1.0 LANGUAGES CXX)

option(GMODS_STRICT "Enable strict compiler warnings" ON)
option(GMODS_WARN_AS_ERROR "Treat warnings as errors" OFF)
option(GMODS_BUILD_EXAMPLES "Build example programs" ON)
option(GMODS_BUILD_TESTS "Build test programs" ON)
set(GMODS_GSEXP_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../gsexp"
    CACHE PATH "Path to a gsexp source tree when gsexp::gsexp is not already available")

if(NOT TARGET gsexp::gsexp)
    if(EXISTS "${GMODS_GSEXP_SOURCE_DIR}/CMakeLists.txt")
        set(GSEXP_BUILD_EXAMPLES OFF CACHE BOOL "Build gsexp examples" FORCE)
        set(GSEXP_BUILD_TESTS OFF CACHE BOOL "Build gsexp tests" FORCE)
        set(GSEXP_BUILD_BENCHMARKS OFF CACHE BOOL "Build gsexp benchmarks" FORCE)
        add_subdirectory("${GMODS_GSEXP_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/_deps/gsexp")
    else()
        message(FATAL_ERROR
            "gsexp::gsexp target was not found and GMODS_GSEXP_SOURCE_DIR does not point "
            "to a gsexp source tree: ${GMODS_GSEXP_SOURCE_DIR}")
    endif()
endif()

add_library(gmods
    src/catalog.cpp
    src/hash.cpp
    src/manifest.cpp
    src/resolve.cpp
    src/selection.cpp
    src/types.cpp
    src/version.cpp
)

add_library(gmods::gmods ALIAS gmods)

target_include_directories(gmods
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(gmods PUBLIC cxx_std_20)
target_link_libraries(gmods PUBLIC gsexp::gsexp)

function(gmods_apply_warnings target_name)
    if(NOT GMODS_STRICT)
        return()
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
        if(GMODS_WARN_AS_ERROR)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
        )
        if(GMODS_WARN_AS_ERROR)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

gmods_apply_warnings(gmods)

if(GMODS_BUILD_EXAMPLES)
    add_executable(gmods_demo examples/gmods_demo.cpp)
    target_link_libraries(gmods_demo PRIVATE gmods::gmods)
    target_compile_features(gmods_demo PRIVATE cxx_std_20)
    gmods_apply_warnings(gmods_demo)
endif()

if(GMODS_BUILD_TESTS)
    enable_testing()

    add_executable(gmods_tests tests/gmods_tests.cpp)
    target_link_libraries(gmods_tests PRIVATE gmods::gmods)
    target_compile_features(gmods_tests PRIVATE cxx_std_20)
    gmods_apply_warnings(gmods_tests)

    add_test(NAME gmods_tests COMMAND gmods_tests)
endif()
