# SPDX-License-Identifier: GPL-2.0+
#
# Copyright (c) 2016 Beniamino Galvani <b.galvani@gmail.com>

ifndef CONFIG_AMLOGIC_MODIFY
obj-y += board-common.o sm.o board-info.o
endif
obj-$(CONFIG_MESON_GX) += board-gx.o
obj-$(CONFIG_MESON_AXG) += board-axg.o
obj-$(CONFIG_MESON_G12A) += board-g12a.o
obj-$(CONFIG_MESON_A1) += board-a1.o
obj-$(CONFIG_ARCH_MESON) += $(SOC)/
obj-$(CONFIG_AMLOGIC_MODIFY) += common/
obj-$(CONFIG_ARMV8_MULTIENTRY) += lowlevel.o smp.o
