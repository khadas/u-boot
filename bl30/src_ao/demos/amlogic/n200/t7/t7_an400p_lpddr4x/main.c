/*
 * Copyright (C) 2014-2018 Amlogic, Inc. All rights reserved.
 *
 * All information contained herein is Amlogic confidential.
 *
 * This software is provided to you pursuant to Software License Agreement
 * (SLA) with Amlogic Inc ("Amlogic"). This software may be used
 * only in accordance with the terms of this agreement.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification is strictly prohibited without prior written permission from
 * Amlogic.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/* Kernel includes. */
#include "FreeRTOS.h" /* Must come first. */
#include "task.h"     /* RTOS task related API prototypes. */
#include "queue.h"    /* RTOS queue related API prototypes. */
#include "timers.h"   /* Software timer related API prototypes. */
#include "semphr.h"   /* Semaphore related API prototypes. */
#include "myprintf.h"

//#include <stdio.h>
//#include <stdlib.h>
//#include <string.h>
#include <unistd.h>

#include "n200_eclic.h"
#include "n200_func.h"
#include "uart.h"
#include "wifi_bt_wake.h"

#include "common.h"

#include "riscv_encoding.h"

#include "hdmi_cec.h"
#include "suspend.h"
#include "vrtc.h"
#include "mailbox_api.h"
#include "version.h"
#include "bd71837.h"
#include "meson_i2c.h"
#include "gpio-data.h"
#include "gpio.h"
#include "eth.h"
#include "stick_mem.h"
#include "ir.h"
//#include "printf.h"
#define INT_TEST_NEST_DEPTH  6
#define INT_TEST_GPIO_NUM  6
#define INT_TEST_TASK_DELAY  50 // ms
#define TASK_TEST_STACK_DEPTH  200

//#define GPIO_INT_SOURCE(x) (SOC_PIC_INT_GPIO_BASE + x)

/* Configure board type:
 *   Board under test :        SIGNAL_BOARD_ENABLE     0
 *   Signal generation board : SIGNAL_BOARD_ENABLE     1
 */
#define SIGNAL_BOARD_ENABLE       0

#define INT_TEST_INT_WAVE_ENABLE  1

#if INT_TEST_INT_WAVE_ENABLE
    #define INT_TEST_TIMER_PERIOD  500    // ms
    #define INT_TEST_INT_DELAY    10    // ms
#else
    #define INT_TEST_TIMER_PERIOD  500    // ms
    #define INT_TEST_INT_DELAY    0x3ff    // ms
#endif

#define INT_TEST_MAX_TIMER_PERIOD	100 // ms
#define INT_TEST_MIN_TIMER_PERIOD	50 // ms
#define INT_TEST_MUTE_TIMER_PERIOD	200 // ms

/* Interrupt handler */
void DefaultInterruptHandler(void);
void GPIOInterruptHandler( uint32_t num, uint32_t priority );
void vApplicationIdleHook( void );
void config_eclic_irqs ( void );
void vApplicationIdleHook( void );
void vApplicationMallocFailedHook( void );
void vApplicationStackOverflowHook( TaskHandle_t xTask, signed char *pcTaskName );
void power_on_off_cpu(void);

extern void create_str_task(void);

/* pmic_bd71837 dev_id */
int pmic_bd71837_id = -1;

struct pmic_i2c bd71837_i2c = {
	.name = "i2c_ao_a",
	.scl = GPIOD_2,
	.scl_value = PIN_FUNC1,
	.sda = GPIOD_3,
	.sda_value = PIN_FUNC1,
	.port = I2C_AO_A,
};

void config_eclic_irqs (void)
{
	eclic_init (ECLIC_NUM_INTERRUPTS);
	//time_init   in port.c
	eclic_set_nlbits(0);
}

void DefaultInterruptHandler(void){}

#if BRINGUP_TEST
/* Timer handle */
TimerHandle_t xSoftTimer = NULL;

static void vPrintSystemStatus(TimerHandle_t xTimer) {
	(void)xTimer;
	taskENTER_CRITICAL();
	//printf("\nTimer ...\r\n");
	taskEXIT_CRITICAL();
}

static void vPrintTask1( void *pvParameters )
{
	/*make compiler happy*/
	(void)pvParameters;

	for ( ;; )
	{
		//printf("\nvPTask1 tick=%d\n",(unsigned int)xTaskGetTickCount());
		vTaskDelay(pdMS_TO_TICKS(1000));
		//dump_fsm();
	}
}

static void vPrintTask2( void *pvParameters )
{
	/*make compiler happy*/
	(void)pvParameters;
	vTaskDelay(pdMS_TO_TICKS(500));
	for ( ;; )
	{
	//	printf("\nvPTask2 tick=%d\n",(unsigned int)xTaskGetTickCount());
		vTaskDelay(pdMS_TO_TICKS(500));
	}
}
#endif

void hardware_init(void);
void hardware_init()
{
	config_eclic_irqs();
#ifdef configAOCPU_BUSRESPERR_DETECTION
	config_eclic_busresperr_irq();
#endif
	config_pmp();
	pmic_regulators_register(&BD71837_PMIC,&pmic_bd71837_id);
	pmic_i2c_init(pmic_bd71837_id,&bd71837_i2c);
}


// Test target board
int main(void)
{
	uint32_t i;
	//init_printf(NULL, stdout_putf);

	hardware_init();

	vUartInit();
	printf("\nStarting AOCPU FreeRTOS...\r\n");
	version();

	// Initialize GPIOs, PIC and timer
	//vGPIOInit();

	// Delay
	for (i = 0; i < 4; ++i)
		printf("AOCPU_IRQ_SEL=0x%x\n",REG32(AOCPU_IRQ_SEL0 + i*4));

	stick_mem_init();
	stick_mem_write(STICK_REBOOT_FLAG, WATCHDOG_REBOOT);
	iMboxInit();

	register_bt_rpc_callback();

#if BRINGUP_TEST
	// Create timer
	xSoftTimer = xTimerCreate("Timer", pdMS_TO_TICKS(100), pdTRUE, NULL, vPrintSystemStatus);
	printf("Starting timer ...\r\n");
	xTimerStart(xSoftTimer, 0);

	xTaskCreate(vPrintTask1, "Print1", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
	xTaskCreate(vPrintTask2, "Print2", configMINIMAL_STACK_SIZE, NULL, 2, NULL);
#endif

#if configBL30_VERSION_SAVE
	bl30_plat_save_version();
#endif

	vCecCallbackInit(CEC_CHIP_T7);
	vRtcInit();
	vETHMailboxCallback();
	vIRMailboxEnable();
	create_str_task();

#if defined(ACS_DIS_PRINT_FLAG) && configSUPPORT_STICK_MEM
	if (REG32(ACS_DIS_PRINT_REG) & ACS_DIS_PRINT_FLAG)
		vBL30PrintControlInit();
#endif

	printf("Starting task scheduler ...\r\n");
	vTaskStartScheduler();

	/*
	 * The for loop is necessary for matching the FreeRTOS's format rules.
	 */
	/* coverity[no_escape] */
	for (;;);

	return 0;
}

void vApplicationIdleHook( void )
{
   //printf("enter idle task\n");

   //write_csr(mie, 1); // open mstatue.mie
   asm volatile ("wfi"); // enter low power mode
}
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook( void )
{
	/* The malloc failed hook is enabled by setting
	 * configUSE_MALLOC_FAILED_HOOK to 1 in FreeRTOSConfig.h.
	 *
	 * Called if a call to pvPortMalloc() fails because there is insufficient
	 * free memory available in the FreeRTOS heap. pvPortMalloc() is called
	 * internally by FreeRTOS API functions that create tasks, queues, software
	 * timers, and semaphores. The size of the FreeRTOS heap is set by the
	 * configTOTAL_HEAP_SIZE configuration constant in FreeRTOSConfig.h.
	 */

	printf("bl30 task %s malloc failed\n", pcTaskGetName(xTaskGetCurrentTaskHandle()));
	vPrintFreeListAfterMallocFail();
	/*
	 * The for loop is necessary for matching the FreeRTOS's malloc fail hook.
	 */
	/* coverity[no_escape] */
	for ( ;; )
		;
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t xTask, signed char *pcTaskName )
{
	(void)pcTaskName;
	(void)xTask;

	/* Run time stack overflow checking is performed if
	 * configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook
	 * function is called if a stack overflow is detected. pxCurrentTCB can be
	 * inspected in the debugger if the task name passed into this function is
	 * corrupt.
	 */
	printf("vApplicationStackOverflowHook\n");
	vTaskDumpStack(NULL);
	/*
	 * The for loop is necessary for matching the FreeRTOS's stack overflow hook.
	 */
	/* coverity[no_escape] */
	for ( ; ; )
		;
}
/*-----------------------------------------------------------*/
