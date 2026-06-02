/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _AO_AE_H_
#define _AO_AE_H_

#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "common.h"
#include "irq.h"
#include "interrupt_control_eclic.h"
#include "semphr.h"
#include "timer_source.h"
#include "ae_algo.h"
#include <i2c_v2.h>
#include <gpio.h>
#include <string.h>


struct ao_isp_dev_t {
	u32 irq;
	u32 status;
	SemaphoreHandle_t isp_wait;

	u32 irq_status;
};

struct sensor_param_t {
	struct sensor_info base;
	uint32_t hsize;
	uint32_t vsize;
};

//#define CONFIG_C5_TEST
#define AO_PSRAM_ADDR 0xF4000000
#define SPI_RING_BUFFER_SIZE 0x2000000
#define FRAME_END 0xffffff00

#define FW_EVT_QUEUE_TIMEOUT_MS 2000
#define AE_LUT_SIZE 268
#define AE_LUT_FRM_CNT_IDX 8
#define AE_LUT_HIST_IDX 12

#define SPI_DESC_TAIL 0x5
#define SPI_RING_TO_DESC(val) (((val) << 4) | SPI_DESC_TAIL)

#define OS04E10_NORMAL_I2C_ADDR  (0x6C >> 1)
#define OS04E10_AO_I2C_ADDR  (0x7C >> 1)
#define SENSOR_CHIP_ID 0x530445

#define Wr(addr, data) (*(volatile uint32_t *)(addr) = (data))
#define Rd(addr) (*(volatile uint32_t *)(addr))

void AO_AE_init(void);
void AO_AE_deinit(void);

struct psram_set {
	unsigned int magic;
	unsigned int board_id;
	/* align8 */
	unsigned int version;
	unsigned char psram_mr[12];
	/* align8 */
	unsigned char psram_board_mask;
	unsigned char psram_amlogic_protocol_id;
	unsigned char psram_test_function[2];
	unsigned char psram_vendor_id;
	unsigned char psram_device_id;
	unsigned char psram_soc_drv;
	unsigned char psram_dram_drv;
	/* align8 */
	unsigned int psram_ac_timing0;
	unsigned int psram_ac_timing1;
	unsigned int psram_ac_timing2;
	unsigned int psram_mode_crtl;
	/* align8 */
	unsigned short psram_frequency;
	unsigned short psram_size;
	unsigned int psram_mode_crtl_bl33;
	unsigned int psram_pin_crtl;
	unsigned int psram_lcd_ctrl;
	/* align8 */
	unsigned char psram_pin_dq_in_delay[8];
	unsigned char psram_pin_dq_out_delay[8];
	unsigned char psram_pin_dq_out_oe_delay[8];
	/* align8 */
	unsigned char psram_pin_dm_out_delay;
	unsigned char psram_pin_dm_out_oe_delay;
	unsigned char psram_pin_cs_out_delay;
	unsigned char psram_pin_dqsp_in_delay;
	unsigned char psram_pin_dqsn_in_delay;
	unsigned char psram_pin_ckp_out_delay;
	unsigned char psram_pin_ckn_out_delay;
	/* align8 */
	unsigned char psram_pin_rden_delay;
	unsigned char psram_bdlr_delay;
	unsigned char psram_reserve[6];

	/* pls check alignment of each variable */
} __packed;

struct psram_bl2_set {
	uint16_t psram_mr[12];
	uint32_t psram_ac_timing0;
	uint32_t psram_ac_timing1;
	uint32_t psram_ac_timing2;
	uint32_t psram_mode_crtl;
	uint32_t psram_cur_clk_frequency;
	char psram_cur_amlogic_protocol_id;
	char psram_use_hifi_pll;
	char psram_fixed_latency_enable;
	char psram_initial_latency;
	char psram_cmd_cycle;
	char psram_enable_data_mask;
	char psram_user_cmd_code_read_register;
	char psram_user_cmd_code_write_register;
	char psram_user_cmd_code_read_memory;
	char psram_user_cmd_code_write_memory;
	uint32_t axi_req_ctrl0;
	uint32_t axi_req_ctrl1;
	uint32_t axi_req_ctrl2;
	uint32_t user_ctrl0;
	uint32_t user_ctrl1;
	uint32_t user_ctrl2;
	uint32_t user_ctrl3;
	uint32_t psram_ctrl;
};

struct psram_bl33_set {
	char psram_board_mask;
	char psram_amlogic_protocol_id;
	char psram_test_function[2];
	char psram_vendor_id;
	char psram_device_id;
	uint16_t psram_frequency;
	uint16_t psram_dram_size;
	char psram_soc_drv;
	char psram_dram_drv;
	uint32_t psram_mode_crtl_bl33;
	uint32_t psram_pin_crtl;
	uint32_t psram_lcd_ctrl;
	char psram_pin_dq_in_delay[8];
	char psram_pin_dq_out_delay[8];
	char psram_pin_dq_out_oe_delay[8];
	char psram_pin_dm_out_delay;
	char psram_pin_dm_out_oe_delay;
	char psram_pin_cs_out_delay;
	char psram_pin_dqsp_in_delay;
	char psram_pin_dqsn_in_delay;
	char psram_pin_ckp_out_delay;
	char psram_pin_ckn_out_delay;
	char psram_pin_rden_delay;
	char psram_bdlr_delay;
	char psram_reserver[7];
};

void psram_init_pin(struct psram_set *psram_p_dev);
char psram_init_winbond(struct psram_set *psram_p_dev);
char psram_init_ap(struct psram_set *psram_p_dev);
void psram_re_init(struct psram_set *psram_p_dev);
void psram_frequency_test(struct psram_set *psram_p_dev);
void psram_window_test(struct psram_set *psram_p_dev);
char psram_drv_init(void);
struct psram_set *psram_uboot_get_dev(void);
char psram_calculate_drv(char chip_logic_index, unsigned char driver_strength_value);
char psram_calculate_latency(char chip_logic_index, uint32_t psram_frequency);
char psram_calculate_wl_latency(char chip_logic_index, uint32_t psram_frequency);
void psram_reset_psram(char chip_logic_index);
char psram_lcdl_calibration(void);
void psram_config_phy_delay(struct psram_set *psram_p_dev);
char psram_test(uint32_t test_size);
uint32_t psram_pll_init(struct psram_set *psram_p_dev);
void psram_sweep_vddee_test(struct psram_set *psram_p_dev);
void psram_extra_test(struct psram_set *psram_p_dev);
void psram_config_winbond(char chip_logic_index, uint32_t psram_frequency);
void psram_config_winbond_sleep(void);
void psram_exit_winbond_sleep(void);


#ifdef __cplusplus
}
#endif
#endif /* _AO_AE_H_ */
