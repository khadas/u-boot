/*
 * Copyright (c) 2021-2024 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h"
#include "projdefs.h"
#include "portmacro.h"
#include "semphr.h"
#include "task.h"
#include "saradc.h"

#include <stdbool.h>
#include <unistd.h>
#include "n200_func.h"
#include "common.h"
#include "timer_source.h"

#define DRV_NAME_PREFIX				"SARADC: "

#define SARADC_MAX_FIFO_SIZE			16
#define SARADC_SOFT_AVG_NUM			8

#define SAR_CLK_DIV_MASK			GENMASK(7, 0)
#define SAR_CLK_DIV_SHIFT			(0)
#define SAR_CLK_GATE				BIT(8)
#define SAR_CLK_MUX_MASK			GENMASK(10, 9)

#define P_SARADC(x)				(SARADC_BASE + (x))

#define SARADC_REG0				0x00
#define SARADC_REG0_SAMPLING_STOP		BIT(14)
#define SARADC_REG0_ADC_EN			BIT(9)
#define SARADC_REG0_FIFO_CNT_IRQ_MASK		GENMASK(8, 4)
#define SARADC_REG0_FIFO_CNT_IRQ_SHIFT		(4)
#define SARADC_REG0_FIFO_IRQ_EN			BIT(3)
#define SARADC_REG0_SAMPLE_START		BIT(2)
#define SARADC_REG0_CONTINUOUS_EN		BIT(1)
#define SARADC_REG0_SAMPLING_ENABLE		BIT(0)

#define SARADC_REG1				0x04
#define SARADC_REG1_MAX_INDEX_MASK		GENMASK(26, 24)
#define SARADC_REG1_ENTRY_SHIFT(_chan)		((_chan) * 3)
#define SARADC_REG1_ENTRY_MASK(_chan)		(GENMASK(2, 0) << ((_chan) * 3))

#define SARADC_REG2				0x08
#define SARADC_REG2_AVG_MODE_SHIFT(_chan)	(16 + ((_chan) * 2))
#define SARADC_REG2_AVG_MODE_MASK(_chan)	(GENMASK(17, 16) << ((_chan) * 2))
#define SARADC_REG2_NUM_SAMPLES_SHIFT(_chan)	(0 + ((_chan) * 2))
#define SARADC_REG2_NUM_SAMPLES_MASK(_chan)	(GENMASK(1, 0) << ((_chan) * 2))

#define SARADC_REG3				0x0c
#define SARADC_REG4				0x10
#define SARADC_REG5				0x14
#define SARADC_REG6				0x18
#define SARADC_REG7				0x1c
#define SARADC_REG8				0x20
#define SARADC_REG9				0x24
#define SARADC_REG10				0x28

#define SARADC_REG11				0x2c
#define SARADC_REG11_CHANNEL7_AUX_CTRL_MASK	GENMASK(27, 25)
#define SARADC_REG11_CHANNEL7_AUX_CTRL_SHIFT	(25)

#define SARADC_REG12				0x30
#define SARADC_REG13				0x34
#define SARADC_REG14				0x38

#define SARADC_STATUS0				0x3c
#define SARADC_STATUS0_BUSY_MASK		GENMASK(14, 12)
#define SARADC_STATUS0_FIFO_COUNT_MASK		GENMASK(7, 3)

#define SARADC_STATUS1				0x40
#define SARADC_STATUS2				0x44

#define SARADC_STATUS3				0x48
#define SARADC_STATUS3_FIFO_RD_CHAN_ID_SHIFT	(20)
#define SARADC_STATUS3_FIFO_RD_CHAN_ID_MASK	GENMASK(22, 20)

#define SARADC_STATUS4				0x4c
#define SARADC_STATUS5				0x50
#define SARADC_STATUS6				0x54
#define SARADC_STATUS7				0x58
#define SARADC_STATUS8				0x5c
#define SARADC_STATUS9				0x60
#define SARADC_STATUS10				0x64
#define SARADC_STATUS11				0x68
#define SARADC_STATUS12				0x6c
#define SARADC_STATUS13				0x70
#define SARADC_STATUS14				0x74
#define SARADC_STATUS15				0x78
#define SARADC_RDY				0x80

#if defined(SARADC_INTERRUPT_NUM)
static void vAdcHandlerISR(void);
#endif

static uint32_t SaradcRegBackup[SARADC_REG_NUM] = { 0 };

const char *const ch7Vol[] = {
	"gnd", "vdd/4", "vdd/2", "vdd*3/4", "vdd",
};

static SemaphoreHandle_t adcSemaphoreMutex;
#if defined(SARADC_INTERRUPT_NUM)
static SemaphoreHandle_t adcSemaphoreBinary;
#endif

static int calibParamK;
static int calibParamB;
static bool calibValid;
static int32_t xAdcDoCalibration(void);

static void vBackupSaradcReg(void)
{
	uint8_t ucIndex;

	/* SARADC clock (digital) */
	SaradcRegBackup[0] = REG32(SAR_SYS_CLK_EN_BASE) & BIT(SAR_SYS_CLK_EN_BIT);
	/* Registers can only be operated after the clock is enabled */
	REG32(SAR_SYS_CLK_EN_BASE) |= BIT(SAR_SYS_CLK_EN_BIT);

	for (ucIndex = 0; ucIndex < (SARADC_REG_NUM - 2); ucIndex++) {
		SaradcRegBackup[ucIndex + 1] =
			REG32((unsigned long)P_SARADC(SARADC_REG0) + 0x04 * ucIndex);
	}

	/* saradc clock reg */
	SaradcRegBackup[SARADC_REG_NUM - 1] = REG32((unsigned long)SAR_CLK_BASE);
}

static void vRestoreSaradcReg(void)
{
	uint8_t ucIndex;

	for (ucIndex = 0; ucIndex < (SARADC_REG_NUM - 2); ucIndex++) {
		REG32((unsigned long)(P_SARADC(SARADC_REG0) + 0x04 * ucIndex)) =
			SaradcRegBackup[ucIndex + 1];
	}

	/* saradc clock reg */
	REG32((unsigned long)SAR_CLK_BASE) = SaradcRegBackup[SARADC_REG_NUM - 1];

	REG32(SAR_SYS_CLK_EN_BASE) &= ~BIT(SAR_SYS_CLK_EN_BIT);
	/* SARADC clock (digital) */
	REG32(SAR_SYS_CLK_EN_BASE) |= SaradcRegBackup[0];
}

void vAdcInit(void)
{
	vBackupSaradcReg();

	/* Filter control */
	REG32(P_SARADC(SARADC_REG7)) = SARADC_REG7_INIT;
	REG32(P_SARADC(SARADC_REG8)) = SARADC_REG8_INIT;

	/* Delay configure */
	REG32(P_SARADC(SARADC_REG3)) = SARADC_REG3_INIT;
	REG32(P_SARADC(SARADC_REG4)) = SARADC_REG4_INIT;

	/* Set aux and external vref */
	REG32(P_SARADC(SARADC_REG9)) = SARADC_REG9_INIT;
	REG32(P_SARADC(SARADC_REG10)) = SARADC_REG10_INIT;
	REG32(P_SARADC(SARADC_REG11)) = SARADC_REG11_INIT;

	/* Configure the averaging mode of the channels we use */
	REG32(P_SARADC(SARADC_REG2)) = (0x00000000);

	/* ADC is disabled by default */
	REG32(P_SARADC(SARADC_REG0)) = (0x00400000);

	/* Clock initialization: 3M=24M/(0x7 + 1) */
	REG32_UPDATE_BITS(SAR_CLK_BASE, SAR_CLK_DIV_MASK, 0x7 << SAR_CLK_DIV_SHIFT);

	/* Create mutex semaphore */
	if (!adcSemaphoreMutex) {
		adcSemaphoreMutex = xSemaphoreCreateMutex();
		configASSERT(adcSemaphoreMutex != NULL);
	}

#if defined(SARADC_INTERRUPT_NUM)
	/* Interrupt initialization */
	RegisterIrq(SARADC_INTERRUPT_NUM, 1, vAdcHandlerISR);
	EnableIrq(SARADC_INTERRUPT_NUM);

	/* Create binary semaphore */
	adcSemaphoreBinary = xSemaphoreCreateBinary();
	configASSERT(adcSemaphoreBinary != NULL);
#endif

	/* Get the parameters required for calibration */
	xAdcDoCalibration();
}

void vAdcDeinit(void)
{
#if defined(SARADC_INTERRUPT_NUM)
	DisableIrq(SARADC_INTERRUPT_NUM);
	UnRegisterIrq(SARADC_INTERRUPT_NUM);

	vSemaphoreDelete(adcSemaphoreBinary);
#endif

	vRestoreSaradcReg();
}

void vAdcHwEnable(void)
{
	xSemaphoreTake(adcSemaphoreMutex, portMAX_DELAY);

	REG32_UPDATE_BITS(SAR_CLK_BASE, SAR_CLK_GATE, SAR_CLK_GATE);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_SAMPLING_ENABLE,
			  SARADC_REG0_SAMPLING_ENABLE);

	xSemaphoreGive(adcSemaphoreMutex);
}

void vAdcHwDisable(void)
{
	xSemaphoreTake(adcSemaphoreMutex, portMAX_DELAY);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_SAMPLING_ENABLE, 0);

	REG32_UPDATE_BITS(SAR_CLK_BASE, SAR_CLK_GATE, 0);

	xSemaphoreGive(adcSemaphoreMutex);
}

static inline void prvAdcClearFifo(void)
{
	uint16_t i;

	for (i = 0; i < 32; i++) {
		if (!(REG32(P_SARADC(SARADC_STATUS0)) & SARADC_STATUS0_FIFO_COUNT_MASK))
			break;

		REG32(P_SARADC(SARADC_STATUS3));
	}

#if defined(SARADC_INTERRUPT_NUM)
	/*
	 * Ensure that the adcSemaphoreBinary is in a no-signal state.
	 *
	 * (the interrupt generated during calibration will be
	 * sent once the scheduler is activated)
	 */
	if (calibValid)
		xSemaphoreTake(adcSemaphoreBinary, 0);
#endif
}

static inline void prvAdcEnableChannel(enum AdcChannelType ch, uint8_t idx)
{
	REG32_UPDATE_BITS(P_SARADC(SARADC_REG1), SARADC_REG1_ENTRY_MASK(idx),
			  ch << SARADC_REG1_ENTRY_SHIFT(idx));
}

static inline void prvAdcStartSample(void)
{
#if defined(SARADC_APPLY_WORKAROUND)
	udelay(50);
#endif

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_ADC_EN,
			  SARADC_REG0_ADC_EN);

#if defined(SARADC_APPLY_WORKAROUND)
	udelay(200);
	/* Reset analog */
#if defined(SARADC_RESET_ANALOG_BUILDIN)
	REG32_UPDATE_BITS(SARADC_RESET_ANALOG_REG, BIT(SARADC_RESET_ANALOG_BIT),
			  (SARADC_RESET_ANALOG_ACTIVE) << (SARADC_RESET_ANALOG_BIT));
	udelay(10);
	REG32_UPDATE_BITS(SARADC_RESET_ANALOG_REG, BIT(SARADC_RESET_ANALOG_BIT),
			  !(SARADC_RESET_ANALOG_ACTIVE) << (SARADC_RESET_ANALOG_BIT));
#else
	REG32(SARADC_RESET_REG) = BIT(SARADC_RESET_ANALOG_BIT);
#endif
#endif
	udelay(20);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0),
			  SARADC_REG0_FIFO_IRQ_EN | SARADC_REG0_SAMPLING_STOP,
			  SARADC_REG0_FIFO_IRQ_EN);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_SAMPLE_START,
			  SARADC_REG0_SAMPLE_START);
}

static inline void prvAdcStopSample(void)
{
	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_SAMPLE_START, 0);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0),
			  SARADC_REG0_SAMPLING_STOP | SARADC_REG0_FIFO_IRQ_EN,
			  SARADC_REG0_SAMPLING_STOP);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_ADC_EN, 0);
}

static inline void prvAdcSetAvgMode(enum AdcChannelType ch, enum AdcAvgMode mode)
{
	if (mode == MEDIAN_AVERAGING)
		REG32_UPDATE_BITS(P_SARADC(SARADC_REG2), SARADC_REG2_NUM_SAMPLES_MASK(ch),
				  EIGHT_SAMPLES << SARADC_REG2_NUM_SAMPLES_SHIFT(ch));
	else if (mode == MEAN_AVERAGING)
		REG32_UPDATE_BITS(P_SARADC(SARADC_REG2), SARADC_REG2_NUM_SAMPLES_MASK(ch),
				  FOUR_SAMPLES << SARADC_REG2_NUM_SAMPLES_SHIFT(ch));
	else if (mode == NO_AVERAGING)
		REG32_UPDATE_BITS(P_SARADC(SARADC_REG2), SARADC_REG2_NUM_SAMPLES_MASK(ch),
				  NO_AVERAGING << SARADC_REG2_NUM_SAMPLES_SHIFT(ch));

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG2), SARADC_REG2_AVG_MODE_MASK(ch),
			  mode << SARADC_REG2_AVG_MODE_SHIFT(ch));
}

static inline void prvAdcUpdateIntThresh(uint8_t thresh)
{
	configASSERT(thresh <= SARADC_MAX_FIFO_SIZE);

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_CONTINUOUS_EN,
			  ((thresh == 1) ? 0 : SARADC_REG0_CONTINUOUS_EN));

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG0), SARADC_REG0_FIFO_CNT_IRQ_MASK,
			  thresh << SARADC_REG0_FIFO_CNT_IRQ_SHIFT);
}

static int32_t prvAdcReadRawSample(uint16_t *data, uint16_t datNum, struct AdcInstanceConfig *conf)
{
	uint8_t fifo_ch;
	uint16_t count = 0;
	uint32_t rVal;
	int tmp;
	bool result;

#if defined(SARADC_INTERRUPT_NUM)
	if (calibValid) {
		/* timeout 100ms */
		result = xSemaphoreTake(adcSemaphoreBinary, 100 / portTICK_PERIOD_MS) == pdTRUE;
#else
	if (0) {
#endif
	} else {
		/* 1000 * 100us = 100ms */
		tmp = 1000;
		while (tmp--) {
			result = !!(REG32(P_SARADC(SARADC_STATUS0)) &
				    SARADC_STATUS0_FIFO_COUNT_MASK);
			if (result)
				break;
			udelay(100);
		}
	}

	if (result) {
		while (REG32(P_SARADC(SARADC_STATUS0)) & SARADC_STATUS0_FIFO_COUNT_MASK) {
			if (count >= conf->number || count >= datNum ||
			    count >= SARADC_MAX_FIFO_SIZE)
				break;

			rVal = REG32(P_SARADC(SARADC_STATUS3));

			fifo_ch = (rVal & SARADC_STATUS3_FIFO_RD_CHAN_ID_MASK) >>
				   SARADC_STATUS3_FIFO_RD_CHAN_ID_SHIFT;

			if (fifo_ch != conf->channel)
				return -pdFREERTOS_ERRNO_EINVAL;

			data[count] = rVal & 0xffff;

			if (calibValid) {
				tmp = (int)(short)data[count] - calibParamB;
				tmp = tmp < 0 ? 0 : tmp;
				tmp = tmp * 1000 / calibParamK;
				tmp = tmp > 0xfff ? 0xfff : tmp;
				data[count] = (uint16_t)tmp;
			}

			count++;
		}
	} else {
		return -pdFREERTOS_ERRNO_ETIMEDOUT;
	}

	return count;
}

#if defined(SARADC_INTERRUPT_NUM)
static void vAdcHandlerISR(void)
{
	BaseType_t reschedule = pdFALSE;

	/*
	 * Calibration sampling during initialisation does not use semaphores;
	 * this avoids the issue of SARADC getting hung up during initialisation
	 * before the scheduler is enabled.
	 */
	if (!calibValid)
		return;

	xSemaphoreGiveFromISR(adcSemaphoreBinary, &reschedule);

	portYIELD_FROM_ISR(reschedule);
}
#endif

void vAdcBreakSample(void)
{
	prvAdcStopSample();
#if defined(SARADC_INTERRUPT_NUM)
	xSemaphoreGive(adcSemaphoreBinary);
#endif
}

static int32_t xAdcGetSampleOnce(uint16_t *data, uint16_t datNum, struct AdcInstanceConfig *conf)
{
	int32_t ret;

	xSemaphoreTake(adcSemaphoreMutex, portMAX_DELAY);

	prvAdcClearFifo();

	prvAdcEnableChannel(conf->channel, 0);

	prvAdcSetAvgMode(conf->channel, conf->avgMode);

	prvAdcUpdateIntThresh(conf->number);

	prvAdcStartSample();

	ret = prvAdcReadRawSample(data, datNum, conf);

	prvAdcStopSample();

	xSemaphoreGive(adcSemaphoreMutex);

	if (ret <= 0) {
		printf(DRV_NAME_PREFIX "INVAL SAMPLE %d,%d\n", conf->channel, ret);
		return -pdFREERTOS_ERRNO_EINVAL;
	}

	return ret;
}

int32_t xAdcGetSample(uint16_t *data, uint16_t datNum, struct AdcInstanceConfig *conf)
{
#if defined(SARADC_APPLY_WORKAROUND)
	int32_t sum = 0;
	int32_t ret;
	uint8_t count;
	uint16_t tmp;
	struct AdcInstanceConfig adcConfig = *conf;

	if (conf->avgMode == NO_AVERAGING)
		return xAdcGetSampleOnce(data, datNum, conf);

	/*
	 * In order to facilitate software calculation, only one sampling
	 * data is provided in the workaround.
	 */
	if (datNum > 1) {
		printf(DRV_NAME_PREFIX "EINVAL\n");
		return -pdFREERTOS_ERRNO_EINVAL;
	}

	adcConfig.avgMode = NO_AVERAGING;

	for (count = 0; count < SARADC_SOFT_AVG_NUM; count++) {
		ret = xAdcGetSampleOnce(&tmp, 1, &adcConfig);
		if (ret < 1)
			return ret;
		sum += (int32_t)(short)tmp;
	}

	*data = (short)(sum / SARADC_SOFT_AVG_NUM);

	return ret;
#else
	return xAdcGetSampleOnce(data, datNum, conf);
#endif
}

static int32_t xAdcDoCalibration(void)
{
	int32_t ret;
	uint16_t raw0v;
	uint16_t raw1v8;
	struct AdcInstanceConfig adcConfig = { SARADC_CH7, MEAN_AVERAGING, 1 };

	if (calibValid)
		return 0;

	vAdcHwEnable();

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG11), SARADC_REG11_CHANNEL7_AUX_CTRL_MASK,
			  0 << SARADC_REG11_CHANNEL7_AUX_CTRL_SHIFT);
	ret = xAdcGetSample(&raw0v, 1, &adcConfig);
	if (ret <= 0)
		goto err;

	REG32_UPDATE_BITS(P_SARADC(SARADC_REG11), SARADC_REG11_CHANNEL7_AUX_CTRL_MASK,
			  4 << SARADC_REG11_CHANNEL7_AUX_CTRL_SHIFT);
	ret = xAdcGetSample(&raw1v8, 1, &adcConfig);
	if (ret <= 0)
		goto err;

	calibParamB = (short)raw0v;
	calibParamK = (((short)raw1v8 - (short)raw0v) * 1000) / 4095;
	if (calibParamK <= 0)
		goto err;
	calibValid = true;

	vAdcHwDisable();
	return 0;
err:
	printf(DRV_NAME_PREFIX "CAL FAIL\n");
	vAdcHwDisable();
	return -pdFREERTOS_ERRNO_EINVAL;
}

void vAdcSelfTest(void)
{
	int32_t ret;
	uint32_t i;
	uint16_t adcData[1];
	struct AdcInstanceConfig adcConfig = { SARADC_CH7, NO_AVERAGING, 1 };

	vAdcHwEnable();

	for (i = 0; i < ARRAY_SIZE(ch7Vol); i++) {
		REG32_UPDATE_BITS(P_SARADC(SARADC_REG11), SARADC_REG11_CHANNEL7_AUX_CTRL_MASK,
				  i << SARADC_REG11_CHANNEL7_AUX_CTRL_SHIFT);

		ret = xAdcGetSample(adcData, 1, &adcConfig);
		if (ret <= 0)
			return;

		printf("%-8s: %d\n", ch7Vol[i], adcData[0]);
	}

	vAdcHwDisable();
}
