# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

if(CONFIG_LIBC_STD AND CONFIG_LIBC_AML)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} m c gcc nosys)
elseif(CONFIG_LIBC_AML)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} gcc m)
elseif(CONFIG_LIBC_STD)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} m c gcc)
elseif(CONFIG_LIBC_PICO)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} c gcc)
else()
    set(SYSTEM_LIBS ${SYSTEM_LIBS} m gcc)
endif()

if("${COLLECT_IS_CPP_LIBRARIES}" STREQUAL "1")
    message(STATUS "link c++ stand library for C++ use lib")
    set(SYSTEM_LIBS ${SYSTEM_LIBS} stdc++ c g gcc nosys)
endif()

if(CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 12)
    target_link_options(
        ${TARGET_NAME}
        PUBLIC "-Wl,--no-warn-rwx-segments"
    )
endif()

set(LSCRIPT_COMMON_ARGS
    -imacros${AUTOCONF_H}
    -I ${BOARD_DIR}
    -I ${PROJECT_BINARY_DIR}
    -DCONFIG_EXCEPTION_SVC=1
    -E -xc -P
)

set(TARGET_LINK_ARGS -T"${BOARD_DIR}/lscript.ld")

if(CONFIG_LIB_MCUBOOT_BOOTLOADER)
    list(APPEND LSCRIPT_COMMON_ARGS -DCONFIG_LIB_MCUBOOT_BOOTLOADER=1)
elseif(CONFIG_XIP_MODE)
    # The XIP_START_ADDR and XIP_LENGTH variables are imported from environment
    # variables exported during package compilation
    list(APPEND LSCRIPT_COMMON_ARGS
        -DFLASH_XIP_START_ADDR=${XIP_START_ADDR}
        -DFLASH_XIP_LENGTH=${XIP_LENGTH}
        -DCONFIG_XIP_MODE=1
    )
    list(APPEND TARGET_LINK_ARGS -L${BOARD_DIR}/xip)
endif()

add_custom_command(TARGET ${TARGET_NAME} PRE_BUILD COMMAND ${CMAKE_C_COMPILER}
        ${LSCRIPT_COMMON_ARGS} ${SDK_BASE}/boards/${ARCH}/lscript > ${BOARD_DIR}/lscript.ld
)

target_link_libraries(
    ${TARGET_NAME}
    -Wl,--start-group
    ${COLLECT_LINK_OBJS}
    ${SYSTEM_LIBS} ${COLLECT_LINK_LIBRARIES}
    -Wl,--end-group
    ${TARGET_LINK_ARGS}
)