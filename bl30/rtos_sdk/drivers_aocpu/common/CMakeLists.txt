# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

aml_library_sources(
	drv_errno.c
)

aml_library_sources_ifdef(
	CONFIG_BL30_LOG_SAVE
	ring_buffer.c
)
