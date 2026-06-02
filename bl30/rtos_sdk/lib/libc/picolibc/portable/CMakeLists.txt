# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

aml_add_library()

aml_library_include_directories(
	"${CMAKE_CURRENT_LIST_DIR}"
)

aml_library_sources(
	syscalls.c
	lock_freertos.c
)

if(CONFIG_LIBC_PICO_ALLOCATOR)
aml_library_sources(
	allocator.c
)
else()
aml_library_sources(
	allocator_freertos_adaptor.c
)
endif()

if(CONFIG_LTO_OPTIMIZATION)
  target_compile_options(${CURRENT_LIBRARY} PRIVATE "-fno-lto")
endif()

aml_library_link_libraries(c)
if(CONFIG_VFS)
    aml_library_link_libraries(lib__vfs)
endif()
if(CONFIG_LOG_BUFFER)
    aml_library_link_libraries(utilities__logbuffer)
endif()
aml_library_link_libraries(kernel__${KERNEL})
aml_library_link_libraries(drivers)
aml_link_libraries()
