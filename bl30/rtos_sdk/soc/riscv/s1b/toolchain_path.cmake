# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

# Add the default toolchain path here
if("$ENV{TOOLCHAIN_PATH}" STREQUAL "")
    set(ENV{TOOLCHAIN_PATH} /opt/riscv-none-gcc/7.2.0-4-20180606-1631)
endif()
