/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h" /* Must come first. */
#include "task.h" /* RTOS task related API prototypes. */
#include "queue.h" /* RTOS queue related API prototypes. */
#include "timers.h" /* Software timer related API prototypes. */
#include "semphr.h" /* Semaphore related API prototypes. */
#include "string.h"
#include "common.h"
#include <stdio.h>
#include <unistd.h>
#include "irq.h"
//#include "n200_eclic.h"
#include "n200_func.h"
#include "projdefs.h"
#include "portmacro.h"
#include "suspend.h"
#include "mailbox-api.h"
#include "mailbox-cmd.h"
#include "register.h"
#include "gpio.h"
#include "interrupt_control_eclic.h"
#include "hdmi_cec.h"
#ifdef CONFIG_CEC_WAKEUP
#include "cec-data.h"
#include "hdmi_cec_reg.h"

#include "queue.h"

#ifndef NULL

#define NULL ((void *)0)
#endif

#define CEC_DBG_PRINT 0
#define CEC_REG_DEBUG 0
#define CEC_CFG_DEBUG 0
#define CEC_TASK_DEBUG 0
#define CEC_FW_DEBUG 0

#define PHY_ADDR_LEN 4 /*16bit/4bit*/

#define DEVICE_TV 0
#define DEVICE_RECORDER 1
#define DEVICE_RESERVED 2
#define DEVICE_TUNER 3
#define DEVICE_PLAYBACK 4
#define DEVICE_AUDIO_SYSTEM 5
#define DEVICE_PURE_CEC_SWITCH 6
#define DEVICE_VIDEO_PROCESSOR 7

#if CEC_DBG_PRINT
#define CEC_DBG_LOG(fmt, args...) printf(fmt, ##args)
#else
#define CEC_DBG_LOG(...)
#endif

struct cec_wakeup {
	unsigned int wk_logic_addr : 8;
	unsigned int wk_phy_addr : 16;
	unsigned int wk_port_id : 8;
};

struct st_cec_mailbox_data {
	unsigned int cec_config;
	unsigned int phy_addr;
	unsigned int vendor_id;
	unsigned char osd_name[16];
} __packed;

static TaskHandle_t cecTask;
static unsigned int cec_wait_addr;
static struct cec_wakeup cec_wakup;
static unsigned char hdmi_cec_func_config;
static struct cec_msg cec_msg;
static u32 cec_wakup_flag;
struct st_cec_mailbox_data cec_mailbox;
static u32 cec_ip;
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
/* [0] for msg len */
static unsigned char cec_otp_msg[17];
static unsigned char cec_as_msg[17];
static void cec_set_wk_msg(unsigned char *otp_msg, unsigned char *as_msg);

struct cec_tx_msg_t {
	unsigned char buf[16];
	unsigned char retry;
	unsigned char len;
};

#define CEX_TX_MSG_BUF_NUM 4
#define CEC_TX_MSG_BUF_MASK (CEX_TX_MSG_BUF_NUM - 1)

struct cec_tx_msg {
	struct cec_tx_msg_t msg[CEX_TX_MSG_BUF_NUM];
	unsigned char send_idx;
	unsigned char queue_idx;
};

struct cec_tx_msg cec_tx_msgs = {};
static void cec_reset_addr(void);

static QueueHandle_t cec_rx_msg_queue;
static BaseType_t xHigherPriorityTaskWoken = pdFALSE;


#ifdef CEC_CHIP_SEL_T7
static enum cec_chip_ver cec_chip = CEC_CHIP_T7;
static const int cecb_irq_num = 180;
/*T7 same with SC2 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	CLKCTRL_CECA_CTRL0,
	CLKCTRL_CECA_CTRL1,
	CECA_GEN_CNTL,
	CECA_RW_REG,
	CECA_INTR_MASKN,
	CECA_INTR_CLR,
	CECA_INTR_STAT,

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_S4
static enum cec_chip_ver cec_chip = CEC_CHIP_S4;
static const int cecb_irq_num = 180;
/*s4 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	CLKCTRL_CECA_CTRL0,
	CLKCTRL_CECA_CTRL1,
	CECA_GEN_CNTL,
	CECA_RW_REG,
	CECA_INTR_MASKN,
	CECA_INTR_CLR,
	CECA_INTR_STAT,

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_S1A
static enum cec_chip_ver cec_chip = CEC_CHIP_S1A;
static const int cecb_irq_num = 180;
/*s1a register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	0xffff,/*CLKCTRL_CECA_CTRL0,*/
	0xffff,/*CLKCTRL_CECA_CTRL1,*/
	0xffff,/*CECA_GEN_CNTL,*/
	0xffff,/*CECA_RW_REG,*/
	0xffff,/*CECA_INTR_MASKN,*/
	0xffff,/*CECA_INTR_CLR,*/
	0xffff,/*CECA_INTR_STAT,*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_SC2
static enum cec_chip_ver cec_chip = CEC_CHIP_SC2;
static const int cecb_irq_num = 180;
/*SC2 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	CLKCTRL_CECA_CTRL0,
	CLKCTRL_CECA_CTRL1,
	CECA_GEN_CNTL,
	CECA_RW_REG,
	CECA_INTR_MASKN,
	CECA_INTR_CLR,
	CECA_INTR_STAT,

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_T5
static enum cec_chip_ver cec_chip = CEC_CHIP_T5;
static const int cecb_irq_num = 14;
/*T5 register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*AO_CEC_CLK_CNTL_REG0*/
	0xffff, /*AO_CEC_CLK_CNTL_REG1*/
	0xffff, /*AO_CEC_GEN_CNTL*/
	0xffff, /*AO_CEC_RW_REG*/
	0xffff, /*AO_CEC_INTR_MASKN*/
	0xffff, /*AO_CEC_INTR_CLR*/
	0xffff, /*AO_CEC_INTR_STAT*/

	AO_CECB_CLK_CNTL_REG0,
	AO_CECB_CLK_CNTL_REG1,
	AO_CECB_GEN_CNTL,
	AO_CECB_RW_REG,
	AO_CECB_INTR_MASKN,
	AO_CECB_INTR_CLR,
	AO_CECB_INTR_STAT,

	AO_DEBUG_REG0,
	AO_DEBUG_REG1,

	AO_CEC_STICKY_DATA0,
	AO_CEC_STICKY_DATA1, /*port info return val to kernel*/
	AO_CEC_STICKY_DATA2, /*not use*/
	AO_CEC_STICKY_DATA3, /*not use*/
	AO_CEC_STICKY_DATA4, /*not use*/
	AO_CEC_STICKY_DATA5, /*not use*/
	AO_CEC_STICKY_DATA6, /*not use*/
	AO_CEC_STICKY_DATA7, /*not use*/
};
#elif defined CEC_CHIP_SEL_T3
static enum cec_chip_ver cec_chip = CEC_CHIP_T3;
static const int cecb_irq_num = 180;
/*T3 register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	SYSCTRL_CEC_STICKY_REG0,
	SYSCTRL_CEC_STICKY_REG1, /*port info for kernel*/
	SYSCTRL_CEC_STICKY_REG2, /*not use*/
	SYSCTRL_CEC_STICKY_REG3, /*not use*/
	SYSCTRL_CEC_STICKY_REG4, /*not use*/
	SYSCTRL_CEC_STICKY_REG5, /*not use*/
	SYSCTRL_CEC_STICKY_REG6, /*not use*/
	SYSCTRL_CEC_STICKY_REG7, /*not use*/
};
#elif defined CEC_CHIP_SEL_S5
static enum cec_chip_ver cec_chip = CEC_CHIP_S5;
static const int cecb_irq_num = 69;
/*s5 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	0xffff,/*CLKCTRL_CECA_CTRL0,*/
	0xffff,/*CLKCTRL_CECA_CTRL1,*/
	0xffff,/*CECA_GEN_CNTL,*/
	0xffff,/*CECA_RW_REG,*/
	0xffff,/*CECA_INTR_MASKN,*/
	0xffff,/*CECA_INTR_CLR,*/
	0xffff,/*CECA_INTR_STAT,*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff,//AO_CEC_STICKY_DATA0,
	0xffff,//AO_CEC_STICKY_DATA1,
	0xffff,//AO_CEC_STICKY_DATA2,
	0xffff,//AO_CEC_STICKY_DATA3,
	0xffff,//AO_CEC_STICKY_DATA4,
	0xffff,//AO_CEC_STICKY_DATA5,
	0xffff,//AO_CEC_STICKY_DATA6,
	0xffff,//AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_T5M
static enum cec_chip_ver cec_chip = CEC_CHIP_T5M;
static const int cecb_irq_num = 180;
/*T5M register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	SYSCTRL_CEC_STICKY_REG0,
	SYSCTRL_CEC_STICKY_REG1, /*port info for kernel*/
	SYSCTRL_CEC_STICKY_REG2, /*not use*/
	SYSCTRL_CEC_STICKY_REG3, /*not use*/
	SYSCTRL_CEC_STICKY_REG4, /*not use*/
	SYSCTRL_CEC_STICKY_REG5, /*not use*/
	SYSCTRL_CEC_STICKY_REG6, /*not use*/
	SYSCTRL_CEC_STICKY_REG7, /*not use*/
};
#elif defined CEC_CHIP_SEL_T6D
static enum cec_chip_ver cec_chip = CEC_CHIP_T6D;
static const int cecb_irq_num = 180;
/*t6d register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	SYSCTRL_CEC_STICKY_REG0,
	SYSCTRL_CEC_STICKY_REG1, /*port info for kernel*/
	SYSCTRL_CEC_STICKY_REG2, /*not use*/
	SYSCTRL_CEC_STICKY_REG3, /*not use*/
	SYSCTRL_CEC_STICKY_REG4, /*not use*/
	SYSCTRL_CEC_STICKY_REG5, /*not use*/
	SYSCTRL_CEC_STICKY_REG6, /*not use*/
	SYSCTRL_CEC_STICKY_REG7, /*not use*/
};
#elif defined CEC_CHIP_SEL_T6W
static enum cec_chip_ver cec_chip = CEC_CHIP_T6W;
static const int cecb_irq_num = 180;
/*t6w register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	SYSCTRL_CEC_STICKY_REG0,
	SYSCTRL_CEC_STICKY_REG1, /*port info for kernel*/
	SYSCTRL_CEC_STICKY_REG2, /*not use*/
	SYSCTRL_CEC_STICKY_REG3, /*not use*/
	SYSCTRL_CEC_STICKY_REG4, /*not use*/
	SYSCTRL_CEC_STICKY_REG5, /*not use*/
	SYSCTRL_CEC_STICKY_REG6, /*not use*/
	SYSCTRL_CEC_STICKY_REG7, /*not use*/
};
#elif defined CEC_CHIP_SEL_S7
static enum cec_chip_ver cec_chip = CEC_CHIP_S7;
static const int cecb_irq_num = 180;
/*s7 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	CLKCTRL_CECA_CTRL0,
	CLKCTRL_CECA_CTRL1,
	CECA_GEN_CNTL,
	CECA_RW_REG,
	CECA_INTR_MASKN,
	CECA_INTR_CLR,
	CECA_INTR_STAT,

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_S7D
static enum cec_chip_ver cec_chip = CEC_CHIP_S7D;
static const int cecb_irq_num = 180;
/*s7 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	CLKCTRL_CECA_CTRL0,
	CLKCTRL_CECA_CTRL1,
	CECA_GEN_CNTL,
	CECA_RW_REG,
	CECA_INTR_MASKN,
	CECA_INTR_CLR,
	CECA_INTR_STAT,

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_S6
static enum cec_chip_ver cec_chip = CEC_CHIP_S6;
static const int cecb_irq_num = 180;
/*s6 register enum cec_reg_idx */
unsigned int cec_reg_tab[] = {
	CLKCTRL_CECA_CTRL0,
	CLKCTRL_CECA_CTRL1,
	CECA_GEN_CNTL,
	CECA_RW_REG,
	CECA_INTR_MASKN,
	CECA_INTR_CLR,
	CECA_INTR_STAT,

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#elif defined CEC_CHIP_SEL_TXHD2
static enum cec_chip_ver cec_chip = CEC_CHIP_TXHD2;
static const int cecb_irq_num = 11;
/* based on T5M, register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*AO_CEC_CLK_CNTL_REG0*/
	0xffff, /*AO_CEC_CLK_CNTL_REG1*/
	0xffff, /*AO_CEC_GEN_CNTL*/
	0xffff, /*AO_CEC_RW_REG*/
	0xffff, /*AO_CEC_INTR_MASKN*/
	0xffff, /*AO_CEC_INTR_CLR*/
	0xffff, /*AO_CEC_INTR_STAT*/

	AO_CECB_CLK_CNTL_REG0,
	AO_CECB_CLK_CNTL_REG1,
	AO_CECB_GEN_CNTL,
	AO_CECB_RW_REG,
	AO_CECB_INTR_MASKN,
	AO_CECB_INTR_CLR,
	AO_CECB_INTR_STAT,

	AO_DEBUG_REG0,
	AO_DEBUG_REG1,

	AO_CEC_STICKY_DATA0,
	AO_CEC_STICKY_DATA1, /*port info return val to kernel*/
	AO_CEC_STICKY_DATA2, /*port info return val to kernel*/
	AO_CEC_STICKY_DATA3, /*not use*/
	AO_CEC_STICKY_DATA4, /*not use*/
	AO_CEC_STICKY_DATA5, /*not use*/
	AO_CEC_STICKY_DATA6, /*not use*/
	AO_CEC_STICKY_DATA7, /*not use*/
};
#elif defined CEC_CHIP_SEL_T3X
static enum cec_chip_ver cec_chip = CEC_CHIP_T3X;
static const int cecb_irq_num = 69;
/*T3X register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	SYSCTRL_CEC_STICKY_REG0,
	SYSCTRL_CEC_STICKY_REG1, /*port info for kernel*/
	SYSCTRL_CEC_STICKY_REG2, /*not use*/
	SYSCTRL_CEC_STICKY_REG3, /*not use*/
	SYSCTRL_CEC_STICKY_REG4, /*not use*/
	SYSCTRL_CEC_STICKY_REG5, /*not use*/
	SYSCTRL_CEC_STICKY_REG6, /*not use*/
	SYSCTRL_CEC_STICKY_REG7, /*not use*/
};
#elif defined CEC_CHIP_SEL_T6X
static enum cec_chip_ver cec_chip = CEC_CHIP_T6X;
static const int cecb_irq_num = 180;
/*T6X register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	CLKCTRL_CECB_CTRL0,
	CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	SYSCTRL_CEC_STICKY_REG0,
	SYSCTRL_CEC_STICKY_REG1, /*port info for kernel*/
	SYSCTRL_CEC_STICKY_REG2, /*not use*/
	SYSCTRL_CEC_STICKY_REG3, /*not use*/
	SYSCTRL_CEC_STICKY_REG4, /*not use*/
	SYSCTRL_CEC_STICKY_REG5, /*not use*/
	SYSCTRL_CEC_STICKY_REG6, /*not use*/
	SYSCTRL_CEC_STICKY_REG7, /*not use*/
};
#elif defined CEC_CHIP_SEL_A9
static enum cec_chip_ver cec_chip = CEC_CHIP_A9;
static const int cecb_irq_num = 23;
/*T6X register table enum cec_reg_idx*/
unsigned int cec_reg_tab[] = {
	0xffff, /*CLKCTRL_CECA_CTRL0*/
	0xffff, /*CLKCTRL_CECA_CTRL1*/
	0xffff, /*CECA_GEN_CNTL*/
	0xffff, /*CECA_RW_REG*/
	0xffff, /*CECA_INTR_MASKN*/
	0xffff, /*CECA_INTR_CLR*/
	0xffff, /*CECA_INTR_STAT*/

	AO_CLKCTRL_CECB_CTRL0,
	AO_CLKCTRL_CECB_CTRL1,
	CECB_GEN_CNTL,
	CECB_RW_REG,
	CECB_INTR_MASKN,
	CECB_INTR_CLR,
	CECB_INTR_STAT,

	SYSCTRL_STATUS_REG0,
	SYSCTRL_STATUS_REG1,

	/* same as t7c */
	0xffff, //AO_CEC_STICKY_DATA0,
	0xffff, //AO_CEC_STICKY_DATA1,
	0xffff, //AO_CEC_STICKY_DATA2,
	0xffff, //AO_CEC_STICKY_DATA3,
	0xffff, //AO_CEC_STICKY_DATA4,
	0xffff, //AO_CEC_STICKY_DATA5,
	0xffff, //AO_CEC_STICKY_DATA6,
	0xffff, //AO_CEC_STICKY_DATA7,
};
#endif

#if CEC_REG_DEBUG
static const char *const ceca_reg_name1[] = {
	"CEC_TX_MSG_LENGTH", "CEC_TX_MSG_CMD",	  "CEC_TX_WRITE_BUF",  "CEC_TX_CLEAR_BUF",
	"CEC_RX_MSG_CMD",    "CEC_RX_CLEAR_BUF",  "CEC_LOGICAL_ADDR0", "CEC_LOGICAL_ADDR1",
	"CEC_LOGICAL_ADDR2", "CEC_LOGICAL_ADDR3", "CEC_LOGICAL_ADDR4", "CEC_CLOCK_DIV_H",
	"CEC_CLOCK_DIV_L"
};

static const char *const ceca_reg_name2[] = { "CEC_RX_MSG_LENGTH", "CEC_RX_MSG_STATUS",
					      "CEC_RX_NUM_MSG", "CEC_TX_MSG_STATUS",
					      "CEC_TX_NUM_MSG" };

static const char *const ceca_reg_name3[] = { "STAT_0_0", "STAT_0_1", "STAT_0_2", "STAT_0_3",
					      "STAT_1_0", "STAT_1_1", "STAT_1_2" };
#endif

void cec_delay(u32 cnt)
{
	volatile u32 tmp = cnt;

	while (tmp-- > 0)
		asm volatile(" nop ");
}

static int cec_strlen(char *p)
{
	return strlen(p);
}

static void *cec_memcpy(void *memto, const void *memfrom, unsigned int size)
{
	return memcpy(memto, memfrom, size);
}

void *cec_update_config_data(void *data)
{
	unsigned int i;

	memcpy((void *)&cec_mailbox, data, sizeof(struct st_cec_mailbox_data));

	if (cec_mailbox.cec_config & CEC_CFG_DBG_EN) {
		printf("cec_config:0x%x\n", cec_mailbox.cec_config);
		printf("phy_addr:0x%x\n", cec_mailbox.phy_addr);
		CEC_DBG_LOG("vendor_id:0x%x\n", cec_mailbox.vendor_id);
		CEC_DBG_LOG("osd_name:");
		for (i = 0; i < 16; i++)
			CEC_DBG_LOG(" 0x%x", cec_mailbox.osd_name[i]);
		CEC_DBG_LOG("\n");
	}

	return NULL;
}

static void write_ao(enum cec_reg_idx addr, unsigned int data)
{
	unsigned int real_addr;

	real_addr = cec_reg_tab[addr];

	if (real_addr == 0xffff) {
		CEC_DBG_LOG("%s no reg:0x%x", __func__, addr);
		return;
	}
#if CEC_FW_DEBUG
	//printf("%s :0x%x val:0x%x\n", __func__, real_addr, data);
#endif
	REG32(real_addr) = data;
}

static unsigned int read_ao(enum cec_reg_idx addr)
{
	unsigned int real_addr;
	unsigned int data;

	real_addr = cec_reg_tab[addr];

	if (real_addr == 0xffff) {
		CEC_DBG_LOG("%s no reg:0x%x\n", __func__, addr);
		return 0x0;
	}

	data = REG32(real_addr);
#if CEC_FW_DEBUG
	//printf("%s :0x%x val:0x%x\n", __func__, real_addr, data);
#endif
	return data;
}

static unsigned long cecb_rd_reg(unsigned long addr)
{
	unsigned long data32;
	unsigned int timeout = 0;

	data32 = 0;
	data32 |= 0 << 16; // [16]   cec_reg_wr
	data32 |= 0 << 8; // [15:8] cec_reg_wrdata
	data32 |= addr << 0; // [7:0]  cec_reg_addr
	write_ao(CECB_REG_RW_REG, data32);
	while (data32 & (1 << 23)) {
		if (timeout++ > 500) {
			CEC_DBG_LOG("cecb r reg 0x%x fail\n", (unsigned int)addr);
			break;
		}
		data32 = read_ao(CECB_REG_RW_REG); /*REG32(CECB_RW_REG);*/
	}
	data32 = ((read_ao(CECB_REG_RW_REG)) >> 24) & 0xff;

	return data32;
} /* cecb_rd_reg */

static void cecb_wr_reg(unsigned long addr, unsigned long data)
{
	unsigned long data32;
	unsigned int timeout = 0;

	data32 = read_ao(CECB_REG_RW_REG);
	while (data32 & (1 << 23)) {
		if (timeout++ > 200) {
			CEC_DBG_LOG("cecb w reg 0x%x fail\n", (unsigned int)addr);
			break;
		}
		/*data32 = REG32(CECB_RW_REG);*/
		data32 = read_ao(CECB_REG_RW_REG);
	}

	data32 = 0;
	data32 |= 1 << 16; // [16]   cec_reg_wr
	data32 |= data << 8; // [15:8] cec_reg_wrdata
	data32 |= addr << 0; // [7:0]  cec_reg_addr
	write_ao(CECB_REG_RW_REG, data32);
} /* aocec_wr_only_reg */

static inline void cecb_set_bits(uint32_t reg, uint32_t bits, uint32_t start, uint32_t len)
{
	unsigned int tmp;

	tmp = cecb_rd_reg(reg);
	tmp &= ~(((1 << len) - 1) << start);
	tmp |= (bits << start);
	cecb_wr_reg(reg, tmp);
}

#if (CEC_IP != CEC_B)
static unsigned long ceca_rd_reg(unsigned long addr)
{
	unsigned long data32;
	unsigned int timeout = 0;

	data32 = 0;
	data32 |= 0 << 16; // [16]   cec_reg_wr
	data32 |= 0 << 8; // [15:8] cec_reg_wrdata
	data32 |= addr << 0; // [7:0]  cec_reg_addr
	write_ao(CECA_REG_RW_REG, data32);
	while (data32 & (1 << 23)) {
		if (timeout++ > 500) {
			CEC_DBG_LOG("cecb r reg 0x%x fail\n", (unsigned int)addr);
			break;
		}
		data32 = read_ao(CECA_REG_RW_REG);
	}
	data32 = ((read_ao(CECA_REG_RW_REG)) >> 24) & 0xff;

	return data32;
} /* cecb_rd_reg */

static void ceca_wr_reg(unsigned long addr, unsigned long data)
{
	unsigned long data32;
	unsigned int timeout = 0;

	data32 = read_ao(CECA_REG_RW_REG);
	while (data32 & (1 << 23)) {
		if (timeout++ > 200) {
			CEC_DBG_LOG("cecb w reg 0x%x fail\n", (unsigned int)addr);
			break;
		}
		data32 = read_ao(CECA_REG_RW_REG);
	}

	data32 = 0;
	data32 |= 1 << 16; // [16]   cec_reg_wr
	data32 |= data << 8; // [15:8] cec_reg_wrdata
	data32 |= addr << 0; // [7:0]  cec_reg_addr
	write_ao(CECA_REG_RW_REG, data32);
} /* aocec_wr_only_reg */
#endif

static void cec_set_reg_bits(enum cec_reg_idx addr, unsigned int value, unsigned int offset,
			     unsigned int len)
{
	unsigned int data32 = 0;

	data32 = read_ao(addr); //REG32(addr);
	data32 &= ~(((1 << len) - 1) << offset);
	data32 |= (value & ((1 << len) - 1)) << offset;
	//REG32(addr) = data32;
	write_ao(addr, data32);
}

#if CEC_REG_DEBUG
static void dump_cec_reg(void)
{
	u32 i = 0;
	unsigned char reg;
	unsigned int reg32;

	if (cec_ip == CEC_B) {
		reg32 = read_ao(CECB_REG_CLK_CNTL_REG0);
		printf("CECB_CLK_CNTL0:0x%x\n", reg32);
		reg32 = read_ao(CECB_REG_CLK_CNTL_REG1);
		printf("CECB_CLK_CNTL1:0x%x\n", reg32);
		reg32 = read_ao(CECB_REG_GEN_CNTL);
		printf("CECB_GEN_CNTL:0x%x\n", reg32);
		reg32 = read_ao(CECB_REG_RW_REG);
		printf("CECB_RW:0x%x\n", reg32);
		reg32 = read_ao(CECB_REG_INTR_MASKN);
		printf("CECB_INT_MASKN:0x%x\n", reg32);
		reg32 = read_ao(CECB_REG_INTR_STAT);
		printf("CECB_INT_STAT:0x%x\n", reg32);

		printf("CECB_CTRL:0x%x\n", cecb_rd_reg(DWC_CECB_CTRL));
		printf("CECB_CTRL2:0x%x\n", cecb_rd_reg(DWC_CECB_CTRL2));
		printf("CECB_MASK:0x%x\n", cecb_rd_reg(DWC_CECB_INTR_MASK));
		printf("CECB_ADDR_L:0x%x\n", cecb_rd_reg(DWC_CECB_LADD_LOW));
		printf("CECB_ADDR_H:0x%x\n", cecb_rd_reg(DWC_CECB_LADD_HIGH));
		printf("CECB_TX_CNT:0x%x\n", cecb_rd_reg(DWC_CECB_TX_CNT));
		printf("CECB_RX_CNT:0x%x\n", cecb_rd_reg(DWC_CECB_RX_CNT));
		printf("CECB_STAT0:0x%x\n", cecb_rd_reg(DWC_CECB_STAT0));
		printf("CECB_LOCK:0x%x\n", cecb_rd_reg(DWC_CECB_LOCK_BUF));
		printf("CECB_WKUPCTRL:0x%x\n", cecb_rd_reg(DWC_CECB_WAKEUPCTRL));

		printf("CECB_RX buffer:");
		for (i = 0; i < 16; i++) {
			reg = cecb_rd_reg(DWC_CECB_RX_DATA00 + i);
			printf(" 0x%x", reg);
		}
		printf("\n");
		printf("CECB_TX buffer:");
		for (i = 0; i < 16; i++) {
			reg = cecb_rd_reg(DWC_CECB_TX_DATA00 + i);
			printf(" 0x%x", reg);
		}
	} else {
		reg32 = read_ao(CECA_REG_CLK_CNTL_REG0);
		printf("CECA_CLK_CNTL0:0x%x\n", reg32);
		reg32 = read_ao(CECA_REG_CLK_CNTL_REG1);
		printf("CECA_CLK_CNTL1:0x%x\n", reg32);
		reg32 = read_ao(CECA_REG_GEN_CNTL);
		printf("CECA_GEN_CNTL:0x%x\n", reg32);
		reg32 = read_ao(CECA_REG_RW_REG);
		printf("CECA_RW:0x%x\n", reg32);
		reg32 = read_ao(CECA_REG_INTR_MASKN);
		printf("CECA_INT_MASKN:0x%x\n", reg32);
		reg32 = read_ao(CECA_REG_INTR_STAT);
		printf("CECA_INT_STAT:0x%x\n", reg32);

		for (i = 0; i < ARRAY_SIZE(ceca_reg_name1); i++)
			printf("%s:0x%x\n", ceca_reg_name1[i], ceca_rd_reg(i + 0x10));

		for (i = 0; i < ARRAY_SIZE(ceca_reg_name2); i++)
			printf("%s:0x%x\n", ceca_reg_name2[i], ceca_rd_reg(i + 0x90));

		for (i = 0; i < ARRAY_SIZE(ceca_reg_name3); i++)
			printf("%s:0x%x\n", ceca_reg_name3[i], ceca_rd_reg(i + 0xa0));
	}
	printf("\n");
}
#endif


/* OTP message */
static void *cec_get_wakeup_info1(void *msg)
{
	u32 val;

	/*val = cec_wakup.wk_logic_addr | (cec_wakup.wk_phy_addr << 8) |*/
	/*	(cec_wakup.wk_port_id << 24);*/
	val = read_ao(CEC_REG_STICK_DATA1);
	/* need to clear wakeup info after read,
	 * avoid it's mis-used in next wakeup
	 */
	write_ao(CEC_REG_STICK_DATA1, 0);
	*(u32 *)msg = val;
	//printf("[%s]: info=0x%x\n", __func__, val);

	return NULL;
}

/* active source message */
static void *cec_get_wakeup_info2(void *msg)
{
	u32 val;

	val = read_ao(CEC_REG_STICK_DATA2);
	/* need to clear wakeup info after read,
	 * avoid it's mis-used in next wakeup
	 */
	write_ao(CEC_REG_STICK_DATA2, 0);
	*(u32 *)msg = val;
	//printf("[%s]: info=0x%x\n", __func__, val);

	return NULL;
}

static void cec_enable_irq(u32 onoff)
{
#if (CEC_IP == CEC_B)
		if (onoff) {
			/*enable the interrupt*/
			/*REG32(CECB_INTR_MASKN) = CECB_IRQ_EN_MASK;*/
			write_ao(CECB_REG_INTR_MASKN, CECB_IRQ_EN_MASK);
			cecb_wr_reg(DWC_CECB_WAKEUPCTRL, WAKEUP_DIS_MASK);
		} else {
			/*REG32(CECB_INTR_MASKN) = 0;*/
			write_ao(CECB_REG_INTR_MASKN, 0);
			cecb_wr_reg(DWC_CECB_WAKEUPCTRL, WAKEUP_DIS_MASK);
		}
#else
		if (onoff)
			cec_set_reg_bits(CECA_REG_INTR_MASKN, 0x6, 0, 3);
		else
			cec_set_reg_bits(CECA_REG_INTR_MASKN, 0x0, 0, 3);
#endif
	/*printf("%s cec_ip:%d\n", __func__);*/
}

static void cec_clear_int_sts(void)
{
	unsigned int reg;

#if (CEC_IP == CEC_B)
		reg = read_ao(CECB_REG_INTR_STAT);
		if (reg)
			write_ao(CECB_REG_INTR_CLR, reg);
#else
		reg = read_ao(CECA_REG_INTR_STAT);
		if (reg)
			write_ao(CECA_REG_INTR_CLR, reg);
#endif
}

static void cec_set_pin_mux(void)
{
	xPinmuxSet(CEC_PIN_MX, CEC_PIN_FUNC);
	printf("%s pin mux:0x%x func:0x%x\n", __func__, CEC_PIN_MX, CEC_PIN_FUNC);
}

#if (CEC_IP == CEC_B)
static void cecb_hw_reset(void)
{
#if (CEC_IP == CEC_B)
	unsigned int reg;
	unsigned int data32;

	//printf("cecb reset\n");
	reg = (0 << 31) | (0 << 30) | (1 << 28) | /* clk_div0/clk_div1 in turn */
	      ((732 - 1) << 12) | /* Div_tcnt1 */
	      ((733 - 1) << 0); /* Div_tcnt0 */
	/*REG32(CLKCTRL_CECB_CTRL0) = reg;*/
	write_ao(CECB_REG_CLK_CNTL_REG0, reg);
	reg = (0 << 13) | ((11 - 1) << 12) | ((8 - 1) << 0);
	/*REG32(CLKCTRL_CECB_CTRL1) = reg;*/
	write_ao(CECB_REG_CLK_CNTL_REG1, reg);

	reg = read_ao(CECB_REG_CLK_CNTL_REG0); /*REG32(CLKCTRL_CECB_CTRL0);*/
	reg |= (1 << 31);
	/*REG32(CLKCTRL_CECB_CTRL0) = reg;*/
	write_ao(CECB_REG_CLK_CNTL_REG0, reg);

	/*_udelay(200);*/
	reg |= (1 << 30);
	/*REG32(CLKCTRL_CECB_CTRL0) = reg;*/
	write_ao(CECB_REG_CLK_CNTL_REG0, reg);

	data32 = 0;
	data32 |= (7 << 12); /* filter_del */
	data32 |= (1 << 8); /* filter_tick: 1us */
	data32 |= (1 << 3); /* enable system clock */
	data32 |= 0 << 1; /* [2:1]	cntl_clk: */
	/* 0=Disable clk (Power-off mode); */
	/* 1=Enable gated clock (Normal mode); */
	/* 2=Enable free-run clk (Debug mode). */
	data32 |= 1 << 0; /* [0]	  sw_reset: 1=Reset */
	/*REG32(CECB_GEN_CNTL) = data32;*/
	write_ao(CECB_REG_GEN_CNTL, data32);
	/* Enable gated clock (Normal mode). */
	cec_set_reg_bits(CECB_REG_GEN_CNTL, 1, 1, 1);
	/* Release SW reset */
	cec_set_reg_bits(CECB_REG_GEN_CNTL, 0, 0, 1);

	reg = 0;
	reg |= (0 << 6); /*curb_err_init*/
	reg |= (0 << 5); /*en_chk_sbitlow*/
	reg |= (2 << 0); /*rise_del_max*/
	cecb_wr_reg(DWC_CECB_CTRL2, reg);
	cec_set_pin_mux();

	cec_clear_int_sts();
	/*enable the interrupt*/
	cec_enable_irq(1);
	cec_delay(200);
#endif
}
#endif

#if (CEC_IP != CEC_B)
static u32 ceca_hw_reset(void)
{
#if (CEC_IP == CEC_A)
	unsigned int reg;
	unsigned int data32;

	printf("ceca reset\n");
	reg = (0 << 31) | (0 << 30) | (1 << 28) | /* clk_div0/clk_div1 in turn */
	      ((732 - 1) << 12) | /* Div_tcnt1 */
	      ((733 - 1) << 0); /* Div_tcnt0 */
	write_ao(CECA_REG_CLK_CNTL_REG0, reg);
	reg = (0 << 13) | ((11 - 1) << 12) | ((8 - 1) << 0);
	write_ao(CECA_REG_CLK_CNTL_REG1, reg);

	reg = read_ao(CECA_REG_CLK_CNTL_REG0);
	reg |= (1 << 31);
	write_ao(CECA_REG_CLK_CNTL_REG0, reg);

	cec_delay(200);
	reg |= (1 << 30);
	write_ao(CECA_REG_CLK_CNTL_REG0, reg);

	data32 = 0;
	data32 |= (7 << 12); /* filter_del */
	data32 |= (1 << 8); /* filter_tick: 1us */
	data32 |= (1 << 3); /* enable system clock */
	data32 |= 0 << 1; /* [2:1]	cntl_clk: */
	/* 0=Disable clk (Power-off mode); */
	/* 1=Enable gated clock (Normal mode); */
	/* 2=Enable free-run clk (Debug mode). */
	data32 |= 1 << 0; /* [0]	  sw_reset: 1=Reset */
	write_ao(CECA_REG_GEN_CNTL, data32);
	/* Enable gated clock (Normal mode). */
	cec_set_reg_bits(CECA_REG_GEN_CNTL, 1, 1, 1);
	/* Release SW reset */
	cec_set_reg_bits(CECA_REG_GEN_CNTL, 0, 0, 1);

	cec_set_pin_mux();

	cec_clear_int_sts();
	/*enable the interrupt*/
	cec_enable_irq(1);
	cec_delay(200);
#endif
	return 0;
}
#endif

static void cec_hw_reset(void)
{
#if (CEC_IP == CEC_B)
	cecb_hw_reset();
#else
	ceca_hw_reset();
#endif
}

static void remote_cecb_ll_rx(void)
{
	int i;
	int len;
	struct cec_msg_buf rx_buf;

	len = cecb_rd_reg(DWC_CECB_RX_CNT);
	if (len > 16)
		len = 16;
	//printf("cec R:");
	for (i = 0; i < len; i++) {
		//cec_msg.buf[cec_msg.rx_write_pos].msg[i] = cecb_rd_reg(DWC_CECB_RX_DATA00 + i);
		//printf(" 0x%02x", cec_msg.buf[cec_msg.rx_write_pos].msg[i]);
		rx_buf.msg[i] = cecb_rd_reg(DWC_CECB_RX_DATA00 + i);
		//printf(" 0x%02x", rx_buf.msg[i]);
	}
	/* clr CEC lock bit */
	cecb_wr_reg(DWC_CECB_LOCK_BUF, 0);
	//cec_msg.buf[cec_msg.rx_write_pos].msg_len = len;
	rx_buf.msg_len = len;
	if (len > 1)
		xQueueSendToBackFromISR(cec_rx_msg_queue, &rx_buf, &xHigherPriorityTaskWoken);
	//printf("\n");
}

#if (CEC_IP != CEC_B)
static u32 ceca_rx_buf_clear(void)
{
	ceca_wr_reg(CECA_RX_CLEAR_BUF, 0x1);
	ceca_wr_reg(CECA_RX_CLEAR_BUF, 0x0);

	return 0;
}

static unsigned char remote_ceca_ll_rx(void)
{
	int i;
	int len;

	len = ceca_rd_reg(CECA_RX_MSG_LENGTH) + 1;
	if (len > 16)
		len = 16;
	printf("cec R:");
	for (i = 0; i < len; i++) {
		cec_msg.buf[cec_msg.rx_write_pos].msg[i] = ceca_rd_reg(CECA_RX_MSG_0_HEADER + i);
		printf(" 0x%02x", cec_msg.buf[cec_msg.rx_write_pos].msg[i]);
	}

	write_ao(CECA_REG_INTR_CLR, (1 << 2));
	ceca_wr_reg(CECA_RX_MSG_CMD, RX_ACK_CURRENT);
	ceca_wr_reg(CECA_RX_MSG_CMD, RX_NO_OP);
	ceca_rx_buf_clear();
	cec_msg.buf[cec_msg.rx_write_pos].msg_len = len;
	printf("\n");
	return 0;
}
#endif

static void remote_cec_ll_rx(void)
{
#if (CEC_IP == CEC_B)
		remote_cecb_ll_rx();
#else
		remote_ceca_ll_rx();
#endif
}

static void cec_buf_clear(void)
{
	int i;

	for (i = 0; i < 16; i++)
		cec_msg.buf[cec_msg.rx_read_pos].msg[i] = 0;
}

static void cec_tx_buf_init(void)
{
	int i, j;

	for (j = 0; j < CEX_TX_MSG_BUF_NUM; j++) {
		for (i = 0; i < 16; i++)
			cec_tx_msgs.msg[j].buf[i] = 0;
		cec_tx_msgs.msg[j].retry = 0;
		cec_tx_msgs.msg[j].len = 0;
	}
}

static void cec_queue_tx_msg(unsigned char *msg, unsigned char len)
{
	int s_idx, q_idx;

	s_idx = cec_tx_msgs.send_idx;
	q_idx = cec_tx_msgs.queue_idx;
	if (((q_idx + 1) & CEC_TX_MSG_BUF_MASK) == s_idx) {
		CEC_DBG_LOG("tx buffer full, abort msg\n");
		cec_reset_addr();
		return;
	}
	if (len && msg) {
		cec_memcpy(cec_tx_msgs.msg[q_idx].buf, msg, len);
		cec_tx_msgs.msg[q_idx].len = len;
		cec_tx_msgs.queue_idx = (q_idx + 1) & CEC_TX_MSG_BUF_MASK;
	}
}

static void cecb_triggle_tx(unsigned char *msg, unsigned char len)
{
	int i = 0, lock;

	while (1) {
		/* send is in process */
		lock = cecb_rd_reg(DWC_CECB_LOCK_BUF);
		if (lock) {
			CEC_DBG_LOG("rx msg in tx\n");
			return;
		}
		if (cecb_rd_reg(DWC_CECB_CTRL) & 0x01)
			i++;
		else
			break;
		if (i > 25) {
			CEC_DBG_LOG("lock:0x%x, wait busy timeout\n", lock);
			return;
		}
		cec_delay(50);
	}

	printf("cec T:");
	for (i = 0; i < len; i++) {
		cecb_wr_reg(DWC_CECB_TX_DATA00 + i, msg[i]);
		printf(" 0x%02x", msg[i]);
	}
	printf("\n");

	/* start send */
	cecb_wr_reg(DWC_CECB_TX_CNT, len);
	cecb_set_bits(DWC_CECB_CTRL, 3, 0, 3);
}

#if (CEC_IP != CEC_B)
static int ceca_triggle_tx(unsigned char *msg, unsigned char len)
{
	int i = 0 /*, lock*/;
	unsigned int j = 40;
	unsigned int tx_stat;
	static int cec_timeout_cnt = 1;

	while (1) {
		/*check idle*/
		tx_stat = ceca_rd_reg(CECA_TX_MSG_STATUS);
		if (tx_stat != TX_BUSY)
			break;

		if (!(j--)) {
			CEC_DBG_LOG("ceca waiting busy timeout\n");
			ceca_wr_reg(CECA_TX_MSG_CMD, TX_ABORT);
			cec_timeout_cnt++;
			if (cec_timeout_cnt > 0x08)
				cec_hw_reset();
			break;
		}

		cec_delay(50);
	}

	tx_stat = ceca_rd_reg(CECA_TX_MSG_STATUS);
	if (tx_stat == TX_IDLE || tx_stat == TX_DONE) {
		CEC_DBG_LOG("cec T:");
		for (i = 0; i < len; i++) {
			ceca_wr_reg(CECA_TX_MSG_0_HEADER + i, msg[i]);
			CEC_DBG_LOG(" 0x%02x", msg[i]);
		}
		CEC_DBG_LOG("\n");

		ceca_wr_reg(CECA_TX_MSG_LENGTH, len - 1);
		ceca_wr_reg(CECA_TX_MSG_CMD, TX_REQ_CURRENT);
	} else {
		CEC_DBG_LOG("err tx state 0x%x\n", tx_stat);
	}

	return 0;
}
#endif

static void cec_triggle_tx(unsigned char *msg, unsigned char len)
{
#if (CEC_IP == CEC_B)
		cecb_triggle_tx(msg, len);
#else
		ceca_triggle_tx(msg, len);
#endif
}

static void remote_cec_ll_tx(unsigned char *msg, unsigned char len)
{
	cec_queue_tx_msg(msg, len);
	cec_triggle_tx(msg, len);
}

static int cecb_check_irq_sts(void)
{
	unsigned int reg = TX_IDLE;
	unsigned int ret = TX_IDLE;
	unsigned int cnt = 0;

	while (cec_tx_msgs.queue_idx != cec_tx_msgs.send_idx) {
		reg = read_ao(CECB_REG_INTR_STAT);
		if (reg)
			write_ao(CECB_REG_INTR_CLR, reg);

		if (reg & CECB_IRQ_TX_DONE) {
			ret = TX_DONE;
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			printf("tx:TX_DONE %d\n", cnt);
			break;
		}

		if (reg & CECB_IRQ_TX_NACK) {
			ret = TX_ERROR;
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			CEC_DBG_LOG("tx:TX_NACK %d\n", cnt);
			break;
		}
		if (reg & CECB_IRQ_TX_ARB_LOST) {
			ret = TX_BUSY;
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			CEC_DBG_LOG("tx:TX_ABT_LOST %d\n", cnt);
			break;
		}
		if (reg & CECB_IRQ_TX_ERR_INITIATOR) {
			ret = TX_BUSY;
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			CEC_DBG_LOG("tx:TX_ERR_INIT %d\n", cnt);
			break;
		}

		if (cnt++ >= 200) {
			CEC_DBG_LOG("%s time out %d\n", __func__, cnt);
			/* cnt = 0; */
			break;
		}
		cec_delay(200);
	}

	return ret;
}

#if (CEC_IP != CEC_B)
static int ceca_check_irq_sts(void)
{
	unsigned int reg;
	unsigned int ret = TX_IDLE;
	unsigned int cnt = 0;
	unsigned int int_st;

	while (cec_tx_msgs.queue_idx != cec_tx_msgs.send_idx) {
		int_st = read_ao(CECA_REG_INTR_STAT);
		if (int_st)
			write_ao(CECA_REG_INTR_CLR, int_st);
		else

			reg = ceca_rd_reg(CECA_TX_MSG_STATUS);
		if (reg == TX_DONE) {
			ret = TX_DONE;
			ceca_wr_reg(CECA_TX_MSG_CMD, TX_NO_OP);
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			//printf("ping_cec_ll_tx:TX_DONE\n");
			break;
		}

		if (reg == TX_ERROR) {
			ret = TX_ERROR;
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			ceca_wr_reg(CECA_TX_MSG_CMD, TX_NO_OP);
			//printf("ping_cec_ll_tx:TX_ERROR\n");
			break;
		}

		if (reg != TX_BUSY)
			break;

		if (cnt++ >= 200) {
			//printf("%s time out %d\n", __func__, cnt);
			/* cnt = 0; */
			break;
		}
		cec_delay(200);
	}

	return ret;
}
#endif

static int cec_check_irq_sts(void)
{
	unsigned int ret;

#if (CEC_IP == CEC_B)
		ret = cecb_check_irq_sts();
#else
		ret = ceca_check_irq_sts();
#endif
	return ret;
}

static void ping_cec_ll_tx(unsigned char *msg, unsigned char len)
{
	/*printf("ping: 0x%x\n", msg[0]);*/
	remote_cec_ll_tx(msg, len);
}

static unsigned char log_addr_to_devtye(unsigned int addr)
{
	static unsigned char addr_map[] = { DEVICE_TV,	     DEVICE_RECORDER, DEVICE_RECORDER,
					    DEVICE_TUNER,    DEVICE_PLAYBACK, DEVICE_AUDIO_SYSTEM,
					    DEVICE_TUNER,    DEVICE_TUNER,    DEVICE_PLAYBACK,
					    DEVICE_RECORDER, DEVICE_TUNER,    DEVICE_PLAYBACK,
					    DEVICE_RESERVED, DEVICE_RESERVED, DEVICE_TV };
	return addr_map[addr & 0xf];
}

static void cec_report_physical_address(void)
{
	unsigned char msg[5];

	msg[0] = ((cec_msg.log_addr & 0xf) << 4) | CEC_BROADCAST_ADDR;
	msg[1] = CEC_OC_REPORT_PHYSICAL_ADDRESS;
	msg[2] = (cec_mailbox.phy_addr >> 8) & 0xff;
	msg[3] = cec_mailbox.phy_addr & 0xff;
	msg[4] = log_addr_to_devtye(cec_msg.log_addr);

	remote_cec_ll_tx(msg, 5);
}

static void cec_report_device_power_status(int dst)
{
	unsigned char msg[3];

	msg[0] = ((cec_msg.log_addr & 0xf) << 4) | (dst & 0xf);
	msg[1] = CEC_OC_REPORT_POWER_STATUS;
	msg[2] = cec_msg.power_status;

	remote_cec_ll_tx(msg, 3);
}

static void cec_set_stream_path(void)
{
	unsigned char phy_addr_ab = (cec_mailbox.phy_addr >> 8) & 0xff;
	unsigned char phy_addr_cd = cec_mailbox.phy_addr & 0xff;

	if ((hdmi_cec_func_config >> CEC_FUNC_MASK) & 0x1) {
		if ((hdmi_cec_func_config >> AUTO_POWER_ON_MASK) & 0x1) {
			if ((phy_addr_ab == cec_msg.buf[cec_msg.rx_read_pos].msg[2]) &&
			    (phy_addr_cd == cec_msg.buf[cec_msg.rx_read_pos].msg[3])) {
				cec_msg.cec_power = 0x1;
				/* no need for playback dev wakeup */
				/* cec_msg.active_source = 1; */
				memset(cec_otp_msg, 0, sizeof(cec_otp_msg));
				cec_otp_msg[0] = cec_msg.buf[cec_msg.rx_read_pos].msg_len;
				memcpy(&cec_otp_msg[1], cec_msg.buf[cec_msg.rx_read_pos].msg,
				       cec_otp_msg[0]);
				cec_set_wk_msg(cec_otp_msg, cec_as_msg);
				CEC_DBG_LOG("%s power on\n", __func__);
			}
		}
	}
}

static int cec_routing_change(void)
{
	unsigned char phy_addr_ab = (cec_mailbox.phy_addr >> 8) & 0xff;
	unsigned char phy_addr_cd = cec_mailbox.phy_addr & 0xff;

	if ((hdmi_cec_func_config >> CEC_FUNC_MASK) & 0x1) {
		if ((hdmi_cec_func_config >> AUTO_POWER_ON_MASK) & 0x1) {
			/* wake up if routing destination is self */
			if ((phy_addr_ab == cec_msg.buf[cec_msg.rx_read_pos].msg[4]) &&
			    (phy_addr_cd == cec_msg.buf[cec_msg.rx_read_pos].msg[5])) {
				cec_msg.cec_power = 0x1;
				/* no need for playback dev wakeup */
				/* cec_msg.active_source = 1; */
				memset(cec_otp_msg, 0, sizeof(cec_otp_msg));
				cec_otp_msg[0] = cec_msg.buf[cec_msg.rx_read_pos].msg_len;
				memcpy(&cec_otp_msg[1], cec_msg.buf[cec_msg.rx_read_pos].msg,
				       cec_otp_msg[0]);
				cec_set_wk_msg(cec_otp_msg, cec_as_msg);
				CEC_DBG_LOG("%s power on\n", __func__);
			}
		}
	}
	return cec_msg.cec_power;
}

static void cec_device_vendor_id(void)
{
	unsigned char msg[5];
	unsigned int vendor_id = cec_mailbox.vendor_id;

	msg[0] = ((cec_msg.log_addr & 0xf) << 4) | CEC_BROADCAST_ADDR;
	msg[1] = CEC_OC_DEVICE_VENDOR_ID;
	msg[2] = (vendor_id >> 16) & 0xff;
	msg[3] = (vendor_id >> 8) & 0xff;
	msg[4] = (vendor_id >> 0) & 0xff;

	remote_cec_ll_tx(msg, 5);
}

//static void cec_menu_status_smp(int menu_status, int dst)
//{
//	unsigned char msg[3];
//
//	msg[0] = ((cec_msg.log_addr & 0xf) << 4) | (dst & 0xf);
//	msg[1] = CEC_OC_MENU_STATUS;
//	msg[2] = menu_status;
//
//	remote_cec_ll_tx(msg, 3);
//}

//static void cec_give_deck_status(int dst)
//{
//	unsigned char msg[3];
//
//	msg[0] = ((cec_msg.log_addr & 0xf) << 4) | (dst & 0xf);
//	msg[1] = CEC_OC_DECK_STATUS;
//	msg[2] = 0x1a;
//
//	remote_cec_ll_tx(msg, 3);
//}

static void cec_set_osd_name(int dst)
{
	unsigned char msg[16];
	unsigned char osd_len = cec_mailbox.osd_name[15];

	msg[0] = ((cec_msg.log_addr & 0xf) << 4) | (dst & 0xf);
	msg[1] = CEC_OC_SET_OSD_NAME;
	if (osd_len > 0 && osd_len <= 14) {
		cec_memcpy(&msg[2], cec_mailbox.osd_name, osd_len);
	} else {
		osd_len = cec_strlen(CONFIG_CEC_OSD_NAME);
		cec_memcpy(&msg[2], CONFIG_CEC_OSD_NAME, osd_len);
	}

	remote_cec_ll_tx(msg, osd_len + 2);
}

static void cec_get_version(int dst)
{
	unsigned char dest_log_addr = cec_msg.log_addr & 0xf;
	unsigned char msg[3];

	if (0xf != dest_log_addr) {
		msg[0] = ((cec_msg.log_addr & 0xf) << 4) | (dst & 0xf);
		msg[1] = CEC_OC_CEC_VERSION;
		msg[2] = CEC_VERSION_14A;
		remote_cec_ll_tx(msg, 3);
	}
}

static int check_addr(int phy_addr)
{
	unsigned int local_addr = (cec_mailbox.phy_addr) & 0xffff;
	unsigned int i, mask = 0xf000, a, b;

	for (i = 0; i < 4; i++) {
		if (!(local_addr & mask))
			break;
		a = local_addr & mask;
		b = phy_addr & mask;
		if (a != b) { // node is not same
			CEC_DBG_LOG("addr fail 1\n");
			return 0;
		}
		mask >>= 4;
	}
	CEC_DBG_LOG("addr ok\n");
	return 1;
}

static int is_playback_dev(int addr)
{
	if (addr != CEC_PLAYBACK_DEVICE_1_ADDR && addr != CEC_PLAYBACK_DEVICE_2_ADDR &&
	    addr != CEC_PLAYBACK_DEVICE_3_ADDR) {
		return 0;
	}
	return 1;
}

static int is_audio_system_dev(int addr)
{
	if ((addr & 0xf) == CEC_AUDIO_SYSTEM_ADDR)
		return 1;

	return 0;
}

/* kernel will recovery the port info from msg. only for backup */
static void cec_save_port_id(void)
{
	unsigned int phy_addr;
	int i, port_id;

	phy_addr = cec_wakup.wk_phy_addr;
	//printf("save port id\n");
	if ((phy_addr == 0xFFFF) || ((phy_addr & 0xF000) == 0)) {
		cec_wakup.wk_port_id = 0xFF;
		return;
	}

	for (i = 0; i < PHY_ADDR_LEN; i++) {
		port_id = (phy_addr >> (PHY_ADDR_LEN - i - 1) * 4) & 0xF;
		if (port_id == 0) {
			port_id = (phy_addr >> (PHY_ADDR_LEN - i) * 4) & 0xF;
			break;
		}
	}
	cec_wakup.wk_port_id = port_id;
}

static void cec_handle_message(void)
{
	unsigned char opcode;
	unsigned char source;
	unsigned int phy_addr;
	struct cec_msg_buf tmp_msg;

	//get msg from queue
	if (xQueueReceive(cec_rx_msg_queue, (void *)&tmp_msg, 0)) {
		memcpy(cec_msg.buf[cec_msg.rx_read_pos].msg, tmp_msg.msg, tmp_msg.msg_len);
		cec_msg.buf[cec_msg.rx_read_pos].msg_len = tmp_msg.msg_len;
	} else {
		return;
	}

	source = (cec_msg.buf[cec_msg.rx_read_pos].msg[0] >> 4) & 0xf;
	if ((hdmi_cec_func_config & CEC_CFG_FUNC_EN) &&
	    (cec_msg.buf[cec_msg.rx_read_pos].msg_len > 1)) {
		opcode = cec_msg.buf[cec_msg.rx_read_pos].msg[1];
		printf("handl:0x%02x\n", opcode);
		switch (opcode) {
		case CEC_OC_GET_CEC_VERSION:
			cec_get_version(source);
			break;
//		case CEC_OC_GIVE_DECK_STATUS:
//			cec_give_deck_status(source);
//			break;
		case CEC_OC_GIVE_PHYSICAL_ADDRESS:
			cec_report_physical_address();
			break;
		case CEC_OC_GIVE_DEVICE_VENDOR_ID:
			cec_device_vendor_id();
			break;
		case CEC_OC_GIVE_OSD_NAME:
			cec_set_osd_name(source);
			break;
		case CEC_OC_SET_STREAM_PATH:
			cec_set_stream_path();
			break;
		case CEC_OC_ROUTING_CHANGE:
			cec_routing_change();
			break;
		case CEC_OC_GIVE_DEVICE_POWER_STATUS:
			cec_report_device_power_status(source);
			break;
		case CEC_OC_USER_CONTROL_PRESSED:
			if (((hdmi_cec_func_config >> CEC_FUNC_MASK) & 0x1) &&
			    ((hdmi_cec_func_config >> AUTO_POWER_ON_MASK) & 0x1) &&
			    (cec_msg.buf[cec_msg.rx_read_pos].msg_len == 3) &&
			    ((0x40 == cec_msg.buf[cec_msg.rx_read_pos].msg[2]) ||
			     (0x6d == cec_msg.buf[cec_msg.rx_read_pos].msg[2]) ||
			     (0x09 == cec_msg.buf[cec_msg.rx_read_pos].msg[2]))) {
				cec_msg.cec_power = 0x1;
				memset(cec_otp_msg, 0, sizeof(cec_otp_msg));
				cec_otp_msg[0] = cec_msg.buf[cec_msg.rx_read_pos].msg_len;
				memcpy(&cec_otp_msg[1], cec_msg.buf[cec_msg.rx_read_pos].msg,
				       cec_otp_msg[0]);
				cec_set_wk_msg(cec_otp_msg, cec_as_msg);
				CEC_DBG_LOG("user power on\n");
			}
			break;
//		case CEC_OC_MENU_REQUEST:
//			cec_menu_status_smp(DEVICE_MENU_INACTIVE, source);
//			break;

		/* TV Wake up by image/text view on */
		case CEC_OC_IMAGE_VIEW_ON:
		case CEC_OC_TEXT_VIEW_ON:
			if (((hdmi_cec_func_config >> CEC_FUNC_MASK) & 0x1) &&
			    ((hdmi_cec_func_config >> AUTO_POWER_ON_MASK) & 0x1) &&
			    (!is_playback_dev(cec_msg.log_addr))) {
				/* request active source needed */
				phy_addr = 0xffff;
				cec_msg.cec_power = 0x1;
				cec_wakup.wk_logic_addr = source;
				cec_wakup.wk_phy_addr = phy_addr;
				memset(cec_otp_msg, 0, sizeof(cec_otp_msg));
				cec_otp_msg[0] = cec_msg.buf[cec_msg.rx_read_pos].msg_len;
				memcpy(&cec_otp_msg[1], cec_msg.buf[cec_msg.rx_read_pos].msg,
				       cec_otp_msg[0]);
				cec_set_wk_msg(cec_otp_msg, cec_as_msg);
				CEC_DBG_LOG("otp power on\n");
			}
			break;

		/* TV Wake up by active source*/
		case CEC_OC_ACTIVE_SOURCE:
			phy_addr = (cec_msg.buf[cec_msg.rx_read_pos].msg[2] << 8) |
				   (cec_msg.buf[cec_msg.rx_read_pos].msg[3] << 0);
			if (((hdmi_cec_func_config >> CEC_FUNC_MASK) & 0x1) &&
			    ((hdmi_cec_func_config >> AUTO_POWER_ON_MASK) & 0x1) &&
			    (!is_playback_dev(cec_msg.log_addr) && check_addr(phy_addr))) {
				cec_msg.cec_power = 0x1;
				cec_msg.active_source = 1;
				cec_wakup.wk_logic_addr = source;
				cec_wakup.wk_phy_addr = phy_addr;
				memset(cec_as_msg, 0, sizeof(cec_as_msg));
				cec_as_msg[0] = cec_msg.buf[cec_msg.rx_read_pos].msg_len;
				memcpy(&cec_as_msg[1], cec_msg.buf[cec_msg.rx_read_pos].msg,
				       cec_as_msg[0]);
				cec_set_wk_msg(cec_otp_msg, cec_as_msg);
				CEC_DBG_LOG("active src power on:0x%x\n", phy_addr);
			}
			break;
		case CEC_OC_SYSTEM_AUDIO_MODE_REQUEST:
			/* soundbar will wakeup when receive this msg */
			if (((hdmi_cec_func_config >> CEC_FUNC_MASK) & 0x1) &&
			    ((hdmi_cec_func_config >> AUTO_POWER_ON_MASK) & 0x1) &&
			    is_audio_system_dev(cec_msg.log_addr)) {
				phy_addr = 0xffff;
				cec_msg.cec_power = 0x1;
				cec_wakup.wk_logic_addr = source;
				cec_wakup.wk_phy_addr = phy_addr;
				memset(cec_otp_msg, 0, sizeof(cec_otp_msg));
				cec_otp_msg[0] = cec_msg.buf[cec_msg.rx_read_pos].msg_len;
				if (cec_otp_msg[0] <= MAX_MSG)
					memcpy(&cec_otp_msg[1],
						cec_msg.buf[cec_msg.rx_read_pos].msg,
						cec_otp_msg[0]);
				cec_set_wk_msg(cec_otp_msg, cec_as_msg);
				CEC_DBG_LOG("system audio mode request wakeup\n");
			}
			break;
		default:
			break;
		}
	}
}

static void cec_set_log_addr(int addr)
{
#if (CEC_IP == CEC_B)
		cecb_wr_reg(DWC_CECB_LADD_LOW, 0);
		cecb_wr_reg(DWC_CECB_LADD_HIGH, 0x00);
		if (addr > 15)
			return;
		if ((addr & 0x0f) < 8)
			cecb_wr_reg(DWC_CECB_LADD_LOW, 1 << addr);
		else
			cecb_wr_reg(DWC_CECB_LADD_HIGH, (1 << (addr - 8)) /* | 0x80*/);
#else
		ceca_wr_reg(CECA_LOGICAL_ADDR0, 0);
		ceca_wr_reg(CECA_LOGICAL_ADDR1, 0x00);
		if (addr > 15)
			return;
		if ((addr & 0x0f) < 8)
			ceca_wr_reg(CECA_LOGICAL_ADDR0, 1 << addr);
		else
			ceca_wr_reg(CECA_LOGICAL_ADDR1, (1 << (addr - 8)) /* | 0x80*/);
#endif
	cec_delay(100);
}

static void cec_reset_addr(void)
{
	int addr = cec_msg.log_addr;

	cec_hw_reset();
	cec_set_log_addr(addr);
}

static unsigned char cec_get_log_addr(void)
{
	int i, reg;

#if (CEC_IP == CEC_B)
		reg = cecb_rd_reg(DWC_CECB_LADD_LOW);
		reg = (cecb_rd_reg(DWC_CECB_LADD_HIGH) << 8) | reg;
		for (i = 0; i < 16; i++) {
			if (reg & (1 << i))
				break;
		}
		if (reg & 0x8000 && i < 16)
			return i + 16;
		else if (i < 16)
			return i;
#else
		reg = ceca_rd_reg(CECA_LOGICAL_ADDR0);
		reg = (ceca_rd_reg(CECA_LOGICAL_ADDR1) << 8) | reg;
		for (i = 0; i < 16; i++) {
			if (reg & (1 << i))
				break;
		}
		if (reg & 0x8000 && i < 16)
			return i + 16;
		else if (i < 16)
			return i;
#endif
	return 0xff;
}

#if (CEC_IP == CEC_B)
static void cecb_irq_handler(void)
{
	unsigned char s_idx;
	static int busy_count;
	int irq;

	irq = read_ao(CECB_REG_INTR_STAT);
	if (irq)
		write_ao(CECB_REG_INTR_CLR, irq);
	else
		return;

#if CEC_REG_DEBUG
	if (irq) {
		printf("irq sts:0x%x\n", irq);
		dump_cec_reg();
	}
#endif
	if (irq & CECB_IRQ_RX_EOM) {
		remote_cec_ll_rx();
//		(cec_msg.rx_write_pos == cec_msg.rx_buf_size - 1) ? (cec_msg.rx_write_pos = 0) :
//								    (cec_msg.rx_write_pos++);
#if CEC_REG_DEBUG
		printf("RX_OK\n");
#endif
	}
	if (irq & CECB_IRQ_RX_ERR_FOLLOWER) {
		//printf("RX_ERROR\n");
		cecb_wr_reg(DWC_CECB_LOCK_BUF, 0);
	}
	if (irq & CECB_IRQ_RX_WAKEUP) {
		//printf("rx wake up\n");
		cecb_wr_reg(DWC_CECB_WAKEUPCTRL, 0);
		/* TODO: wake up system if needed */
	}

	if (irq & CECB_IRQ_TX_DONE) {
		cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
		s_idx = cec_tx_msgs.send_idx;
		if (cec_tx_msgs.send_idx != cec_tx_msgs.queue_idx) {
			//printf("TX_OK\n");
			cec_triggle_tx(cec_tx_msgs.msg[s_idx].buf, cec_tx_msgs.msg[s_idx].len);
		} else {
#if CEC_REG_DEBUG
			printf("TX_END\n");
#endif
		}
		busy_count = 0;
	}

	if (irq & CECB_IRQ_TX_NACK) {
		CEC_DBG_LOG("@TX_NACK\n");
		s_idx = cec_tx_msgs.send_idx;
		if (cec_tx_msgs.msg[s_idx].retry < 2) {
			cec_tx_msgs.msg[s_idx].retry++;
			cec_triggle_tx(cec_tx_msgs.msg[s_idx].buf, cec_tx_msgs.msg[s_idx].len);
		} else {
			/*printf("TX retry too much, abort msg\n");*/
			cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
		}
		busy_count = 0;
	}

	if (irq & CECB_IRQ_TX_ERR_INITIATOR) {
		CEC_DBG_LOG("@TX_ERR_INIT\n");
		s_idx = cec_tx_msgs.send_idx;
		if (cec_tx_msgs.send_idx != cec_tx_msgs.queue_idx) { // triggle tx if idle
			cec_triggle_tx(cec_tx_msgs.msg[s_idx].buf, cec_tx_msgs.msg[s_idx].len);
		}
		busy_count = 0;
	}

	if (irq & CECB_IRQ_TX_ARB_LOST) {
		busy_count++;
		if (busy_count >= 2000) {
			CEC_DBG_LOG("busy too long, reset hw\n");
			cec_reset_addr();
			busy_count = 0;
		}
	}

//	if (cec_msg.rx_read_pos != cec_msg.rx_write_pos)
//		cec_handle_message();
}
#endif

#if (CEC_IP != CEC_B)
static u32 ceca_irq_handler(void)
{
	unsigned char s_idx;
	static int busy_count;
	int irq;

	irq = read_ao(CECA_REG_INTR_STAT);
	if (irq)
		write_ao(CECA_REG_INTR_CLR, irq);
	else
		return 0;
#if CEC_REG_DEBUG
	if (irq) {
		printf("cec a irq sts:0x%x\n", irq);
		//dump_cec_reg();
	}
#endif

	if (0xf == ceca_rd_reg(CECA_RX_NUM_MSG)) {
		ceca_wr_reg(CECA_RX_CLEAR_BUF, 0x1);
		ceca_wr_reg(CECA_RX_CLEAR_BUF, 0x0);
		ceca_wr_reg(CECA_RX_MSG_CMD, RX_ACK_CURRENT);
		ceca_wr_reg(CECA_RX_MSG_CMD, RX_NO_OP);
		printf("error:hw_buf overflow\n");
	}

	switch (ceca_rd_reg(CECA_RX_MSG_STATUS)) {
	case RX_DONE:
		if (1 == ceca_rd_reg(CECA_RX_NUM_MSG)) {
			remote_cec_ll_rx();
			(cec_msg.rx_write_pos == cec_msg.rx_buf_size - 1) ?
				(cec_msg.rx_write_pos = 0) :
				(cec_msg.rx_write_pos++);
		}
		ceca_wr_reg(CECA_RX_MSG_CMD, RX_ACK_CURRENT);
		ceca_wr_reg(CECA_RX_MSG_CMD, RX_NO_OP);
		printf("RX_OK\n");
		break;
	case RX_ERROR:
		printf("RX_ERROR\n");
		if (TX_ERROR == ceca_rd_reg(CECA_TX_MSG_STATUS)) {
			printf("TX_ERROR\n");
			cec_reset_addr();
		} else {
			printf("TX_other\n");
			ceca_wr_reg(CECA_RX_MSG_CMD, RX_ACK_CURRENT);
			ceca_wr_reg(CECA_RX_MSG_CMD, RX_NO_OP);
		}
		break;
	default:
		break;
	}

	switch (ceca_rd_reg(CECA_TX_MSG_STATUS)) {
	case TX_DONE:
		ceca_wr_reg(CECA_TX_MSG_CMD, TX_NO_OP);
		cec_tx_msgs.send_idx = (cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
		s_idx = cec_tx_msgs.send_idx;
		if (cec_tx_msgs.send_idx != cec_tx_msgs.queue_idx) {
			printf("TX_OK\n");
			cec_triggle_tx(cec_tx_msgs.msg[s_idx].buf, cec_tx_msgs.msg[s_idx].len);
		} else {
			printf("TX_END\n");
		}
		busy_count = 0;
		break;

	case TX_ERROR:
		printf("@TX_NACK\n");
		if (RX_ERROR == ceca_rd_reg(CECA_RX_MSG_STATUS)) {
			printf("@RX_ERROR\n");
			cec_reset_addr();
		} else {
			ceca_wr_reg(CECA_TX_MSG_CMD, TX_NO_OP);
			s_idx = cec_tx_msgs.send_idx;
			if (cec_tx_msgs.msg[s_idx].retry < 3) {
				cec_tx_msgs.msg[s_idx].retry++;
				cec_triggle_tx(cec_tx_msgs.msg[s_idx].buf,
					       cec_tx_msgs.msg[s_idx].len);
			} else {
				printf("TX retry too much, abort msg\n");
				cec_tx_msgs.send_idx =
					(cec_tx_msgs.send_idx + 1) & CEC_TX_MSG_BUF_MASK;
			}
		}
		busy_count = 0;
		break;

	case TX_IDLE:
		s_idx = cec_tx_msgs.send_idx;
		if (cec_tx_msgs.send_idx != cec_tx_msgs.queue_idx)
			cec_triggle_tx(cec_tx_msgs.msg[s_idx].buf, cec_tx_msgs.msg[s_idx].len);
		busy_count = 0;
		break;

	case TX_BUSY:
		busy_count++;
		if (busy_count >= 2000) {
			printf("busy too long, reset hw\n");
			cec_reset_addr();
			busy_count = 0;
		}
		break;

	default:
		break;
	}

	if (cec_msg.rx_read_pos != cec_msg.rx_write_pos)
		cec_handle_message();

	return 0;
}
#endif

static void cec_irq_handler(void)
{
#if (CEC_IP == CEC_B)
	cecb_irq_handler();
#else
	ceca_irq_handler();
#endif
}

static unsigned int *probe;
static unsigned int ping_state; /*0:send statue, 1:check irq state*/
static unsigned int idle_cnt;

static void cec_node_init(void)
{
	static unsigned int retry;
	/*static unsigned int regist_devs = 0;*/
	static unsigned char idx, sub_idx;
	unsigned int log_addr;
	int tx_stat;
	unsigned char msg[16];
	/*unsigned int kern_log_addr = (REG32(SYSCTRL_STATUS_REG1) >> 16) & 0xf;*/
	unsigned int kern_log_addr = (read_ao(CEC_REG_STS1) >> 16) & 0xf;
	unsigned int player_dev[3][3] = { { CEC_PLAYBACK_DEVICE_1_ADDR, CEC_PLAYBACK_DEVICE_2_ADDR,
					    CEC_PLAYBACK_DEVICE_3_ADDR },
					  { CEC_PLAYBACK_DEVICE_2_ADDR, CEC_PLAYBACK_DEVICE_3_ADDR,
					    CEC_PLAYBACK_DEVICE_1_ADDR },
					  { CEC_PLAYBACK_DEVICE_3_ADDR, CEC_PLAYBACK_DEVICE_1_ADDR,
					    CEC_PLAYBACK_DEVICE_2_ADDR } };

#if CEC_FW_DEBUG
	printf("%s\n", __func__);
#endif

	cec_wait_addr = 0;
	cec_wakup_flag = 0;
	if (retry >= 12) { // retry all device addr
		cec_msg.log_addr = 0x0f;
		printf("failed on retried all possible address\n");
		return;
	}
	memset(&cec_wakup, 0, sizeof(cec_wakup));
	if (probe == NULL) {
		cec_msg.rx_read_pos = 0;
		cec_msg.rx_write_pos = 0;
		cec_msg.rx_buf_size = 2;

		cec_msg.power_status = 1;
		cec_msg.active_source = 0;
		cec_msg.cec_power = 0;
		cec_tx_msgs.send_idx = 0;
		cec_tx_msgs.queue_idx = 0;
		cec_msg.log_addr = 0;
		cec_tx_buf_init();
		cec_buf_clear();
		retry = 0;
		/*regist_devs = 0;*/
		idx = 0;
		/*_udelay(100);*/
		/*
		 * use kernel cec logic address to detect which logic address is the
		 * started one to allocate.
		 */
		printf("addr from kernel:0x%x\n", kern_log_addr);
		/* we don't need probe TV address */
		if (!is_playback_dev(kern_log_addr)) {
			cec_set_log_addr(kern_log_addr);
			msg[0] = (kern_log_addr << 4) | kern_log_addr;
			ping_cec_ll_tx(msg, 1);
			cec_msg.log_addr = 0x10 | kern_log_addr;
			/*_udelay(100);*/
			printf("log_addr:0x%x ADDR0:0x%x\n", cec_msg.log_addr, cec_get_log_addr());
			probe = NULL;
			/*regist_devs = 0;*/
			idx = 0;
			retry = 0;
			/*check_standby();*/
			return;
		}

		for (idx = 0; idx < 3; idx++) {
			if (kern_log_addr == player_dev[idx][0]) {
				sub_idx = 0;
				probe = (unsigned int *)&player_dev[idx];
				break;
			}
		}

		if (probe == NULL)
			probe = player_dev[0];
		sub_idx = 0;
		/*cec_hw_reset();*/
		ping_state = 0;
		idle_cnt = 0;
		retry = 0;
	} else {
		/* ping dev addr */
		log_addr = player_dev[idx][sub_idx];
		cec_set_log_addr(log_addr);
		msg[0] = (log_addr << 4) | log_addr;
		/*printf("%s ping:idx:%d, 0x%x\n", __func__, sub_idx, msg[0]);*/
		if (!ping_state) {
			ping_cec_ll_tx(msg, 1);
			cec_delay(500);
			ping_state = 1;
		} else {
			tx_stat = cec_check_irq_sts();
			if (tx_stat == TX_BUSY) { // can't get cec bus
				//printf("TX_BUSY");
				cec_hw_reset();
				if (retry++ > 4) {
					CEC_DBG_LOG("TX_BUSY retry too much, log_addr:0x%x\n",
					       probe[sub_idx]);
					retry = 0;
				}
				ping_state = 0;
				return;
			} else if (tx_stat == TX_ERROR) {
				cec_delay(100);
				/*address had allocated*/
				cec_msg.log_addr = player_dev[idx][sub_idx];
				cec_set_log_addr(cec_msg.log_addr);
				CEC_DBG_LOG("Set log_addr:0x%x,addr0:0x%x\n", cec_msg.log_addr,
				       cec_get_log_addr());
				probe = NULL;
				/*regist_devs = 0;*/
				idx = 0;
				retry = 0;
				ping_state = 0;
				return;
			} else if (tx_stat == TX_DONE) {
				CEC_DBG_LOG("TX_DONE somebody takes cec log_addr:0x%x\n",
				       player_dev[idx][sub_idx]);
				ping_state = 0;
			} else {
				/*idle*/
				if (idle_cnt++ > 5)
					ping_state = 0; /*to tx state*/
				else
					return;
			}

			/*need ping next address*/
			sub_idx++;
			if (sub_idx == 3) {
				sub_idx = 0;
				/* no match addr*/
				cec_msg.log_addr = 0x0f;
				cec_set_log_addr(cec_msg.log_addr);
				printf("CEC allocate logic address failed\n");
			}
		}
	}
}

static u32 cec_suspend_wakeup_chk(void)
{
	u32 timeout_flag = 0;

	if ((cec_msg.cec_power == 0x1) && (hdmi_cec_func_config & CEC_CFG_FUNC_EN)) {
		if (cec_wait_addr++ < 80) {
			if (cec_msg.active_source) {
				cec_save_port_id();
				timeout_flag = 1;
				CEC_DBG_LOG("active src cmd in, wakeup\n");
			}
			CEC_DBG_LOG(".");
		} else {
			timeout_flag = 1;
		}
	}

	if (timeout_flag) {
		cec_wakup_flag = 1;
		//printf("wakeup\n");
		/*set_cec_val0(CEC_WAKEUP);*/
		return 1;
	} else {
		return 0;
	}
}

u32 cec_suspend_handle(void)
{
	u32 active_src_flag = 0;

	/*cec_sts_check();*/
	cec_suspend_wakeup_chk();
	if (cec_msg.log_addr) {
		if (hdmi_cec_func_config & CEC_CFG_FUNC_EN) {
			EnableIrq(cecb_irq_num);//enable irq after ping log_addr
			cec_handle_message();
			if (cec_msg.cec_power == 0x1) {
				if (cec_msg.active_source) {
					cec_save_port_id();
					/*cec power key*/
					active_src_flag = 1;
					CEC_DBG_LOG("message wakeup\n");
				}
			}
		}
	} else if (hdmi_cec_func_config & CEC_CFG_FUNC_EN) {
		cec_node_init();
	}

	if (active_src_flag) {
		CEC_DBG_LOG("active source:0x%x\n", cec_msg.active_source);
		CEC_DBG_LOG("wk_logic_addr:0x%x\n", cec_wakup.wk_logic_addr);
		CEC_DBG_LOG("wk_phy_addr:0x%x\n", cec_wakup.wk_phy_addr);
		CEC_DBG_LOG("wk_port_id:0x%x\n", cec_wakup.wk_port_id);
		return 1;
	} else
		return 0;
}

static void cec_irq_process(void)
{
	cec_irq_handler();
}

u32 cec_init_config(void)
{
#if CEC_CFG_DEBUG
	write_ao(CEC_REG_STS0, 0x8000002f);
	//write_ao(CEC_REG_STS1, 0x000000);
	write_ao(CEC_REG_STS1, 0x441000);
	cec_mailbox.cec_config |= CEC_CFG_DBG_EN;
#endif

	hdmi_cec_func_config = read_ao(CEC_REG_STS0);
	/*cec_mailbox.cec_config = hdmi_cec_func_config;*/
	cec_mailbox.phy_addr = read_ao(CEC_REG_STS1);
	cec_ip = CEC_IP;
	//printf("cec_ip %d\n", cec_ip);
	if (cec_mailbox.cec_config & CEC_CFG_DBG_EN) {
		printf("%s\n", CEC_VERSION);
		printf("cec cfg1:0x%x\n", hdmi_cec_func_config);
		printf("cec cfg2:0x%x\n", read_ao(CEC_REG_STS1));
	}
	if (hdmi_cec_func_config & CEC_CFG_FUNC_EN) {
		probe = NULL;
		ping_state = 0;
		idle_cnt = 0;
		cec_msg.log_addr = 0;
		cec_hw_reset();
		/*cec_node_init();*/
	} else {
		cec_enable_irq(0);
		DisableIrq(cecb_irq_num);
	}

#if CEC_REG_DEBUG
	dump_cec_reg();
#endif
	/*cec enable*/
	if (hdmi_cec_func_config & CEC_CFG_FUNC_EN)
		return 1;
	else
		return 0;
}

u32 cec_get_wakup_flag(void)
{
	return cec_wakup_flag;
}

static void *cec_get_wakeup_otp_msg(void *msg)
{
	if (msg)
		memcpy(msg, (void *)cec_otp_msg, sizeof(cec_otp_msg));
	return NULL;
}

static void *cec_get_wakeup_as_msg(void *msg)
{
	if (msg)
		memcpy(msg, (void *)cec_as_msg, sizeof(cec_as_msg));
	return NULL;
}

/* wakeup message from source
 * <Image View On> 0x04 len = 2
 * <Text View On> 0x0D len = 2
 * <Active Source> 0x82 len = 4
 *
 * wakeup message from TV
 * <Set Stream Path> 0x86 len = 4
 * <Routing Change> 0x80 len = 6
 * <remote key> 0x40 0x6d 0x09 len = 3
 * if <Routing Change> is received
 * then ignore other otp/as msg
 */
static void cec_set_wk_msg(unsigned char *otp_msg, unsigned char *as_msg)
{
	unsigned int tmp_otp_msg = 0;
	unsigned int tmp_as_msg = 0;

	if (!otp_msg || !as_msg)
		return;

	if (otp_msg[0] > 8) {
		//printf("wrong otp msg len: %d\n", otp_msg[0]);
		if (as_msg[0] == 4) {
			tmp_as_msg = as_msg[1] << 24 | as_msg[2] << 16 | as_msg[3] << 8 | as_msg[4];
			write_ao(CEC_REG_STICK_DATA2, tmp_as_msg);
		}
	} else if (otp_msg[0] > 4) {
		/* otp msg store in two stick regs */
		tmp_otp_msg = otp_msg[1] << 24 | otp_msg[2] << 16 | otp_msg[3] << 8 | otp_msg[4];
		write_ao(CEC_REG_STICK_DATA1, tmp_otp_msg);
		tmp_otp_msg = 0;
		tmp_otp_msg = otp_msg[5] << 24 | otp_msg[6] << 16 | otp_msg[7] << 8 | otp_msg[8];
		write_ao(CEC_REG_STICK_DATA2, tmp_otp_msg);
	} else if (otp_msg[0] > 0) {
		/* otp msg store in one stick reg */
		tmp_otp_msg = otp_msg[1] << 24 | otp_msg[2] << 16 | otp_msg[3] << 8 | otp_msg[4];
		write_ao(CEC_REG_STICK_DATA1, tmp_otp_msg);
		if (as_msg[0] == 4) {
			tmp_as_msg = as_msg[1] << 24 | as_msg[2] << 16 | as_msg[3] << 8 | as_msg[4];
			write_ao(CEC_REG_STICK_DATA2, tmp_as_msg);
		}
	}
}

void vCEC_task(void __unused * pvParameters)
{
	u32 ret;
	u32 buf[4] = { 0 };

	memset(cec_otp_msg, 0, sizeof(cec_otp_msg));
	memset(cec_as_msg, 0, sizeof(cec_as_msg));
	if (CEC_ON == 0) {
		CEC_DBG_LOG("cec define disabled\n");
		goto idle;
	}

	buf[0] = CEC_WAKEUP;
	/* pvParameters = pvParameters; */
	ret = cec_init_config();
	if (!ret) {
		CEC_DBG_LOG("cec not enable\n");
		goto idle;
	}
	cec_delay(100);
	while (1) {
		//printf("%s 01\n", __func__);
		vTaskDelay(pdMS_TO_TICKS(20));
		cec_suspend_handle();
		if (cec_get_wakup_flag()) {
			CEC_DBG_LOG("%s wakeup\n", __func__);
			STR_Wakeup_src_Queue_Send(buf);
			break;
		}
	}

idle:
	for (;;) {
		vTaskDelay(pdMS_TO_TICKS(2000));
		//printf("%s idle\n", __func__);
	}
}

#if (CEC_TASK_DEBUG)
static TaskHandle_t cecTask_temp;
#endif
void vCecCallbackInit(enum __unused cec_chip_ver chip_mode)
{
	(void)chip_mode;

	if (CEC_ON == 0)
		return;

	/*initial bl30 start call*/
	cec_mailbox.cec_config = CEC_CFG_FUNC_EN | CEC_CFG_OTP_EN | CEC_CFG_PW_ON_EN;
	cec_mailbox.phy_addr = 0x1000;

	cec_mailbox.osd_name[0] = 'a';
	cec_mailbox.osd_name[1] = 'm';
	cec_mailbox.osd_name[2] = 'l';
	cec_mailbox.osd_name[14] = 3;

	/* for shutdown/resume case */
	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
			MBX_CMD_GET_CEC_INFO1, cec_get_wakeup_info1, 1);
	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
			MBX_CMD_GET_CEC_INFO2, cec_get_wakeup_info2, 1);
	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
			MBX_CMD_SET_CEC_DATA, cec_update_config_data, 1);

	/* only for suspend/resume case, for shutdown/resume
	 * case, need sticky registers to store wakeup info.
	 * as box have no CEC sticky registers, now wakeup
	 * msg can only be transfered under suspend/resume.
	 */
	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
			MBX_CMD_GET_WAKEUP_OTP_MSG, cec_get_wakeup_otp_msg, 1);
	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
			MBX_CMD_CLR_WAKEUP_AS_MSG, cec_get_wakeup_as_msg, 1);

		/* only for temp debug, only for no resume function */
#if (CEC_TASK_DEBUG)
	xTaskCreate(vCEC_task, "CECtask", configMINIMAL_STACK_SIZE, NULL, CEC_TASK_PRI,
		    &cecTask_temp);
#endif
}

void vCecMBoxCallbackInit(void)
{
	vCecCallbackInit(cec_chip);
}

static void cec_req_irq(u32 onoff)
{
	if (onoff == 0) {
		DisableIrq(cecb_irq_num);
		UnRegisterIrq(cecb_irq_num);
		vQueueDelete(cec_rx_msg_queue);
	} else {
		cec_rx_msg_queue = xQueueCreate(10, sizeof(struct cec_msg_buf));
		RegisterIrq(cecb_irq_num, 2, cec_irq_process);
		DisableIrq(cecb_irq_num);
	}
}

void vCECInit(void)
{
	cec_req_irq(1);
	xTaskCreate(vCEC_task, "CECtask", configMINIMAL_STACK_SIZE, NULL, CEC_TASK_PRI,
		&cecTask);
}

void vCECDeinit(void)
{
	cec_req_irq(0);
	if (cecTask)
		vTaskDelete(cecTask);
	printf("exit cec under uboot\n");
}

#endif
