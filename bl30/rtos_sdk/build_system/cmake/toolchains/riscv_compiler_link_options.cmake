# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

if(CONFIG_LIBC_STD AND CONFIG_LIBC_AML)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} m c gcc nosys)
elseif(CONFIG_LIBC_AML)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} gcc m)
elseif(CONFIG_LIBC_STD)
    set(SYSTEM_LIBS ${SYSTEM_LIBS} m c gcc)
else()
    set(SYSTEM_LIBS ${SYSTEM_LIBS} m gcc)
endif()

if("${COLLECT_IS_CPP_LIBRARIES}" STREQUAL "1")
    message(STATUS "link c++ stand library for C++ use lib")
    set(SYSTEM_LIBS ${SYSTEM_LIBS} stdc++ c g gcc nosys)
endif()

if(CONFIG_COMM OR CONFIG_COMM_SIM)
    target_link_libraries(
        ${TARGET_NAME}
        -Wl,--start-group
        ${COLLECT_LINK_OBJS}
        ${SYSTEM_LIBS} ${COLLECT_LINK_LIBRARIES}
        -Wl,--end-group
        -T"${BOARD_DIR}/ld_scripts/lscript.ld"
    )
else()
    add_custom_command(TARGET ${TARGET_NAME} PRE_BUILD COMMAND ${CMAKE_C_COMPILER} -imacros${AUTOCONF_H} -I ${BOARD_DIR} -E -xc -P ${BOARD_DIR}/lscript.ld > ${BOARD_DIR}/lscript)
    target_link_libraries(
        ${TARGET_NAME}
        -Wl,--start-group
        ${COLLECT_LINK_OBJS}
        ${SYSTEM_LIBS} ${COLLECT_LINK_LIBRARIES}
        -Wl,--end-group
        -T"${BOARD_DIR}/lscript"
    )
endif()
