/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef __DPTX_COMMON_H_
#define __DPTX_COMMON_H_

#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include <div64.h>

/* 20240704: lcd tcon support user info */
#define DPTX_DRV_VERSION    "20240820"

// extern unsigned long clk_util_clk_msr(unsigned long clk_mux);

// void mdelay(unsigned long n);

static inline uint32_t count_bit(uint32_t n)
{
	uint32_t c = 0;

	for (; n; ++c)
		n &= n - 1;
	return c;
}

static inline unsigned long long edptx_div(unsigned long long num, uint32_t den)
{
	unsigned long long ret = num;

	do_div(ret, den);
	return ret;
}

static inline unsigned long long edptx_div_around(unsigned long long num, uint32_t den)
{
	unsigned long long ret = num + den / 2;

	if (den == 1)
		return num;
	do_div(ret, den);
	return ret;
}

#define edptx_diff(a, b) (((a) >= (b)) ? ((a) - (b)) : ((b) - (a)))

#define CAP_COMP(X, Y) ({typeof(X) x_ = (X); typeof(Y) y_ = (Y); (x_ < y_) ? x_ : y_; })

enum DP_link_rate_e {
	DP_LINK_RATE_RBR    = 0x06,
	DP_LINK_RATE_2P16G  = 0x08,
	DP_LINK_RATE_HBR    = 0x0a,
	DP_LINK_RATE_3P24G  = 0x0c,
	DP_LINK_RATE_4P32G  = 0x0f,
	DP_LINK_RATE_HBR2   = 0x14,
	DP_LINK_RATE_HBR3   = 0x1e,

	DP_LINK_RATE_UBR10  = 0x1,
	DP_LINK_RATE_UBR135 = 0x2,
	DP_LINK_RATE_UBR20  = 0x3,
	DP_LINK_RATE_INVALID = 0,
};

#define eDPTX_TPS_DISABLE      0
#define eDPTX_TPS1             1
#define eDPTX_TPS2             2
#define eDPTX_TPS3             3
#define eDPTX_TPS4             4
#define eDPTX_QUAL_PAT_DISABLE 5
#define eDPTX_D10P2            6
#define eDPTX_SYMBOL_ERROR_MSR 7
#define eDPTX_PRBS7            8
#define eDPTX_80BIT_CUSTOM     9
#define eDPTX_HBR2_EYE         10
#define eDPTX_CP2520_2         11
#define eDPTX_CP2520_3         12
#define eDPTX_TRP_CR           eDPTX_TPS1
#define eDPTX_TRP_EQ           0xf0

#define DPTX_AUX_CMD_WRITE            0x8
#define DPTX_AUX_CMD_READ             0x9
#define DPTX_AUX_CMD_I2C_WRITE        0x0
#define DPTX_AUX_CMD_I2C_WRITE_MOT    0x4
#define DPTX_AUX_CMD_I2C_READ         0x1
#define DPTX_AUX_CMD_I2C_READ_MOT     0x5
#define DPTX_AUX_CMD_I2C_WRITE_STATUS 0x2

struct dptx_aux_req_s {
	u32 address; //20bit for DPCD and 8 bit for I2C
	u8 cmd_code;
	u8 byte_cnt; //up to 16 word
	u8 *data;
};

/* dptx GPIO */
void edptx_gpio_set(const char *name, int value);
unsigned int edptx_gpio_input_get(const char *name);
void edptx_HPD_pinmux_set(struct edptx_drv_s *edp);

/* VENC */
unsigned int edptx_get_encl_line_cnt(struct edptx_drv_s *edp);
unsigned int edptx_get_max_line_cnt(struct edptx_drv_s *edp);
void edptx_debug_test(struct edptx_drv_s *edp, uint8_t num);
void edptx_set_venc_timing(struct edptx_drv_s *edp);
void edptx_set_venc(struct edptx_drv_s *edp);
void edptx_venc_enable(struct edptx_drv_s *edp, uint8_t flag);
void edptx_mute_set(struct edptx_drv_s *edp, uint8_t flag);
int edptx_venc_probe(struct edptx_drv_s *edp);

/* ANALOG PHY */
void edptx_phy_enable(struct edptx_drv_s *edp, uint8_t port);
void edptx_phy_disable(struct edptx_drv_s *edp, uint8_t port);
void edptx_phy_set_lane(struct edptx_drv_s *edp, uint8_t port, uint8_t lane_mask);
void edptx_phy_probe(struct edptx_drv_s *edp);

/* CLK */
void edptx_clk_config_print(struct edptx_drv_s *edp);
void edptx_clk_set_link_clk(struct edptx_drv_s *edp, uint8_t port, uint8_t dptx_link_rate);
void edptx_clk_set_vid_clk(struct edptx_drv_s *edp, uint32_t pixel_clk);
void edptx_clk_set_ssc(struct edptx_drv_s *edp, uint8_t status);
void edptx_clk_config_probe(struct edptx_drv_s *edp);

/* IP-interface */
uint8_t edptx_if_aux_write(struct edptx_drv_s *edp, uint8_t port,
				uint32_t addr, int len, uint8_t *buf);
uint8_t edptx_if_aux_write_single(struct edptx_drv_s *edp, uint8_t port,
				uint32_t addr, uint8_t val);
uint8_t edptx_if_aux_read(struct edptx_drv_s *edp, uint8_t port,
				uint32_t addr, int len, uint8_t *buf);
uint8_t edptx_if_aux_i2c_op(struct edptx_drv_s *edp, uint8_t port,
				uint8_t cmd_type, uint32_t dev_addr, uint8_t len, uint8_t *data);
void edptx_if_transmit_pattern(struct edptx_drv_s *edp, uint8_t port, uint8_t pattern, uint8_t lane,
			uint32_t cos_80b_0, uint32_t cos_80b_1, uint32_t cos_80b_2);
void edptx_if_set_MSA(struct edptx_drv_s *edp, uint8_t port);
#define DPTX_RESET_COMBO_DPHY          BIT(0)
#define DPTX_RESET_eDP_PIPE            BIT(1)
#define DPTX_RESET_eDP_CTRL            BIT(2)
#define DPTX_RESET_AUX_CLK_DIVIDER     BIT(3)
#define DPTX_RESET_PHY                 BIT(4)
#define DPTX_RESET_VENC                BIT(5)
#define DPTX_RESET_ALL                 0xff
void edptx_if_path_reset(struct edptx_drv_s *edp, uint8_t port, uint8_t mask);
void edptx_if_set_lane_cfg(struct edptx_drv_s *edp, uint8_t port);
void edptx_if_set_phy_cfg(struct edptx_drv_s *edp, uint8_t port, uint8_t lane_mask);
void edptx_if_transmitter_init(struct edptx_drv_s *edp, uint8_t port);

#define DPTX_IP_TRANSMITTER_OUTPUT_OFF              0
#define DPTX_IP_TRANSMITTER_OUTPUT_MAIN_STREAM_OFF  1
#define DPTX_IP_TRANSMITTER_OUTPUT_ON               2
void edptx_if_transmitter_output(struct edptx_drv_s *edp, uint8_t port, uint8_t en);
uint8_t edptx_if_get_hpd_level(struct edptx_drv_s *edp, uint8_t port);
uint16_t edptx_if_get_hpd_irq(struct edptx_drv_s *edp, uint8_t port);

#define DPTX_IRQ_REPLY_TIMEOUT_MASK    BIT(3)
#define DPTX_IRQ_REPLY_RECEIVED_MASK   BIT(2)
#define DPTX_IRQ_HPD_EVENT_MASK        BIT(1)
#define DPTX_IRQ_HPD_IRQ_EVENT         BIT(0)
void edptx_if_set_hpd_interrupt_mask(struct edptx_drv_s *edp, uint8_t port, u8 mask);

#define DPTX_SCRAMBLE_RESET_OFF              0
#define DPTX_SCRAMBLE_RESET_ON               1
#define DPTX_eDP_ALTERNATIVE_SCRAMBLE_RESET  2
void edptx_if_scramble_reset_set(struct edptx_drv_s *edp, uint8_t port, u8 sr_type);
void edptx_if_PSR1_ctrl(struct edptx_drv_s *edp, uint8_t port, uint8_t flag);
void edptx_if_PSR2_ctrl(struct edptx_drv_s *edp, uint8_t port, uint8_t flag);
void edptx_if_reg_store(struct edptx_drv_s *edp, uint8_t port, uint32_t d0, uint32_t d1);
void edptx_if_reg_store_get(struct edptx_drv_s *edp, uint8_t port, uint32_t *d0, uint32_t *d1);

void edptx_if_IP_probe(struct edptx_drv_s *edp);
/* IP-interface END */

/* dptx_link_training.c */
struct eDPTX_test_pat_s {
	char *name;
	uint8_t data;
	bool SR_disable, encoding_en;
};

extern struct eDPTX_test_pat_s DP_test_pat[];

#define DPTX_LINK_TRAINING_AUTO      0
#define DPTX_FAST_LINK_TRAINING      1
#define DPTX_FULL_LINK_TRAINING      2
int edptx_link_training(struct edptx_drv_s *edp);
int edptx_full_link_training(struct edptx_drv_s *edp);
int edptx_fast_link_training(struct edptx_drv_s *edp);

/* dptx_EDID_DisplayID.c */
int __dptx_EDID_probe(struct edptx_drv_s *edp);

/* dptx_vmode_mgr.c */
void edptx_print_vmode(struct edptx_drv_s *edp, uint8_t print_flag);
void edptx_vmode_manage(struct edptx_drv_s *edp);

/* dptx_utils.c */
extern uint16_t edptx_train_rd_intv[5];
extern uint16_t edptx_PSR_setup_time[8];
// extern char *eDP_ver_str[6];
uint8_t edptx_vswing_ds_to_phy(struct edptx_drv_s *edp, uint8_t ds_level);
uint8_t edptx_preem_ds_to_phy(struct edptx_drv_s *edp, uint8_t ds_level);
uint8_t ds_to_DPCD_LANESET(uint8_t ds_level);
uint8_t edptx_ds_to_vswing(uint8_t ds);
uint8_t edptx_ds_to_preem(uint8_t ds);
uint8_t edptx_v_p_to_ds(uint8_t vsw, uint8_t preem);
void dptx_link_cfg_dft(struct edptx_drv_s *edp, uint8_t port);
uint8_t edptx_DPCD_capability_to_link_cfg(struct edptx_drv_s *edp, uint8_t port);
void edptx_link_policy_maker(struct edptx_drv_s *edp, uint8_t port);
uint8_t edptx_vid_band_width_check(struct edptx_drv_s *edp, uint32_t pclk, uint8_t bpp);

int edptx_connector_check(struct edptx_drv_s *edp);
int edptx_outputmode_check(struct edptx_drv_s *edp, char *mode);

void edptx_set_phy_config(struct edptx_drv_s *edp, uint8_t port, uint8_t use_preset);
void edptx_set_lane_config(struct edptx_drv_s *edp, uint8_t port);
void edptx_eDP_PSR1(struct edptx_drv_s *edp, uint8_t port, uint8_t flag);
void edptx_eDP_PSR2(struct edptx_drv_s *edp, uint8_t port, uint8_t flag);
void edptx_set_pattern_to_all_port(struct edptx_drv_s *edp, unsigned char pattern,
			uint32_t cos_80b_0,  uint32_t cos_80b_1, uint32_t cos_80b_2);
/* ************* DPTX VMODE related ************/
struct edptx_vmode_s *edptx_get_vmode(struct edptx_drv_s *edp, uint8_t th);
struct edptx_vmode_s *edptx_get_optimum_vmode(struct edptx_drv_s *edp);
void edptx_vmode_apply_to_act_timing(struct edptx_drv_s *edp, struct edptx_vmode_s *vmd);
void edptx_act_timing_apply(struct edptx_drv_s *edp);
void edptx_list_support_vmode(struct edptx_drv_s *edp);
void edptx_user_set_vmode(struct edptx_drv_s *edp, uint8_t vmd_idx);

extern struct edptx_detail_timing_s DPTX_SafeMode_640x480_timing;
extern struct edptx_vmode_s DPTX_SafeMode_640x480_vmode;

void edptx_update_ctrl_store_args(struct edptx_drv_s *edp);

void dptx_act_timing_to_venc_config(struct edptx_drv_s *edp);

uint8_t __str_add_vmode(struct edptx_drv_s *edp, char *buf, uint8_t vmd_idx, uint8_t fr);

#define DPTX_PHY_STA_VSW_0_PREEM_0     0
#define DPTX_PHY_STA_VSW_0_PREEM_1     1
#define DPTX_PHY_STA_VSW_0_PREEM_2     2
#define DPTX_PHY_STA_VSW_0_PREEM_3     3
#define DPTX_PHY_STA_VSW_1_PREEM_0     4
#define DPTX_PHY_STA_VSW_1_PREEM_1     5
#define DPTX_PHY_STA_VSW_1_PREEM_2     6
#define DPTX_PHY_STA_VSW_2_PREEM_0     7
#define DPTX_PHY_STA_VSW_2_PREEM_1     8
#define DPTX_PHY_STA_VSW_3_PREEM_0     9
#define DPTX_PHY_STA_DISABLE           0xff

// //! Content Protect
void edptx_set_content_protection(struct edptx_drv_s *edp, uint8_t port);

void edptx_drv_check_HPD(struct edptx_drv_s *edp);
void edptx_driver_ready(struct edptx_drv_s *edp);
void edptx_drv_start(struct edptx_drv_s *edp);
void edptx_drv_disp_on(struct edptx_drv_s *edp);
void edptx_drv_disp_off(struct edptx_drv_s *edp);
void edptx_driver_close(struct edptx_drv_s *edp);
void edptx_drv_eDP_PSR1_en(struct edptx_drv_s *edp, uint8_t port_mask, uint8_t en);
void edptx_drv_eDP_PSR2_en(struct edptx_drv_s *edp, uint8_t port_mask, uint8_t en);

// ! debug
void edptx_info_print(struct edptx_drv_s *edp);
void edptx_reg_print(struct edptx_drv_s *edp);
void edptx_debug_reset(struct edptx_drv_s *edp, uint8_t port_mask, uint8_t reset_part);

#endif
