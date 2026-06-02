# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

if(CONFIG_LIBC_AML)

aml_add_library()

aml_library_include_directories(
	${CMAKE_CURRENT_SOURCE_DIR}
)

if(CONFIG_COMM OR CONFIG_COMM_SIM)
aml_library_sources(
	aml_strlen.c
	aml_memcpy.c
	aml_memset.c
	aml_memcmp.c
)
else()
aml_library_sources(
	aml_cvt.c
	aml_scanf.c
	aml_putchar.c
	aml_printf.c
	aml_malloc.c
	aml_calloc.c
	aml_free.c
	aml_fls.c
	aml_fflush.c
	aml_atoi.c
	aml_errno.c
	ctype/aml_ctype.c
	ctype/aml_isalpha.c
	ctype/aml_isdigit.c
	ctype/aml_islower.c
	ctype/aml_isspace.c
	ctype/aml_isupper.c
	ctype/aml_tolower.c
	aml_strcat.c
	aml_strncat.c
	aml_strlcat.c
	aml_strcmp.c
	aml_strncmp.c
	aml_strlen.c
	aml_strnlen.c
	aml_strcpy.c
	aml_stpcpy.c
	aml_strncpy.c
	aml_strtoul.c
	aml_sprintf.c
	aml_snprintf.c
	aml_vsnprintf.c
	aml_strcasecmp.c
	aml_strncasecmp.c
	aml_init_array.c
	aml_fini_array.c
	aml_strchr.c
)

set_source_files_properties(
	aml_vsnprintf.c
	PROPERTIES COMPILE_FLAGS
	"-Wno-implicit-fallthrough"
)

if(CONFIG_LIBC_AML_REENT)
aml_library_sources(
	aml_impure.c
	)
endif()

if(CONFIG_ARM64)
#memmove is a alias function as memcpy in aml_memcpy.S
aml_library_sources(
	asm/${ARCH}/aml_memcpy.S
	asm/${ARCH}/aml_memset.S
	asm/${ARCH}/aml_memcmp.S
	)
else()
aml_library_sources(
	aml_memcpy.c
	aml_memset.c
	aml_memmove.c
	aml_memcmp.c
	)

endif()
endif() # CONFIG_COMM
if(CONFIG_STACK_PROTECTOR_STRONG)
aml_library_sources(
	aml_stackprotector.c
	)
endif()

aml_library_link_libraries(arch__${ARCH})
aml_library_link_libraries(drivers)
aml_library_link_libraries(kernel__${KERNEL})
aml_library_link_libraries(libc__common)

aml_link_libraries()

endif()

