/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include "FreeRTOS.h"
#include "suspend.h"
#include "task.h"
#include "gpio.h"
#include "gpio-data.h"
#include "common.h"

#include "queue.h"    /* RTOS queue related API prototypes. */
#include "timers.h"   /* Software timer related API prototypes. */
#include "semphr.h"   /* Semaphore related API prototypes. */
#include "hdmirx_wake.h"
#include "timer_source.h"

#define GPIOW_13_PORT4 301
#define GPIO_NULL 0
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
#define GPIO_HDMI_RX1_POWER	GPIOW_1
#else
/* for A9 */
#define GPIO_HDMI_RX1_POWER	GPIOH_3
#endif
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
#define GPIO_HDMI_RX2_POWER	GPIOW_9
#define GPIO_HDMI_RX3_POWER	GPIOW_5
#define GPIO_HDMI_RX4_POWER	GPIOW_13_PORT4//for port4
#endif



static void hdmirx_IRQHandle(void)
{
	uint32_t buf[4] = {0};

	vDisableGpioIRQ(GPIO_HDMI_RX1_POWER);
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	vDisableGpioIRQ(GPIO_HDMI_RX2_POWER);
	vDisableGpioIRQ(GPIO_HDMI_RX3_POWER);
	vDisableGpioIRQ(GPIO_HDMI_RX4_POWER);
#endif
	if (xGpioGetValue(GPIO_HDMI_RX1_POWER)
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
		|| xGpioGetValue(GPIO_HDMI_RX2_POWER)
		|| xGpioGetValue(GPIO_HDMI_RX3_POWER)
		|| xGpioGetValue(GPIO_HDMI_RX4_POWER)
#endif
		) {
		buf[0] = HDMI_RX_WAKEUP;
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
		INFO("hdmirx_5v A/B/C/D input lvl: %d : %d : %d : %d",
			xGpioGetValue(GPIO_HDMI_RX1_POWER),
			xGpioGetValue(GPIO_HDMI_RX2_POWER),
			xGpioGetValue(GPIO_HDMI_RX3_POWER),
			xGpioGetValue(GPIO_HDMI_RX4_POWER));
#else
		INFO("hdmirx_5v A/input lvl: %d",
			xGpioGetValue(GPIO_HDMI_RX1_POWER));
#endif
	}
	STR_Wakeup_src_Queue_Send_FromISR(buf);
}

void hdmirx_GpioIRQRegister(void)
{
	/* clear pinmux */
	xPinmuxSet(GPIO_HDMI_RX1_POWER, PIN_FUNC0);
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	xPinmuxSet(GPIO_HDMI_RX2_POWER, PIN_FUNC0);
	xPinmuxSet(GPIO_HDMI_RX3_POWER, PIN_FUNC0);
	xPinmuxSet(GPIO_HDMI_RX4_POWER, PIN_FUNC0);
#endif
	xGpioSetDir(GPIO_HDMI_RX1_POWER, GPIO_DIR_IN);
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	xGpioSetDir(GPIO_HDMI_RX2_POWER, GPIO_DIR_IN);
	xGpioSetDir(GPIO_HDMI_RX3_POWER, GPIO_DIR_IN);
	xGpioSetDir(GPIO_HDMI_RX4_POWER, GPIO_DIR_IN);
#endif
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	INFO("hdmirx_5v A/B/C/D input lvl: %d : %d : %d : %d",
		xGpioGetValue(GPIO_HDMI_RX1_POWER),
		xGpioGetValue(GPIO_HDMI_RX2_POWER),
		xGpioGetValue(GPIO_HDMI_RX3_POWER),
		xGpioGetValue(GPIO_HDMI_RX4_POWER));
#else
	INFO("hdmirx_5v A/input lvl: %d",
		xGpioGetValue(GPIO_HDMI_RX1_POWER));
#endif

	xRequestGpioIRQ(GPIO_HDMI_RX1_POWER, hdmirx_IRQHandle, IRQF_TRIGGER_RISING);
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	xRequestGpioIRQ(GPIO_HDMI_RX2_POWER, hdmirx_IRQHandle, IRQF_TRIGGER_RISING);
	xRequestGpioIRQ(GPIO_HDMI_RX3_POWER, hdmirx_IRQHandle, IRQF_TRIGGER_RISING);
	xRequestGpioIRQ(GPIO_HDMI_RX4_POWER, hdmirx_IRQHandle, IRQF_TRIGGER_RISING);
#endif
}

void hdmirx_GpioIRQFree(void)
{
	vFreeGpioIRQ(GPIO_HDMI_RX1_POWER);
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	vFreeGpioIRQ(GPIO_HDMI_RX2_POWER);
	vFreeGpioIRQ(GPIO_HDMI_RX3_POWER);
	vFreeGpioIRQ(GPIO_HDMI_RX4_POWER);
#endif
	/* recovery pinmux */
	xPinmuxSet(GPIO_HDMI_RX1_POWER, PIN_FUNC1);
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	xPinmuxSet(GPIO_HDMI_RX2_POWER, PIN_FUNC1);
	xPinmuxSet(GPIO_HDMI_RX3_POWER, PIN_FUNC1);
	xPinmuxSet(GPIO_HDMI_RX4_POWER, PIN_FUNC1);
#endif
}

void rx_wr_reg_b(unsigned long reg_addr, unsigned int val)
{
	REG32(reg_addr) = val;
}

unsigned int rx_rd_reg_b(unsigned long reg_addr)
{
	return REG32(reg_addr);
}

void hdmirx_wr_single_top(unsigned long addr, unsigned long data, unsigned char port)
{
	unsigned long dev_offset = 0;

#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	dev_offset = HDMIRX_SINGLE_TOP_BASE_T3X + HDMIRX_SINGLE_TOP_OFFSET_T3X * port;
#else
	dev_offset = HDMIRX_SINGLE_TOP_BASE_A9 + port * 0;
#endif
	rx_wr_reg_b(dev_offset + (addr << 2), data);
}

unsigned int hdmirx_rd_single_top(unsigned long reg_addr, unsigned char port)
{
	unsigned long dev_offset = 0;

	#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	dev_offset = HDMIRX_SINGLE_TOP_BASE_T3X + HDMIRX_SINGLE_TOP_OFFSET_T3X * port;
	#else
	dev_offset = HDMIRX_SINGLE_TOP_BASE_A9 + port * 0;
	#endif
	return rx_rd_reg_b(dev_offset + (reg_addr << 2));
}

unsigned int hdmirx_rd_common_top(unsigned long reg_addr)
{
	unsigned long dev_offset = 0;

#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	dev_offset = HDMIRX_COMMON_TOP_BASE_T3X;
#else
	dev_offset = HDMIRX_COMMON_TOP_BASE_A9;
#endif
	return rx_rd_reg_b(dev_offset + (reg_addr << 2));
}

void hdmirx_wr_common_top(unsigned long addr, unsigned long data)
{
	unsigned long dev_offset = 0;

#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	dev_offset = HDMIRX_COMMON_TOP_BASE_T3X;
#else
	dev_offset = HDMIRX_COMMON_TOP_BASE_A9;
#endif
	rx_wr_reg_b(dev_offset + (addr << 2), data);
}

unsigned long hdmirx_rd_amlphy_t3x(unsigned long addr, unsigned char port)
{
	int data;
	unsigned long base_ofst = 0;

	base_ofst = HDMIRX_PHY_BASE_T3X + HDMIRX_PHY_OFFSET_T3X * port;
	data = rx_rd_reg_b(base_ofst + addr);
	return data;
}

void hdmirx_wr_amlphy_t3x(unsigned long addr, unsigned long data, unsigned char port)
{
	unsigned long base_ofst = 0;

	base_ofst = HDMIRX_PHY_BASE_T3X + HDMIRX_PHY_OFFSET_T3X * port;
	rx_wr_reg_b(base_ofst + addr, data);
}

unsigned long hdmirx_rd_amlphy_a9(unsigned long addr)
{
	int data;
	unsigned long base_ofst = 0;

	base_ofst = HDMIRX_PHY_BASE_A9;
	data = rx_rd_reg_b(base_ofst + addr);
	return data;
}

void hdmirx_wr_amlphy_a9(unsigned long addr, unsigned long data)
{
	unsigned long base_ofst = 0;

	base_ofst = HDMIRX_PHY_BASE_A9;
	rx_wr_reg_b(base_ofst + addr, data);
}

void aml_phy_cfg_t3x_20(unsigned char port)
{
	unsigned long data32;

	hdmirx_wr_amlphy_t3x(T3X_HDMIRX20PHY_DCHA_AFE, 0x00f77666, port);
	udelay(5);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX20PHY_DCHA_DFE, 0x40100459, port);
	udelay(5);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX20PHY_DCHD_CDR, 0x04000095, port);
	udelay(5);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX20PHY_DCHD_EQ, 0x30880065, port);
	udelay(5);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX20PHY_DCHA_MISC1, 0xffe00080, port);
	udelay(5);
	data32 = 0x11c73002;
	/* rterm en */
	data32 &= (~(0xf << 28));
	data32 |= (0xf << 28);
	/* port select */
	data32 &= (~(0xf << 24));
	data32 |= ((1 << port) << 24);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX20PHY_DCHA_MISC2, data32, port);
}

void aml_phy_cfg_t3x_21(unsigned char port)
{
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_MISC0, 0x1ff777f, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_MISC1, 0x10f7000f, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_MISC2, 0x00001a00, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_DCHA_AFE, 0x0370ffff, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_DCHA_DFE, 0x05ff1a05, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_DCHA_PI, 0x51070030, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_DCHA_CTRL, 0x07f06555, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_DCHD_CDR, 0x04407cc2, port);
	hdmirx_wr_amlphy_t3x(T3X_HDMIRX21PHY_DCHD_EQ, 0x30133069, port);
	//printf("rx_21_phy_cfg\n");
}

void aml_phy_cfg_a9(void)
{
	hdmirx_wr_amlphy_a9(A9_HDMIRX20PHY_DCHA_AFE, 0x51827333);
	hdmirx_wr_amlphy_a9(A9_HDMIRX20PHY_DCHA_DFE, 0x5519f843);
	hdmirx_wr_amlphy_a9(A9_HDMIRX20PHY_DCHD_CDR, 0x40074d3);
	hdmirx_wr_amlphy_a9(A9_HDMIRX20PHY_DCHD_EQ, 0x30e33050);
	hdmirx_wr_amlphy_a9(A9_HDMIRX20PHY_DCHA_MISC1, 0xff330070);
	hdmirx_wr_amlphy_a9(A9_HDMIRX20PHY_DCHA_MISC2, 0xf1873000);
}

void hdmirx_phy_init_t3x(void)
{
	aml_phy_cfg_t3x_20(0);
	aml_phy_cfg_t3x_20(1);
	aml_phy_cfg_t3x_21(2);
	aml_phy_cfg_t3x_21(3);
}

void hdmirx_phy_init(void)
{
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	hdmirx_phy_init_t3x();
#else
	aml_phy_cfg_a9();
#endif
}

void top_common_init_t3x(void)
{
	unsigned long data32 = 0;

	hdmirx_wr_single_top(TOP_SW_RESET, 0, E_PORT0);
	hdmirx_wr_single_top(TOP_SW_RESET, 0, E_PORT1);
	hdmirx_wr_single_top(TOP_SW_RESET, 0, E_PORT2);
	hdmirx_wr_single_top(TOP_SW_RESET, 0, E_PORT3);
	hdmirx_wr_common_top(HDMIRX_TOP_SW_RESET_COMMON, 0);
	data32 = 0;
	/* bit4: hpd override, bit5: hpd reverse */
	data32 |= 1 << 4;
	data32 |= 1 << 5;
	data32 |= 0xf << 0;
	/* pull down all the hpd */
	hdmirx_wr_common_top(TOP_HPD_PWR5V, data32);
}

void top_common_init_a9(void)
{
	unsigned long data32 = 0;

	hdmirx_wr_common_top(TOP_SW_RESET, 0);
	data32 = 0;
	/* bit4: hpd override, bit5: hpd reverse */
	data32 |= 1 << 4;
	data32 |= 1 << 5;
	data32 |= 0xf << 0;
	/* pull down all the hpd */
	hdmirx_wr_common_top(TOP_HPD_PWR5V, data32);
}

void top_common_init(void)
{
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	top_common_init_t3x();
#else
	top_common_init_a9();
#endif
}

void hdmirx_init(void)
{
	top_common_init();
	hdmirx_phy_init();
	udelay(500);
	printf("rx 30-20260526\n");
}

int hdmirx_get_squelch_sts_t3x(void)
{
	int sts_ch0, sts_ch1, sts_ch2, sts_ch3;
	int ret = 0;

	sts_ch0 = hdmirx_rd_single_top(TOP_MISC_STAT0_T3X, E_PORT0) & 1;
	sts_ch1 = hdmirx_rd_single_top(TOP_MISC_STAT0_T3X, E_PORT1) & 1;
	sts_ch2 = hdmirx_rd_single_top(TOP_MISC_STAT0_T3X, E_PORT2) & 1;
	sts_ch3 = hdmirx_rd_single_top(TOP_MISC_STAT0_T3X, E_PORT3) & 1;
	if (sts_ch0 || sts_ch1 || sts_ch2 || sts_ch3)
		ret = 1;
	return ret;
}

int hdmirx_get_squelch_sts_a9(void)
{
	return hdmirx_rd_single_top(TOP_MISC_STAT0_T3X, 0) & 1;
}

static int hdmirx_get_squelch_sts(void)
{
#if defined(CONFIG_SOC_T3X) || defined(CONFIG_SOC_T6X)
	return hdmirx_get_squelch_sts_t3x();
#else
	return hdmirx_get_squelch_sts_a9();
#endif
}

static sqo_state_t sqo_state;
static int stable_cnt;
void vHDMIRX_task(void *pvParameters)
{
    (void)pvParameters;
    unsigned long cur_sqo;

    hdmirx_init();
    vTaskDelay(pdMS_TO_TICKS(HDMIRX_SQO_SETTLE_MS));

    sqo_state = hdmirx_get_squelch_sts();
    stable_cnt = 0;

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(HDMIRX_SQO_POLL_MS));
        cur_sqo = hdmirx_get_squelch_sts();

        switch (sqo_state) {
            case SQO_STATE_INIT_HAS:
                if (cur_sqo) {
                    if (++stable_cnt >= HDMIRX_SQO_DEBOUNCE_CNT) {
                        sqo_state = SQO_STATE_INIT_NONE;
                        stable_cnt = 0;
                    }
                } else {
                    stable_cnt = 0;
                }
                break;

            case SQO_STATE_INIT_NONE:
                if (!cur_sqo) {
                    if (++stable_cnt >= HDMIRX_SQO_DEBOUNCE_CNT) {
                        sqo_state = SQO_STATE_STABLE_NONE;
                        stable_cnt = 0;
                    }
                } else {
                    stable_cnt = 0;
                }
                break;

            case SQO_STATE_STABLE_NONE:
                if (cur_sqo) {
                    if (stable_cnt < HDMIRX_SQO_DEBOUNCE_CNT) {
                        stable_cnt++;
                    }
                    if (stable_cnt >= HDMIRX_SQO_DEBOUNCE_CNT) {
                        sqo_state = SQO_STATE_STABLE_HAS;
                        stable_cnt = 0;
                    }
                } else if (stable_cnt > 0) {
                    stable_cnt--;
                }
                break;

            case SQO_STATE_STABLE_HAS:
				/* waiting for wakeup */
                break;

            default:
                break;
        }

        if (cur_sqo && (sqo_state == SQO_STATE_STABLE_HAS)) {
            uint32_t buf[1] = { HDMI_RX_WAKEUP };
            STR_Wakeup_src_Queue_Send_FromISR(buf);
            printf("rx sqo_rise, wakeup\n");
            break;
        }
    }

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

