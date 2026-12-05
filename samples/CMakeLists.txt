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

add_subdirectory(icon-family)
