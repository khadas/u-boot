# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

aml_library_sources_ifdef(
	CONFIG_I2C
	i2c.c
)

aml_library_sources_ifdef(
	CONFIG_I2C_V2
	i2c_v2.c
)
