/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "ddr.h"
#include "common.h"
#include "register.h"
#include "FreeRTOS.h"
#include "task.h"
#include "soc.h"
#include "suspend_debug_ddr.h"
#include "../timer_source/timer_source.h"

#define DDR_SUSPEND_VERSION   "AML_TXHD2_DDR_1_1"
//#define ENABLE_DMC_DDR_TEST
#ifdef ENABLE_DMC_DDR_TEST
#define TEST_START_ADDRESS   0x10000000
#define TEST_END_ADDRESS     0x20000000
#endif

#define timere_read()	REG32(TIMERE_LOW_REG)
/* io defines */
#define wr_reg(addr, val) ((*((volatile uint32_t *)(addr))) = (val))
#define rd_reg(addr) (*((volatile uint32_t *)(addr)))

/*clear [mask] 0 bits in [addr], set these 0 bits with [value] corresponding bits*/
#define modify_reg(addr, value, mask) wr_reg(addr, ((rd_reg(addr) & (mask)) | (value)))
#define wait_set(addr, loc)                                                                        \
	do {                                                                                       \
	} while (0 == (rd_reg(addr) & (1 << loc)))
#define wait_clr(addr, loc)                                                                        \
	do {                                                                                       \
	} while ((uint32_t)(1 << loc) == (rd_reg(addr) & (1 << loc)))
#define wait_equal(addr, data)                                                                     \
	do {                                                                                       \
	} while (data != (rd_reg(addr)))

//#define mdelay(tim) vTaskDelay(tim)
#define mdelay(tim) udelay(tim*1000)
#define DDR_SUSPEND_MODE_MANUAL_TRIGGER_DFI_INIT_START 2

unsigned int g_nFlagASR;
unsigned int g_nAPDBack;
unsigned int g_nASRBack;
unsigned int g_nDMCReqBack; //for backup DMC req reg
unsigned int vco_ddr0;
unsigned int g_ndfinitcfg_value;
unsigned int dramfreq_input;
//unsigned int g_nAPDSet;
#define DMC_BASE_ADD    (0xff638400)
#define AML_PHY_BASE_ADD    (0xfe000000)

#define T3_ASR_CFG      (0x0003fe00)
#define P1_ASR_CFG      (0x00fffe00)

#ifdef ENABLE_DMC_DDR_TEST
static unsigned int dmc_ddr_test(unsigned int start_add, unsigned int write_enable,
	unsigned int read_enable, unsigned int read_compare, unsigned int test_end_add,
	unsigned int pattern, unsigned int seed)
{
	seed = 2;
#define DATA_LOOP_PATTERN_INDEX  (4 + 32)        //0xff
	unsigned int dmc_test_sts = 0;
	unsigned int dmc_error = 0;
	//unsigned int pattern_select = 0;
	unsigned int pattern_value = 0;
	unsigned int pattern_inv_value = 0;

	dmc_error = 0;
	{
		test_end_add = test_end_add - 4;        //sha must bit 0-6 ==ff;
	}
	wr_reg(DMC_TEST_STA, start_add);                // RESET FIFOS  //0x03d81e3f
	wr_reg(DMC_TEST_EDA, test_end_add);             //0x07d81e3f
	if (pattern == 0) {
		wr_reg(DMC_TEST_WD0, 0xaa5555aa);
		wr_reg(DMC_TEST_WD1, 0x55aaaa55);
		wr_reg(DMC_TEST_WD2, 0);
		wr_reg(DMC_TEST_WD3, 0xffffffff);
		wr_reg(DMC_TEST_WD4, 0);
		wr_reg(DMC_TEST_WD5, 0x0000ffff);
		wr_reg(DMC_TEST_WD6, 0xffff0000);
		wr_reg(DMC_TEST_WD7, 0x33cccc33);
		wr_reg(DMC_TEST_WD0 + 32, 0xaa5555aa);
		wr_reg(DMC_TEST_WD1 + 32, 0x55aaaa55);
		wr_reg(DMC_TEST_WD2 + 32, 0);
		wr_reg(DMC_TEST_WD3 + 32, 0xffffffff);
		wr_reg(DMC_TEST_WD4 + 32, 0);
		wr_reg(DMC_TEST_WD5 + 32, 0x0000ffff);
		wr_reg(DMC_TEST_WD6 + 32, 0xffff0000);
		wr_reg(DMC_TEST_WD7 + 32, 0x33cccc33);
	} else if (pattern < 33) {
		wr_reg(DMC_TEST_WD0, ((1 << (pattern - 1)) + seed));
		wr_reg(DMC_TEST_WD1, ((2 << (pattern - 1)) + seed));
		wr_reg(DMC_TEST_WD2, ((3 << (pattern - 1)) + seed));
		wr_reg(DMC_TEST_WD3, ((4 << (pattern - 1)) + seed));
		wr_reg(DMC_TEST_WD4, ((4 << (pattern - 1))));
		wr_reg(DMC_TEST_WD5, ((4 << (pattern - 1))));
		wr_reg(DMC_TEST_WD6, ((4 << (pattern - 1))));
		wr_reg(DMC_TEST_WD7, ((4 << (pattern - 1))));
		if (pattern > 16) {
			wr_reg(DMC_TEST_WD4, ((4 << (pattern - 1)) + 0x01010101));
			wr_reg(DMC_TEST_WD5, ((4 << (pattern - 1)) + 0x01010101));
			wr_reg(DMC_TEST_WD6, ((4 << (pattern - 1)) + 0x01010101));
			wr_reg(DMC_TEST_WD7, ((4 << (pattern - 1)) + 0x01010101));
		} else if (pattern > 1) {
			wr_reg(DMC_TEST_WD4, ((4 << (pattern - 1)) + 0x01010101));
			wr_reg(DMC_TEST_WD5, ((4 << (pattern - 1)) + 0x01010101));
			wr_reg(DMC_TEST_WD6, ((4 << (pattern - 1)) + 0x01010101));
			wr_reg(DMC_TEST_WD7, ((4 << (pattern - 1)) + 0x01010101));
		}
	} else {
		//pattern_select = pattern - 33;
		pattern_value = 1;// cpu_ddr_test_init_pattern_generator(pattern_select, 0);
		pattern_inv_value = ~pattern_value;
		for (char counter = 0; counter < 32; ) {
			wr_reg((DMC_TEST_WD0 + counter), pattern_value);
			counter = counter + 4;
			wr_reg((DMC_TEST_WD0 + counter), pattern_inv_value);
			if (counter == 16)
				wr_reg((DMC_TEST_WD0 + counter), 0);
			counter = counter + 4;
		}
		for (char counter = 0; counter < 32; ) { //for g12b-revb register not continuous
			wr_reg((DMC_TEST_WD8 + counter), pattern_value);
			counter = counter + 4;
			wr_reg((DMC_TEST_WD8 + counter), pattern_inv_value);
			if (counter == 16)
				wr_reg((DMC_TEST_WD0 + counter), ~0);
			counter = counter + 4;
		}
	}

	//must clear watchdog and done flag jiaxing debug 2016_12_07
	wr_reg(DMC_TEST_STS, 0x8000001f);
	//wdg should >rfc value ,use dmc clk count.
	wr_reg(DMC_TEST_WDG, 0xf000f000);
	//should repeat 1 times for read ,all will fail when data increase jiaxing debug 20180322
	if ((pattern == 1) || ((pattern < 33) && pattern))
		wr_reg(DMC_TEST_CTRL, (1 << 31) | (read_compare << 27) | (0 << 28) | (0 << 25) |
		(1 << 24) | (0 << 20) | (1 << 23) | (0x0 << 16) | (0 << 8) | (0x428) |
		(3 << 18) | (write_enable << 30) | (read_enable << 29));
	else
		wr_reg(DMC_TEST_CTRL, (1 << 31) | (read_compare << 27) | (0 << 28) | (1 << 24) |
		(0x0 << 16) | (0 << 18) | (0x0 << 0) | (0 << 8) | (0x428) | (3 << 18) |
		(write_enable << 30) | (read_enable << 29));

	do {
		mdelay(100);
		dmc_test_sts = (rd_reg(DMC_TEST_STS));
		printf("\n dmc_test_sts %08x\n", dmc_test_sts);
	} while (!(dmc_test_sts & 0xc0000000));

	wr_reg(DMC_TEST_CTRL, 0x00000000);

	if ((dmc_test_sts & 0x40000000))
		dmc_error = 1;
	else
		//can not deter write trigger ,or can not quickly recover dmc with phy? 2016_12_12
		if (dmc_test_sts & 0x40000001)
			dmc_error = 1;

	dmc_error = dmc_error + (rd_reg(DMC_TEST_ERR_CNT));
	dmc_test_sts = (rd_reg(DMC_TEST_STS));
	wr_reg(DMC_TEST_STS, dmc_test_sts);
	//must write sts value to clear watchdog and done flag

if (dmc_error) {
	for (unsigned int counter1 = 0; counter1 < (DMC_TEST_RDRSP_ADDR + 4 - DMC_TEST_STA);) {
		printf("\n counter %08x %08x", counter1, (rd_reg(DMC_TEST_STA + (counter1))));
		counter1 = counter1 + 4;
	}
		//clear read buffer dmc test reset
		wr_reg(DMC_SOFT_RST, (rd_reg(DMC_SOFT_RST)) & (~((1 << 29) | (1 << 24))));
		udelay(1);
		wr_reg(DMC_SOFT_RST, (rd_reg(DMC_SOFT_RST)) | ((1 << 29)) | (1 << 24));
		udelay(1);
	}
	return dmc_error;
}

//unsigned int apb_sec_ctrl = 0;
//#define DDR_APB_SEC_CTRL                           ((0x00f0  << 2) + 0xff639000)
#endif

//#define DMC_DRAM_ASR_CTRL ((0x008d  << 2) + 0xff638400)//for example
void dram_suspend_asr(void)
{
	g_nFlagASR = rd_reg(DMC_DRAM_ASR_CTRL);
	wr_reg(DMC_DRAM_ASR_CTRL, P1_ASR_CFG);
}

void dram_resume_asr(void)
{
	wr_reg(DMC_DRAM_ASR_CTRL, g_nFlagASR);
}

#define AML_DDR_CHANNEL_ALL_IDLE   (0x0fffffff)

void vDDR_suspend(uint32_t st_f)
{
	#ifdef ENABLE_DMC_DDR_TEST
	unsigned int ddr_bist_test_error = 0;

	ddr_bist_test_error = dmc_ddr_test(TEST_START_ADDRESS, 1, 0, 0, TEST_END_ADDRESS, 1, 0);
	ddr_bist_test_error = dmc_ddr_test(TEST_START_ADDRESS, 0, 1, 1, TEST_END_ADDRESS, 1, 0);
	if (ddr_bist_test_error) {
		ddr_bist_test_error =
		dmc_ddr_test(TEST_START_ADDRESS, 0, 1, 1, TEST_END_ADDRESS, 1, 0) +
			ddr_bist_test_error;
		ddr_bist_test_error =
		dmc_ddr_test(TEST_START_ADDRESS, 0, 1, 1, TEST_END_ADDRESS, 1, 0) +
			ddr_bist_test_error;
	}
	printf("suspend dmc full test result = %d\n", ddr_bist_test_error);
	#endif
	//printf("aml log : DDR suspend...dummy\n");
	//return;

	(void)st_f;
	//unsigned int time_start, time_end;
	printf("Enter ddr suspend\n");

	g_nAPDBack = rd_reg(DMC_DRAM_APD_CTRL);
	wr_reg(DMC_DRAM_APD_CTRL, 0);
	g_nASRBack = rd_reg(DMC_DRAM_ASR_CTRL);
	wr_reg(DMC_DRAM_ASR_CTRL, 0);

	while (AML_DDR_CHANNEL_ALL_IDLE != rd_reg(DMC_CHAN_STS)) {
		printf("DMC_CHAN_STS: 0x%x\n", rd_reg(DMC_CHAN_STS));
#if BL30_SUSPEND_DEBUG_EN
/* ddr suspend debug : print vio reg and clear */
	dmc_status_print_clear();
#endif
		vTaskDelay(pdMS_TO_TICKS(100000));
	}

#if BL30_SUSPEND_DEBUG_EN
/* ddr suspend debug : print vio before REQ_CTRL disabled*/
	dmc_status_disable_print();
#endif

	/*backup and clear DMC req*/
	g_nDMCReqBack = rd_reg(DMC_REQ_CTRL);
	wr_reg(DMC_REQ_CTRL, 0); //bit0: A53.
	vTaskDelay(pdMS_TO_TICKS(1));

	/* suspend flow */
	/*PCTL to selfrefresh*/
	wr_reg(DMC_DRAM_SCFG, 2);
	udelay(2);

	//DMC_DRAM_STAT=3:DRAM_SLEEP;
	while (((rd_reg(DMC_DRAM_STAT)) & 0xf0) != 0x30) {
		//printf("DMC_DRAM_STAT22-ch0: 0x%x\n", rd_reg(DMC_DRAM_STAT));
		udelay(1);
	}

	udelay(2);
	g_ndfinitcfg_value = rd_reg(DMC_DRAM_DFIINITCFG);
	//g_ndfinitcfg_value = ((2 << 6) | (0 << 1) | (0 << 8) | (2 << 14) | (1 << 16) | (0 << 18));
	wr_reg(DMC_DRAM_DFIINITCFG, 0);
	wr_reg(DMC_DRAM_DFIINITCFG,
	(1 | (0 << 6) | (1 << 8) | (0 << 14) | (0 << 16) | (1 << 18)));
	mdelay(1);

	wait_clr(DMC_DRAM_DFIINITCFG, 31);
	mdelay(1);

	wr_reg((AML_PHY_BASE_ADD + 0x8000), (rd_reg(AML_PHY_BASE_ADD + 0x8000) &
		(~(0x1 << 2))));//turn off ddr0 odtp

	wr_reg((AML_PHY_BASE_ADD + 0x8004), (rd_reg(AML_PHY_BASE_ADD + 0x8004) &
		(~(0x1 << 2))));//turn off ddr0 odtn

	wr_reg((AML_PHY_BASE_ADD + 0x0150), (rd_reg(AML_PHY_BASE_ADD + 0x0150) &
		(~(0x1 << 16))));//disable phy p_ck_start_phase

	wr_reg((AML_PHY_BASE_ADD + 0xe024), 1);
	wr_reg((AML_PHY_BASE_ADD + 0xe044), 2);//turn off deskew pll

	wr_reg((AML_PHY_BASE_ADD + 0xe020), (rd_reg(AML_PHY_BASE_ADD + 0xe020) &
		(~(0x7 << 0))));//disable p_ck and dfi clk

	vco_ddr0 = rd_reg(AML_PHY_BASE_ADD + 0xe000);//save vco

	//force PLL reset,AM_DDR0_PLL_CNTL_OFFSET0=0xe000
	//disable master pll //bit 28 enable bit 29 reset
	wr_reg((AML_PHY_BASE_ADD + 0xe000), (vco_ddr0 | (0x1 << 29)));
	wr_reg((AML_PHY_BASE_ADD + 0xe000), (vco_ddr0 & (~(3 << 28))) | (0 << 28));
	//printf("oytest1\n");
	/* print time consumption */
	//time_end = rd_reg(P_ISA_TIMERE);
	//printf("ddr suspend time: %dus\n", time_end - time_start);
	printf("\nddr suspend is done\n");
	//ddr_suspend_resume_test((1024<<20), 100, 3, 3, 0, 0);
	//ddr_suspend_resume_test((80<<20), 10000000, 0, 3, 0, 0);
}

static unsigned int pll_lock(unsigned int ddr_channel)
{
	(void)ddr_channel;
	unsigned int lock_cnt_ch0 = 50000;
	unsigned int phy_base_add_temp;
//	if (ddr_channel == 1)
		phy_base_add_temp = AML_PHY_BASE_ADD;
//	else
//		phy_base_add_temp = 0xfc000000;

	wr_reg((phy_base_add_temp + 0xe000), (vco_ddr0 & (~(3 << 28))) | (0 << 28));
	//mdelay(2);
	wr_reg((phy_base_add_temp + 0xe000), (vco_ddr0 & (~(3 << 28))) | (1 << 28));
	wr_reg((phy_base_add_temp + 0xe00c), rd_reg(phy_base_add_temp + 0xe00c) &
		(~(0x1 << 28)));  //reset pll lock;
	//mdelay(2);//pll lock need 10us
	udelay(30);
	wr_reg((phy_base_add_temp + 0xe000), (vco_ddr0 & (~(3 << 28))) | (3 << 28));
	//mdelay(2);//check lock
	wr_reg((phy_base_add_temp + 0xe020), 0xb0300007);

	dramfreq_input = 1176;
	//enable dfi clk to deskew pll ,pclk dfi clk gate
	wr_reg((phy_base_add_temp + 0xe044), 0x2);//reset deskew pll
	//mdelay(1);
	wr_reg((phy_base_add_temp + 0xe048), 0x481dd03c);

	if (dramfreq_input < 900)
		wr_reg((phy_base_add_temp + 0xe04c), 0x009f824a);
		//<1.8 0x009f824a >1.8 0x009fc24a
	else
		wr_reg((phy_base_add_temp + 0xe04c), 0x009fc24a);
		//<1.8 0x009f824a >1.8 0x009fc24a

	wr_reg((phy_base_add_temp + 0xe044), 0x6);
	//mdelay(1);
	wr_reg((phy_base_add_temp + 0xe044), 0x4);
	//mdelay(1);
	wr_reg((phy_base_add_temp + 0xe044), 0xd);
	//bit3 deskew pll pclk to dll  enable
	//mdelay(1);

	//poll_reg_phy(phy_base_add, 0x0000e044, 0, 0x80000000, 0x80000000);
	do {
		udelay(30);//delay time need debug,10us OK,50000*10us=500ms;
	} while (((rd_reg(phy_base_add_temp + 0xe044) &
		(1 << 31)) != (uint32_t)(1 << 31)) && (lock_cnt_ch0--));

	if (lock_cnt_ch0 == 0)
		return lock_cnt_ch0;

	//mdelay(1);
	return lock_cnt_ch0;
}

void vDDR_resume(uint32_t st_f)
{
	//unsigned int time_start, time_end;
	unsigned int ret = 0;
	uint32_t last_time;
	(void)st_f;

	printf("Enter ddr resume\n");
	//mdelay(100);//20250326 zhiguang.ouyang.wait 100ms for power ready.
	last_time = timere_read();

//return;

//time_start = rd_reg(P_ISA_TIMERE);
/* resume flow */
//	ret = pll_lock();
	if (!pll_lock(0)) {
		printf("ddr pll lock r1\n");
		//wr_reg(AM_DDR_PLL_CNTL3, rd_reg(AM_DDR_PLL_CNTL3) | (1 << 31));
		ret = pll_lock(0);
		if (!ret) {
			printf("ddr pll lock r2\n");
			//wr_reg(AM_DDR_PLL_CNTL6, 0x55540000);
			ret = pll_lock(0);
			if (!ret) {
				printf("ddr pll lock r2\n");
				while (1)
					;
			}
		}
	}
	wr_reg((AML_PHY_BASE_ADD + 0xe024), 0x53);
	//mdelay(1);

	//enalbe all pclk dfi ctrl clk
	//recovery p_ck_start_phase
	wr_reg((AML_PHY_BASE_ADD + 0x0150), rd_reg(AML_PHY_BASE_ADD + 0x0150) &
		(~(0x1 << 16)));
	wr_reg((AML_PHY_BASE_ADD + 0x0150), rd_reg(AML_PHY_BASE_ADD + 0x0150) |
		(0x1 << 16));
	//mdelay(1);
	//recovery odtp zq
	wr_reg((AML_PHY_BASE_ADD + 0x8000), rd_reg(AML_PHY_BASE_ADD + 0x8000) |
		(0x1 << 2));
	//recovery odtn zq
	wr_reg((AML_PHY_BASE_ADD + 0x8004), rd_reg(AML_PHY_BASE_ADD + 0x8004) |
		(0x1 << 2));
	//mdelay(1);
	//printf("start lp2 exit init start\n");
	wr_reg(DMC_DRAM_DFIINITCFG,
	((0 << 6) | (1 << 8) | (0 << 14) | (0 << 16) | (1 << 18)));
	printf("start lp2 exit init start...\n");
	//mdelay(1);
	/*wait for DFI init done*/
	wait_set(DMC_DRAM_DFIINITCFG, 31);
	//mdelay(1);
	/*PCTL to access mode*/
	wr_reg(DMC_DRAM_SCFG, 4);
	udelay(1);
	//mdelay(3);
	//DMC_DRAM_STAT=1:cfg state;=0x2:self refresh state;=0x4:DRAM_ACCESS,normal working state;
	while ((((rd_reg(DMC_DRAM_STAT)) & 0x4) != 4)) {
		printf("DMC_DRAM_STAT: 0x%x\n", rd_reg(DMC_DRAM_STAT));
		//mdelay(1);
	}

#if BL30_SUSPEND_DEBUG_EN
/* ddr suspend debug : print vio reg and channel status before resume */
	show_dmc_port_status();
#endif

	#ifdef ENABLE_DMC_DDR_TEST
	unsigned int ddr_bist_test_error = 0;
	//ddr_bist_test_error = dmc_ddr_test(TEST_START_ADDRESS, 1, 0, 0, TEST_END_ADDRESS, 1, 0);
	ddr_bist_test_error = dmc_ddr_test(TEST_START_ADDRESS, 0, 1, 1, TEST_END_ADDRESS, 1, 0);
	if (ddr_bist_test_error) {
		ddr_bist_test_error =
		dmc_ddr_test(TEST_START_ADDRESS, 0, 1, 1, TEST_END_ADDRESS, 1, 0) +
			ddr_bist_test_error;
		ddr_bist_test_error =
		dmc_ddr_test(TEST_START_ADDRESS, 0, 1, 1, TEST_END_ADDRESS, 1, 0) +
			ddr_bist_test_error;
	}
	printf("resume dmc full test result = %d\n", ddr_bist_test_error);
	#endif

	wr_reg(DMC_REQ_CTRL, g_nDMCReqBack);

	wr_reg(DMC_DRAM_APD_CTRL, g_nAPDBack);

	wr_reg(DMC_DRAM_ASR_CTRL, g_nASRBack);

	printf("ddr resume done %d us\n", timere_read() - last_time);
	//printf("DMC_DRAM_STAT: 0x%x\n", rd_reg(DMC_DRAM_STAT));
	//mdelay(4);//resume power not ready,must add 2ms;20250326 zhiguang.ouyang.
}

