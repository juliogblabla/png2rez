# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# Extracts a family with rez2png, checks when files are replaced, and
# converts the PNGs back with png2rez: the bytes must be the same.
#   REZ2PNG, PNG2REZ  the tools
#   DATA              the directory of make_test_files
#   OUT               a directory of this test's own, emptied first

file(REMOVE_RECURSE "${OUT}")

# run(0|1 command ...): checks the exit status, sets output
function(run expect)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT status EQUAL expect)
        message(FATAL_ERROR "status ${status}, not ${expect}: ${ARGN}\n${out}${err}")
    endif()
    set(output "${out}${err}" PARENT_SCOPE)
endfunction()

run(0 "${REZ2PNG}" "${DATA}/family.bin" --list -o "${OUT}")
if(EXISTS "${OUT}")
    message(FATAL_ERROR "--list wrote something")
endif()

run(0 "${REZ2PNG}" "${DATA}/family.bin" -o "${OUT}")
file(GLOB files "${OUT}/*")
list(LENGTH files count)
if(NOT count EQUAL 7)
    message(FATAL_ERROR "${count} files, not 7: ${files}")
endif()

# Two files exist: nothing at all is written, they are not touched, and the
# message names both, and only them.
file(REMOVE ${files})
set(edited "${OUT}/family--5-ics8.png")
set(edited2 "${OUT}/family--5-ICON.png")
file(WRITE "${edited}" "edited")
file(WRITE "${edited2}" "edited")
run(1 "${REZ2PNG}" "${DATA}/family.bin" -o "${OUT}")
file(GLOB files "${OUT}/*")
list(LENGTH files count)
file(READ "${edited}" text)
file(READ "${edited2}" text2)
if(NOT count EQUAL 2 OR NOT "${text}${text2}" STREQUAL "editededited")
    message(FATAL_ERROR "files were written without --overwrite: ${files}")
endif()
string(REGEX MATCHALL "family--5-[A-Za-z0-9]+\\.png" named "${output}")
if(NOT named STREQUAL "family--5-ICON.png;family--5-ics8.png")
    message(FATAL_ERROR "the existing files are not listed:\n${output}")
endif()
run(0 "${REZ2PNG}" "${DATA}/family.bin" -o "${OUT}" --overwrite)

foreach(type ICON ICN icl4 icl8 ics ics4 ics8)
    run(0 "${PNG2REZ}" "${OUT}/family--5-${type}.png" -t ${type} -o "${OUT}/${type}.bin")
    run(0 "${CMAKE_COMMAND}" -E compare_files "${OUT}/${type}.bin" "${DATA}/${type}.data")
endforeach()

# A PNG that can't be replaced is an error, and is not deleted. An empty
# directory stands for it: unlike a read-only file, it also stops root.
file(REMOVE "${edited}")
file(MAKE_DIRECTORY "${edited}")
run(1 "${REZ2PNG}" "${DATA}/family.bin" -t ics8 -o "${OUT}" --overwrite)
if(NOT IS_DIRECTORY "${edited}")
    message(FATAL_ERROR "--overwrite deleted what it couldn't replace")
endif()
