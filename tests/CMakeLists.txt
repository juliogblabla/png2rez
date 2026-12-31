# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Julio Gerchman

# Unit tests of the conversion code, with Boost.Test like Retro68's Rez.
find_package(Boost CONFIG COMPONENTS unit_test_framework REQUIRED)
add_executable(png2rez_unit_tests unit_tests.cpp)
target_link_libraries(png2rez_unit_tests PRIVATE png2rez_core Boost::unit_test_framework)
# stb_image_write (in the stb submodule, compiled in png2rez_core) makes
# test images.
target_include_directories(png2rez_unit_tests SYSTEM PRIVATE "${STB_DIR}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(png2rez_unit_tests PRIVATE -Wall -Wextra)
endif()
add_test(NAME unit_tests COMMAND png2rez_unit_tests)

# Command-line tests: run png2rez (or rez2png) and check its exit status and output.
set(DATA "${CMAKE_CURRENT_SOURCE_DIR}/data")
set(OUT "${CMAKE_CURRENT_BINARY_DIR}/out")
file(MAKE_DIRECTORY "${OUT}")

# cli_test(NAME name ARGS ... [TOOL target] [FAIL] [SIZE bytes] [OUTPUT file] [MATCH regex])
function(cli_test)
    cmake_parse_arguments(T "FAIL" "NAME;TOOL;SIZE;OUTPUT;MATCH" "ARGS" ${ARGN})
    if(NOT T_TOOL)
        set(T_TOOL png2rez)
    endif()
    string(REPLACE ";" "|" args "${T_ARGS}")
    add_test(NAME cli_${T_NAME}
        COMMAND ${CMAKE_COMMAND}
            -DTOOL=$<TARGET_FILE:${T_TOOL}>
            "-DARGS=${args}"
            -DFAIL=${T_FAIL}
            "-DSIZE=${T_SIZE}"
            "-DOUTPUT=${T_OUTPUT}"
            "-DMATCH=${T_MATCH}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_cli_test.cmake")
endfunction()

cli_test(NAME help ARGS --help MATCH "ICN \\(ICN#\\)")
cli_test(NAME version ARGS --version MATCH "png2rez [0-9]")
cli_test(NAME ICON ARGS ${DATA}/square-32.png -t ICON -o ${OUT}/ICON.bin
    OUTPUT ${OUT}/ICON.bin SIZE 128)
cli_test(NAME ICN ARGS ${DATA}/square-32.png -t ICN -o ${OUT}/ICN.bin
    OUTPUT ${OUT}/ICN.bin SIZE 256)
cli_test(NAME icl4 ARGS ${DATA}/square-32.png -t icl4 -o ${OUT}/icl4.bin
    OUTPUT ${OUT}/icl4.bin SIZE 512)
cli_test(NAME icl8 ARGS ${DATA}/square-32.png -t icl8 -f raw -o ${OUT}/icl8.bin
    OUTPUT ${OUT}/icl8.bin SIZE 1024)
cli_test(NAME ics ARGS ${DATA}/square-16.png -t ics -o ${OUT}/ics.bin
    OUTPUT ${OUT}/ics.bin SIZE 64)
cli_test(NAME ics4 ARGS ${DATA}/square-16.png -t ics4 -o ${OUT}/ics4.bin
    OUTPUT ${OUT}/ics4.bin SIZE 128)
cli_test(NAME ics8 ARGS ${DATA}/square-16.png -t ics8 -o ${OUT}/ics8.bin
    OUTPUT ${OUT}/ics8.bin SIZE 256)
# Rows 0-1 are transparent (white); rows 2-7 are red and green, both
# nearer to black: bits 2-13 set (3FFC).
cli_test(NAME hex_stdout ARGS ${DATA}/square-16.png -t ics -f hex
    MATCH "\\$\"0000 0000 3FFC 3FFC 3FFC 3FFC 3FFC 3FFC\"")
cli_test(NAME wrong_size ARGS ${DATA}/square-16.png -t icl8 -o ${OUT}/wrong_size.bin
    FAIL OUTPUT ${OUT}/wrong_size.bin SIZE 0 MATCH "16x16 pixels, but icl8 needs 32x32")
cli_test(NAME unknown_type ARGS ${DATA}/square-32.png -t "ICN#" FAIL MATCH "without '#'")
cli_test(NAME unknown_format ARGS ${DATA}/square-32.png -t ICN -f rez FAIL MATCH "raw or hex")
cli_test(NAME missing_type ARGS ${DATA}/square-32.png FAIL MATCH "-t \\(type\\) is required")
cli_test(NAME no_input ARGS -t ICN FAIL MATCH "give an input file")
cli_test(NAME two_inputs ARGS ${DATA}/square-32.png ${DATA}/square-16.png -t ICN FAIL
    MATCH "too many positional options")
cli_test(NAME missing_input ARGS ${DATA}/missing.png -t ICN FAIL MATCH "can't read")
cli_test(NAME not_png ARGS ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt -t ICN FAIL MATCH "can't read")

# rez2png, if it is built.
if(NOT TARGET rez2png)
    return()
endif()

add_executable(rez2png_unit_tests rez2png_unit_tests.cpp)
target_link_libraries(rez2png_unit_tests PRIVATE rez2png_core Boost::unit_test_framework)
add_executable(make_test_files make_test_files.cpp)
target_compile_features(make_test_files PRIVATE cxx_std_17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(rez2png_unit_tests PRIVATE -Wall -Wextra)
    target_compile_options(make_test_files PRIVATE -Wall -Wextra)
endif()
add_test(NAME rez2png_unit_tests COMMAND rez2png_unit_tests)

set(MAC "${CMAKE_CURRENT_BINARY_DIR}/mac")
file(MAKE_DIRECTORY "${MAC}")
add_custom_command(TARGET make_test_files POST_BUILD
    COMMAND make_test_files "${MAC}" VERBATIM)

add_test(NAME rez2png_files
    COMMAND ${CMAKE_COMMAND}
        -DREZ2PNG=$<TARGET_FILE:rez2png>
        -DPNG2REZ=$<TARGET_FILE:png2rez>
        "-DDATA=${MAC}"
        "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/rez2png_files"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/rez2png_files_test.cmake")

cli_test(TOOL rez2png NAME rez2png_help ARGS --help MATCH "--overwrite")
cli_test(TOOL rez2png NAME rez2png_version ARGS --version MATCH "rez2png [0-9]")
# The name's quotes and its Mac Roman bullet (A5) are escaped.
cli_test(TOOL rez2png NAME rez2png_list ARGS ${MAC}/family.bin -l
    MATCH "ICN# -5 \"A .x22name.x22.xA5\"\n")
cli_test(TOOL rez2png NAME rez2png_filter ARGS ${MAC}/family.bin -l -t icl8 -t ics8 -i -5
    MATCH "^icl8 -5\nics8 -5\n$")
cli_test(TOOL rez2png NAME rez2png_untidy
    ARGS ${MAC}/untidy.bin -o ${OUT}/untidy --overwrite
    MATCH "written: 3, skipped: 2.*icl8 1 is written opaque")
cli_test(TOOL rez2png NAME rez2png_no_match ARGS ${MAC}/family.bin -i 6 FAIL
    MATCH "no matching icons")
cli_test(TOOL rez2png NAME rez2png_no_icons ARGS ${MAC}/noicons.bin FAIL
    MATCH "no matching icons")
cli_test(TOOL rez2png NAME rez2png_macbinary1 ARGS ${MAC}/macbinary1.bin FAIL
    MATCH "MacBinary I files are not supported")
cli_test(TOOL rez2png NAME rez2png_truncated ARGS ${MAC}/truncated.bin FAIL
    MATCH "has no resources: it may be damaged")
cli_test(TOOL rez2png NAME rez2png_bad_length ARGS ${MAC}/badlength.bin FAIL
    MATCH "resource fork is damaged")
cli_test(TOOL rez2png NAME rez2png_missing_input ARGS ${MAC}/missing.bin FAIL
    MATCH "no such file")
cli_test(TOOL rez2png NAME rez2png_unknown_type ARGS ${MAC}/family.bin -t "ICN#" FAIL
    MATCH "without '#'")
cli_test(TOOL rez2png NAME rez2png_two_inputs ARGS ${MAC}/family.bin ${MAC}/untidy.bin FAIL
    MATCH "too many positional options")
cli_test(TOOL rez2png NAME rez2png_no_input ARGS -l FAIL MATCH "give an input file")
