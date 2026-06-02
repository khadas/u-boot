# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

aml_library_sources_ifdef(
	CONFIG_NET_IPV4
	ipv4.c
)

aml_library_sources_ifdef(
	CONFIG_NET_MDNSOFFLOAD
	mdns_offload.c
)
