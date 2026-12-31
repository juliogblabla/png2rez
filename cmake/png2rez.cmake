# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# CMake support for using png2rez in other projects, such as Retro68
# applications (ADR-0010). Include this file, then call png2rez_convert():
#
#   include(third_party/png2rez/cmake/png2rez.cmake)
#
#   png2rez_convert(INPUT icons/app-32.png TYPES ICN icl4 icl8
#                   [NAME app] [FORMAT raw|hex]
#                   [OUTPUT_DIRECTORY dir] [OUTPUTS var])
#
# For each type, a build step runs png2rez on INPUT and writes
# <OUTPUT_DIRECTORY>/<NAME>-<TYPE>.bin (.r with FORMAT hex). NAME defaults
# to the PNG's name without extension; OUTPUT_DIRECTORY defaults to
# CMAKE_CURRENT_BINARY_DIR, the directory Retro68's add_application runs
# Rez in, so that a .r file there can say:
#
#   data 'icl8' (128) { $$read("app-icl8.bin") };
#
# The step runs again when the PNG or png2rez changes. OUTPUTS names a
# variable that receives the list of files written: make Rez depend on
# them, after add_application, with:
#
#   add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/app.r.rsrc.bin
#                      DEPENDS ${outputs} APPEND)
#
# Where png2rez comes from, in this order:
#   1. the png2rez target, inside png2rez's own build;
#   2. PNG2REZ_EXECUTABLE, if set (cache variable);
#   3. this file's png2rez source tree (for example a git submodule):
#      built once, with this computer's compiler, as an external project.
#      It is a program for the development machine, not for the Mac, so
#      it can't be built by the Mac project itself (ADR-0010);
#   4. an installed png2rez, found on the PATH or next to this file.

include_guard(GLOBAL)

set(_PNG2REZ_MODULE_DIR "${CMAKE_CURRENT_LIST_DIR}")

set(PNG2REZ_EXECUTABLE "" CACHE FILEPATH
    "png2rez program to use; empty: build it from source, or find it")

# Sets <out_var> to the png2rez program to run, and <dep_var> to what the
# build steps must depend on.
function(_png2rez_tool out_var dep_var)
    if(TARGET png2rez)
        set(${out_var} "$<TARGET_FILE:png2rez>" PARENT_SCOPE)
        set(${dep_var} png2rez PARENT_SCOPE)
        return()
    endif()
    if(PNG2REZ_EXECUTABLE)
        set(${out_var} "${PNG2REZ_EXECUTABLE}" PARENT_SCOPE)
        set(${dep_var} "${PNG2REZ_EXECUTABLE}" PARENT_SCOPE)
        return()
    endif()

    get_filename_component(source_dir "${_PNG2REZ_MODULE_DIR}/.." ABSOLUTE)
    if(EXISTS "${source_dir}/src/main.cpp" AND EXISTS "${source_dir}/CMakeLists.txt")
        if(NOT TARGET png2rez_host)
            if(NOT EXISTS "${source_dir}/third_party/stb/stb_image.h")
                message(FATAL_ERROR "${source_dir}/third_party/stb is empty: png2rez's "
                    "own submodule is not checked out. Run: git submodule update --init --recursive")
            endif()
            include(ExternalProject)
            set(binary_dir "${CMAKE_BINARY_DIR}/png2rez-host")
            # A separate CMake project, configured without the caller's
            # toolchain file, so it is built for this computer. It is built
            # every time (a quick no-op when nothing changed), so that
            # updating the submodule rebuilds png2rez.
            ExternalProject_Add(png2rez_host
                SOURCE_DIR "${source_dir}"
                BINARY_DIR "${binary_dir}"
                CMAKE_ARGS
                    -DCMAKE_BUILD_TYPE=Release
                    -DBUILD_TESTING=OFF
                    -DPNG2REZ_BUILD_SAMPLES=OFF
                    -DPNG2REZ_BUILD_REZ2PNG=OFF
                    -DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
                INSTALL_COMMAND ""
                BUILD_ALWAYS TRUE
                BUILD_BYPRODUCTS "${binary_dir}/png2rez${CMAKE_HOST_EXECUTABLE_SUFFIX}")
            set_property(GLOBAL PROPERTY _PNG2REZ_HOST_EXE
                "${binary_dir}/png2rez${CMAKE_HOST_EXECUTABLE_SUFFIX}")
        endif()
        get_property(exe GLOBAL PROPERTY _PNG2REZ_HOST_EXE)
        set(${out_var} "${exe}" PARENT_SCOPE)
        set(${dep_var} png2rez_host "${exe}" PARENT_SCOPE)
        return()
    endif()

    # NO_CMAKE_FIND_ROOT_PATH: Retro68's toolchain points CMake's searches
    # at the 68K files; png2rez is a program for this computer.
    find_program(_PNG2REZ_FOUND png2rez
        HINTS "${_PNG2REZ_MODULE_DIR}/../../../bin" "${RETRO68_ROOT}/bin"
        NO_CMAKE_FIND_ROOT_PATH)
    if(NOT _PNG2REZ_FOUND)
        message(FATAL_ERROR "png2rez not found. Set PNG2REZ_EXECUTABLE, or include "
            "png2rez.cmake from a png2rez source tree (for example a git submodule).")
    endif()
    set(${out_var} "${_PNG2REZ_FOUND}" PARENT_SCOPE)
    set(${dep_var} "${_PNG2REZ_FOUND}" PARENT_SCOPE)
endfunction()

function(png2rez_convert)
    cmake_parse_arguments(PARSE_ARGV 0 ARG ""
        "INPUT;NAME;FORMAT;OUTPUT_DIRECTORY;OUTPUTS" "TYPES")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "png2rez_convert: unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT ARG_INPUT)
        message(FATAL_ERROR "png2rez_convert: INPUT (a PNG file) is required")
    endif()
    if(NOT ARG_TYPES)
        message(FATAL_ERROR "png2rez_convert: TYPES is required "
            "(ICON, ICN, icl4, icl8, ics, ics4, ics8)")
    endif()
    if(NOT ARG_FORMAT)
        set(ARG_FORMAT raw)
    endif()
    if(ARG_FORMAT STREQUAL "raw")
        set(ext ".bin")
    elseif(ARG_FORMAT STREQUAL "hex")
        set(ext ".r")
    else()
        message(FATAL_ERROR "png2rez_convert: FORMAT must be raw or hex, not ${ARG_FORMAT}")
    endif()

    get_filename_component(input "${ARG_INPUT}" ABSOLUTE)
    if(NOT ARG_NAME)
        get_filename_component(ARG_NAME "${input}" NAME_WE)
    endif()
    if(NOT ARG_OUTPUT_DIRECTORY)
        set(ARG_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
    get_filename_component(outdir "${ARG_OUTPUT_DIRECTORY}" ABSOLUTE
        BASE_DIR "${CMAKE_CURRENT_BINARY_DIR}")

    _png2rez_tool(tool tool_deps)

    set(outputs "")
    foreach(type IN LISTS ARG_TYPES)
        if(NOT type MATCHES "^(ICON|ICN|icl4|icl8|ics|ics4|ics8)$")
            message(FATAL_ERROR "png2rez_convert: unknown type '${type}' "
                "(ICON, ICN, icl4, icl8, ics, ics4, ics8; without '#')")
        endif()
        set(out "${outdir}/${ARG_NAME}-${type}${ext}")
        add_custom_command(
            OUTPUT "${out}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${outdir}"
            COMMAND "${tool}" "${input}" -t ${type} -f ${ARG_FORMAT} -o "${out}"
            DEPENDS "${input}" ${tool_deps}
            COMMENT "png2rez ${ARG_INPUT} -t ${type}"
            VERBATIM)
        list(APPEND outputs "${out}")
    endforeach()

    if(ARG_OUTPUTS)
        set(${ARG_OUTPUTS} ${${ARG_OUTPUTS}} ${outputs} PARENT_SCOPE)
    endif()
endfunction()
