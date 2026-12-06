# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# Samples: png2rez used with Retro68's Rez. They need Rez, which comes
# with a Retro68 build; without it they are skipped.

find_program(REZ Rez
    HINTS "$ENV{HOME}/Retro68-build/toolchain/bin"
    DOC "Retro68's Rez, for the samples")

if(NOT REZ)
    message(STATUS "Rez not found: the samples are not built. "
        "Set REZ to Retro68's Rez (Retro68-build/toolchain/bin/Rez) to build them.")
    return()
endif()
message(STATUS "Samples use Rez: ${REZ}")

include(${PROJECT_SOURCE_DIR}/cmake/png2rez.cmake)

add_subdirectory(icon-family)

# retro68-app is a Retro68 application: a separate CMake project,
# configured with Retro68's toolchain file, which is found next to Rez.
# It is built as an external project, the way another project would build
# it, so it also checks the CMake module's submodule path: it builds its
# own png2rez for this computer from this source tree.
get_filename_component(_retro68_bin "${REZ}" DIRECTORY)
find_file(RETRO68_TOOLCHAIN_FILE retro68.toolchain.cmake
    HINTS "${_retro68_bin}/../m68k-apple-macos/cmake"
    NO_DEFAULT_PATH
    DOC "Retro68's toolchain file, for samples/retro68-app")
if(NOT RETRO68_TOOLCHAIN_FILE)
    message(STATUS "Retro68's toolchain file not found: samples/retro68-app is not built. "
        "Set RETRO68_TOOLCHAIN_FILE to build it.")
    return()
endif()
message(STATUS "samples/retro68-app uses ${RETRO68_TOOLCHAIN_FILE}")

include(ExternalProject)
ExternalProject_Add(sample_retro68_app
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/retro68-app"
    BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/retro68-app"
    CMAKE_ARGS
        "-DCMAKE_TOOLCHAIN_FILE=${RETRO68_TOOLCHAIN_FILE}"
        "-DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>"
    INSTALL_COMMAND ""
    # Built every time (a quick no-op when nothing changed), so that
    # changes to the sample, the module or png2rez rebuild it.
    BUILD_ALWAYS TRUE)
