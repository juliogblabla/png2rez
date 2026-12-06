# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# A Retro68 application whose icon is made by png2rez during the build:
# how another project (such as piscsi-client-mac) uses png2rez as a git
# submodule. A separate CMake project, configured with Retro68's toolchain
# file (see README.md):
#
#   cmake -S samples/retro68-app -B build-app \
#     -DCMAKE_TOOLCHAIN_FILE=$HOME/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
#   cmake --build build-app

cmake_minimum_required(VERSION 3.16)
project(png2rez-sample-app C)

# In another project this would be
#   include(third_party/png2rez/cmake/png2rez.cmake)
# The module builds png2rez from that source tree for this computer, as a
# separate project, before it is needed.
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/png2rez.cmake)

# The icon family, from one PNG per size. The files go into this build
# directory, where Rez runs, so app.r reads them as "app-<TYPE>.bin".
png2rez_convert(INPUT icons/app-32.png NAME app TYPES ICN icl4 icl8 OUTPUTS icon_files)
png2rez_convert(INPUT icons/app-16.png NAME app TYPES ics ics4 ics8 OUTPUTS icon_files)

# CREATOR is the application's signature, used by the BNDL resource in
# app.r: with both, the Finder shows the application's icon.
add_application(IconSample CREATOR "P2RZ" main.c app.r)

# Retro68's add_application makes the compiled resources depend on app.r
# only: add the converted files, so that changing a PNG rebuilds the app.
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/app.r.rsrc.bin
    DEPENDS ${icon_files}
    APPEND)
