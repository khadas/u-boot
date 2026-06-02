# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

if(CONFIG_LIBC_COMMON)

aml_add_library()

aml_library_include_directories(
	${CMAKE_CURRENT_SOURCE_DIR}
)

aml_library_sources(
	uint64_divmod.c
)

if (CONFIG_BOOT_CPP_SUPPORT)
	add_subdirectory(cplusplus)
endif()

aml_library_link_libraries(arch__${ARCH})

aml_link_libraries()

endif()

