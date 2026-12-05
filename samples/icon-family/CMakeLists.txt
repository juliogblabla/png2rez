# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# Builds IconFamily.bin: a MacBinary resource file with an icon family
# made by png2rez, to open with ResEdit on a Mac or in an emulator.

set(dir "${CMAKE_CURRENT_BINARY_DIR}")

# One png2rez run per resource: a PNG per size, reduced to every depth
# (ADR-0004).
set(converted "")
foreach(spec
        "icon-32.png;ICN" "icon-32.png;icl4" "icon-32.png;icl8"
        "icon-16.png;ics" "icon-16.png;ics4" "icon-16.png;ics8")
    list(GET spec 0 png)
    list(GET spec 1 type)
    set(out "${dir}/icon-${type}.bin")
    add_custom_command(
        OUTPUT "${out}"
        COMMAND png2rez "${CMAKE_CURRENT_SOURCE_DIR}/${png}" -t ${type} -o "${out}"
        DEPENDS png2rez "${CMAKE_CURRENT_SOURCE_DIR}/${png}"
        COMMENT "png2rez ${png} -t ${type}"
        VERBATIM)
    list(APPEND converted "${out}")
endforeach()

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
