# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman
#
# Runs one command-line test (see cli_test in CMakeLists.txt):
#   PNG2REZ  the tool
#   ARGS     its arguments, separated by |
#   FAIL     TRUE if png2rez must fail (exit status not 0)
#   OUTPUT   a file to check; with SIZE 0, it must not exist
#   SIZE     the file's expected size in bytes
#   MATCH    a regular expression the standard output and error must match

string(REPLACE "|" ";" args "${ARGS}")
if(OUTPUT)
    file(REMOVE "${OUTPUT}")
endif()
execute_process(COMMAND "${PNG2REZ}" ${args}
    RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)

if(FAIL AND status EQUAL 0)
    message(FATAL_ERROR "png2rez succeeded, but should have failed:\n${out}${err}")
elseif(NOT FAIL AND NOT status EQUAL 0)
    message(FATAL_ERROR "png2rez failed (${status}):\n${err}")
endif()

if(OUTPUT AND DEFINED SIZE AND NOT SIZE STREQUAL "")
    if(SIZE EQUAL 0)
        if(EXISTS "${OUTPUT}")
            message(FATAL_ERROR "${OUTPUT} should not exist")
        endif()
    else()
        file(SIZE "${OUTPUT}" size)
        if(NOT size EQUAL SIZE)
            message(FATAL_ERROR "${OUTPUT} has ${size} bytes, not ${SIZE}")
        endif()
    endif()
endif()

if(MATCH AND NOT "${out}${err}" MATCHES "${MATCH}")
    message(FATAL_ERROR "output doesn't match '${MATCH}':\n${out}${err}")
endif()
