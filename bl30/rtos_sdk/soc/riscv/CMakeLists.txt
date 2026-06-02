# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

aml_add_library()

aml_library_include_directories(
	${CMAKE_CURRENT_SOURCE_DIR}
)

if (CONFIG_SOC_T5W OR CONFIG_SOC_T5D)
aml_library_sources(
	n200_func.c
	interrupt_control_pic.c
	${SOC}/soc_business.c
	${SOC}/mailbox_soc.c
)
else()
aml_library_sources(
	n200_func.c
	interrupt_control_eclic.c
	${SOC}/soc_business.c
	${SOC}/mailbox_soc.c
)
endif()

aml_library_sources_ifdef(
	CONFIG_AOCPU_PSO
	n200_pso.c
)

aml_library_sources_ifdef(
	CONFIG_RISCV_PMA
	riscv_pma.c
)

add_subdirectory(${SOC})

redefine_file_macro()

target_compile_options(
	${CURRENT_LIBRARY}
	PRIVATE
	-Wno-builtin-macro-redefined
)

aml_library_link_libraries(arch__${ARCH})

aml_link_libraries()
