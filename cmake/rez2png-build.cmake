# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# Builds rez2png (ADR-0016), included by the main CMakeLists.txt. It needs
# more than png2rez: Boost.Filesystem and Retro68's libhfs, for the copy of
# Retro68's ResourceFiles library. Without them it is skipped.

find_package(Boost CONFIG QUIET COMPONENTS filesystem)

# Prefer the libhfs installed with Rez: other libraries have the same name.
set(_hfs_hints "$ENV{HOME}/Retro68-build/toolchain")
if(REZ)
    get_filename_component(_rez_bin "${REZ}" DIRECTORY)
    list(INSERT _hfs_hints 0 "${_rez_bin}/..")
endif()
find_path(HFS_INCLUDE_DIR hfs.h HINTS ${_hfs_hints} PATH_SUFFIXES include
    DOC "Directory of Retro68's hfs.h, for rez2png")
find_library(HFS_LIBRARY hfs HINTS ${_hfs_hints} PATH_SUFFIXES lib
    DOC "Retro68's libhfs, for rez2png")

if(NOT TARGET Boost::filesystem OR NOT HFS_INCLUDE_DIR OR NOT HFS_LIBRARY)
    message(STATUS "rez2png is not built: it needs Boost.Filesystem and Retro68's libhfs. "
        "Set HFS_INCLUDE_DIR and HFS_LIBRARY to Retro68-build/toolchain/include "
        "and Retro68-build/toolchain/lib/libhfs.a to build it.")
    return()
endif()

# Retro68's code, compiled without our warnings: it is not ours to change.
set(_resourcefiles "${CMAKE_CURRENT_SOURCE_DIR}/third_party/retro68-resourcefiles")
add_library(retro68_resourcefiles STATIC
    "${_resourcefiles}/BinaryIO.cc"
    "${_resourcefiles}/ResType.cc"
    "${_resourcefiles}/ResourceFile.cc"
    "${_resourcefiles}/ResourceFork.cc")
target_include_directories(retro68_resourcefiles SYSTEM PUBLIC "${_resourcefiles}")
target_include_directories(retro68_resourcefiles SYSTEM PRIVATE "${HFS_INCLUDE_DIR}")
target_link_libraries(retro68_resourcefiles PUBLIC Boost::filesystem "${HFS_LIBRARY}")

# Finding the icons, shared by the tool and its tests.
add_library(rez2png_core STATIC src/resources.cpp)
target_link_libraries(rez2png_core PUBLIC png2rez_core retro68_resourcefiles)

add_executable(rez2png src/rez2png.cpp)
target_link_libraries(rez2png PRIVATE rez2png_core Boost::program_options)
target_compile_definitions(rez2png PRIVATE PNG2REZ_VERSION="${PROJECT_VERSION}")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(retro68_resourcefiles PRIVATE -w)
    target_compile_options(rez2png_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(rez2png PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS rez2png RUNTIME DESTINATION bin)
