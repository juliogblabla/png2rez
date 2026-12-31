# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# png2rez: converts PNG images into classic Macintosh icon resources.
# rez2png: the inverse, extracts icons from resource forks (ADR-0016).
# Built like Retro68's host tools: C++17, CMake, Boost (ADR-0011).

cmake_minimum_required(VERSION 3.16)
project(png2rez VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Boost CONFIG COMPONENTS program_options REQUIRED)

# stb_image is a git submodule (ADR-0005).
set(STB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb")
if(NOT EXISTS "${STB_DIR}/stb_image.h")
    message(FATAL_ERROR
        "third_party/stb is empty. Run: git submodule update --init")
endif()

# The palettes are data files (palettes/*.hex), compiled into png2rez.
# CMake reads them when it configures, and configures again when they
# change.
function(read_palette file count out_var)
    file(STRINGS "${file}" colors)
    list(LENGTH colors n)
    if(NOT n EQUAL count)
        message(FATAL_ERROR "${file} has ${n} colors, not ${count}")
    endif()
    set(text "")
    foreach(c IN LISTS colors)
        if(NOT c MATCHES "^[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]$")
            message(FATAL_ERROR "${file}: '${c}' is not a color (rrggbb)")
        endif()
        string(SUBSTRING "${c}" 0 2 r)
        string(SUBSTRING "${c}" 2 2 g)
        string(SUBSTRING "${c}" 4 2 b)
        string(APPEND text "    {0x${r}, 0x${g}, 0x${b}},\n")
    endforeach()
    set(${out_var} "${text}" PARENT_SCOPE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
endfunction()

read_palette("${CMAKE_CURRENT_SOURCE_DIR}/palettes/mac-16-colors.hex" 16 PALETTE_16)
read_palette("${CMAKE_CURRENT_SOURCE_DIR}/palettes/mac-256-colors.hex" 256 PALETTE_256)
configure_file(src/palettes.cpp.in "${CMAKE_CURRENT_BINARY_DIR}/palettes.cpp" @ONLY)

# The conversion code, as a library shared by the tool and the tests.
add_library(png2rez_core STATIC
    src/extract.cpp
    src/icon.cpp
    src/image.cpp
    src/output.cpp
    src/palette.cpp
    src/stb_image.c
    src/stb_image_write.c
    "${CMAKE_CURRENT_BINARY_DIR}/palettes.cpp")
target_include_directories(png2rez_core PUBLIC src)
target_include_directories(png2rez_core SYSTEM PRIVATE "${STB_DIR}")

# Our code must build without warnings; stb's code is not ours to change.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(png2rez_core PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wpedantic>)
    set_source_files_properties(src/stb_image.c src/stb_image_write.c PROPERTIES COMPILE_OPTIONS -w)
endif()

add_executable(png2rez src/main.cpp)
target_link_libraries(png2rez PRIVATE png2rez_core Boost::program_options)
target_compile_definitions(png2rez PRIVATE
    PNG2REZ_VERSION="${PROJECT_VERSION}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(png2rez PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS png2rez RUNTIME DESTINATION bin)

# Retro68's Rez, for the samples; Retro68's libhfs is found next to it.
find_program(REZ Rez
    HINTS "$ENV{HOME}/Retro68-build/toolchain/bin"
    DOC "Retro68's Rez, for the samples")

option(PNG2REZ_BUILD_REZ2PNG "Build rez2png (needs Retro68's libhfs and Boost.Filesystem)" ON)
if(PNG2REZ_BUILD_REZ2PNG)
    include(cmake/rez2png-build.cmake)
endif()

# The CMake module for other projects (cmake/png2rez.cmake); installed, it
# finds the installed png2rez in ../../../bin.
install(FILES cmake/png2rez.cmake DESTINATION share/png2rez/cmake)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

option(PNG2REZ_BUILD_SAMPLES "Build the samples (needs Retro68's Rez)" ON)
if(PNG2REZ_BUILD_SAMPLES)
    add_subdirectory(samples)
endif()
