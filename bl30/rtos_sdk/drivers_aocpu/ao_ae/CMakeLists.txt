# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

#aml_library_include_directories(
#	${CMAKE_CURRENT_LIST_DIR}
#)

aml_library_sources_ifdef(
	CONFIG_AO_AE
	ao_ae.c
	psram.c
)

#target_link_libraries(${TARGET_NAME}
#    ${CMAKE_CURRENT_SOURCE_DIR}/libopenae.a
#)

set(LIBAE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/libopenae.a)
add_library(openae STATIC IMPORTED GLOBAL)

set_property(TARGET openae PROPERTY
    IMPORTED_LOCATION "${LIBAE_PATH}")

target_include_directories(openae INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR})

aml_library_link_libraries(openae)
