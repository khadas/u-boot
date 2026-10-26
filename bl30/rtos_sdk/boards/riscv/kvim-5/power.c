/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "common.h"
#include "gpio.h"
#include "ir.h"
#include "eth.h"
#include "soc.h"
#include "suspend.h"
#include "task.h"
#include "gpio.h"
#include "pwm.h"
#include "pwm_plat.h"
#include "keypad.h"
#include "timer_source.h"
#include "power.h"
#include "watchdog.h"
#include "mailbox-api.h"
#include "suspend_debug.h"
#if BL30_SUSPEND_DEBUG_EN
#include "suspend_debug_a9.h"
#endif
#include "suspend_err.h"
#include "rtc.h"
#include "board_common.h"
#include "hdmirx_wake.h"
#include "stick_mem.h"
#include "dsp.h"
#include "hdmi_cec.h"
#include "ao_domain_ress.h"
#include "meson-pm.h"
#define CONFIG_HDMIRX_PLUGIN_WAKEUP
#define CONFIG_HDMIRX_TMDS_WAKEUP
#ifdef CONFIG_I2C_V2
#include "aocpu_i2c.h"
#endif

//HIZ_GPIO_CTRL(VCC_5V_USB, GPIO_INVALID) // TODO: module owner must check!
GE_GPIO_CTRL(VDDCPU, GPIOD_2, NOINVERT) // TODO: module owner must check!
GE_GPIO_CTRL(PWR_CTL3, GPIOAO_2, NOINVERT) // TODO: module owner must check!
GE_GPIO_CTRL(VDDIO_C, GPIOD_12, NOINVERT) // TODO: module owner must check!
GE_GPIO_CTRL(VDDEE, GPIO_TEST_N, NOINVERT)
#ifdef CONFIG_HDMIRX_TMDS_WAKEUP
static TaskHandle_t hdmirxTask;
#endif

#define MCU_I2C_ADDR		0x18
#define MCU_POWEROFF_REG	0x80
#define MCU_POWEROFF_CMD	0x01

#ifdef CONFIG_IR
static struct IRPowerKey prvPowerKeyList[] = {
	{ 0xef10fe01, IR_NORMAL }, /* ref tv pwr */
	{ 0xba45bd02, IR_NORMAL }, /* small ir pwr */
	{ 0xef10fb04, IR_NORMAL }, /* old ref tv pwr */
	{ 0xeb14ff00, IR_NORMAL }, /* Khadas remote pwr */
	{ 0xf20dfe01, IR_NORMAL },
	{ 0xe51afb04, IR_NORMAL },
	{ 0xde217788, IR_NORMAL },
	{ 0x3ac5bd02, IR_CUSTOM },
	{}
};

static void vIRHandler(struct IRPowerKey *pkey)
{
	uint32_t buf[4] = { 0 };

	if (pkey->type == IR_NORMAL)
		buf[0] = REMOTE_WAKEUP;
	else if (pkey->type == IR_CUSTOM)
		buf[0] = REMOTE_CUS_WAKEUP;

	stick_mem_write(STICK_IR_WAKEUP_KEY, pkey->code);
	/* do sth below  to wakeup*/
	STR_Wakeup_src_Queue_Send_FromISR(buf);
};
#endif

void str_hw_init(void)
{
#if defined(CONFIG_WATCHDOG)
	vSetWdtFlag();
	vWatchdogEnable();
#endif

#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	/*enable device & wakeup source interrupt*/
	if (!IS_EN(BL30_IR_WAKEUP_MASK))
#endif
#ifdef CONFIG_IR
		vIRInit(MODE_HARD_NEC, GPIOD_5, PIN_FUNC1, prvPowerKeyList,
			ARRAY_SIZE(prvPowerKeyList), vIRHandler);
#endif

#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip IR wakeup\n");
#endif
	vRtcEnableIrq();
#if BL30_SUSPEND_DEBUG_EN
	if (IS_EN(BL30_RTC_WAKEUP_MASK)) {
		printf("skip RTC wakeup\n");
		vRtcDisableIrq();
	}
#endif

#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif

	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadInit();
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip SARADC wakeup\n");
#endif

	/* If the EE is powered off,
	 * most wake-up sources will not be supported.
	 */
	if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE)) {
		/* Wi-Fi/BT wakeup needs to be disabled
		 * since the wake pin is on EE.
		 */
		suspend_debug_flag |= BL30_BT_WAKEUP_MASK;
		return;
	}

#ifdef CONFIG_ETHERNET
	vETHInit();
#endif

#ifdef CONFIG_HDMIRX_PLUGIN_WAKEUP
	if (REG32(TOP_EDID_RAM_OVR0_DATA_A9) & 0x1)
		hdmirx_GpioIRQRegister();
#endif
#ifdef CONFIG_HDMIRX_TMDS_WAKEUP
		xTaskCreate(vHDMIRX_task, "HDMIRXtask", configMINIMAL_STACK_SIZE,
				NULL, 2, &hdmirxTask);
#endif

	vDSPVadWakeupInit();
#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif
}

void str_hw_disable(void)
{
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
#endif
	/* If the EE is powered off,
	 * most wake-up sources will not be supported.
	 */
	if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE))
		goto AO_DOMAIN_WAKEUP_SOURCES;

	vDSPVadWakeupDeinit();

	#ifdef CONFIG_HDMIRX_TMDS_WAKEUP
			if (hdmirxTask)
				vTaskDelete(hdmirxTask);
	#endif
	#ifdef CONFIG_HDMIRX_PLUGIN_WAKEUP
		if (REG32(TOP_EDID_RAM_OVR0_DATA_A9) & 0x1)
			hdmirx_GpioIRQFree();
	#endif

#ifdef CONFIG_ETHERNET
	vETHDeint();
#endif

AO_DOMAIN_WAKEUP_SOURCES:
	/*disable wakeup source interrupt*/
#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadDeinit();

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_IR_WAKEUP_MASK))
#endif
#ifdef CONFIG_IR
		vIRDeint();
#endif

#ifdef CONFIG_CEC_WAKEUP
	vCECDeinit();
#endif
	vRtcDisableIrq();
	vRestoreGpioIrqReg();
#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif

#if defined(CONFIG_WATCHDOG)
	vWatchdogDisable();
	vClrWdtFlag();
#endif
}

#define BY401_HW0 0 //ee and gpu(core+sram) ddr use pwm_e
//#define BY401_HW1 1 //ee and nna(core+sram) use pwm_f

static uint32_t hw_id;

static u32 _vddee_and_other_ctrl(int *old_vol_ee, int target_ee, int *old_vol_ddr, int target_ddr)
{
	int ret;

	get_board_id(&hw_id);

	if (hw_id == BY401_HW0) {
		ret = vPwmMesongetvoltage(VDDEE_DDR_GPU_VOLT);
		if (ret < 0)
			return PWR_ERROR_VDDEE;
		*old_vol_ee = ret;

		ret = vPwmMesonsetvoltage(VDDEE_DDR_GPU_VOLT, target_ee);
		if (ret < 0)
			return PWR_ERROR_VDDEE;
	} else { //by401 HW v1 or v2...
		ret = vPwmMesongetvoltage(VDD_NPU_EE_VOLT_HW1);
		if (ret < 0)
			return PWR_ERROR_VDDEE;
		*old_vol_ee = ret;

		ret = vPwmMesonsetvoltage(VDD_NPU_EE_VOLT_HW1, target_ee);
		if (ret < 0)
			return PWR_ERROR_VDDEE;

		//ddr volt getting and setting is same up ee
		ret = vPwmMesongetvoltage(VDD_DDR_VOLT_HW1);
		if (ret < 0)
			return PWR_ERROR_DDR_EN;
		*old_vol_ddr = ret;

		ret = vPwmMesonsetvoltage(VDD_DDR_VOLT_HW1, target_ddr);
		if (ret < 0)
			return PWR_ERROR_DDR_EN;

	}

	return 0;
}

static int vdd_ee;
static int vdd_ddr;
//ddr volt is same with ee at str
#define VDDEE_DDR_STR_VOLT	710

static u32 vddee_and_other_ctrl(int str_state)
{
	if (str_state == SUSPEND)
		return _vddee_and_other_ctrl(&vdd_ee, VDDEE_DDR_STR_VOLT,
					     &vdd_ddr, VDDEE_DDR_STR_VOLT);
	else
		return _vddee_and_other_ctrl(&vdd_ee, vdd_ee, &vdd_ddr, vdd_ddr);
}
#define SELFTEST_5S_WAKEUP 0
#if (SELFTEST_5S_WAKEUP)
static TimerHandle_t xSoftTimer;
static void vperiod_task(TimerHandle_t xTimer)
{
	uint32_t buf[4] = { 0 };
	(void)xTimer;

	printf("wake up ...\n");
	xTimerStop(xSoftTimer, 0);

	buf[0] = POWER_KEY_WAKEUP;
	STR_Wakeup_src_Queue_Send(buf);
}

static inline void period_wakeup_init(void)
{
	if (xSoftTimer) {
		xTimerStart(xSoftTimer, 0);
		return;
	}

	xSoftTimer = xTimerCreate("Timer_wakeup", pdMS_TO_TICKS(5000), pdTRUE, NULL, vperiod_task);
	xTimerStart(xSoftTimer, 0);
}
#endif


u32 str_power_on(int shutdown_flag)
{
	u32 ret = 0;

	(void)shutdown_flag;
	pre_aodomain_resume(0);
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif
		PWR_CTL3_on();

		if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE))
			VDDEE_on();
		else {
			ret = vddee_and_other_ctrl(RESUME);
			printf("EE power always on ...\n");
		}

		if (GET_MODULE_VAL(DDR, SYS_DEEP_MODE) != DDR_NORMAL)
			VDDCPU_on();
		else
			printf("DDR is normal, don't touch vdd_ddr power.\n");

		VDDIO_C_on();

		/*Wait POWERON_VDDCPU_DELAY for VDDCPU stable*/
		vTaskDelay(POWERON_VDDCPU_DELAY);

		printf("vddcpu on\n");
#if BL30_SUSPEND_DEBUG_EN
	}
	/* size over load */
	dump_cpu_fsm_regs();
	show_pwm_regs(hw_id);
	exit_func_print();
#endif
	ao_domain_resume(0);

	return ret;
}

u32 str_power_off(int shutdown_flag)
{
	u32 ret = 0;

	ao_domain_suspend(0);
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif

		/***power off A510 vdd_cpu***/
		VDDIO_C_off();
		if (GET_MODULE_VAL(DDR, SYS_DEEP_MODE) != DDR_NORMAL)
			VDDCPU_off();
		else
			printf("DDR is normal, don't touch vdd_ddr power.\n");

		if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE))
			VDDEE_off();
		else {
			vddee_and_other_ctrl(SUSPEND);
			printf("EE power always on ...\n");
		}

#if (SELFTEST_5S_WAKEUP)
		period_wakeup_init();
#endif

		/* Diagnostic: retain PCIE_3V3 and VCC5V_EXT during suspend. */
		if (shutdown_flag == 1)
			PWR_CTL3_off();
		else
			printf("PWR_CTL3 kept on during suspend\n");

		printf("Power down\n");
#if BL30_SUSPEND_DEBUG_EN
	} else
		printf("skip power switch\n");
	dump_cpu_fsm_regs();
	show_pwm_regs(hw_id);
	exit_func_print();
#endif
	post_aodomain_suspend(0);

#ifdef CONFIG_I2C_V2
	if (shutdown_flag == 1) {
		uint8_t val = MCU_POWEROFF_CMD;

		printf("mcu off\n");
		ret = xAocpuI2cInit();
		if (ret)
			return ret;

		ret = xAocpuI2cWrite(MCU_I2C_ADDR, MCU_POWEROFF_REG, &val, 1);
		if (ret)
			printf("power off mcu fail\n");
	}
#endif

	return ret;
}
