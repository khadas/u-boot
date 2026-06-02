# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

aml_add_library()

aml_library_include_directories(
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/include
)

redefine_file_macro()

target_compile_options(
	${CURRENT_LIBRARY}
	PRIVATE
	-Wno-builtin-macro-redefined
)

add_subdirectory(startup)

aml_library_link_libraries(kernel__${KERNEL})
if(CONFIG_DEBUG_COREDUMP)
aml_library_link_libraries(utilities__coredump)
endif()

aml_link_libraries()
