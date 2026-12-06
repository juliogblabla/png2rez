# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# Builds IconFamily.bin: a MacBinary resource file with an icon family
# made by png2rez, to open with ResEdit on a Mac or in an emulator.

set(dir "${CMAKE_CURRENT_BINARY_DIR}")
set(converted "")

# One png2rez run per resource, with png2rez's CMake module: a PNG per
# size, reduced to every depth (ADR-0004). The files are written into
# this build directory as icon-<TYPE>.bin.
png2rez_convert(INPUT icon-32.png NAME icon TYPES ICN icl4 icl8 OUTPUTS converted)
png2rez_convert(INPUT icon-16.png NAME icon TYPES ics ics4 ics8 OUTPUTS converted)

# Rez runs in the build directory, so that the $$read file names in the
# .r file are found; it is run again when a converted file changes. A
# .bin output is MacBinary. Rez's default type and creator are rsrc/RSED:
# a ResEdit file.
add_custom_command(
    OUTPUT "${dir}/IconFamily.bin"
    COMMAND "${REZ}" "${CMAKE_CURRENT_SOURCE_DIR}/icon-family.r" -o "${dir}/IconFamily.bin"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon-family.r" ${converted}
    WORKING_DIRECTORY "${dir}"
    COMMENT "Rez icon-family.r -> IconFamily.bin"
    VERBATIM)

add_custom_target(sample_icon_family ALL DEPENDS "${dir}/IconFamily.bin")
