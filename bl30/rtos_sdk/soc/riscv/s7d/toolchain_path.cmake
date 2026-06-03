# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.

# SPDX-License-Identifier: MIT

# Add the default toolchain path here
if("$ENV{TOOLCHAIN_PATH}" STREQUAL "")
    set(ENV{TOOLCHAIN_PATH} /opt/riscv-none-gcc/8.2.0-2.2-20190521-0004)
endif()
