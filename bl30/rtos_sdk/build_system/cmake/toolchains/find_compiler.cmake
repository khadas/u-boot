# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

# Toolchain file is processed multiple times, however, it cannot access CMake cache on some runs.
# We store the search path in an environment variable so that we can always access it.
if("$ENV{TOOLCHAIN_PATH}" STREQUAL "")
    set(TOOLCHAIN_PATH $ENV{OUTPUT_DIR}/toolchains/$ENV{COMPILER}-$ENV{TOOLCHAIN_KEYWORD})
else()
    set(TOOLCHAIN_PATH "$ENV{TOOLCHAIN_PATH}")
endif()

set(COMPILER $ENV{COMPILER})

# Find the compiler executable and store its path in a cache entry ${compiler_path}.
# If not found, issue a fatal message and stop processing. TOOLCHAIN_PATH can be provided from
# commandline as additional search path.
function(aml_find_compiler compiler_path compiler_exe)
    # Search user provided path first.
    find_program(
        ${compiler_path} ${compiler_exe}
        PATHS ${TOOLCHAIN_PATH} PATH_SUFFIXES bin
        NO_DEFAULT_PATH
    )
    if("${${compiler_path}}" STREQUAL "${compiler_path}-NOTFOUND")
        message(FATAL_ERROR "${compiler_exe} not found in specify search path: ${TOOLCHAIN_PATH}.")
    endif()
endfunction()
