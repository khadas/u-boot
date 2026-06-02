/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ao_ae.h"

static struct ao_isp_dev_t ao_isp_dev;
static TaskHandle_t aoisp;
static struct xI2cModule i2cmod;

static uint32_t spi_desc[8] = {
	0x8F000000,//cfg_start bit23=0(psramB) bit24-27=1 bit31=1
	0x30500000,//cfg_bus bit22= 1(rxb) bit23=0(rxB) bit21-20=1(2lane)
	0x00000000,//TX
	0x00000000,
	0xF3C00118,//RX will be replace
	0x00000000,
	SPI_RING_TO_DESC(SPI_RING_BUFFER_SIZE),//eg:0x00002805,
	AO_PSRAM_ADDR,//PSRAM addr
};

static struct sensor_param_t os04e10 = {
	.base = {
		.min_expos_line = 0x1,
		.max_expos_line = 0x21c,//0x220 will no irq
		.max_gain = 15*256,
		.expos_line = 0x140,
		.gain = 256,
	},
	.hsize = 512,
	.vsize = 512,
};

static struct sensor_param_t *cur_sensor = &os04e10;

static int OS04E10_write_register_ao(uint16_t reg, uint8_t value);
static void ae_task_delete(void);

static void Wr_reg_bits(uintptr_t reg, uint32_t val, uint32_t start, uint32_t len)
{
	uint32_t mask = ((1UL << len) - 1UL) << start;
	uint32_t tmp = Rd(reg);

	tmp &= ~mask;
	tmp |= (val << start) & mask;

	Wr(reg, tmp);
}

static void ae_lut_dump(struct ae_stats_info *ae_stats)
{
	uint32_t val;

	if (!ae_stats)
		return;

	Wr(AO_ISP_AE_ADDR, 0);

	for (uint32_t i = 0; i < AE_LUT_SIZE; i++) {

		val = Rd(AO_ISP_AE_DATA);

		if (i == AE_LUT_FRM_CNT_IDX) {
			ae_stats->frm_cnt = val;
		} else if (i >= AE_LUT_HIST_IDX &&
				i < AE_LUT_HIST_IDX + AE_HISTOGRAM_SIZE) {
			ae_stats->hist[i - AE_LUT_HIST_IDX] = val;
		}
	}
}

#ifdef CONFIG_C5_TEST
static unsigned long long last_ts;
static void fps_check(void)
{
	unsigned long long now;
	unsigned long long diff;
	unsigned int fps_x100;

	now = timere_read_us();

	if (last_ts != 0) {

		diff = now - last_ts;

		fps_x100 = (1000000ULL * 100) / diff;

		printf("interval = %llu us\n", diff);
		printf("fps = %u.%02u\n",
		fps_x100 / 100,
				fps_x100 % 100);
	}

	last_ts = now;
}
#endif

static void aoisp_task(void *arg)
{
	(void)arg;
	struct ae_stats_info ae_stats;
	struct sensor_info sns_info;
	struct ae_res ae_out;
	struct ae_res last_ae_res = {0};
	unsigned short reg_val;

	uint32_t res;

	sns_info = cur_sensor->base;

	for (;;) {
		xSemaphoreTake(ao_isp_dev.isp_wait, portMAX_DELAY);

		res = Rd(AO_ISP_AE_CTRL_1);
		if (res & BIT(31))
			break;

		sns_info.expos_line = last_ae_res.expos_line;
		sns_info.gain = last_ae_res.gain;

		ae_lut_dump(&ae_stats);

		//printf("-frm_cnt = %d-\n", ae_stats.frm_cnt);

#ifdef CONFIG_C5_TEST
		for (uint32_t i = 0; i < AE_HISTOGRAM_SIZE; i++) {
			if (ae_stats.hist[i] != 0x00000000)
				printf("AE_HIST[%3d] = 0x%08x\n", i, ae_stats.hist[i]);
		}
#endif
		libae_process(&ae_stats, &sns_info, &ae_out);

		last_ae_res.expos_line = ae_out.expos_line;
		last_ae_res.gain = ae_out.gain;

		OS04E10_write_register_ao(0x1501, (ae_out.expos_line >> 8) & 0xFF);
		OS04E10_write_register_ao(0x1502, ae_out.expos_line & 0xFF);

		reg_val = (ae_out.gain & 0x3FFF) << 1;

		OS04E10_write_register_ao(0x1508, (reg_val >> 8) & 0xFF);
		OS04E10_write_register_ao(0x1509, reg_val & 0xFF);

	}
	AO_AE_deinit();

	ae_task_delete();
}

static int is_first_trigger = 1;
static void ao_isp_interrupt_handler(void)
{
	BaseType_t reschedule = pdFALSE;

	ao_isp_dev.irq_status = Rd(AO_ISP_AE_IRQ_STAT);
	Wr(AO_ISP_AE_IRQ_CTRL, 0x891);

	if (ao_isp_dev.irq_status & (1 << 0)) {
		Wr(AO_ISP_FRM_START_CTRL, 0x020d0004);
		Wr(AO_ISP_FRM_START_CTRL, 0x010d0004);
	}
	if (ao_isp_dev.irq_status & (1 << 4)) {
		if (is_first_trigger) {
			Wr_reg_bits(AO_ISP_FRM_START_CTRL, 1, 16, 2);
			Wr_reg_bits(AO_ISP_FRM_START_CTRL, 3, 18, 2);
			is_first_trigger = 0;
		}
	}

	if (ao_isp_dev.irq_status & 0x1) {
		xSemaphoreGiveFromISR(ao_isp_dev.isp_wait, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	}
}

static void ae_task_create(void)
{
	ao_isp_dev.isp_wait = xSemaphoreCreateCounting(1, 0);

	//Greater numbers indicate higher priority. max=6
	xTaskCreate(aoisp_task, "aoisp", configMINIMAL_STACK_SIZE, NULL,
					configMAX_PRIORITIES - 3, (TaskHandle_t *)&aoisp);
}

static void aoisp_irq_enable(void)
{
	ao_isp_dev.irq_status = 0;
	ao_isp_dev.irq = IRQ_NUM_AO_ISP;

	//Greater numbers indicate higher priority. max=15
	RegisterIrq(ao_isp_dev.irq, 14, ao_isp_interrupt_handler);
	EnableIrq(ao_isp_dev.irq);
}

static void aoisp_irq_disable(void)
{
	DisableIrq(ao_isp_dev.irq);
	UnRegisterIrq(ao_isp_dev.irq);
}

static void ae_task_delete(void)
{
	if (ao_isp_dev.isp_wait) {
		vSemaphoreDelete(ao_isp_dev.isp_wait);
		ao_isp_dev.isp_wait = NULL;
	}

	aoisp = NULL;
	vTaskDelete(NULL);
}

static void cfg_aoisp(int aoisp_en, int hsize, int vsize)
{
	int blk_ae_hstep = ((hsize/4) + 1)*2;
	int blk_ae_vstep = vsize;
	int ae_blk_hnum = 2;
	int ae_blk_vnum = 1;
	int BASE_ADDR = 0x4e0000;

	if (aoisp_en) {
		Wr_reg_bits(AO_ISP_UNPACK_CTRL, 1, 1, 1);//reg_unpack_enable
		Wr_reg_bits(AO_ISP_TOP_CTRL, 1, 0, 1);//reg_ae_en
		Wr_reg_bits(AO_ISP_TOP_FRM_SIZE, hsize, 16, 16);
		Wr_reg_bits(AO_ISP_TOP_FRM_SIZE, vsize, 0, 16);
		Wr_reg_bits(AO_ISP_AE_IRQ_CTRL, 1, 0, 1);//reg_ae_wrap_irq_en
		Wr_reg_bits(AO_ISP_AE_IRQ_CTRL, 1, 4, 1);
		Wr_reg_bits(AO_ISP_TOP_CTRL, 1, 1, 1);

		Wr_reg_bits(ISP_AE_BLK_SIZE + BASE_ADDR, blk_ae_hstep, 16, 10);//blk_hstep
		Wr_reg_bits(ISP_AE_BLK_SIZE + BASE_ADDR, blk_ae_vstep, 0, 10);//blk_vstep
		Wr_reg_bits(ISP_AE_HV_BLKNUM + BASE_ADDR, ae_blk_hnum, 16, 6);//blk_hnum
		Wr_reg_bits(ISP_AE_HV_BLKNUM + BASE_ADDR, ae_blk_vnum, 0, 6);//blk_vnum
		Wr_reg_bits(ISP_AE_CTRL + BASE_ADDR, 0, 7, 1);//reg_ae_input_2ln
	}

	Wr(ISP_AE_BLK_WT_ADDR + BASE_ADDR, 0);
	for (int i = 0; i < 31; i++)
		Wr(ISP_AE_BLK_WT_DATA + BASE_ADDR, 286331153);
}

static void aoisp_disable(void)
{
	Wr_reg_bits(AO_ISP_UNPACK_CTRL, 0, 1, 1);
	Wr_reg_bits(AO_ISP_TOP_CTRL, 0, 0, 1);
	Wr_reg_bits(AO_ISP_AE_IRQ_CTRL, 0, 0, 1);
}

static void cfg_aospi(void)
{
	uint32_t SPI_DESC_BASE_REG;

	SPI_DESC_BASE_REG = (uint32_t)&spi_desc[0];
	spi_desc[4] = SPI_DESC_BASE_REG + 0x18;

	/* wait AO SPI internal FSM stable */
	udelay(200);

	Rd(AO_LV_SPI_CFG_READY);

	Wr(AO_LV_SPI_CFG_SPI, 0x2);

	Wr(AO_LV_SPI_FRM_END_REG, FRAME_END);

	//The ring_cnt_reg should set same as descriptor byte_length
	Wr(AO_LV_SPI_RING_CNT, SPI_RING_BUFFER_SIZE);

	Wr(AO_LV_SPI_DESC_LIST0, SPI_DESC_BASE_REG);

	Wr(AO_LV_SPI_DESC_LIST1, 0x80000000);
}

static void aospi_disable(void)
{
	Wr_reg_bits(AO_LV_SPI_CFG_START, 0, 31, 1);
	Wr_reg_bits(AO_LV_SPI_CFG_READY, 1, 0, 1);
}

static void set_i2c_pinmux(void)
{
	//gpio ao0/ao1
	unsigned int regval = readl(0xffa04000);

	regval &= 0xffffff00;
	regval |= 0x11;
	writel(regval, 0xffa04000);
}

static void vI2CMasterInit(void)
{
	/*init i2c master*/
	set_i2c_pinmux();

	i2cmod.I2C_Module_id = 0;
	i2cmod.I2C_Mode = I2C_MODE_MASTER;
	xI2cPortInit(&i2cmod);
	/* set i2c speed,400kHZ*/
	xI2cSetBusSpeed(400000, i2cmod.I2C_Module_id);
}

static int OS04E10_read_register_normal(uint16_t reg)
{
	uint8_t data;
	int ret;

	ret = xI2cMesonRead16(&i2cmod, OS04E10_NORMAL_I2C_ADDR, reg, &data, 1);
	if (ret < 0) {
		printf("normal read reg 0x%04x failed\n", reg);
		return ret;
	}

	return data;
}

static int OS04E10_write_register_normal(uint16_t reg, uint8_t value)
{
	return xI2cMesonWrite16(&i2cmod, OS04E10_NORMAL_I2C_ADDR, reg, &value, 1);
}

static int OS04E10_read_register_ao(uint16_t reg)
{
	uint8_t data;
	int ret;

	ret = xI2cMesonRead16(&i2cmod, OS04E10_AO_I2C_ADDR, reg, &data, 1);
	if (ret < 0) {
		printf("ao read reg 0x%04x failed\n", reg);
		return ret;
	}

	return data;
}

static int OS04E10_write_register_ao(uint16_t reg, uint8_t value)
{
	return xI2cMesonWrite16(&i2cmod, OS04E10_AO_I2C_ADDR, reg, &value, 1);
}

static void OS04E10_get_id(void)
{
	int id = 0, val = 0;

	val = OS04E10_read_register_normal(0x300a);
		id |= (val << 16);
	val = OS04E10_read_register_normal(0x300b);
		id |= (val << 8);
	val = OS04E10_read_register_normal(0x300c);
		id |= val;

	if (id != SENSOR_CHIP_ID) {
		printf("OS04E10 id: 0x%x is wrong,please check\n", id);
		return;
	}

	printf("OS04E10 id: 0x%x\n", id);
}

static void OS04E10_exit_ao_mode(void)
{
	OS04E10_write_register_ao(0x1003, 0x01);
}

#ifdef CONFIG_C5_TEST
static void OS04E10_512x512_sdr_1lane_spi_7fps_8bit_36Mhz(void);
#endif
static void OS04E10_512x512_sdr_2lane_spi_7fps_8bit_9Mhz(void);

static void media_clock_init(void)
{
	Wr(0xfe008330, 0x000000C6);
	Wr(0xfe008334, 0x422000);
	Wr(0xfe008338, 0x60000100);

	//Wr(0xfe00833c, 0x13001300);//mclk0 = 24M, mclk1 = 24M
	Wr(0xfe00833c, 0x12001300);//mclk0 = 24M, mclk1 = disable

	Wr(0xfe008340, 0xD616D616);
	//Wr(0xfe008330, 0x100000C6); //37 125Mhz need enable mclk_pll
	//Wr(0xfe008330, 0x300000C6); //24Mhz not need
	//Wr(0xfe008330, 0x700000C6);
}

static void sensor_reset_pin_set(void)
{
	xPinmuxSet(GPIOAO_8, PIN_FUNC0); //Set the pin function to GPIO
	xGpioSetDir(GPIOAO_8, GPIO_DIR_OUT);//Set the direction to output
	xGpioSetValue(GPIOAO_8, GPIO_LEVEL_HIGH);//Set output to high

	xPinmuxSet(GPIOAO_18, PIN_FUNC0);
	xGpioSetDir(GPIOAO_18, GPIO_DIR_OUT);
	xGpioSetValue(GPIOAO_18, GPIO_LEVEL_LOW);
}

void AO_AE_init(void)
{
	int val;

	psram_drv_init();

	Wr_reg_bits(AO_ISP_AE_CTRL_1, 0, 31, 1);
	Wr(RTCCTRL_AO_SPIRX_EN, (Rd(RTCCTRL_AO_SPIRX_EN) & ~(0xff << 0)) | (0xff << 0));
	//Wr_reg_bits(AO_CLKCTRL_OSCIN_CTRL, 1, 0, 2); //ao_clk=24M for test

	vI2CMasterInit();
	media_clock_init();
	sensor_reset_pin_set();

	OS04E10_get_id();

	ae_task_create();

	aoisp_irq_enable();

#ifdef CONFIG_C5_TEST
	Wr_reg_bits(AO_ISP_AE_CTRL_1, 1, 11, 1);//pattern 1280*720 data=5
#endif

	cfg_aoisp(1, cur_sensor->hsize, cur_sensor->vsize);

	//OS04E10_512x512_sdr_1lane_spi_7fps_8bit_36Mhz();
	OS04E10_512x512_sdr_2lane_spi_7fps_8bit_9Mhz();

	val = OS04E10_read_register_ao(0x2a08);
	if (val & 0x01)
		printf("0x2a08 ok\n");

	mdelay(1);
	cfg_aospi();
}

void AO_AE_deinit(void)
{
	aoisp_irq_disable();
	aoisp_disable();
	aospi_disable();
	OS04E10_exit_ao_mode();
}

#ifdef CONFIG_C5_TEST
static void OS04E10_512x512_sdr_1lane_spi_5fps_8bit_13_5Mhz(void)
{
	int val = 0;

	val = OS04E10_read_register_normal(0x0100);
	if (val == 0x01)
		OS04E10_write_register_normal(0x0100, 0x00);

	OS04E10_write_register_ao(0x1003, 0x01);
	OS04E10_write_register_ao(0x13ff, 0x00);
	OS04E10_write_register_ao(0x1308, 0xe0);
	OS04E10_write_register_ao(0x1899, 0xd3);
	OS04E10_write_register_ao(0x18c0, 0x00);
	OS04E10_write_register_ao(0x18c1, 0x01);
	OS04E10_write_register_ao(0x181e, 0xe6);
	OS04E10_write_register_ao(0x181f, 0x50);
	OS04E10_write_register_ao(0x2a00, 0x08);
	OS04E10_write_register_ao(0x2b01, 0x04);
	OS04E10_write_register_ao(0x2b02, 0x00);
	OS04E10_write_register_ao(0x1a0c, 0x0f);
	OS04E10_write_register_ao(0x1a0d, 0x48);
	OS04E10_write_register_ao(0x165c, 0x10);
	OS04E10_write_register_ao(0x124e, 0x04);
	OS04E10_write_register_ao(0x1649, 0x04);
	OS04E10_write_register_ao(0x1653, 0x86);
	OS04E10_write_register_ao(0x1001, 0x02);
	OS04E10_write_register_ao(0x1501, 0x00);
	OS04E10_write_register_ao(0x1502, 0x10);
	OS04E10_write_register_ao(0x1503, 0xa8);
	OS04E10_write_register_ao(0x1504, 0x0c);
	OS04E10_write_register_ao(0x1506, 0x00);
	OS04E10_write_register_ao(0x1602, 0xcc);
	OS04E10_write_register_ao(0x1603, 0x88);
	OS04E10_write_register_ao(0x1609, 0x05);
	OS04E10_write_register_ao(0x160a, 0x00);
	OS04E10_write_register_ao(0x160c, 0x91);
	OS04E10_write_register_ao(0x160e, 0x20);
	OS04E10_write_register_ao(0x1614, 0x47);
	OS04E10_write_register_ao(0x1615, 0x46);
	OS04E10_write_register_ao(0x1616, 0x34);
	OS04E10_write_register_ao(0x1617, 0x98);
	OS04E10_write_register_ao(0x1647, 0xa7);
	OS04E10_write_register_ao(0x1648, 0x02);
	OS04E10_write_register_ao(0x165c, 0x10);
	OS04E10_write_register_ao(0x165e, 0x0f);
	OS04E10_write_register_ao(0x1670, 0x08);
	OS04E10_write_register_ao(0x1671, 0x08);
	OS04E10_write_register_ao(0x1672, 0x08);
	OS04E10_write_register_ao(0x1673, 0x08);
	OS04E10_write_register_ao(0x1674, 0x0d);
	OS04E10_write_register_ao(0x1675, 0x0d);
	OS04E10_write_register_ao(0x1676, 0x0d);
	OS04E10_write_register_ao(0x1677, 0x0d);
	OS04E10_write_register_ao(0x1678, 0x00);
	OS04E10_write_register_ao(0x1679, 0x08);
	OS04E10_write_register_ao(0x167a, 0x08);
	OS04E10_write_register_ao(0x167b, 0x08);
	OS04E10_write_register_ao(0x1801, 0xe5);
	OS04E10_write_register_ao(0x1802, 0x94);
	OS04E10_write_register_ao(0x180d, 0xf2);
	OS04E10_write_register_ao(0x180f, 0xcd);
	OS04E10_write_register_ao(0x1810, 0xd7);
	OS04E10_write_register_ao(0x1811, 0xea);
	OS04E10_write_register_ao(0x1818, 0xcf);
	OS04E10_write_register_ao(0x1819, 0xd4);
	OS04E10_write_register_ao(0x181a, 0xe8);
	OS04E10_write_register_ao(0x181c, 0xe8);
	OS04E10_write_register_ao(0x1848, 0xcd);
	OS04E10_write_register_ao(0x184a, 0xea);
	OS04E10_write_register_ao(0x184b, 0xd7);
	OS04E10_write_register_ao(0x184d, 0xcd);
	OS04E10_write_register_ao(0x184f, 0xcd);
	OS04E10_write_register_ao(0x1851, 0xcd);
	OS04E10_write_register_ao(0x1853, 0xcd);
	OS04E10_write_register_ao(0x1854, 0xd7);
	OS04E10_write_register_ao(0x1855, 0xe8);
	OS04E10_write_register_ao(0x1856, 0xd7);
	OS04E10_write_register_ao(0x1857, 0xe8);
	OS04E10_write_register_ao(0x1858, 0xd7);
	OS04E10_write_register_ao(0x1859, 0xe8);
	OS04E10_write_register_ao(0x185a, 0xd7);
	OS04E10_write_register_ao(0x185b, 0xe8);
	OS04E10_write_register_ao(0x185d, 0xcd);
	OS04E10_write_register_ao(0x185e, 0xd6);
	OS04E10_write_register_ao(0x185f, 0xe8);
	OS04E10_write_register_ao(0x1868, 0xcf);
	OS04E10_write_register_ao(0x1869, 0xe8);
	OS04E10_write_register_ao(0x186b, 0x72);
	OS04E10_write_register_ao(0x186d, 0x72);
	OS04E10_write_register_ao(0x1873, 0x76);
	OS04E10_write_register_ao(0x1875, 0x76);
	OS04E10_write_register_ao(0x187d, 0xe8);
	OS04E10_write_register_ao(0x187f, 0xcb);
	OS04E10_write_register_ao(0x1880, 0xe5);
	OS04E10_write_register_ao(0x1881, 0xe7);
	OS04E10_write_register_ao(0x1884, 0xcc);
	OS04E10_write_register_ao(0x1885, 0xda);
	OS04E10_write_register_ao(0x188c, 0xe0);
	OS04E10_write_register_ao(0x188d, 0xe3);
	OS04E10_write_register_ao(0x1898, 0xd2);
	OS04E10_write_register_ao(0x1899, 0xd3);
	OS04E10_write_register_ao(0x189c, 0xe9);
	OS04E10_write_register_ao(0x189d, 0xf2);
	OS04E10_write_register_ao(0x189e, 0xe9);
	OS04E10_write_register_ao(0x189f, 0xf2);
	OS04E10_write_register_ao(0x18a0, 0xe9);
	OS04E10_write_register_ao(0x18af, 0xeb);
	OS04E10_write_register_ao(0x18b1, 0xcb);
	OS04E10_write_register_ao(0x18b2, 0xe5);
	OS04E10_write_register_ao(0x18b3, 0xe7);
	OS04E10_write_register_ao(0x18b5, 0xeb);
	OS04E10_write_register_ao(0x18b6, 0xeb);
	OS04E10_write_register_ao(0x18b9, 0xeb);
	OS04E10_write_register_ao(0x18bb, 0xcb);
	OS04E10_write_register_ao(0x18be, 0xe8);
	OS04E10_write_register_ao(0x18c0, 0xf2);
	OS04E10_write_register_ao(0x18c4, 0xf1);
	OS04E10_write_register_ao(0x18c5, 0xf2);
	OS04E10_write_register_ao(0x1a00, 0x00);
	OS04E10_write_register_ao(0x1a01, 0x00);
	OS04E10_write_register_ao(0x1a02, 0x00);
	OS04E10_write_register_ao(0x1a03, 0x00);
	OS04E10_write_register_ao(0x1a04, 0x08);
	OS04E10_write_register_ao(0x1a05, 0x0f);
	OS04E10_write_register_ao(0x1a06, 0x08);
	OS04E10_write_register_ao(0x1a07, 0x0f);
	OS04E10_write_register_ao(0x1a08, 0x02);
	OS04E10_write_register_ao(0x1a09, 0x00);
	OS04E10_write_register_ao(0x1a0a, 0x02);
	OS04E10_write_register_ao(0x1a0b, 0x00);
	OS04E10_write_register_ao(0x1a0c, 0x0f);
	OS04E10_write_register_ao(0x1a0d, 0x48);
	OS04E10_write_register_ao(0x1a0e, 0x02);
	OS04E10_write_register_ao(0x1a0f, 0x28);
	OS04E10_write_register_ao(0x1a10, 0x00);
	OS04E10_write_register_ao(0x1a11, 0x01);
	OS04E10_write_register_ao(0x1a12, 0x00);
	OS04E10_write_register_ao(0x1a13, 0x02);
	OS04E10_write_register_ao(0x1a14, 0x07);
	OS04E10_write_register_ao(0x1a15, 0x01);
	OS04E10_write_register_ao(0x1a16, 0x07);
	OS04E10_write_register_ao(0x1a17, 0x01);
	OS04E10_write_register_ao(0x1a20, 0xaa);
	OS04E10_write_register_ao(0x1a21, 0x65);
	OS04E10_write_register_ao(0x1a34, 0x00);
	OS04E10_write_register_ao(0x1c00, 0x07);
	OS04E10_write_register_ao(0x210d, 0x94);
	OS04E10_write_register_ao(0x2601, 0x9e);
	OS04E10_write_register_ao(0x2603, 0x00);
	OS04E10_write_register_ao(0x260f, 0x24);
	OS04E10_write_register_ao(0x2611, 0x0a);
	OS04E10_write_register_ao(0x2612, 0x04);
	OS04E10_write_register_ao(0x2700, 0x4a);
	OS04E10_write_register_ao(0x2800, 0x08);
	OS04E10_write_register_ao(0x2801, 0x0e);
	OS04E10_write_register_ao(0x2d0d, 0x01);
	OS04E10_write_register_ao(0x1615, 0x46);
	OS04E10_write_register_ao(0x1659, 0x14);
	OS04E10_write_register_ao(0x1200, 0x02);
	OS04E10_write_register_ao(0x2b01, 0x14);//spi mode0 & clk gate
	OS04E10_write_register_ao(0x1000, 0x01);
	printf("1 lane 5fps init\n");
}
#endif

#ifdef CONFIG_C5_TEST
static void OS04E10_512x512_sdr_1lane_spi_7fps_8bit_36Mhz(void)
{
	int val = 0;

	val = OS04E10_read_register_normal(0x0100);
	if (val == 0x01)
		OS04E10_write_register_normal(0x0100, 0x00);

	OS04E10_write_register_ao(0x1003, 0x01);
	OS04E10_write_register_ao(0x13ff, 0x00);
	OS04E10_write_register_ao(0x1308, 0xe0);
	OS04E10_write_register_ao(0x1899, 0xd3);
	OS04E10_write_register_ao(0x18c0, 0x00);
	OS04E10_write_register_ao(0x18c1, 0x01);
	OS04E10_write_register_ao(0x181e, 0xe6);
	OS04E10_write_register_ao(0x181f, 0x50);
	OS04E10_write_register_ao(0x2a00, 0x04);
	OS04E10_write_register_ao(0x2b01, 0x04);
	OS04E10_write_register_ao(0x2b02, 0x00);
	OS04E10_write_register_ao(0x1a0c, 0x0f);
	OS04E10_write_register_ao(0x1a0d, 0x48);
	OS04E10_write_register_ao(0x165c, 0x10);
	OS04E10_write_register_ao(0x124e, 0x04);
	OS04E10_write_register_ao(0x1649, 0x04);
	OS04E10_write_register_ao(0x1653, 0x86);
	OS04E10_write_register_ao(0x1001, 0x02);
	OS04E10_write_register_ao(0x1501, 0x00);
	OS04E10_write_register_ao(0x1502, 0x10);
	OS04E10_write_register_ao(0x1503, 0xa8);
	OS04E10_write_register_ao(0x1504, 0x0c);
	OS04E10_write_register_ao(0x1506, 0x00);
	OS04E10_write_register_ao(0x1602, 0xcc);
	OS04E10_write_register_ao(0x1603, 0x88);
	OS04E10_write_register_ao(0x1609, 0x05);
	OS04E10_write_register_ao(0x160a, 0x00);
	OS04E10_write_register_ao(0x160c, 0x91);
	OS04E10_write_register_ao(0x160e, 0x20);
	OS04E10_write_register_ao(0x1614, 0x47);
	OS04E10_write_register_ao(0x1615, 0x46);
	OS04E10_write_register_ao(0x1616, 0x34);
	OS04E10_write_register_ao(0x1617, 0x98);
	OS04E10_write_register_ao(0x1647, 0xa7);
	OS04E10_write_register_ao(0x1648, 0x02);
	OS04E10_write_register_ao(0x165c, 0x10);
	OS04E10_write_register_ao(0x165e, 0x0f);
	OS04E10_write_register_ao(0x1670, 0x08);
	OS04E10_write_register_ao(0x1671, 0x08);
	OS04E10_write_register_ao(0x1672, 0x08);
	OS04E10_write_register_ao(0x1673, 0x08);
	OS04E10_write_register_ao(0x1674, 0x0d);
	OS04E10_write_register_ao(0x1675, 0x0d);
	OS04E10_write_register_ao(0x1676, 0x0d);
	OS04E10_write_register_ao(0x1677, 0x0d);
	OS04E10_write_register_ao(0x1678, 0x00);
	OS04E10_write_register_ao(0x1679, 0x08);
	OS04E10_write_register_ao(0x167a, 0x08);
	OS04E10_write_register_ao(0x167b, 0x08);
	OS04E10_write_register_ao(0x1801, 0xe5);
	OS04E10_write_register_ao(0x1802, 0x94);
	OS04E10_write_register_ao(0x180d, 0xf2);
	OS04E10_write_register_ao(0x180f, 0xcd);
	OS04E10_write_register_ao(0x1810, 0xd7);
	OS04E10_write_register_ao(0x1811, 0xea);
	OS04E10_write_register_ao(0x1818, 0xcf);
	OS04E10_write_register_ao(0x1819, 0xd4);
	OS04E10_write_register_ao(0x181a, 0xe8);
	OS04E10_write_register_ao(0x181c, 0xe8);
	OS04E10_write_register_ao(0x1848, 0xcd);
	OS04E10_write_register_ao(0x184a, 0xea);
	OS04E10_write_register_ao(0x184b, 0xd7);
	OS04E10_write_register_ao(0x184d, 0xcd);
	OS04E10_write_register_ao(0x184f, 0xcd);
	OS04E10_write_register_ao(0x1851, 0xcd);
	OS04E10_write_register_ao(0x1853, 0xcd);
	OS04E10_write_register_ao(0x1854, 0xd7);
	OS04E10_write_register_ao(0x1855, 0xe8);
	OS04E10_write_register_ao(0x1856, 0xd7);
	OS04E10_write_register_ao(0x1857, 0xe8);
	OS04E10_write_register_ao(0x1858, 0xd7);
	OS04E10_write_register_ao(0x1859, 0xe8);
	OS04E10_write_register_ao(0x185a, 0xd7);
	OS04E10_write_register_ao(0x185b, 0xe8);
	OS04E10_write_register_ao(0x185d, 0xcd);
	OS04E10_write_register_ao(0x185e, 0xd6);
	OS04E10_write_register_ao(0x185f, 0xe8);
	OS04E10_write_register_ao(0x1868, 0xcf);
	OS04E10_write_register_ao(0x1869, 0xe8);
	OS04E10_write_register_ao(0x186b, 0x72);
	OS04E10_write_register_ao(0x186d, 0x72);
	OS04E10_write_register_ao(0x1873, 0x76);
	OS04E10_write_register_ao(0x1875, 0x76);
	OS04E10_write_register_ao(0x187d, 0xe8);
	OS04E10_write_register_ao(0x187f, 0xcb);
	OS04E10_write_register_ao(0x1880, 0xe5);
	OS04E10_write_register_ao(0x1881, 0xe7);
	OS04E10_write_register_ao(0x1884, 0xcc);
	OS04E10_write_register_ao(0x1885, 0xda);
	OS04E10_write_register_ao(0x188c, 0xe0);
	OS04E10_write_register_ao(0x188d, 0xe3);
	OS04E10_write_register_ao(0x1898, 0xd2);
	OS04E10_write_register_ao(0x1899, 0xd3);
	OS04E10_write_register_ao(0x189c, 0xe9);
	OS04E10_write_register_ao(0x189d, 0xf2);
	OS04E10_write_register_ao(0x189e, 0xe9);
	OS04E10_write_register_ao(0x189f, 0xf2);
	OS04E10_write_register_ao(0x18a0, 0xe9);
	OS04E10_write_register_ao(0x18af, 0xeb);
	OS04E10_write_register_ao(0x18b1, 0xcb);
	OS04E10_write_register_ao(0x18b2, 0xe5);
	OS04E10_write_register_ao(0x18b3, 0xe7);
	OS04E10_write_register_ao(0x18b5, 0xeb);
	OS04E10_write_register_ao(0x18b6, 0xeb);
	OS04E10_write_register_ao(0x18b9, 0xeb);
	OS04E10_write_register_ao(0x18bb, 0xcb);
	OS04E10_write_register_ao(0x18be, 0xe8);
	OS04E10_write_register_ao(0x18c0, 0xf2);
	OS04E10_write_register_ao(0x18c4, 0xf1);
	OS04E10_write_register_ao(0x18c5, 0xf2);
	OS04E10_write_register_ao(0x1a00, 0x00);
	OS04E10_write_register_ao(0x1a01, 0x00);
	OS04E10_write_register_ao(0x1a02, 0x00);
	OS04E10_write_register_ao(0x1a03, 0x00);
	OS04E10_write_register_ao(0x1a04, 0x08);
	OS04E10_write_register_ao(0x1a05, 0x0f);
	OS04E10_write_register_ao(0x1a06, 0x08);
	OS04E10_write_register_ao(0x1a07, 0x0f);
	OS04E10_write_register_ao(0x1a08, 0x02);
	OS04E10_write_register_ao(0x1a09, 0x00);
	OS04E10_write_register_ao(0x1a0a, 0x02);
	OS04E10_write_register_ao(0x1a0b, 0x00);
	OS04E10_write_register_ao(0x1a0c, 0x0a);
	OS04E10_write_register_ao(0x1a0d, 0xf8);
	OS04E10_write_register_ao(0x1a0e, 0x02);
	OS04E10_write_register_ao(0x1a0f, 0x28);
	OS04E10_write_register_ao(0x1a10, 0x00);
	OS04E10_write_register_ao(0x1a11, 0x01);
	OS04E10_write_register_ao(0x1a12, 0x00);
	OS04E10_write_register_ao(0x1a13, 0x02);
	OS04E10_write_register_ao(0x1a14, 0x07);
	OS04E10_write_register_ao(0x1a15, 0x01);
	OS04E10_write_register_ao(0x1a16, 0x07);
	OS04E10_write_register_ao(0x1a17, 0x01);
	OS04E10_write_register_ao(0x1a20, 0xaa);
	OS04E10_write_register_ao(0x1a21, 0x65);
	OS04E10_write_register_ao(0x1a34, 0x00);
	OS04E10_write_register_ao(0x1c00, 0x07);
	OS04E10_write_register_ao(0x210d, 0x94);
	OS04E10_write_register_ao(0x2601, 0x9e);
	OS04E10_write_register_ao(0x2603, 0x00);
	OS04E10_write_register_ao(0x260f, 0x24);
	OS04E10_write_register_ao(0x2611, 0x0a);
	OS04E10_write_register_ao(0x2612, 0x04);
	OS04E10_write_register_ao(0x2700, 0x4a);
	OS04E10_write_register_ao(0x2800, 0x08);
	OS04E10_write_register_ao(0x2801, 0x0e);
	OS04E10_write_register_ao(0x2d0d, 0x01);
	OS04E10_write_register_ao(0x1615, 0x46);
	OS04E10_write_register_ao(0x1659, 0x14);
	OS04E10_write_register_ao(0x1200, 0x02);
	OS04E10_write_register_ao(0x2b01, 0x14);//spi mode0 & clk gate
	OS04E10_write_register_ao(0x1000, 0x01);

	printf("1 lane 7fps init\n");
}
#endif

static void OS04E10_512x512_sdr_2lane_spi_7fps_8bit_9Mhz(void)
{
	int val = 0;

	val = OS04E10_read_register_normal(0x0100);
	if (val == 0x01)
		OS04E10_write_register_normal(0x0100, 0x00);

	OS04E10_write_register_ao(0x1003, 0x01);
	OS04E10_write_register_ao(0x13ff, 0x00);
	OS04E10_write_register_ao(0x1308, 0xe0);
	OS04E10_write_register_ao(0x1899, 0xd3);
	OS04E10_write_register_ao(0x18c0, 0x00);
	OS04E10_write_register_ao(0x18c1, 0x01);
	OS04E10_write_register_ao(0x181e, 0xe6);
	OS04E10_write_register_ao(0x181f, 0x50);
	OS04E10_write_register_ao(0x2a00, 0x0c);
	OS04E10_write_register_ao(0x1653, 0x86);
	OS04E10_write_register_ao(0x1001, 0x02);
	OS04E10_write_register_ao(0x1501, 0x00);//exp
	OS04E10_write_register_ao(0x1502, 0x10);//exp
	OS04E10_write_register_ao(0x1503, 0xa8);
	OS04E10_write_register_ao(0x1504, 0x0c);
	OS04E10_write_register_ao(0x1506, 0x00);
	OS04E10_write_register_ao(0x1602, 0xcc);
	OS04E10_write_register_ao(0x1603, 0x88);
	OS04E10_write_register_ao(0x1609, 0x05);
	OS04E10_write_register_ao(0x160a, 0x00);
	OS04E10_write_register_ao(0x160c, 0x91);
	OS04E10_write_register_ao(0x160e, 0x20);
	OS04E10_write_register_ao(0x1614, 0x47);
	OS04E10_write_register_ao(0x1615, 0x45);
	OS04E10_write_register_ao(0x1616, 0x34);
	OS04E10_write_register_ao(0x1617, 0x98);
	OS04E10_write_register_ao(0x1647, 0xa7);
	OS04E10_write_register_ao(0x1648, 0x02);
	OS04E10_write_register_ao(0x165c, 0x13);
	OS04E10_write_register_ao(0x165e, 0x0f);
	OS04E10_write_register_ao(0x1670, 0x08);
	OS04E10_write_register_ao(0x1671, 0x08);
	OS04E10_write_register_ao(0x1672, 0x08);
	OS04E10_write_register_ao(0x1673, 0x08);
	OS04E10_write_register_ao(0x1674, 0x0d);
	OS04E10_write_register_ao(0x1675, 0x0d);
	OS04E10_write_register_ao(0x1676, 0x0d);
	OS04E10_write_register_ao(0x1677, 0x0d);
	OS04E10_write_register_ao(0x1678, 0x00);
	OS04E10_write_register_ao(0x1679, 0x08);
	OS04E10_write_register_ao(0x167a, 0x08);
	OS04E10_write_register_ao(0x167b, 0x08);
	OS04E10_write_register_ao(0x1801, 0xe5);
	OS04E10_write_register_ao(0x1802, 0x94);
	OS04E10_write_register_ao(0x180d, 0xf2);
	OS04E10_write_register_ao(0x180f, 0xcd);
	OS04E10_write_register_ao(0x1810, 0xd7);
	OS04E10_write_register_ao(0x1811, 0xea);
	OS04E10_write_register_ao(0x1818, 0xcf);
	OS04E10_write_register_ao(0x1819, 0xd4);
	OS04E10_write_register_ao(0x181a, 0xe8);
	OS04E10_write_register_ao(0x181c, 0xe8);
	OS04E10_write_register_ao(0x1848, 0xcd);
	OS04E10_write_register_ao(0x184a, 0xea);
	OS04E10_write_register_ao(0x184b, 0xd7);
	OS04E10_write_register_ao(0x184d, 0xcd);
	OS04E10_write_register_ao(0x184f, 0xcd);
	OS04E10_write_register_ao(0x1851, 0xcd);
	OS04E10_write_register_ao(0x1853, 0xcd);
	OS04E10_write_register_ao(0x1854, 0xd7);
	OS04E10_write_register_ao(0x1855, 0xe8);
	OS04E10_write_register_ao(0x1856, 0xd7);
	OS04E10_write_register_ao(0x1857, 0xe8);
	OS04E10_write_register_ao(0x1858, 0xd7);
	OS04E10_write_register_ao(0x1859, 0xe8);
	OS04E10_write_register_ao(0x185a, 0xd7);
	OS04E10_write_register_ao(0x185b, 0xe8);
	OS04E10_write_register_ao(0x185d, 0xcd);
	OS04E10_write_register_ao(0x185e, 0xd6);
	OS04E10_write_register_ao(0x185f, 0xe8);
	OS04E10_write_register_ao(0x1868, 0xcf);
	OS04E10_write_register_ao(0x1869, 0xe8);
	OS04E10_write_register_ao(0x186b, 0x72);
	OS04E10_write_register_ao(0x186d, 0x72);
	OS04E10_write_register_ao(0x1873, 0x76);
	OS04E10_write_register_ao(0x1875, 0x76);
	OS04E10_write_register_ao(0x187d, 0xe8);
	OS04E10_write_register_ao(0x187f, 0xcb);
	OS04E10_write_register_ao(0x1880, 0xe5);
	OS04E10_write_register_ao(0x1881, 0xe7);
	OS04E10_write_register_ao(0x1884, 0xcc);
	OS04E10_write_register_ao(0x1885, 0xda);
	OS04E10_write_register_ao(0x188c, 0xe0);
	OS04E10_write_register_ao(0x188d, 0xe3);
	OS04E10_write_register_ao(0x1898, 0xd2);
	OS04E10_write_register_ao(0x1899, 0xd3);
	OS04E10_write_register_ao(0x189c, 0xe9);
	OS04E10_write_register_ao(0x189d, 0xf2);
	OS04E10_write_register_ao(0x189e, 0xe9);
	OS04E10_write_register_ao(0x189f, 0xf2);
	OS04E10_write_register_ao(0x18a0, 0xe9);
	OS04E10_write_register_ao(0x18af, 0xeb);
	OS04E10_write_register_ao(0x18b1, 0xcb);
	OS04E10_write_register_ao(0x18b2, 0xe5);
	OS04E10_write_register_ao(0x18b3, 0xe7);
	OS04E10_write_register_ao(0x18b5, 0xeb);
	OS04E10_write_register_ao(0x18b6, 0xeb);
	OS04E10_write_register_ao(0x18b9, 0xeb);
	OS04E10_write_register_ao(0x18bb, 0xcb);
	OS04E10_write_register_ao(0x18be, 0xe8);
	OS04E10_write_register_ao(0x18c0, 0xf2);
	OS04E10_write_register_ao(0x18c4, 0xf1);
	OS04E10_write_register_ao(0x18c5, 0xf2);
	OS04E10_write_register_ao(0x1a00, 0x00);
	OS04E10_write_register_ao(0x1a01, 0x00);
	OS04E10_write_register_ao(0x1a02, 0x00);
	OS04E10_write_register_ao(0x1a03, 0x00);
	OS04E10_write_register_ao(0x1a04, 0x08);
	OS04E10_write_register_ao(0x1a05, 0x0f);
	OS04E10_write_register_ao(0x1a06, 0x08);
	OS04E10_write_register_ao(0x1a07, 0x0f);
	OS04E10_write_register_ao(0x1a08, 0x02);
	OS04E10_write_register_ao(0x1a09, 0x00);
	OS04E10_write_register_ao(0x1a0a, 0x02);
	OS04E10_write_register_ao(0x1a0b, 0x00);
	OS04E10_write_register_ao(0x1a0c, 0x0a);
	OS04E10_write_register_ao(0x1a0d, 0xd8);
	OS04E10_write_register_ao(0x1a0e, 0x02);//VTS
	OS04E10_write_register_ao(0x1a0f, 0x28);//VTS = 0x228
	OS04E10_write_register_ao(0x1a10, 0x00);
	OS04E10_write_register_ao(0x1a11, 0x01);
	OS04E10_write_register_ao(0x1a12, 0x00);
	OS04E10_write_register_ao(0x1a13, 0x02);
	OS04E10_write_register_ao(0x1a14, 0x07);
	OS04E10_write_register_ao(0x1a15, 0x01);
	OS04E10_write_register_ao(0x1a16, 0x07);
	OS04E10_write_register_ao(0x1a17, 0x01);
	OS04E10_write_register_ao(0x1a20, 0xaa);
	OS04E10_write_register_ao(0x1a21, 0x65);
	OS04E10_write_register_ao(0x1a34, 0x00);
	OS04E10_write_register_ao(0x1c00, 0x07);
	OS04E10_write_register_ao(0x210d, 0x94);
	OS04E10_write_register_ao(0x2601, 0x9e);
	OS04E10_write_register_ao(0x2603, 0x00);
	OS04E10_write_register_ao(0x260f, 0x24);
	OS04E10_write_register_ao(0x2611, 0x0a);
	OS04E10_write_register_ao(0x2612, 0x04);
	OS04E10_write_register_ao(0x2700, 0x4a);
	OS04E10_write_register_ao(0x2800, 0x08);
	OS04E10_write_register_ao(0x2801, 0x0e);
	OS04E10_write_register_ao(0x2d0d, 0x01);
	OS04E10_write_register_ao(0x1615, 0x46);
	OS04E10_write_register_ao(0x1659, 0x14);
	OS04E10_write_register_ao(0x1200, 0x02);
	OS04E10_write_register_ao(0x2b01, 0x14);//spi mode0 & clk gate
	OS04E10_write_register_ao(0x1000, 0x01);
	printf("2 lane init\n");
}
