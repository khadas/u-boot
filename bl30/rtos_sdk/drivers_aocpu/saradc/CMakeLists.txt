# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

if(CONFIG_SARADC)
if(CONFIG_SOC_A5 OR CONFIG_SOC_A4)
aml_library_sources_ifdef(
	CONFIG_SARADC
	saradc_c2.c
)
elseif(CONFIG_SOC_S7 OR CONFIG_SOC_T6D OR CONFIG_SOC_T6W OR CONFIG_SOC_T6X)
aml_library_sources_ifdef(
	CONFIG_SARADC
	saradc_s7.c
)
elseif(CONFIG_SOC_S7D OR CONFIG_SOC_S6 OR CONFIG_SOC_A9 OR CONFIG_SOC_C5)
aml_library_sources_ifdef(
	CONFIG_SARADC
	saradc_s7d.c
)
else()
aml_library_sources_ifdef(
	CONFIG_SARADC
	saradc.c
)
endif()
else()
aml_library_sources_ifdef(
	CONFIG_SARADC_T5D
	saradc.c
)

aml_library_sources_ifdef(
	CONFIG_SARADC_C2
	saradc_c2.c
)

aml_library_sources_ifdef(
	CONFIG_SARADC_S7
	saradc_s7.c
)

aml_library_sources_ifdef(
	CONFIG_SARADC_S7D
	saradc_s7d.c
)

aml_library_sources_ifdef(
	CONFIG_PDD
	pdd.c
)
endif()
