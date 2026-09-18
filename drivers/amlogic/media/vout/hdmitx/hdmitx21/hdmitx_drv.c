// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <asm/io.h>
#include <linux/delay.h>
#include <amlogic/media/vout/aml_vout.h>
#include <amlogic/media/vout/hdmitx21/hdmitx.h>
#include <amlogic/media/vout/hdmitx_common.h>
#include <amlogic/auge_sound.h>
#include <linux/arm-smccc.h>
#include "hdmitx_drv.h"
#include <amlogic/aml_efuse.h>
#include <asm/amlogic/arch/efuse.h>
/* #include "image.h" */
#include "../hdmitx_common/hdmitx_compliance.h"
#include <amlogic/cpu_id.h>
#include <fdtdec.h>
/* #include <asm/amlogic/arch/io.h> */
/* #include <asm/amlogic/arch/secure_apb.h> */
#include <asm/global_data.h>
#include <amlogic/pm.h>
#include <errno.h>
#include <stdio.h>

#ifdef CONFIG_AML_VOUT
#include <amlogic/media/vout/aml_vout.h>
#endif
#include <amlogic/media/vout/dsc.h>
#define usleep_range(a, b) udelay(a)

static struct hdmitx_dev hdmitx_device;

#define YUV2RGB  1
#define RGB2YUV  2

static void hdmitx_set_phy(struct hdmitx_dev *hdev);
static void hdmitx_set_div40(bool div40);
static void hdmitx21_dither_config(struct hdmitx_dev *hdev);
static enum frl_rate_enum get_current_frl_rate(void);
#ifdef CONFIG_EFUSE_OBJ_API
static void get_hdmi_efuse(struct hdmitx_dev *hdev);
#endif
static void hdmitx_set_frlrate_none(struct hdmitx_dev *hdev);
//static void hdmitx_power_init(void);

struct hdmitx_dev *get_hdmitx21_device(void)
{
	return &hdmitx_device;
}

DECLARE_GLOBAL_DATA_PTR;

/* HSYNC polarity: active high */
#define HSYNC_POLARITY      1
/* VSYNC polarity: active high */
#define VSYNC_POLARITY      1

/* Pixel format: 0=RGB444; 1=YCbCr422; 2=YCbCr444; 3=YCbCr420. */
#define TX_INPUT_COLOR_FORMAT   HDMI_COLORSPACE_YUV444
/* Pixel range: 0=limited; 1=full. */
#define TX_INPUT_COLOR_RANGE    HDMI_COLOR_RANGE_LIM
/* Pixel range: 0=limited; 1=full. */
#define TX_OUTPUT_COLOR_RANGE   HDMI_COLOR_RANGE_LIM

static void hdmitx_set_hw(struct hdmitx_dev *hdev);
static int hdmitx_set_audmode(struct hdmitx_dev *hdev);

static void hdmi_hwp_init(void)
{
	u32 data32;
	u32 reg;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	hdmitx21_mux_ddc();
	/* set MPEG, audio and default video */
	hdmitx21_set_default_clk();
	/*
	 * [8]      hdcp_topology_err
	 * [7]      rxsense_fall
	 * [6]      rxsense_rise
	 * [5]      err_i2c_timeout_pls
	 * [4]      hs_intr
	 * [3]      core_aon_intr_rise
	 * [2]      hpd_fall
	 * [1]      hpd_rise
	 * [0]      core_pwd_intr_rise
	 */
	hdmitx21_wr_reg(HDMITX_TOP_INTR_STAT_CLR, 0x000001ff);

	/*
	 * Enable internal pixclk, tmds_clk, spdif_clk, i2s_clk, cecclk
	 * [   31] free_clk_en
	 * [   13] aud_mclk_sel: 0=Use i2s_mclk; 1=Use spdif_clk. For ACR.
	 * [   12] i2s_ws_inv
	 * [   11] i2s_clk_inv
	 * [    9] tmds_clk_inv
	 * [    8] pixel_clk_inv
	 * [    3] i2s_clk_enable
	 * [    2] tmds_clk_enable
	 * [    1] tmds_clk_enable
	 * [ 0] pixel_clk_enable
	 */
	data32 = 0;
	data32 |= (0 << 31);
	data32 |= ((1 - 0) << 13);
	data32 |= (0 << 12);
	data32 |= (0 << 11);
	data32 |= (0 << 9);
	data32 |= (0 << 8);
	data32 |= (1 << 3);
	data32 |= (1 << 2);
	data32 |= (1 << 1);
	data32 |= (1 << 0);
	hdmitx21_wr_reg(HDMITX_TOP_CLK_CNTL,  data32);
	data32 = 0;
	data32 |= (1 << 8);  /* [  8] hdcp_topology_err */
	data32 |= (1 << 7);  /* [  7] rxsense_fall */
	data32 |= (1 << 6);  /* [  6] rxsense_rise */
	data32 |= (1 << 5);  /* [  5] err_i2c_timeout_pls */
	data32 |= (1 << 4);  /* [  4] hs_intr */
	data32 |= (1 << 3);  /* [  3] core_aon_intr_rise */
	data32 |= (1 << 2);  /* [  2] hpd_fall_intr */
	data32 |= (1 << 1);  /* [  1] hpd_rise_intr */
	data32 |= (1 << 0);  /* [  0] core_pwd_intr_rise */
	hdmitx21_set_bit(HDMITX_TOP_INTR_MASKN, BIT(2) | BIT(1), 1);

	/* -------------------------------------------------------------------------- */
	/* Configure E-DDC interface */
	/*-------------------------------------------------------------------------- */
	data32 = 0;
	data32 |= (1 << 24); /* [26:24] infilter_ddc_intern_clk_divide */
	data32 |= (0 << 16); /* [23:16] infilter_ddc_sample_clk_divide */
	if (hdev->chip_type == MESON_CPU_ID_S5)
		reg = HDMITX_S5_TOP_INFILTER;
	else
		reg = HDMITX_T7_TOP_INFILTER;
	hdmitx21_wr_reg(reg, data32);
	hdmitx21_wr_reg(AON_CYP_CTL_IVCTX, 2);
	/* Original DE generation logic */
	hdmitx21_set_reg_bits(PCLK2TMDS_MISC0_IVCTX, 0, 0, 2);
	/* Control signals for repeat count */
	hdmitx21_set_reg_bits(HBLANK_REKEY_CONTROL_IVCTX, 1, 6, 1);

	/* for 480/576 ddp case, Internal circuit detected Hsync polarity: Use legacy Tx logic */
	hdmitx21_set_reg_bits(HDPLL_FIX0_IVCTX, 0, 0, 1);
	hdmitx21_set_reg_bits(GCP_CNTL_IVCTX, 1, 0, 1);
	/* clear avmute */
	hdmitx21_set_reg_bits(GCP_AUTO_GEN_IVCTX, 2, 2, 2);
	hdmitx21_set_reg_bits(TPI_SC_IVCTX, 0, 3, 1);
	hdmitx21_set_reg_bits(TPI_SC_IVCTX, 1, 7, 1);
}

static struct hdmi_support_mode gxbb_modes[] = {
	{HDMI_114_3840x2160p48_16x9, "2160p48hz", 1},
	{HDMI_111_1920x1080p48_16x9, "1080p48hz", 0},
	{HDMI_97_3840x2160p60_16x9, "2160p60hz", 0},
	{HDMI_96_3840x2160p50_16x9, "2160p50hz", 0},
	{HDMI_95_3840x2160p30_16x9, "2160p30hz", 0},
	{HDMI_94_3840x2160p25_16x9, "2160p25hz", 0},
	{HDMI_93_3840x2160p24_16x9, "2160p24hz", 0},
	{HDMI_102_4096x2160p60_256x135, "smpte60hz", 0},
	{HDMI_101_4096x2160p50_256x135, "smpte50hz", 0},
	{HDMI_100_4096x2160p30_256x135, "smpte30hz", 0},
	{HDMI_99_4096x2160p25_256x135, "smpte25hz", 0},
	{HDMI_98_4096x2160p24_256x135, "smpte24hz", 0},
	{HDMI_97_3840x2160p60_16x9, "2160p60hz420", 1},
	{HDMI_96_3840x2160p50_16x9, "2160p50hz420", 1},
	{HDMI_101_4096x2160p50_256x135, "smpte50hz420", 1},
	{HDMI_102_4096x2160p60_256x135, "smpte60hz420", 1},
	{HDMI_63_1920x1080p120_16x9, "1920x1080p120hz", 0},
	{HDMI_64_1920x1080p100_16x9, "1920x1080p100hz", 0},
	{HDMI_16_1920x1080p60_16x9, "1080p60hz", 0},
	{HDMI_31_1920x1080p50_16x9, "1080p50hz", 0},
	{HDMI_34_1920x1080p30_16x9, "1080p30hz", 0},
	{HDMI_33_1920x1080p25_16x9, "1080p25hz", 0},
	{HDMI_32_1920x1080p24_16x9, "1080p24hz", 0},
	{HDMI_5_1920x1080i60_16x9, "1080i60hz", 0},
	{HDMI_20_1920x1080i50_16x9, "1080i50hz", 0},
	{HDMI_4_1280x720p60_16x9, "720p60hz", 0},
	{HDMI_19_1280x720p50_16x9, "720p50hz", 0},
	{HDMI_18_720x576p50_16x9, "576p50hz", 0},
	{HDMI_3_720x480p60_16x9, "480p60hz", 0},
	{HDMI_22_720x576i50_16x9, "576i50hz", 0},
	{HDMI_7_720x480i60_16x9, "480i60hz", 0},
};

static void hdmitx_list_support_modes(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(gxbb_modes); i++)
		printf("%s\n", gxbb_modes[i].sname);
}

static void hdmitx21_test_bist(unsigned int mode)
{
	u32 height = 1080;
	u32 width = 1920;
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	bool enci_en = false;
	u32 block_num = 32;
	int step_dat = 0;
	int ofst_x = 0;

	if (!hdev->para)
		return;
	if (hdev->para->timing.pi_mode == 0 &&
		(hdev->para->timing.v_active == 480 || hdev->para->timing.v_active == 576) &&
		hdev->chip_type != MESON_CPU_ID_A9)
		enci_en = true;

	switch (mode) {
	case 1:
	case 2:
	case 3:
		/* for enci */
		if (enci_en) {
			/* nearly DE_BEGIN */
			hd21_write_reg(ENCI_TST_CLRBAR_STRT, 0x112);
			/* 1440 / 8 = 0xb4 */
			hd21_write_reg(ENCI_TST_CLRBAR_WIDTH, 0xb4);
			hd21_write_reg(ENCI_TST_Y, 0x200);
			hd21_write_reg(ENCI_TST_CB, 0x200);
			hd21_write_reg(ENCI_TST_CR, 0x200);
			hd21_write_reg(ENCI_TST_EN, 1);
			hd21_write_reg(ENCI_TST_MDSEL, mode);
			break;
		}
		/* for encp */
		width = hdev->para->timing.h_active;
		/* when FRL works, here will be half rate */
		if (hdev->para->frl_rate) {
			width /= 2;
			if (hdev->para->cs == HDMI_COLORSPACE_YUV420 ||
			    hdev->para->dsc_en)
				width /= 2;
		}
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_STRT, 0x113);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_WIDTH, width / 8);
		hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 0, 3, 1);
		hd21_write_reg(VENC_VIDEO_TST_EN, 1);
		hd21_write_reg(VENC_VIDEO_TST_MDSEL, mode);
		break;
	case 4:
		hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 0, 3, 1);//select pattern_gen output
		hd21_set_reg_bits(ENCP_VIDEO_RGBIN_CTRL, 1, 1, 1);//rgb src
		hd21_write_reg(VENC_VIDEO_TST_EN, 1);
		hd21_write_reg(VENC_VIDEO_TST_MDSEL, 4);
		hd21_write_reg(VENC_VIDEO_TST_Y, 256);
		hd21_write_reg(VENC_VIDEO_TST_CB, 12);
		hd21_write_reg(VENC_VIDEO_TST_CR, 3);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_STRT , 1280);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_WIDTH, 720);
		hd21_write_reg(VENC_VIDEO_TST_VDCNT_STSET , 2);
		break;
	case 'x':
	case 'X':
		if (enci_en)
			break;
		width = hdev->para->timing.h_active;
		/* when FRL works, here will be half rate */
		if (hdev->para->frl_rate) {
			width /= 2;
			if (hdev->para->cs == HDMI_COLORSPACE_YUV420)
				width /= 2;
		}
		height = hdev->para->timing.v_active;
		if (hdev->para->vic == HDMI_6_720x480i60_4x3 ||
			hdev->para->vic == HDMI_7_720x480i60_16x9 ||
			hdev->para->vic == HDMI_21_720x576i50_4x3 ||
			hdev->para->vic == HDMI_22_720x576i50_16x9)
			height /= 2;
		hd21_write_reg(VENC_VIDEO_TST_Y, 0x3ff);
		hd21_write_reg(VENC_VIDEO_TST_CB, 0x16);
		hd21_write_reg(VENC_VIDEO_TST_CR, 0x9);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_STRT, height);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_WIDTH, width);
		hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 0, 3, 1);
		hd21_write_reg(VENC_VIDEO_TST_MDSEL, 4);
		hd21_write_reg(VENC_VIDEO_TST_EN, 1);
		break;
	case 'g':
	case 'G':
		width = hdev->para->timing.h_active / block_num;
		step_dat = 1024 / block_num;
		ofst_x = hd21_read_reg(ENCP_VIDEO_HAVON_BEGIN) - 2;
		pr_info("Generate GRAY pattern\n");
		hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 0, 3, 1);//select pattern_gen output
		hd21_set_reg_bits(ENCP_VIDEO_RGBIN_CTRL, 1, 1, 1);//rgb src
		hd21_write_reg(VENC_VIDEO_TST_EN, 1);// test bist en
		hd21_write_reg(VENC_VIDEO_TST_MDSEL, 5);// mode gray
		hd21_set_reg_bits(VENC_VIDEO_TST_Y, step_dat, 0, 10);//gray step dat
		hd21_set_reg_bits(VENC_VIDEO_TST_CB, 0, 0, 3);//gray init sel
		hd21_set_reg_bits(VENC_VIDEO_TST_CR, 7, 0, 3);//gray step sel
		hd21_set_reg_bits(VENC_VIDEO_TST_CR, width , 3, 7);//gray step wid
		hd21_set_reg_bits(VENC_VIDEO_TST_CLRBAR_STRT, ofst_x, 0, 13);//gray ofst x
		break;
	case 'w':
	case 'W': {
		u32 startx, starty, endx, endy;
		u32 hactive = hdev->para->timing.h_active;
		u32 vactive = hdev->para->timing.v_active;

		if (hdev->para->timing.pi_mode == 0)
			vactive /= 2;

		starty = vactive * 2 / 10; // 2/10 border
		startx = hactive * 3 / 10; // 3/10 border
		endy   = vactive * 6 / 10; // 4/10 border
		endx   = hactive * 5 / 10; // 5/10 border

		hd21_write_reg(VENC_VIDEO_TST_EN, 0x87);
		hd21_write_reg(VENC_VIDEO_TST_MDSEL, 6);
		hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 0, 3, 1);
		hd21_set_reg_bits(ENCP_VIDEO_RGBIN_CTRL, 1, 1, 1);
		hd21_write_reg(VENC_VIDEO_TST_VDCNT_STSET, 2);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_STRT, startx);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_WIDTH, starty);
		hd21_write_reg(VENC_VIDEO_TST_Y, 0x3ff);
		hd21_write_reg(VENC_VIDEO_TST_CB, 0x3ff);
		hd21_write_reg(VENC_VIDEO_TST_CR, 0);
		hd21_write_reg(VENC_VIDEO_TST_VDCNT_STSET, 2);
		hd21_write_reg(VENC_VIDEO_TST_VDCNT_STSET, 3);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_STRT, endx);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_WIDTH, endy);
		hd21_write_reg(VENC_VIDEO_TST_Y, 0);
		hd21_write_reg(VENC_VIDEO_TST_CB, 0x3ff);
		hd21_write_reg(VENC_VIDEO_TST_CR, 0x3ff);
		hd21_write_reg(VENC_VIDEO_TST_VDCNT_STSET, 3);
		hd21_write_reg(VENC_VIDEO_TST_VDCNT_STSET, 0);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_STRT, vactive);
		hd21_write_reg(VENC_VIDEO_TST_CLRBAR_WIDTH, hactive);
		break;
	}
	case 0:
	default:
		if (enci_en) {
			hd21_write_reg(ENCI_TST_EN, 0);
		} else {
			hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 1, 3, 1);
			hd21_write_reg(VENC_VIDEO_TST_EN, 0);
		}
		break;
	}
}

static void hdmitx21_output_blank(unsigned int blank)
{
	/* TODO */
}

void get_kernel_enc_idx_clk_source(struct hdmitx_dev *hdev)
{
	char *dt_addr = NULL;
	int nodeoffset;
	char *propdata;

	dt_addr = (char *)env_get_ulong("dtb_mem_addr", 16, 0x1000000);
	if (!dt_addr)
		return;
	if (fdt_check_header(dt_addr) != 0)
		return;
	nodeoffset = fdt_path_offset(dt_addr, "/amhdmitx");
	if (nodeoffset < 0)
		return;

	propdata = (char *)fdt_getprop((const void *)dt_addr, nodeoffset, "enc_idx", NULL);
	if (propdata) {
		if (be32_to_cpup((u32 *)propdata) == 2)
			hdev->enc_idx = 2;
		else if (be32_to_cpup((u32 *)propdata) == 1)
			hdev->enc_idx = 1;
		else
			hdev->enc_idx = 0;
	}
	printf("hdmitx enc_idx: %d\n", hdev->enc_idx);

	propdata = (char *)fdt_getprop((const void *)dt_addr, nodeoffset, "clk_source_idx", NULL);
	if (propdata) {
		if (be32_to_cpup((u32 *)propdata) == 1)
			hdev->clk_source_idx = 1;
		else
			hdev->clk_source_idx = 0;
	}
	printf("hdmitx clk source: %d\n", hdev->clk_source_idx);

	return;
}

static void hdmitx_load_dts_config(struct hdmitx_dev *hdev)
{
	const void *dt_blob;
	int node;
	char *propdata;
	int ret;
	u32 tx_max_frl_rate;
	u32 max_refreshrate;
	u32 hdr_8bit_en = 0;

	hdev->tx_common.tx_hw = &hdev->tx_hw.base;
	struct tx_cap *txcap = &hdev->tx_common.tx_hw->hdmi_tx_cap;

	hdev->tx_common.res_1080p = 0;
	hdev->enc_idx = 0;
	/* default */
	hdev->tx_common.max_refreshrate = 60;
	hdev->tx_common.hdr_8bit_en = 0;
	dt_blob = gd->fdt_blob;
	if (!dt_blob) {
		printf("hdmitx: dt_blob is null\n");
		return;
	}

	ret = fdt_check_header(dt_blob);
	if (ret < 0) {
		printf("hdmitx: check dts: %s\n", fdt_strerror(ret));
		return;
	}

	node = fdt_path_offset(dt_blob, "/amhdmitx");
	if (node < 0) {
		printf("hdmitx: not find /amhdmitx node: %s\n", fdt_strerror(node));
		return;
	}

	propdata = (char *)fdt_getprop(dt_blob, node, "res_1080p", NULL);
	if (propdata) {
		if (be32_to_cpup((u32 *)propdata) == 1)
			hdev->tx_common.res_1080p = 1;
	}
	printf("res_1080p: %d\n", hdev->tx_common.res_1080p);
	hdev->tx_common.vesa_mode_en = 0;
	propdata = (char *)fdt_getprop(dt_blob, node, "vesa_mode_en", NULL);
	if (propdata)
		hdev->tx_common.vesa_mode_en =
			!!be32_to_cpup((u32 *)propdata);
	printf("vesa_mode_en: %d\n", hdev->tx_common.vesa_mode_en);

	/*
	 * bq201-s905d5 viu2 only has 250M
	 * Maximum supported resolution: 1080p60hz
	 */
	if (env_get("connector1_type") && is_valid_hdmi(env_get("connector1_type"))) {
		/*
		 * 1080p_limit
		 * 1: limit to 1080p60hz
		 * 0: unlimited
		 */
		propdata = (char *)fdt_getprop(dt_blob, node, "1080p_limit", NULL);
		if (propdata) {
			if (be32_to_cpup((u32 *)propdata) == 1)
				/*
				 * If 1080p_limit is equal to 1, it means 4k
				 * is not supported, and res_1080p needs to be written as 1
				 */
				hdev->tx_common.res_1080p = 1;
		}
		printf("1080p_limit: %d\n", hdev->tx_common.res_1080p);
	}

	/*
	 * the max tmds cap is 600Mhz by default,
	 * if soc limit to 1080p maximum, then the
	 * max tmds cap is 225Mhz
	 */
	if (hdev->tx_common.res_1080p)
		txcap->tx_max_tmds_clk = 225;
	else
		txcap->tx_max_tmds_clk = 600;

	if (hdev->chip_type == MESON_CPU_ID_S5)
		txcap->dsc_capable = true;
	else
		txcap->dsc_capable = false;

	hdev->tx_max_frl_rate = FRL_NONE; /* default */
	propdata = (char *)fdt_getprop(dt_blob, node, "tx_max_frl_rate", NULL);
	if (propdata) {
		tx_max_frl_rate = be32_to_cpup((u32 *)propdata);
		if (tx_max_frl_rate > FRL_12G4L)
			printf("wrong tx_max_frl_rate %d\n", tx_max_frl_rate);
		else
			hdev->tx_max_frl_rate = tx_max_frl_rate;
	}

	printf("tx_max_frl_rate: %d\n", hdev->tx_max_frl_rate);

	propdata = (char *)fdt_getprop(dt_blob, node, "max_refreshrate", NULL);
	if (propdata) {
		max_refreshrate = be32_to_cpup((u32 *)propdata);
		if (max_refreshrate > 120)
			printf("wrong max_refreshrate %d\n", max_refreshrate);
		else
			hdev->tx_common.max_refreshrate = max_refreshrate;
	}
	printf("max_refreshrate: %d\n", hdev->tx_common.max_refreshrate);

	hdev->vend_name = (char *)fdt_getprop(dt_blob, node, "vendor_name", NULL);
	hdev->prod_desc = (char *)fdt_getprop(dt_blob, node, "product_desc", NULL);

	propdata = (char *)fdt_getprop(dt_blob, node, "hdr_8bit_en", NULL);
	if (propdata) {
		hdr_8bit_en = be32_to_cpup((u32 *)propdata);
		if (hdr_8bit_en)
			hdev->tx_common.hdr_8bit_en = hdr_8bit_en;
	}
	printf("hdr_8bit_en: %d\n", hdev->tx_common.hdr_8bit_en);
}

static void amhdmitx_infoframe_init(struct hdmitx_dev *hdev)
{
	int ret = 0;

	ret = hdmi_vendor_infoframe_init(&hdev->infoframes.vend.vendor.hdmi);
	if (ret)
		pr_info("%s[%d] init vendor infoframe failed %d\n", __func__, __LINE__, ret);
	hdmi_avi_infoframe_init(&hdev->infoframes.avi.avi);
	if (hdev->vend_name && hdev->prod_desc)
		hdmi_spd_infoframe_init(&hdev->infoframes.spd.spd, hdev->vend_name,
					hdev->prod_desc);
	hdmi_audio_infoframe_init(&hdev->infoframes.aud.audio);
	hdmi_drm_infoframe_init(&hdev->infoframes.drm.drm);
}

void hdmitx21_init(void)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	static struct hdmi_format_para para;
	hdev->tx_common.tx_hw = &hdev->tx_hw.base;

	hdev->hwop.get_hpd_state = hdmitx_get_hpd_state;
	hdev->hwop.read_edid = hdmitx21_read_edid;
	hdev->hwop.turn_off = hdmitx_turnoff;
	hdev->hwop.list_support_modes = hdmitx_list_support_modes;
	hdev->hwop.dump_regs = hdmitx21_dump_regs;
	hdev->hwop.test_bist = hdmitx21_test_bist;
	hdev->hwop.test_prbs = hdmitx_test_prbs;
	hdev->hwop.set_div40 = hdmitx_set_div40;
	hdev->hwop.output_blank = hdmitx21_output_blank;
	hdmitx_load_dts_config(hdev);
	hdmi_hwp_init();
	amhdmitx_infoframe_init(hdev);
#ifdef CONFIG_EFUSE_OBJ_API
	get_hdmi_efuse(hdev);
#endif
	hdev->para = &para;
	hdev->dfm_type = -1;
	/* enable analog frequency division by default on S7 & S7D & S6 */
	if (hdev->chip_type >= MESON_CPU_ID_S7)
		hdev->clk_analog_path = 1;
	/*
	 * After the S7 chip, uboot introduced a standby solution,
	 * and power consumption was reduced after standby.
	 */
	//if (hdev->chip_type >= MESON_CPU_ID_S7)
	//	hdmitx_power_init();
}

/*
 * vid_pll_clk for master clk
 * RA bit[18:16] source 0: vid_pll0_clk
 * RG[7:0] XD0
 * RA[2:0] DIV4/2/1_EN
 */
static void set_vid_clk_div(struct hdmitx_dev *hdev, u32 div)
{
	/* default clk source : 0 */
	if (hdev->chip_type == MESON_CPU_ID_A9) {
		if (hdev->clk_source_idx == 1) {
			/* select vid_pll_clk_pre */
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL_A9, 0, 16, 3);
			/* for clk div */
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV_A9, div - 1, 0, 8);
			/* clk div gate */
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL_A9, 1, 0, 1);
		} else {
			/* select vid_pll_clk_pre */
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL_A9, 0, 16, 3);
			/* for clk div */
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_DIV_A9, div - 1, 0, 8);
			/* clk div gate */
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL_A9, 7, 0, 3);
		}
		if (hdev->clk_analog_path) {
			/* bit15
			 * 1: Analog frequency division
			 * 0: Digital frequency division(default)
			 */
			hd21_set_reg_bits(CLKCTRL_HDMI_CLK_CTRL_A9, 1, 15, 1);
			pr_info("select vid_pix_clk source for encp/pixel_clk\n");
		}
	} else {
		/* select vid_pll_clk */
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, 0, 16, 3);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_DIV, div - 1, 0, 8);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, 7, 0, 3);
		if (hdev->chip_type == MESON_CPU_ID_S7||
			hdev->chip_type == MESON_CPU_ID_S7D) {
			/* bit[18:16]:sel clk source.3'h0:vid_pll_clk, 3'h3:vid_pix_clk */
			/* [49]hdmi_vx1_pix_clk */
			if (hdev->clk_analog_path)
				hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, 3, 16, 3);
		}
	}
}

/* RD bit[5]:pixel clk gate enable */
static void set_hdmi_tx_pixel_div(u32 div)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	u32 vid_clk_ctrl0;
	u32 vid_clk_ctrl2;
	u32 hdmi_clk_ctrl0;

	if (hdev->chip_type == MESON_CPU_ID_A9) {
		if (hdev->clk_source_idx == 1)
			vid_clk_ctrl0 = CLKCTRL_VIID_CLK0_CTRL_A9;
		else
			vid_clk_ctrl0 = CLKCTRL_VID_CLK0_CTRL_A9;
		vid_clk_ctrl2 = CLKCTRL_VID_CLK0_CTRL2_A9;
		hdmi_clk_ctrl0 = CLKCTRL_HDMI_CLK_CTRL_A9;
	} else {
		vid_clk_ctrl0 = CLKCTRL_VID_CLK0_CTRL;
		vid_clk_ctrl2 = CLKCTRL_VID_CLK0_CTRL2;
		hdmi_clk_ctrl0 = CLKCTRL_HDMI_CLK_CTRL;
	}

	/* enable gate */
	hd21_set_reg_bits(vid_clk_ctrl2, 1, 5, 1);
	/* for s7 s7d s6 */
	if (hdev->chip_type == MESON_CPU_ID_S7 || hdev->chip_type == MESON_CPU_ID_S7D ||
	    hdev->chip_type == MESON_CPU_ID_S6 || hdev->chip_type == MESON_CPU_ID_A9) {
		if (hdev->para->cs == HDMI_COLORSPACE_YUV420) {
			hd21_set_reg_bits(vid_clk_ctrl0, 1, 1, 1);
			// div 2
			hd21_set_reg_bits(hdmi_clk_ctrl0, hdev->clk_source_idx == 1 ? 9 : 1, 16, 4);
		} else {
			// div 1
			hd21_set_reg_bits(hdmi_clk_ctrl0, hdev->clk_source_idx == 1 ? 8 : 0, 16, 4);
		}
	}
}

/*
 * RG [27:24] ENCP_CLK_SEL no need for S5? S5 use RE[15:12] as div
 * RA bit[19]: CLK_EN0
 * todo
 */
static void set_encp_div(void)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	switch (hdev->chip_type) {
	case MESON_CPU_ID_A9:
		if (hdev->clk_source_idx == 1)
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL_A9, 1, 19, 1);
		else
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL_A9, 1, 19, 1);
		break;
	case MESON_CPU_ID_S5:
	case MESON_CPU_ID_T7:
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_DIV, 1, 24, 4);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, 1, 19, 1);
		break;
	default:
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_DIV, 0, 24, 4);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, 1, 19, 1);
		break;
	}
}

/*
 * RD bit[2] ENCP CLK GATE, but for clk tree of S5,
 * RD bit[3] is for gate of ENC, not bit[2].
 * todo
 */
static void hdmitx_enable_encp_clk(void)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	/* default config
	 * enc_idx = 0, clk_source_idx = 0
	 */
	if (hdev->chip_type == MESON_CPU_ID_A9) {
		if (hdev->enc_idx == 1 && hdev->clk_source_idx == 1) {
			/* enc1 clk sel div1, use v2 clk config */
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV_A9, 8, 8, 4);
			/* enc1 clk gate */
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2_A9, 1, 11, 1);
		} else if (hdev->enc_idx == 1 && hdev->clk_source_idx == 0) {
			/* enc1 clk sel div1, use v0 clk config */
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV_A9, 0, 8, 4);
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2_A9, 1, 11, 1);
		} else if (hdev->enc_idx == 0 && hdev->clk_source_idx == 1) {
			/* enc0 clk sel div1, use v2 clk config*/
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV_A9, 8, 12, 4);
			/* enc0 clk gate */
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2_A9, 1, 10, 1);
		} else {
			/* enc0 clk sel div1 */
			hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV_A9, 0, 12, 4);
			/* enc0 clk gate */
			hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2_A9, 1, 10, 1);
		}
	} else {
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 2, 1);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 3, 1); /* TODO */
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 5, 1);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 9, 1);
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 10, 1);
		hd21_set_reg_bits(CLKCTRL_HTX_CLK_CTRL1, 1, 24, 1);
	}
}

static void hdmitx_enable_enci_clk(void)
{
	/* a9 not use enci */
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 0, 2);
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 2, 1);
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 3, 1);
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 5, 1);
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 9, 1);
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 10, 1);
	hd21_set_reg_bits(CLKCTRL_HTX_CLK_CTRL1, 1, 24, 1);
}

static void set_hdmitx_fe_clk(void)
{
	u32 tmp = 0;
	u32 vid_clk_cntl2;
	u32 vid_clk_div;
	u32 hdmi_clk_cntl;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (hdev->chip_type == MESON_CPU_ID_A9) {
		vid_clk_cntl2 = CLKCTRL_VID_CLK0_CTRL2_A9;
		vid_clk_div = CLKCTRL_VID_CLK0_DIV_A9;
		hdmi_clk_cntl = CLKCTRL_HDMI_CLK_CTRL_A9;

	} else {
		/* RD bit[9]: Gclk_hdmi_tx_fe_clk */
		vid_clk_cntl2 = CLKCTRL_VID_CLK0_CTRL2;
		/* RG [27:24] ENCP_CLK_SEL no need for S5? */
		vid_clk_div = CLKCTRL_VID_CLK0_DIV;
		/*
		* register wrong for S5, CLKCTRL_ENC0_HDMI_CLK_CTRL?
		* CLKCTRL_HDMI_CLK_CTRL bit[23:20] reserved in S5
		*/
		hdmi_clk_cntl = CLKCTRL_HDMI_CLK_CTRL;
	}

	hd21_set_reg_bits(vid_clk_cntl2, 1, 9, 1);

	if (hdev->chip_type == MESON_CPU_ID_A9) {
		hd21_set_reg_bits(hdmi_clk_cntl, hdev->clk_source_idx == 1 ? 8 : 0, 20, 4);
	} else {
		/* divider same as encp */
		tmp = (hd21_read_reg(vid_clk_div) >> 24) & 0xf;
		if (hdev->chip_type == MESON_CPU_ID_S1A)
			tmp = 0;
		hd21_set_reg_bits(hdmi_clk_cntl, tmp, 20, 4);
	}
}

static void _hdmitx21_set_clk(struct hdmitx_dev *hdev)
{
	set_vid_clk_div(hdev, 1);
	set_hdmi_tx_pixel_div(1);
	set_encp_div();
	hdmitx_enable_encp_clk();
	set_hdmitx_fe_clk();
}

/*
 * check the h_total with depth
 * for example, VIC4, 720p60hz
 * htotal will be 1650/8bit, 2062.5/10bit, 2475/12bit under tmds
 * htotal will be 825/8bit, 1031.25/10bit, 1237.5/12bit under frl
 * which will has the fraction.
 * Under such case, the GCP phase will be dynamic value
 */
static bool is_deep_htotal_frac(bool frl_mode, u32 h_total,
	enum hdmi_colorspace cs, enum hdmi_color_depth cd)
{
	if (frl_mode) {
		if (cs == HDMI_COLORSPACE_YUV420) {
			if (cd == COLORDEPTH_24B) {
				if (h_total % 4)
					return 1;
			} else if (cd == COLORDEPTH_30B) {
				if (h_total * 5 % 16)
					return 1;
			} else if (cd == COLORDEPTH_36B) {
				if (h_total * 3 % 8)
					return 1;
			}
		} else if (cs == HDMI_COLORSPACE_YUV444 || cs == HDMI_COLORSPACE_RGB) {
			if (cd == COLORDEPTH_24B) {
				if (h_total % 2)
					return 1;
			} else if (cd == COLORDEPTH_30B) {
				if (h_total * 5 % 8)
					return 1;
			} else if (cd == COLORDEPTH_36B) {
				if (h_total * 3 % 4)
					return 1;
			}
		} else if (cs == HDMI_COLORSPACE_YUV422) {
			if (h_total % 2)
				return 1;
		}
	} else {
		if (cs == HDMI_COLORSPACE_YUV420) {
			if (cd == COLORDEPTH_24B) {
				if (h_total % 2)
					return 1;
			} else if (cd == COLORDEPTH_30B) {
				if (h_total * 5 % 8)
					return 1;
			} else if (cd == COLORDEPTH_36B) {
				if (h_total * 3 % 4)
					return 1;
			}
		} else if (cs == HDMI_COLORSPACE_YUV444 || cs == HDMI_COLORSPACE_RGB) {
			if (cd == COLORDEPTH_24B) {
				return 0;
			} else if (cd == COLORDEPTH_30B) {
				if (h_total * 5 % 4)
					return 1;
			} else if (cd == COLORDEPTH_36B) {
				if (h_total * 3 % 2)
					return 1;
			}
		} else if (cs == HDMI_COLORSPACE_YUV422) {
			return 0;
		}
	}
	return 0;
}

static bool is_deep_phase_unstable(enum hdmi_colorspace cs, enum hdmi_color_depth cd)
{
	u8 gcp_cur_st = (hdmitx21_rd_reg(GCP_CUR_STAT_IVCTX) >> 5) & 0x3;

	pr_info("%s[%d] gcp_cur_st %d\n", __func__, __LINE__, gcp_cur_st);
	if (cs == HDMI_COLORSPACE_YUV422) {
		if (gcp_cur_st != 0)
			return 1;
	} else {
		if (cd == COLORDEPTH_36B) {
			if (gcp_cur_st != 0x2)
				return 1;
		} else {
			if (gcp_cur_st)
				return 1;
		}
	}

	return 0;
}

/* Enable CLK_ENCL */
void enable_crt_video_encl(u32 enable, u32 in_sel)
{
	/*
	 * RE bit[15:12] encl_clk_sel, 0: vid_pll0_clk
	 * encl_clk_sel:hi_viid_clk_div[15:12]
	 */
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV, in_sel,  12, 4);
	if (in_sel <= 4) {
		/*
		 * #if (SDF_CORNER == 0 || SDF_CORNER == 2)    //ss_corner
		 *       hd21_set_reg_bits(CLKCTRL_VID_CLK_CTRL, 1, 16, 3);  //sel div4 : 500M
		 * #endif
		 */
		/* RA bit[1:0] div2/1 */
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, 1, in_sel, 1);
	} else {
		hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL, 1, in_sel - 8, 1);
	}
	/*
	 * RD bit[3]: ENCL gated clock
	 * gclk_encl_clk:hi_vid_clk_cntl2[3]
	 */
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, enable, 3, 1);
}

/* Enable CLK_ENCP, no use for S5, already configure previously */
void enable_crt_video_encp(u32 enable, u32 in_sel)
{
	enable_crt_video_encl(enable, in_sel);
}

void enable_crt_video_encl2(u32 enable, u32 in_sel)
{
	/* encl_clk_sel:hi_viid_clk_div[15:12] */
	hd21_set_reg_bits(CLKCTRL_VIID_CLK2_DIV, in_sel, 12, 4);
	if (in_sel <= 4) { //V1
	/*
	 * #if (SDF_CORNER == 0 || SDF_CORNER == 2)    //ss_corner
	 *       hd21_set_reg_bits(CLKCTRL_VID_CLK_CTRL, 1, 16, 3);  //sel div4 : 500M
	 * #endif
	 */
		hd21_set_reg_bits(CLKCTRL_VID_CLK2_CTRL, 3, 0, 2);
	} else {
		hd21_set_reg_bits(CLKCTRL_VIID_CLK2_CTRL, 1, in_sel - 8, 1);
	}
	/*
	 * gclk_encl_clk:hi_vid_clk_cntl2[3]
	 * cts_enc2_clk
	 */
	hd21_set_reg_bits(CLKCTRL_VID_CLK2_CTRL2, enable, 3, 1);
}

/* Enable CLK_ENCP */
void enable_crt_video_encp2(u32 enable, u32 in_sel)
{
	enable_crt_video_encl2(enable, in_sel);
}

/*
 * master_clk selects source from vid_pll0_clk or vid_pll1_clk(fpll_pixel_clk)
 * under FRL mode, no matter DSC or non-DSC, select fpll_pixel_clk
 * it's used for pixel/pnx/enc/fe clk under frl & non-DSC mode;
 * and used for pixel/pnx clk under frl & DSC mode (enc_clk mux to v2_master_clk
 * and fe_clk mux to GP2_pll, refer to hdmitx_mux_gp2_pll);
 */
static void hdmitx_mux_vid_pll_clk(struct hdmitx_dev *hdev)
{
	/* RA bit[18:16] vid_pll_clk source: 0 vid_pll0_clk, 4 vid_pll1_clk */
	if (hdev->chip_type == MESON_CPU_ID_S5)
		hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL, hdev->para->frl_rate ? 4 : 0, 16, 3);
}

/*
 * In the DSC mode, the v2_master_clk will choose gp2_pll_clk
 * this mux is for enc_clk & fe_clk
 * note enc_clk need go through CRT_VIDEO, while fe_clk can
 * directly mux to gp2_pll
 */
static void hdmitx_mux_gp2_pll(struct hdmitx_dev *hdev)
{
	/*
	 * RB bit[18:16] V2_cntl_clk_in_sel
	 * bit[19] V2_cntl_clk_en0, bit[0]:V2_cntl_div1_en
	 * select gp2_pll_clk->v2_master_clk->enc_clk div1
	 */
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL, 1, 16, 3);
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL, 1, 19, 1);
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_CTRL, 1, 0, 1);

	/*
	 * RE bit[15:12] enc_clk mux to v2_master_clk
	 * bit[7:0] V2_cntl_xd0
	 * bit[16] V2_cntl_clk_div_en
	 */
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV, 8, 12, 4);
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV, 0, 0, 8);
	hd21_set_reg_bits(CLKCTRL_VIID_CLK0_DIV, 1, 16, 1);

	/* RD bit[3] ENC gate enable */
	hd21_set_reg_bits(CLKCTRL_VID_CLK0_CTRL2, 1, 3, 1);

	/* RF fe_clk mux to gp2_pll_clk */
	hd21_set_reg_bits(CLKCTRL_ENC_HDMI_CLK_CTRL, 1, 13, 2); /* mux */
	hd21_set_reg_bits(CLKCTRL_ENC_HDMI_CLK_CTRL, 1, 12, 1); /* en */
	hd21_set_reg_bits(CLKCTRL_ENC_HDMI_CLK_CTRL, 0, 8, 4); /* div */
}

/*
 * Enable HDMI_TX_PIXEL_CLK
 * Note: when in_sel == 15, select tcon_clko
 */
void enable_crt_video_hdmi(u32 enable, u32 in_sel, u8 enc_sel)
{
	u32 data32;
	u32 addr_vid_clk02;
	u32 addr_viid_clk02;
	u32 addr_vid_clk022;
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	struct hdmi_format_para *para = hdev->para;

	addr_vid_clk02 = (enc_sel == 0) ? CLKCTRL_VID_CLK0_CTRL : CLKCTRL_VID_CLK2_CTRL;
	addr_viid_clk02 = (enc_sel == 0) ? CLKCTRL_VIID_CLK0_CTRL : CLKCTRL_VIID_CLK2_CTRL;
	addr_vid_clk022 = (enc_sel == 0) ? CLKCTRL_VID_CLK0_CTRL2 : CLKCTRL_VID_CLK2_CTRL2;

	if (in_sel <= 4) { //V1
		if (in_sel == 1)
			/*
			 * If 420 mode, need to turn on div1_clk for hdmi_tx_fe_clk
			 * For hdmi_tx_fe_clk and hdmi_tx_pnx_clk
			 */
			hd21_set_reg_bits(addr_vid_clk02, 3, 0, 2);
	} else if (in_sel <= 9) { //V2
		/* For hdmi_tx_pixel_clk */
		hd21_set_reg_bits(addr_viid_clk02, 1, in_sel - 8, 1);
	}

	/*
	 * RD bit[10,9,5] for pnx/fe/pixel clk gate
	 */
	/* Enable hdmi_tx_pnx_clk */
	hd21_set_reg_bits(addr_vid_clk022, enable, 10, 1);
	/* Enable hdmi_tx_fe_clk */
	hd21_set_reg_bits(addr_vid_clk022, enable, 9, 1);
	/* Enable hdmi_tx_pixel_clk */
	hd21_set_reg_bits(addr_vid_clk022, enable, 5, 1);

	/*
	 * RF
	 * [22:21] clk_sl: 0=enc0_hdmi_tx_pnx_clk, 1=enc2_hdmi_tx_pnx_clk.
	 * [   20] clk_en for hdmi_tx_pnx_clk
	 * [19:16] clk_div for hdmi_tx_pnx_clk
	 * [14:13] clk_sl: 0=enc0_hdmi_tx_fe_clk, 1=enc2_hdmi_tx_fe_clk.
	 * [   12] clk_en for hdmi_tx_fe_clk
	 * [11: 8] clk_div for hdmi_tx_fe_clk
	 * [ 6: 5] clk_sl: 0=enc0_hdmi_tx_pixel_clk, 1=enc2_hdmi_tx_pixel_clk.
	 * [    4] clk_en for hdmi_tx_pixel_clk
	 * [ 3: 0] clk_div for hdmi_tx_pixel_clk
	 * this bit13 of CLKCTRL_ENC_HDMI_CLK_CTRL will select source from
	 * enc0_hdmi_tx_fe_clk, while it need to select source from gp2
	 */
	data32 = 0;
	data32 = (enc_sel << 21) |
		 (0 << 20) |
		 (0 << 16) |
		 (enc_sel << 13) |
		 (0 << 12) |
		 (0 << 8) |
		 (enc_sel << 5) |
		 (0 << 4) |
		 (0 << 0);
	if (hdev->chip_type == MESON_CPU_ID_S5) {
		if (para->cs == HDMI_COLORSPACE_YUV420 && !hdev->para->frl_rate) {
			data32 |= (1 << 0); /* pixel_clk DIV */
			data32 |= (1 << 8); /* fe_clk DIV */
			data32 |= (1 << 16); /* pnx_clk DIV */
		}
	}
	hd21_write_reg(CLKCTRL_ENC_HDMI_CLK_CTRL, data32);
	hd21_set_reg_bits(CLKCTRL_ENC_HDMI_CLK_CTRL, 1, 20, 1);
	hd21_set_reg_bits(CLKCTRL_ENC_HDMI_CLK_CTRL, 1, 12, 1);
	hd21_set_reg_bits(CLKCTRL_ENC_HDMI_CLK_CTRL, 1, 4, 1);
}   /* enable_crt_video_hdmi */

static void construct_avi_packet(struct hdmitx_dev *hdev)
{
	struct hdmi_avi_infoframe *info = &hdev->infoframes.avi.avi;
	struct hdmi_format_para *para = hdev->para;
	char *scan_info = env_get("scan_info");
	bool kernel_6_12 = get_kernel_dtb_info();
	struct rx_cap *prxcap = &hdev->RXCap;
	/* underscan is the default value */
	enum hdmi_scan_mode scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
	enum hdmi_picture_aspect pic_ar = hdmitx_mode_get_vic_aspect_ratio(para->timing.vic);

	hdmi_avi_infoframe_init(info);

	info->version = 2;
	info->colorspace = para->cs;
	if (para->timing.v_active <= 576)
		info->colorimetry = HDMI_COLORIMETRY_ITU_601;
	else
		info->colorimetry = HDMI_COLORIMETRY_ITU_709;
	if (pic_ar == HDMI_PICTURE_ASPECT_4_3)
		info->picture_aspect = HDMI_PICTURE_ASPECT_4_3;
	else if (pic_ar == HDMI_PICTURE_ASPECT_NONE)
		info->picture_aspect = HDMI_PICTURE_ASPECT_NONE;
	else
		info->picture_aspect = HDMI_PICTURE_ASPECT_16_9;
	info->active_aspect = HDMI_ACTIVE_ASPECT_PICTURE;
	info->itc = 0;
	info->extended_colorimetry = HDMI_EXTENDED_COLORIMETRY_XV_YCC_601;
	info->quantization_range = HDMI_QUANTIZATION_RANGE_LIMITED;
	info->nups = HDMI_NUPS_UNKNOWN;
	info->video_code = para->timing.vic;
	if (para->timing.vic == HDMI_95_3840x2160p30_16x9 ||
		para->timing.vic == HDMI_94_3840x2160p25_16x9 ||
		para->timing.vic == HDMI_93_3840x2160p24_16x9 ||
		para->timing.vic == HDMI_98_4096x2160p24_256x135 ||
		para->timing.vic >= HDMITX_VESA_OFFSET)
		/* HDMI Spec V1.4b P151 */
		info->video_code = 0;
	/* refer to CTA-861-H Page 69 */
	if (info->video_code >= 128)
		info->version = 3;
	info->ycc_quantization_range = HDMI_YCC_QUANTIZATION_RANGE_LIMITED;
	info->content_type = HDMI_CONTENT_TYPE_GRAPHICS;
	info->pixel_repeat = 0;
	/* interlaced modes */
	if (para->timing.pi_mode == 0) {
		if (para->timing.h_active == 1440)
			info->pixel_repeat = 1;
		if (para->timing.h_active == 2880)
			info->pixel_repeat = 3;
	}
	info->top_bar = 0;
	info->bottom_bar = 0;
	info->left_bar = 0;
	info->right_bar = 0;

	/* NO_DATA for special TV set, and underscan for other TV sets */
	if (hdmitx_find_vendor_scan_non_std(hdev->rawedid)) {
		info->scan_mode = HDMI_SCAN_MODE_NONE;
	} else if (scan_info && kernel_6_12) {
		/* Add scan info policy only to kernel 6.12 */
		if (scan_info[0] == '0')
			info->scan_mode = HDMI_SCAN_MODE_NONE;
		else if (scan_info[0] == '1')
			info->scan_mode = HDMI_SCAN_MODE_OVERSCAN;
		else if (scan_info[0] == '2')
			info->scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
		else if (scan_info[0] == '3')
			info->scan_mode =
				hdmitx_check_scan_info(prxcap, scan_mode, para->timing.vic);
	} else {
		/*
		 * If uboot does not configure the scan_info environment,
		 * the kernel default configuration is underscan
		 */
		info->scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
	}

	hdmi_avi_infoframe_set(info);
}

static void construct_spd_packet(struct hdmitx_dev *hdev)
{
	struct hdmi_spd_infoframe *info = &hdev->infoframes.spd.spd;

	if (hdev->vend_name && hdev->prod_desc)
		hdmi_spd_infoframe_set(info);
}

static void construct_audio_packet(struct hdmitx_dev *hdev)
{
	struct hdmi_audio_infoframe *info = &hdev->infoframes.aud.audio;

	hdmi_audio_infoframe_init(info);

	info->coding_type = HDMI_AUDIO_CODING_TYPE_STREAM;
	info->channels = CC_2CH + 1;
	hdmi_audio_infoframe_set(info);
}

static void hdmi_set_vend_spec_infofram(struct hdmitx_dev *hdev,
					enum hdmi_vic videocode)
{
	u8 db[28] = {0};
	u8 *ven_db = &db[1];
	u8 ven_hb[3];

	ven_hb[0] = 0x81;
	ven_hb[1] = 0x01;
	ven_hb[2] = 0x5;
	memset(db, 0, sizeof(db));

	/* For non-4kx2k mode setting */
	if (videocode == 0) {
		hdmi_vend_infoframe_rawset(NULL, NULL);
		return;
	}

	ven_db[0] = GET_OUI_BYTE0(HDMI_IEEE_OUI);
	ven_db[1] = GET_OUI_BYTE1(HDMI_IEEE_OUI);
	ven_db[2] = GET_OUI_BYTE2(HDMI_IEEE_OUI);
	/* 4k x 2k  Spec P156 */
	ven_db[3] = 0x00;

	if (videocode == HDMI_95_3840x2160p30_16x9) {
		ven_db[3] = 0x20;
		ven_db[4] = 0x1;
	} else if (videocode == HDMI_94_3840x2160p25_16x9) {
		ven_db[3] = 0x20;
	ven_db[4] = 0x2;
	} else if (videocode == HDMI_93_3840x2160p24_16x9) {
		ven_db[3] = 0x20;
		ven_db[4] = 0x3;
	} else if (videocode == HDMI_98_4096x2160p24_256x135) {
		ven_db[3] = 0x20;
		ven_db[4] = 0x4;
	} else {
		;
	}
	hdmi_vend_infoframe_rawset(ven_hb, db);
}

static void set_hdmitx_enc_idx(unsigned int val)
{
	struct arm_smccc_res res;

	arm_smccc_smc(HDCPTX_IOOPR, CONF_ENC_IDX, 1, !!val, 0, 0, 0, 0, &res);
}

//new future for s1a and later chips
static void vpu_hdmi_set_matrix(struct hdmitx_dev *hdev, int mode)
{
	u32 MATRIX_COEF00_01;
	u32 MATRIX_COEF02_10;
	u32 MATRIX_COEF11_12;
	u32 MATRIX_COEF20_21;
	u32 MATRIX_COEF22;
	u32 MATRIX_PRE_OFFSET0_1;
	u32 MATRIX_PRE_OFFSET2;
	u32 MATRIX_OFFSET0_1;
	u32 MATRIX_OFFSET2;
	u32 MATRIX_EN_CTRL;
	u32 vpu_hdmi_fmt_ctrl;

	if (hdev->chip_type == MESON_CPU_ID_A9) {
		MATRIX_COEF00_01 = VPU_HDMI_MATRIX_COEF00_01_A9;
		MATRIX_COEF02_10 = VPU_HDMI_MATRIX_COEF02_10_A9;
		MATRIX_COEF11_12 = VPU_HDMI_MATRIX_COEF11_12_A9;
		MATRIX_COEF20_21 = VPU_HDMI_MATRIX_COEF20_21_A9;
		MATRIX_COEF22 = VPU_HDMI_MATRIX_COEF22_A9;
		MATRIX_PRE_OFFSET0_1 = VPU_HDMI_MATRIX_PRE_OFFSET0_1_A9;
		MATRIX_PRE_OFFSET2 = VPU_HDMI_MATRIX_PRE_OFFSET2_A9;
		MATRIX_OFFSET0_1 = VPU_HDMI_MATRIX_OFFSET0_1_A9;
		MATRIX_OFFSET2 = VPU_HDMI_MATRIX_OFFSET2_A9;
		MATRIX_EN_CTRL = VPU_HDMI_MATRIX_EN_CTRL_A9;
		vpu_hdmi_fmt_ctrl = VPU_HDMI_FMT_CTRL_A9;
	} else {
		MATRIX_COEF00_01 = VPU_HDMI_MATRIX_COEF00_01;
		MATRIX_COEF02_10 = VPU_HDMI_MATRIX_COEF02_10;
		MATRIX_COEF11_12 = VPU_HDMI_MATRIX_COEF11_12;
		MATRIX_COEF20_21 = VPU_HDMI_MATRIX_COEF20_21;
		MATRIX_COEF22 = VPU_HDMI_MATRIX_COEF22;
		MATRIX_PRE_OFFSET0_1 = VPU_HDMI_MATRIX_PRE_OFFSET0_1;
		MATRIX_PRE_OFFSET2 = VPU_HDMI_MATRIX_PRE_OFFSET2;
		MATRIX_OFFSET0_1 = VPU_HDMI_MATRIX_OFFSET0_1;
		MATRIX_OFFSET2 = VPU_HDMI_MATRIX_OFFSET2;
		MATRIX_EN_CTRL = VPU_HDMI_MATRIX_EN_CTRL;
		vpu_hdmi_fmt_ctrl = VPU_HDMI_FMT_CTRL;
	}

	switch (mode) {
	case YUV2RGB:
		pr_info("ycbcr2rgb matrix\n");
		//ycbcr not full range, 601 conversion		/* vd1/post */
		hd21_write_reg(MATRIX_PRE_OFFSET0_1,
			(0x1e00 << 16) | 0x1fc0);
		hd21_write_reg(MATRIX_PRE_OFFSET2, 0x1e00);

		/*
		 * -512  [1577	  1024	  0   ]   [Cr] [64]   [R]
		 * -64	 [-469	  1024	  -188] * [Y ] [64] = [G]
		 * -512  [0		  1024	  1858]   [Cb] [64]   [B]
		 */
		hd21_write_reg(MATRIX_COEF00_01, (0x0615 << 16) | 0x0400);
		hd21_write_reg(MATRIX_COEF02_10, (0x0000 << 16) | 0x1e2b);
		hd21_write_reg(MATRIX_COEF11_12, (0x0400 << 16) | 0x1f44);
		hd21_write_reg(MATRIX_COEF20_21, (0x0000 << 16) | 0x0400);
		hd21_write_reg(MATRIX_COEF22, 0x0742);
		hd21_write_reg(MATRIX_OFFSET0_1, (0x0040 << 16) | 0x0040);
		hd21_write_reg(MATRIX_OFFSET2, 0x0040);

		//enable matrix_ycbcr2rgb
		hd21_set_reg_bits(vpu_hdmi_fmt_ctrl, 3, 0, 2);
		break;
	case RGB2YUV:
		pr_info("rgb2ycbcr matrix\n");
		/*
		 * ycbcr not full range, 601 conversion
		 * [0.439	 -0.368 -0.071]   [R]	[Cr]
		 * [0.257	 0.504	 0.098] * [G]	[Y ]
		 * [-0.148	 -0.291  0.439]   [B] = [Cb]
		 */
		hd21_write_reg(MATRIX_PRE_OFFSET0_1, 0x0);
		hd21_write_reg(MATRIX_PRE_OFFSET2, 0x0);
		hd21_write_reg(MATRIX_COEF00_01, (0x1c2 << 16) | 0x1e87);
		hd21_write_reg(MATRIX_COEF02_10, (0x1fb7 << 16) | 0x107);
		hd21_write_reg(MATRIX_COEF11_12, (0x204 << 16) | 0x64);
		hd21_write_reg(MATRIX_COEF20_21, (0x1f68 << 16) | 0x1ed6);
		hd21_write_reg(MATRIX_COEF22, 0x1c2);
		hd21_write_reg(MATRIX_OFFSET0_1, ((0x0200)  << 16) | (0x40));
		hd21_write_reg(MATRIX_OFFSET2, (0x0200));
		/* enable matrix_rgb2ycbcr */
		hd21_set_reg_bits(vpu_hdmi_fmt_ctrl, 0, 0, 2);
		break;
	default:
		pr_err("unsupported matrix mode\n");
	}
}

/* need enable phy to digital and keep tmds clk */
static void hdmitx_set_phy_todig(struct hdmitx_dev *hdev)
{
	switch (hdev->chip_type) {
	case MESON_CPU_ID_S7:
	case MESON_CPU_ID_S7D:
	case MESON_CPU_ID_S6:
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3, 0, 1, 1);
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3, 0, 3, 1);
		usleep_range(100, 110);
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3, 3, 0, 2);
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3, 1, 3, 1);
		break;
	case MESON_CPU_ID_A9:
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3_A9, 0, 1, 1);
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3_A9, 0, 3, 1);
		usleep_range(100, 110);
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3_A9, 3, 0, 2);
		hd21_set_reg_bits(ANACTRL_HDMIPHY_CTRL3_A9, 1, 3, 1);
		break;
	default:
		/* pr_info("not match chip type to enable phy to dig\n"); */
		return;
	}
	pr_info("enable phy to dig\n");
}

static void hdmitx_set_clkdiv(struct hdmitx_dev *hdev)
{
}

static void hdmitx21_set_reset_reg_bit(u32 addr, u32 bit_nr)
{
	if (bit_nr > 31)
		return;

	hdmitx21_set_reg_bits(addr, 1, bit_nr, 1);
	hdmitx21_set_reg_bits(addr, 0, bit_nr, 1);
}

/*
 * not use, maybe use later and enable here
 * static void hdmitx21_nreset_reg_bit(u32 addr, u32 bit_nr)
 * {
 *	if (bit_nr > 31)
 *		return;
 *	hdmitx21_set_reg_bits(addr, 0, bit_nr, 1);
 *	hdmitx21_set_reg_bits(addr, 1, bit_nr, 1);
 * }
 */

void hdmitx_soft_reset(u32 bits_nr)
{
	pr_info("%s[%d]\n", __func__, __LINE__);
	if (bits_nr & BIT(0)) {
		/* 18or10to20 fifos Software reset */
		hdmitx21_set_reset_reg_bit(PWD_SRST_IVCTX, 2);
	}
	if (bits_nr & BIT(1)) {
		/* Software Reset. Reset all internal logic */
		hdmitx21_set_reset_reg_bit(PWD_SRST_IVCTX, 0);
	}
	if (bits_nr & BIT(2)) {
		/* reset for the cipher engine */
		hdmitx21_set_reset_reg_bit(HDCP_CTRL_IVCTX, 2);
	}
	if (bits_nr & BIT(3)) {
		/* HW TPI State Machine Reset */
		hdmitx21_set_reset_reg_bit(AON_CYP_CTL_IVCTX, 3);
	}
	if (bits_nr & BIT(4)) {
		/* Software Reset for hdcp2x logic only */
		hdmitx21_set_reset_reg_bit(HDCP2X_TX_SRST_IVCTX, 5);
	}
	if (bits_nr & BIT(5)) {
		/* PCLK to TCLK Video FIFO Software reset */
		hdmitx21_set_reset_reg_bit(PWD_SRST_IVCTX, 1);
		/* clear pfifo intr */
		hdmitx21_set_reg_bits(INTR2_SW_TPI_IVCTX, 1, 1, 1);
	}
}

void hdmitx21_set(struct hdmitx_dev *hdev)
{
	struct hdmi_format_para *para = hdev->para;
	u32 enc_sel = 0;
	u32 data32;
	u32 vpu_hdmi_setting_reg = VPU_HDMI_SETTING;
	u32 vpu_hdmi_fmt_ctrl_reg = VPU_HDMI_FMT_CTRL;
	enum hdmi_vic vic = para->timing.vic;
	unsigned char checksum[11];
	enum hdmi_vic videocode;
#ifdef CONFIG_AML_VOUT
	struct vinfo_s *info = vout_get_current_vinfo();
#endif
	struct dsc_notifier_data_s dsc_notifier_data;

	para->frl_rate = hdmitx_select_frl_rate(&para->dsc_en,
						hdev->tx_common.tx_hw->hdmi_tx_cap.dsc_policy,
						para->vic, para->cs, para->cd);
	if (para->dsc_en && hdev->chip_type == MESON_CPU_ID_S5) {
		/*
		 * notify hdmitx format to dsc, and dsc module will
		 * calculate pps data and venc/pixel clock
		 */
		dsc_notifier_data.pic_width = hdev->para->timing.h_active;
		dsc_notifier_data.pic_height = hdev->para->timing.v_active;
		dsc_notifier_data.color_format = hdev->para->cs;
		/*
		 * note: for y422 need set bpc to 8 in pps,
		 * otherwise y422 iter in cts HFR1-85 will fail
		 */
		if (hdev->para->cs == HDMI_COLORSPACE_YUV422)
			dsc_notifier_data.bits_per_component = 8;
		else if (hdev->para->cd == COLORDEPTH_24B)
			dsc_notifier_data.bits_per_component = 8;
		else if (hdev->para->cd == COLORDEPTH_30B)
			dsc_notifier_data.bits_per_component = 10;
		else if (hdev->para->cd == COLORDEPTH_36B)
			dsc_notifier_data.bits_per_component = 12;
		else
			dsc_notifier_data.bits_per_component = 8;
		dsc_notifier_data.fps = hdev->para->timing.v_freq;
#ifdef CONFIG_AML_DSC_ENC
		int ret;
		ret = aml_set_dsc_input_param(&dsc_notifier_data);
		if (ret < 0)
			pr_info("[%s] set dsc input param error\n", __func__);
		else
			;
#endif

#ifdef CONFIG_AML_DSC_ENC
			hdmitx_get_dsc_data(&hdev->dsc_data);
#endif
	}
	/* if manual_frl_rate is true, set to force frl_rate */
	if (hdev->manual_frl_rate) {
		para->frl_rate = hdev->manual_frl_rate;
		pr_info("manually frl rate %d\n", para->frl_rate);
	}

	/* explicitly clear frl rate firstly when output FRL */
	hdmitx_set_frlrate_none(hdev);
	/* gp2 setting has been set for fe/enc for dsc*/
	hdmitx21_set_clk(hdev);
	hdmitx_phy_pre_init(hdev);
	/* if (hdev->chip_type < MESON_CPU_ID_S5) */
	_hdmitx21_set_clk(hdev);
	/* [92]cts_htx_tmds clk config */
	hdmitx_set_clkdiv(hdev);
	hdmitx_mux_vid_pll_clk(hdev);
	//if (!hdev->pxp_mode)
	//	aml_audio_init();  /* Init audio hw firstly */
	if (hdev->enc_idx == 2) {
		set_hdmitx_enc_idx(2);
		hd21_set_reg_bits(VPU_DISP_VIU2_CTRL, 1, 29, 1);
		//hd21_set_reg_bits(VPU_VIU_VENC_MUX_CTRL, 2, 2, 2);
	} else if (hdev->enc_idx == 1) {
		set_hdmitx_enc_idx(1);
	}
	/* dsc program step8.1: Make sure VENC timing gen is disabled. */
	hdmitx21_venc_en(0, 0);

	/* turn off venc0/1 */
	switch (hdev->chip_type) {
	case MESON_CPU_ID_A9:
		hd21_set_reg_bits(VPU_HDMI_SETTING_A9, 0, (hdev->enc_idx == 0) ? 0 : 1, 1);
		break;
	default:
		break;
	}

	/* dsc program step8.3: Program VPU/HDMI setting. */
	/* below crt_video_encp* is ENC for T7 */
	if (hdev->chip_type == MESON_CPU_ID_T7) {
		if (hdev->enc_idx == 0)
			enable_crt_video_encp(1, 0);
		else
			enable_crt_video_encp2(1, 0);
	}
	/* set divider for pixel/pnx/fe clk and gate */
	/* it will override above set for enc/fe for DSC */
	enable_crt_video_hdmi(1,
			      (TX_INPUT_COLOR_FORMAT == HDMI_COLORSPACE_YUV420) ? 1 : 0,
			      hdev->enc_idx);
	if (para->dsc_en)
		hdmitx_mux_gp2_pll(hdev);

	/* configure GCP */
	/*
	 * for 8bit depth or y422: non-merge gcp mode + clr_avmute,
	 * for dc mode: merge gcp mode + clr_avmute
	 */
	if (para->cs == HDMI_COLORSPACE_YUV422 || para->cd == COLORDEPTH_24B || para->dsc_en) {
		hdmitx21_set_reg_bits(GCP_CNTL_IVCTX, 0, 0, 1);
		/* hdmi_gcppkt_manual_set(1); */
	} else {
		/* hdmi_gcppkt_manual_set(0); */
		hdmitx21_set_reg_bits(GCP_CNTL_IVCTX, 1, 0, 1);
	}

	/*
	 * --------------------------------------------------------
	 * Enable viu vsync interrupt, enable hdmitx interrupt, enable htx_hdcp22 interrupt
	 * --------------------------------------------------------
	 */
	hd21_write_reg(VPU_VENC_CTRL, 1);
	if (hdev->enc_idx == 2) {
		/* Enable VENC2 to HDMITX path */
		hd21_set_reg_bits(SYSCTRL_VPU_SECURE_REG0, 1, 16, 1);
	}
	/*
	 * --------------------------------------------------------
	 * Set TV encoder for HDMI
	 * --------------------------------------------------------
	 */
	pr_info("configure venc\n");
	/* only 480i / 576i use the ENCI */
	if (para->timing.pi_mode == 0 &&
		(para->timing.v_active == 480 || para->timing.v_active == 576) &&
		hdev->chip_type != MESON_CPU_ID_A9) {
		/* sel enci timming */
		hd21_write_reg(VPU_VENC_CTRL, 0);
		set_tv_enci_new(hdev, enc_sel, vic, 1);
		hdmitx_enable_enci_clk();
	} else {
		/* A9 not have enci, use encp to configure the output interlaced format */
		pr_info("sel encp timming\n");
		/* sel encp timming */
		hd21_write_reg(VPU_VENC_CTRL, 1);
		set_tv_encp_new(hdev, enc_sel, vic, 1);
		hdmitx_enable_encp_clk();
	}

	/*
	 * --------------------------------------------------------
	 * Configure video format timing for HDMI:
	 * Based on the corresponding settings in set_tv_enc.c, calculate
	 * the register values to meet the timing requirements defined in CEA-861-D
	 * --------------------------------------------------------
	 */
	pr_info("configure VIC%d timing\n", vic);

	/*
	 * [ 1: 0] hdmi_vid_fmt. 0=444; 1=convert to 422; 2=convert to 420.
	 * [ 3: 2] chroma_dnsmp_h. 0=use pixel 0; 1=use pixel 1; 2=use average.
	 * [    4] dith_en. 1=enable dithering before HDMI TX input.
	 * [    5] hdmi_dith_md: random noise selector.
	 * [ 9: 6] hdmi_dith10_cntl.
	 * [   10] hdmi_round_en. 1= enable 12-b rounded to 10-b.
	 * [   11] tunnel_en
	 * [21:12] hdmi_dith_new
	 * [23:22] chroma_dnsmp_v. 0=use line 0; 1=use line 1; 2=use average.
	 * [27:24] pix_repeat
	 * [   31] for s7d: cntl_hdmi_matrix_en. 1=enable(yuv2rgb or rgb2yuv);
	 * VPU_HDMI_FMT_CTRL in every chips need check
	 */
	data32 = 0;
	switch (hdev->chip_type) {
	case MESON_CPU_ID_S6:
		/* bit[31] = 1 enable ycbcr2rgb or rgb2yuv */
		data32 = (((para->cs == HDMI_COLORSPACE_RGB) ? 3 :
				(para->cs == HDMI_COLORSPACE_YUV420) ? 2 :
			  (para->cs == HDMI_COLORSPACE_YUV422) ? 1 : 0) << 0) |
			  (0 << 2) |
			  (0 << 4) |
			  (0 << 5) |
			  (0 << 6) |
			  (((para->cd == COLORDEPTH_24B) ? 1 : 0) << 10) |
			  (0 << 11) |
			  (0 << 12) |
			  (2 << 22) |
			  (0 << 24) |
			  (((para->cs == HDMI_COLORSPACE_RGB) ? 1U : 0U) << 31);
		break;
	case MESON_CPU_ID_A9:
		vpu_hdmi_fmt_ctrl_reg = VPU_HDMI_FMT_CTRL_A9;
		/* bit[31] = 1 enable ycbcr2rgb or rgb2yuv */
		data32 = (((para->cs == HDMI_COLORSPACE_RGB) ? 3 :
				(para->cs == HDMI_COLORSPACE_YUV420) ? 2 :
				(para->cs == HDMI_COLORSPACE_YUV422) ? 1 : 0) << 0) |
				(((para->cd == COLORDEPTH_24B) ? 1 : 0) << 10) |
				(2 << 22) |
				(para->timing.pixel_repetition_factor << 24) |
				(((para->cs == HDMI_COLORSPACE_RGB) ? 1 : 0) << 31);
		break;
	case MESON_CPU_ID_S1A:
		/* bit[1,0] = 3 enable ycbcr2rgb */
		data32 = (para->cs == HDMI_COLORSPACE_RGB) ?
			  3 : ((para->cs == HDMI_COLORSPACE_YUV422) ? 1 : 0) |
			  (2 << 2) |
			  (0 << 4) |
			  (0 << 5) |
			  (0 << 6) |
			  (((para->cd == COLORDEPTH_24B) ? 1 : 0) << 10) |
			  (0 << 11) |
			  (0 << 12) |
			  (2 << 22) |
			  (0 << 24);
		break;
	case MESON_CPU_ID_S7:
	case MESON_CPU_ID_S7D:
		/* bit[1,0] = 3 enable ycbcr2rgb */
		data32 = (((para->cs == HDMI_COLORSPACE_RGB) ? 3 :
			(para->cs == HDMI_COLORSPACE_YUV420) ? 2 :
			(para->cs == HDMI_COLORSPACE_YUV422) ? 1 : 0) << 0) |
			  (2 << 2) |
			  (0 << 4) |
			  (0 << 5) |
			  (0 << 6) |
			  (((para->cd == COLORDEPTH_24B) ? 1 : 0) << 10) |
			  (0 << 11) |
			  (0 << 12) |
			  (2 << 22) |
			  (0 << 24);
		if (hdev->chip_type == MESON_CPU_ID_S7D &&
			para->cs == HDMI_COLORSPACE_RGB)
			data32 |= 1U << 31;
		break;
	case MESON_CPU_ID_T7:
	case MESON_CPU_ID_S5:
	default:
		data32 = (((para->cs == HDMI_COLORSPACE_YUV420) ? 2 :
			  (para->cs == HDMI_COLORSPACE_YUV422) ? 1 : 0) << 0) |
			  (2 << 2) |
			  (0 << 4) |
			  (0 << 5) |
			  (0 << 6) |
			  (((para->cd == COLORDEPTH_24B) ? 1 : 0) << 10) |
			  (0 << 11) |
			  (0 << 12) |
			  (2 << 22) |
			  (0 << 24);
		if (para->frl_rate && para->cs == HDMI_COLORSPACE_YUV420)
			data32 |= 3 << 0; // 3:420 dual port
		break;
	}
	hd21_write_reg(vpu_hdmi_fmt_ctrl_reg, data32);
	/*
	 * [    2] inv_hsync_b
	 * [    3] inv_vsync_b
	 * [    4] hdmi_dith_en_b. For 10-b to 8-b.
	 * [    5] hdmi_dith_md_b. For 10-b to 8-b.
	 * [ 9: 6] hdmi_dith10_b. For 10-b to 8-b.
	 * [   10] hdmi_round_en_b. For 10-b to 8-b.
	 * [21:12] hdmi_dith_new_b. For 10-b to 8-b.
	 */
	data32 = 0;
	data32 = (0 << 2) |
		(0 << 3) |
		(0 << 4) |
		(0 << 5) |
		(0 << 6) |
		(((para->cd == COLORDEPTH_24B) ? 1 : 0) << 10) |
		(0 << 12);
	if (hdev->chip_type == MESON_CPU_ID_A9)
		hd21_write_reg(VPU_HDMI_DITH_CNTL_A9, data32);
	else
		hd21_write_reg(VPU_HDMI_DITH_CNTL, data32);
	hdmitx21_dither_config(hdev);

	/* Set this timer very small on purpose, to test the new function */
	hdmitx21_wr_reg(HDMITX_TOP_I2C_BUSY_CNT_MAX,  30);

	data32 = 0;
	data32 |= (1U << 31); /* [   31] cntl_hdcp14_min_size_v_en */
	data32 |= (240 << 16); /* [28:16] cntl_hdcp14_min_size_v */
	data32 |= (1 << 15); /* [   15] cntl_hdcp14_min_size_h_en */
	data32 |= (640 << 0);  /* [13: 0] cntl_hdcp14_min_size_h */
	hdmitx21_wr_reg(HDMITX_TOP_HDCP14_MIN_SIZE, data32);

	data32 = 0;
	data32 |= (1U << 31); /* [   31] cntl_hdcp22_min_size_v_en */
	data32 |= (1080 << 16); /* [28:16] cntl_hdcp22_min_size_v */
	data32 |= (1 << 15); /* [   15] cntl_hdcp22_min_size_h_en */
	data32 |= (1920 << 0);  /* [13: 0] cntl_hdcp22_min_size_h */
	hdmitx21_wr_reg(HDMITX_TOP_HDCP22_MIN_SIZE, data32);

	hdmitx_soft_reset(RESET_SOFTWARE_LOGIC | RESET_CIPHER_ENGINE |
		RESET_HW_TPI | RESET_HDCP2X_LOGIC);

	if (para->dsc_en)
		hdmitx21_set_reg_bits(PCLK2TMDS_MISC1_IVCTX, 1, 4, 1);
	else
		hdmitx21_set_reg_bits(PCLK2TMDS_MISC1_IVCTX, 0, 4, 1);
	if (hdev->chip_type == MESON_CPU_ID_S5) {
		/* block hsync, this is need to enable when in DSC mode */
		if (para->dsc_en)
			hdmitx21_set_reg_bits(H21TXSB_CTRL_1_IVCTX, 1, 2, 1);
		else
			hdmitx21_set_reg_bits(H21TXSB_CTRL_1_IVCTX, 0, 2, 1);
	}
	hdmitx_set_hw(hdev);
	/*
	 * dsc program step8.4: Configure VENC timing gen to be slave mode
	 * (receive hs/vs sync signal from DSC encoder timing gen)
	 */
	if (hdev->chip_type == MESON_CPU_ID_S5 && para->dsc_en)
		hd21_set_reg_bits(ENCP_VIDEO_SYNC_MODE, 1, 4, 1);
	else
		hd21_set_reg_bits(ENCP_VIDEO_SYNC_MODE, 0, 4, 1);
	/* move enable venc to the end */
	/* if (para->timing.pi_mode == 0 && */
	   /*  (para->timing.v_active == 480 || para->timing.v_active == 576)) */
		/* hdmitx21_venc_en(1, 0); */
	/* else */
		/* hdmitx21_venc_en(1, 1); */
	construct_avi_packet(hdev);
	construct_spd_packet(hdev);

	videocode = para->timing.vic;
	if (videocode == HDMI_95_3840x2160p30_16x9 ||
		videocode == HDMI_94_3840x2160p25_16x9 ||
		videocode == HDMI_93_3840x2160p24_16x9 ||
		videocode == HDMI_98_4096x2160p24_256x135)
		hdmi_set_vend_spec_infofram(hdev, videocode);

	/* if TV support traditional SDR, then enable hdr.sdr packet by default */
	if (hdev->RXCap.hdr_info2.hdr_support & 0x1) {
		struct master_display_info_s data = {0};

		data.features = 0x00010100;
		hdmitx_set_drm_pkt(&data);
	}

	/* [1   0] src_sel, t7 and s5 is differnet
	 * for t7:
	 * 0=disable hdmi source; 1=select VENC0 data to hdmi; 2=select VENC2 data to hdmi
	 * for s5:
	 * 0=disable hdmi source; 1=venc output to hdmi; 3=vencp output to hdmi
	 * [    2] inv_hsync. 1=Invert Hsync polarity.
	 * [    3] inv_vsync. 1=Invert Vsync polarity.
	 * [    4] inv_dvi_clk. 1=Invert clock to external DVI,
	 *         (clock inversion exists at internal HDMI).
	 * YUV420. Output Y1Y0C to hdmitx.
	 * YUV444/422/RGB. Output CrYCb, CY0, or RGB to hdmitx.
	 * [ 7: 5] comp_map_post. Data from vfmt is CrYCb(444), CY0(422), CY0Y1(420) or RGB,
	 *         map the data to desired format before go to hdmitx:
	 * 0=output {2,1,0};
	 * 1=output {1,0,2};
	 * 2=output {1,2,0};
	 * 3=output {0,2,1};
	 * 4=output {0,1,2};
	 * 5=output {2,0,1};
	 * 6,7=Rsrv.
	 * [11: 8] wr_rate_pre. 0=A write every clk1; 1=A write every 2 clk1; ...;
	 *                      15=A write every 16 clk1.
	 * [15:12] rd_rate_pre. 0=A read every clk2; 1=A read every 2 clk2; ...;
	 *                      15=A read every 16 clk2.
	 * RGB. Output RGB to vfmt.
	 * YUV. Output CrYCb to vfmt.
	 * [18:16] comp_map_pre. Data from VENC is YCbCr or RGB, map data to desired
	 *                       format before go to vfmt:
	 * 0=output YCbCr(RGB);
	 * 1=output CbCrY(GBR);
	 * 2=output CbYCr(GRB);
	 * 3=output CrYCb(BRG);
	 * 4=output CrCbY(BGR);
	 * 5=output YCrCb(RBG);
	 * 6,7=Rsrv.
	 * [23:20] wr_rate_post. 0=A write every clk1; 1=A write every 2 clk1; ...;
	 *                       15=A write every 16 clk1.
	 * [27:24] rd_rate_post. 0=A read every clk2; 1=A read every 2 clk2; ...;
	 *                       15=A read every 16 clk2.
	 * only for s5:
	 * [29:28] cntl_hdmi_in_fmt
	 * 0=1ppc;
	 * 1=2ppc;
	 * 2=4ppc;
	 * only for s5:
	 * [   31] cntl_dsc_mux_en
	 * 0=vpu to hdmitx
	 * 1=vpu to dsc
	 */
	data32 = 0;
	switch (hdev->chip_type) {
	case MESON_CPU_ID_S5:
		/* move enable de-couple fifo to the end */
		data32 |= (1 << 0);
		data32 |= (((para->cs != HDMI_COLORSPACE_YUV420 &&
					para->frl_rate) ? 1 : 0) << 1);
		data32 |= (para->timing.h_pol << 2);
		data32 |= (para->timing.v_pol << 3);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 4 : 0) << 5);
		if (para->frl_rate)
			data32 |= ((para->cs == HDMI_COLORSPACE_YUV420 ? 2 : 1) << 28);
		else
			data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 1 : 0) << 8);

		if (para->dsc_en) {
			/* for dsc y420/y444, no need comp_map_post */
			data32 &= (~(0x7 << 5));
			if (hdev->para->cs == HDMI_COLORSPACE_YUV422)
				data32 |= (5 << 5);
			/* no up_sample and data split */
			hd21_set_reg_bits(ENCP_VIDEO_MODE_ADV, 0, 0, 3);
			data32 &= (~(1 << 1));
			/* 4ppc to dsc module */
			data32 |= (2 << 28);
		}
		/* recommend flow: dsc mux->dsc configure/dsc_enc_en/dsc_tmg_en->venc_enable */
		data32 |= ((!!para->dsc_en) << 31);
		break;
	case MESON_CPU_ID_S1A:
	case MESON_CPU_ID_S7:
		if (para->timing.pi_mode == 0 &&
			(para->timing.v_active == 480 || para->timing.v_active == 576))
			data32 |= 1;
		else
			data32 |= 2;
		data32 |= (para->timing.h_pol << 2);
		data32 |= (para->timing.v_pol << 3);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 4 : 0) << 5);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 1 : 0) << 20);
		break;
	case MESON_CPU_ID_S7D:
	case MESON_CPU_ID_S6:
		if (para->timing.pi_mode == 0 &&
			(para->timing.v_active == 480 || para->timing.v_active == 576))
			data32 |= 1;
		else
			data32 |= 2;
		data32 |= (para->timing.h_pol << 2);
		data32 |= (para->timing.v_pol << 3);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 4 : 0) << 5);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 1 : 0) << 20);
		break;
	case MESON_CPU_ID_A9:
		vpu_hdmi_setting_reg = VPU_HDMI_SETTING_A9;

		data32 |= (para->timing.h_pol << 2);
		data32 |= (para->timing.v_pol << 3);
		//bit[5]  = 0 output CrYCb(BRG)
		//bit[16] = 1 comp_map_pre
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 4 : 0) << 5);
		/* Input source is Y,Cb,Cr, need to reorder to Cr,Y,Cb for BT.709 matrix.
		 * comp_map_pre=3 (output CrYCb) works for all formats (YUV444/420/422, RGB).
		 */
		data32 |= (3 << 16);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 1 : 0) << 20);
		break;
	case MESON_CPU_ID_T7:
	default:
		data32 |= ((hdev->enc_idx == 0) ? 1 : 2);
		data32 |= (para->timing.h_pol << 2);
		data32 |= (para->timing.v_pol << 3);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 4 : 0) << 5);
		data32 |= ((TX_INPUT_COLOR_FORMAT ==
					HDMI_COLORSPACE_RGB ? 0 : 3) << 16);
		data32 |= (((para->cs == HDMI_COLORSPACE_YUV420) ? 1 : 0) << 20);
		break;
	}

	hd21_write_reg(vpu_hdmi_setting_reg, data32);
	/* after s1a, ycbcr -> rgb */
	if (hdev->chip_type == MESON_CPU_ID_S1A ||
		hdev->chip_type == MESON_CPU_ID_S7 ||
		hdev->chip_type == MESON_CPU_ID_S7D ||
		hdev->chip_type == MESON_CPU_ID_S6 ||
		hdev->chip_type == MESON_CPU_ID_A9)
		if (para->cs == HDMI_COLORSPACE_RGB)
			vpu_hdmi_set_matrix(hdev, YUV2RGB);

#ifdef CONFIG_AML_VOUT
	if (info) {
		info->cur_enc_ppc = 1;
		info->vpp_post_out_color_fmt = 0;
	}
	if (info && hdev->chip_type == MESON_CPU_ID_S5) {
		if (get_current_frl_rate())
			info->cur_enc_ppc = 4;
		if (para->dsc_en) {
			if (hdev->para->cs == HDMI_COLORSPACE_RGB)
				info->vpp_post_out_color_fmt = 1;
			else
				info->vpp_post_out_color_fmt = 0;
		} else {
			info->vpp_post_out_color_fmt = 0;
		}
		pr_info("vpp_post_out_color_fmt: %d\n", info->vpp_post_out_color_fmt);
	}
#endif

#ifdef CONFIG_AML_DSC_ENC
	if (hdev->chip_type == MESON_CPU_ID_S5 && para->dsc_en) {
		hdmitx_dsc_cvtem_pkt_send(&hdev->dsc_data.pps_data, &hdev->para->timing);
		/* dsc program step8.5: Program DSC settings. */
		/* dsc program step8.6: Enable DSC encoder timing gen 'reg_tmg_en' */
		aml_dsc_enable(true);
	}
#endif
	/* enable decouple fifo and venc tmg */
	switch (hdev->chip_type) {
	case MESON_CPU_ID_A9:
		/* bit[1:0]: turn on venc0/venc1
		 * 1: set enc0 to hdmi
		 * 2: set enc1 to hdmi
		 */
		hd21_set_reg_bits(VPU_HDMI_SETTING_A9, 1, (hdev->enc_idx == 0) ? 0 : 1, 1);
		break;
	default:
		break;
	}

	/* enable venc */
	if (para->timing.pi_mode == 0 &&
	    (para->timing.v_active == 480 || para->timing.v_active == 576) &&
		hdev->chip_type != MESON_CPU_ID_A9)
		hdmitx21_venc_en(1, 0);
	else
		hdmitx21_venc_en(1, 1);

	hdmitx_set_phy_todig(hdev);
	if (!hdev->pxp_mode) {
		/*
		* when GCP phase is a fix value, here need check the phase is stable or not
		* otherwise it may cause display flash and abnormal issue
		*/
		{
			enum hdmi_colorspace cs = hdev->para->cs;
			enum hdmi_color_depth cd = hdev->para->cd;
			unsigned int h_total = para->timing.h_total;
			bool h_unstable = 0;
			int loop = 20;

			/*check the GCP phase is a fix value*/
			h_unstable = is_deep_htotal_frac(0, h_total, cs, cd);
			pr_info("%s[%d] frl_rate %d htotal %d cs %d cd %d h_unstable %d\n",
				__func__, __LINE__, get_current_frl_rate(), h_total, cs, cd, h_unstable);
			if (!h_unstable && hdev->chip_type > MESON_CPU_ID_T7) {
				while (loop--) {
					hdmitx21_poll_reg(SYS_STAT_IVCTX, 1 << 0, ~(1 << 0), HZ / 100);
					if (is_deep_phase_unstable(cs, cd)) {
						/* reset pfifo */
						hdmitx_soft_reset(RESET_PFIFO);
						continue;
					} else {
						break;
					}
				}
				if (loop < 0)
					pr_err("%s[%d] phase is still unstable\n", __func__,
					__LINE__);
			}
		}
	}
	hdmitx_set_phy(hdev);
	if (hdev->chip_type == MESON_CPU_ID_S5)
		hdmitx_dfm_cfg(0, 0);
	hdev->flt_train_st = 0;
	if (hdev->chip_type == MESON_CPU_ID_S5) {
		if (!para->frl_rate)
			hdmitx_dfm_cfg(0, 0);
		else
			hdmitx_dfm_cfg(1, 0);
	}
	if (hdev->chip_type == MESON_CPU_ID_S5) {
		if (para->frl_rate) {
			u32 tri_bytes_per_line = 0;
			bool ret = 0;
			int hc_active = 0;

			if (para->dsc_en) {
#ifdef CONFIG_AML_DSC_ENC
				/* hc_active = dsc_get_hc_active_by_mode(hdev->dsc_data.dsc_mode);*/
				/* the pixel_clk is for dual pixel, need double when calculate */
				ret = frl_check_full_bw(HDMI_COLORSPACE_YUV444, COLORDEPTH_24B,
							hdev->dsc_data.cts_hdmi_tx_pixel_clk /
							1000 * 2,
					hc_active, para->frl_rate, &tri_bytes_per_line);
#endif
			} else {
				ret = frl_check_full_bw(hdev->para->cs, hdev->para->cd,
							hdev->para->timing.pixel_freq,
							hdev->para->timing.h_active,
					para->frl_rate, &tri_bytes_per_line);
			}
			/* manual mode */
			if (hdev->dfm_type == 1) {
				hdmitx_dfm_cfg(1, tri_bytes_per_line);
			} else if (hdev->dfm_type == 2) {
				hdmitx_dfm_cfg(2, 0);
			} else if (hdev->dfm_type == 0) {
				hdmitx_dfm_cfg(0, 0);
			} else {
				if (ret)
					hdmitx_dfm_cfg(1, tri_bytes_per_line);
				else
					hdmitx_dfm_cfg(2, 0);
			}

			pr_info("%s hc_active: %d, need full_bw: %d, tri_bytes_per_line: %d, dfm_type: %d\n",
				__func__, hc_active, ret, tri_bytes_per_line, hdev->dfm_type);
		}

		/*
		 * fix dsc snow screen issue and dsc cts HFR1-85,Iter-04 snow screen:
		 * reset pfifo before training
		 */
		if (para->dsc_en) {
			hdmitx_soft_reset(RESET_PFIFO);
			/* clear pfifo intr */
			hdmitx21_set_reg_bits(INTR2_SW_TPI_IVCTX, 0, 1, 1);
		}
		if (hdev->RXCap.max_frl_rate && para->frl_rate)
			hdev->flt_train_st = hdmitx_frl_training_main(para->frl_rate);
	}
	if (hdev->pxp_mode)
		return; /* skip in pxp */

	/*
	 * null char needed to terminate the string
	 * otherwise garbage in checksum logopara
	 */
	memcpy(checksum, hdev->RXCap.hdmichecksum, 10);
	checksum[10] = '\0';
	env_set("hdmichecksum", (const char *)checksum);
}

static void hdmitx_set_frlrate_none(struct hdmitx_dev *hdev)
{
	u8 data;

	/* such as T7 unsupport FRL, skip frl flow */
	if (hdev->chip_type != MESON_CPU_ID_S5)
		return;

	if (hdev->RXCap.max_frl_rate > FRL_NONE &&
	    hdev->RXCap.scdc_present == 1 &&
	    hdev->para->frl_rate > FRL_NONE) {
		scdc_tx_frl_cfg1_set(0);
		data = scdc_tx_update_flags_get();
		if (data & FLT_UPDATE)
			scdc_tx_update_flags_set(FLT_UPDATE);
	}
}

static void hdmi_phy_suspend(void)
{
	u32 phy_cntl0 = ANACTRL_HDMIPHY_CTRL0;
	u32 phy_cntl3 = ANACTRL_HDMIPHY_CTRL3;
	u32 phy_cntl5 = ANACTRL_HDMIPHY_CTRL5;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (hdev->chip_type == MESON_CPU_ID_S5)
		phy_cntl5 = ANACTRL_HDMIPHY_CTRL6;
	else
		phy_cntl5 = ANACTRL_HDMIPHY_CTRL5;

	hd21_write_reg(phy_cntl0, 0x0);
	/* keep PHY_CNTL3 bit[1:0] as 0b11,
	 * otherwise may cause HDCP22 boot failed
	 */
	/* for s7 need keep PHY_CNTL3 bit[3:0] as 1011(B)
	 * keep tmds_clk, because hdcp14 certification requires tmds_clk,
	 * otherwise it may poll fail lead to crash.
	 */
	switch (hdev->chip_type) {
	case MESON_CPU_ID_S7:
	case MESON_CPU_ID_S7D:
		hd21_write_reg(phy_cntl3, 0xC1B);
		hd21_write_reg(phy_cntl5, 0x0);
		break;
	case MESON_CPU_ID_S6:
		/*
		 * s6 needed to optimize power consumption at early suspend,
		 * writing 0 to PHY_CNTL3 can optimize power consumption,
		 * and disable tmds_clk
		 */
		hd21_write_reg(phy_cntl3, 0x0);
		hd21_write_reg(phy_cntl5, 0x0);
		break;
	case MESON_CPU_ID_A9:
		phy_cntl0 = ANACTRL_HDMIPHY_CTRL0_A9;
		phy_cntl3 = ANACTRL_HDMIPHY_CTRL3_A9;
		phy_cntl5 = ANACTRL_HDMIPHY_CTRL5_A9;
		hd21_write_reg(phy_cntl3, 0x0);
		hd21_write_reg(phy_cntl5, 0x0);
		break;
	default:
		hd21_write_reg(phy_cntl3, 0x3);
		hd21_write_reg(phy_cntl5, 0x800);
		break;
	}
}

#ifdef CONFIG_AML_DSC_ENC
static int dsc_dis_dbg;
#endif
void hdmitx_module_disable(void)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (hdev->para->frl_rate) {
		frl_tx_stop(hdev);
		hdmitx_set_frlrate_none(hdev);
	}
	hdmi_phy_suspend();

	/* turn off enc timing gen->disable dsc encoder */
#ifdef CONFIG_AML_DSC_ENC
	if (hdev->chip_type == MESON_CPU_ID_S5) {
		hdmitx21_venc_en(0, 0);
		if (dsc_dis_dbg >= 0) {
			aml_dsc_enable(false);
			hdmitx_dsc_cvtem_pkt_disable();
		}
	}
#endif
}

/***********************************************
 * parameters:  mode, such as 720p60hz, 1080p50hz...
 *              frac, 1=59.94/29.97hz.
 * return:      viu_mux
 ************************************************/
unsigned int hdmi_outputmode_check(char *mode, unsigned int frac)
{
	int i, ret = 0xff;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	get_kernel_enc_idx_clk_source(hdev);

	if (hdev->chip_type >= MESON_CPU_ID_S5) {
		const struct hdmi_timing *timing = NULL;

		timing = hdmitx21_gettiming_from_name(mode);
		if (timing)
			ret = 0;
	} else { /* for T7 use */
		for (i = 0; i < ARRAY_SIZE(gxbb_modes); i++) {
			if (!strcmp(mode, gxbb_modes[i].sname)) {
				ret = 0;
				break;
			}
		}
	}

	if (ret) {
		printf("hdmitx: outputmode[%s] is invalid\n", mode);
		return VIU_MUX_MAX;
	}

	if (frac) {
		if (hdmitx_likely_frac_rate_mode(mode) == 0) {
			printf("hdmitx: outputmode[%s] don't support frac\n", mode);
			return VIU_MUX_MAX;
		}
	}

	if ((!strcmp(mode, "480i60hz")) || (!strcmp(mode, "576i50hz")))
		ret = VIU_MUX_ENCI;
	else
		ret = VIU_MUX_ENCP;

	ret |= hdev->enc_idx << 4;

	return ret;
}

bool is_hdmi_mode(char *mode)
{
	int i;
	bool ret = false;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (!mode)
		return false;

	/* check hdmi mode for S5 */
	if (hdev->chip_type == MESON_CPU_ID_S5) {
		const struct hdmi_timing *timing = NULL;

		timing = hdmitx21_gettiming_from_name(mode);
		if (timing)
			return true;
		else
			return false;
	}

	/* check hdmi mode for t7 */
	for (i = 0; i < ARRAY_SIZE(gxbb_modes); i++) {
		if (!strcmp(mode, gxbb_modes[i].sname)) {
			ret = true;
			break;
		}
	}
	return ret;
}

static void set_aud_acr_pkt(struct hdmitx_dev *hdev)
{
	u32 aud_n_para = 0;
	u32 char_rate = 0;
	struct hdmi_format_para *para = NULL;
	int cd = 4;

	if (!hdev)
		return;
	para = hdev->para;
	if (!para)
		return;

	/* if current mode is 59.94hz not 60hz, char_rate will shift down 0.1% */
	char_rate = para->timing.pixel_freq;
	if (hdmitx_check_frac_rate(hdev) == 1)
		char_rate = char_rate - char_rate / 1001;
	if (para->cs == HDMI_COLORSPACE_YUV422)
		cd = 4;
	else
		cd = para->cd;
	if (para->cs == HDMI_COLORSPACE_YUV420)
		char_rate = char_rate / 2;
	aud_n_para = hdmitx_hw_get_audio_n_paras(FS_48K,
						 cd, char_rate);

	if (hdev->para->frl_rate)
		aud_n_para = hdmi21_get_frl_aud_n_paras(FS_48K, hdev->para->frl_rate);
	hdmitx21_set_reg_bits(ACR_CTS_CLK_DIV_IVCTX, hdev->para->frl_rate ? 1 : 0, 4, 1);

	pr_info("audio: aud_n_para = %d\n", aud_n_para);
	hdmitx21_wr_reg(N_SVAL1_IVCTX, (aud_n_para >> 0) & 0xff); //N_SVAL1
	hdmitx21_wr_reg(N_SVAL2_IVCTX, (aud_n_para >> 8) & 0xff); //N_SVAL2
	hdmitx21_wr_reg(N_SVAL3_IVCTX, (aud_n_para >> 16) & 0xff); //N_SVAL3
}

/* in uboot, the audio is fixed as 48k, 2ch, PCM */
static int hdmitx_set_audmode(struct hdmitx_dev *hdev)
{
	u32 data32;

	hdmitx21_set_reg_bits(AIP_RST_IVCTX, 1, 0, 1);
	hdmitx21_set_audioclk(1);
	hdmitx21_wr_reg(AIP_HDMI2MHL_IVCTX, 0x00); //AIP
	hdmitx21_wr_reg(PKT_FILTER_0_IVCTX, 0x02); //PKT FILTER
	hdmitx21_wr_reg(ASRC_IVCTX, 0x00); //ASRC
	hdmitx21_wr_reg(VP_INPUT_SYNC_ADJUST_CONFIG_IVCTX, 0x01); //vp__

	data32 = 0;
	/*UDP_TXCTRL : [1] layout; [7] aud_mute_en */
	hdmitx21_wr_reg(AUDP_TXCTRL_IVCTX, data32 & 0xff);
	/* R_CTRL  bit[3]:reg_no_mclk_ctsgen_sel_pclk. bit[0]: make hw_cts_hw_sw_sel = 0 */
	hdmitx21_wr_reg(ACR_CTRL_IVCTX, 0x02);

	set_aud_acr_pkt(hdev);

	/* FREQ 00:mclk=128*Fs;01:mclk=256*Fs;10:mclk=384*Fs;11:mclk=512*Fs;...*/
	hdmitx21_wr_reg(FREQ_SVAL_IVCTX, 0);

	/*
	 * [7:6] reg_tpi_spdif_sample_size: 0=Refer to stream header;
	 * 1=16-bit; 2=20-bit; 3=24-bit
	 */
	/* [  4] reg_tpi_aud_mute */
	data32 = 0;
	data32 |= (3 << 6);
	data32 |= (0 << 4);
	hdmitx21_wr_reg(TPI_AUD_CONFIG_IVCTX,    data32);

	/* i2s_spdif */
	if (0) {
		hdmitx21_wr_reg(I2S_IN_MAP_IVCTX, 0xE4); /* I2S_IN_MAP */
		hdmitx21_wr_reg(I2S_IN_CTRL_IVCTX, 0x20); /* I2S_IN_CTRL [5] reg_cbit_order TODO */
		hdmitx21_wr_reg(I2S_IN_SIZE_IVCTX, 0x0b); /* I2S_IN_SIZE */
		hdmitx21_wr_reg(I2S_CHST0_IVCTX, 0x15); /* I2S_CHST0 */
		hdmitx21_wr_reg(I2S_CHST1_IVCTX, 0x55); /* I2S_CHST1 */
		hdmitx21_wr_reg(I2S_CHST2_IVCTX, 0xfa); /* I2S_CHST2 */
		hdmitx21_wr_reg(I2S_CHST3_IVCTX, 0x32); /* I2S_CHST3 */
		hdmitx21_wr_reg(I2S_CHST4_IVCTX, 0x2b); /* I2S_CHST4 */
	}

	/*
	 * [7:4] I2S_EN SD0~SD3
	 * [  3] DSD_EN
	 * [  2] HBRA_EN
	 * [  1] SPID_EN  Enable later in test.c, otherwise initial junk data will be sent
	 * [ 0] PKT_EN
	 */
	data32 = 0;
	data32 |= (0 << 4);
	data32 |= (0 << 3);
	data32 |= (0 << 2);
	data32 |= (0 << 1);
	data32 |= (0 << 0);
	hdmitx21_wr_reg(AUD_MODE_IVCTX, 0x2);  /* AUD_MOD */
	hdmitx21_wr_reg(AUD_EN_IVCTX, 0x03);           /* AUD_EN */
	construct_audio_packet(hdev);
	hdmitx21_set_reg_bits(AIP_RST_IVCTX, 0, 0, 1);
	return 0;
}

/*
 * refer to hdmi2.1b spec 10.4.1.4
 * bit0: scrambling_enable
 *		0, disable
 *		1, enable
 * bit1: TMDS_Bit_Clock_Ratio
 *		0, 1/10
 *		1, 1/40
 */
static void hdmitx_set_scdc_div40(bool div40)
{
	u32 addr = DDC_SCDCDIV_ADDR;
	u32 scram_en = 0;
	u32 clk_ratio = 0;
	u32 data = 0;

	if (div40) {
		scram_en = 1;
		clk_ratio = 1;
	}

	data |= scram_en;
	data |= (clk_ratio << 1);
	scdc21_wr_sink(addr, data);
}

static void set_t7_top_div40(bool div40)
{
	u32 data32;

	pr_info("div40: %d\n", div40);
	/* Enable normal output to PHY */
	if (div40) {
		data32 = 0;
		data32 |= (0 << 16); /* [25:16] tmds_clk_pttn[19:10] */
		data32 |= (0 << 0);  /* [ 9: 0] tmds_clk_pttn[ 9: 0] */
		hdmitx21_wr_reg(HDMITX_T7_TOP_TMDS_CLK_PTTN_01, data32); /* TODO */

		data32 = 0;
		data32 |= (0x3ff << 16); /* [25:16] tmds_clk_pttn[39:30] */
		data32 |= (0x3ff << 0);  /* [ 9: 0] tmds_clk_pttn[29:20] */
		hdmitx21_wr_reg(HDMITX_T7_TOP_TMDS_CLK_PTTN_23, data32);
	} else {
		hdmitx21_wr_reg(HDMITX_T7_TOP_TMDS_CLK_PTTN_01, 0x001f001f);
		hdmitx21_wr_reg(HDMITX_T7_TOP_TMDS_CLK_PTTN_23, 0x001f001f);
	}
	hdmitx21_wr_reg(HDMITX_T7_TOP_TMDS_CLK_PTTN_CNTL, 0x1);
	/*
	 * [14:12] tmds_sel: 0=output 0; 1=output normal data;
	 *                    2=output PRBS; 4=output shift pattn
	 * [11: 8] shift_pttn
	 * [ 4: 0] prbs_pttn
	 */
	data32 = 0;
	data32 |= (1 << 12);
	data32 |= (0 << 8);
	data32 |= (0 << 0);
	hdmitx21_wr_reg(HDMITX_TOP_BIST_CNTL, data32);

	if (div40)
		hdmitx21_wr_reg(HDMITX_T7_TOP_TMDS_CLK_PTTN_CNTL, 0x2);
}

static void set_s5_top_div40(bool div40, u32 frl_mode)
{
	u32 data32;

	pr_info("div40: %d\n", div40);
	/* Enable normal output to PHY */
	if (div40) {
		data32 = 0;
		data32 |= (0 << 16); /* [25:16] tmds_clk_pttn[19:10] */
		data32 |= (0 << 0);  /* [ 9: 0] tmds_clk_pttn[ 9: 0] */
		hdmitx21_wr_reg(HDMITX_S5_TOP_TMDS_CLK_PTTN_01, data32); /* TODO */

		data32 = 0;
		data32 |= (0x3ff << 16); /* [25:16] tmds_clk_pttn[39:30] */
		data32 |= (0x3ff << 0);  /* [ 9: 0] tmds_clk_pttn[29:20] */
		hdmitx21_wr_reg(HDMITX_S5_TOP_TMDS_CLK_PTTN_23, data32);
	} else {
		hdmitx21_wr_reg(HDMITX_S5_TOP_TMDS_CLK_PTTN_01, 0x001f001f);
		hdmitx21_wr_reg(HDMITX_S5_TOP_TMDS_CLK_PTTN_23, 0x001f001f);
	}
	hdmitx21_wr_reg(HDMITX_S5_TOP_TMDS_CLK_PTTN_CNTL, 0x1);
	/*
	 * [18:16] tmds_sel: 0=output 0; 1=output normal data;
	 *                   2=output PRBS; 4=output shift pattn
	 * [11: 8] shift_pttn
	 * [ 4: 0] prbs_pttn
	 */
	data32 = 0;
	data32 |= (1 << 16);
	data32 |= (0 << 8);
	data32 |= (0 << 0);
	hdmitx21_wr_reg(HDMITX_TOP_BIST_CNTL, data32);
	hdmitx21_set_reg_bits(HDMITX_TOP_BIST_CNTL, frl_mode ? 1 : 0, 19, 1);

	if (div40)
		hdmitx21_wr_reg(HDMITX_S5_TOP_TMDS_CLK_PTTN_CNTL, 0x2);
}

static void hdmitx_set_div40(bool div40)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	/*
	 * under frl mode, not send tmds clk ratio,
	 * or forcely send tmds clk ratio/scramble as 0?
	 * reserved for future compliance issue
	 */
	/* if (hdev->frl_rate == FRL_NONE) */
	hdmitx_set_scdc_div40(div40);
	switch (hdev->chip_type) {
	case MESON_CPU_ID_S5:
		set_s5_top_div40(div40, hdev->para->frl_rate);
		break;
	case MESON_CPU_ID_S1A:
		pr_info("The chip don't support over 3G\n");
		hdmitx21_set_reg_bits(HDMITX_TOP_BIST_CNTL, 1, 12, 1);
		break;
	case MESON_CPU_ID_S6:
	case MESON_CPU_ID_S7:
	case MESON_CPU_ID_S7D:
	case MESON_CPU_ID_T7:
	case MESON_CPU_ID_A9:
	default:
		set_t7_top_div40(div40);
		break;
	}
	hdmitx21_wr_reg(SCRCTL_IVCTX, (1 << 5) | !!div40);
}

static enum frl_rate_enum get_current_frl_rate(void)
{
	u8 rate = hdmitx21_rd_reg(FRL_LINK_RATE_CONFIG_IVCTX) & 0xf;

	if (rate >= FRL_RATE_MAX)
		rate = FRL_NONE;

	return rate;
}

static int hdmi_move_hdr_pkt(bool flag)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	struct hdmi_format_para *para = hdev->para;
	enum hdmi_vic vic = para->timing.vic;
	const struct hdmi_timing *timing;
	u8 move_val = 0;

	/* Only S7 and later SOCs have this function */
	if (hdev->chip_type == MESON_CPU_ID_S7 || hdev->chip_type == MESON_CPU_ID_S7D ||
	    hdev->chip_type == MESON_CPU_ID_S6 || hdev->chip_type == MESON_CPU_ID_A9) {
		if (flag) {
			timing = hdmitx_mode_vic_to_hdmi_timing(vic);
			if (timing) {
				move_val = timing->v_front + timing->v_sync + 1;
				pr_info("vic = %d, move_val = %d\n", vic, move_val);
				/* Move HDR PKT behind VSYNC */
				pkt_send_position_change(0, GEN_PKT, move_val);
			}
		} else {
			/* Restore HDR PKT to default position */
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX,
					hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) | 0x40);
			hdmitx21_wr_reg(PKT_LOC_GEN_IVCTX, 0);
		}
	}
	return 0;
}

#define NUM_INT_VSYNC   INT_VEC_VIU1_VSYNC

/*
 * Pixel bit width: 4=24-bit; 5=30-bit; 6=36-bit; 7=48-bit.
 * Pixel format: 0=RGB444; 1=YCbCr422; 2=YCbCr444; 3=YCbCr420.
 * Pixel range: 0=limited; 1=full.
 * Pixel format: 0=RGB444; 1=YCbCr422; 2=YCbCr444; 3=YCbCr420.
 * Pixel range: 0=limited; 1=full.
 * 0:TMDS_CLK_rate=TMDS_Character_rate; 1:TMDS_CLK_rate=TMDS_Character_rate/4,
 * for TMDS_Character_rate>340Mcsc.
 */
static void config_hdmi21_tx(struct hdmitx_dev *hdev)
{
	struct hdmi_format_para *para = hdev->para;
	/* Pixel bit width: 4=24-bit; 5=30-bit; 6=36-bit; 7=48-bit. */
	u8 color_depth = COLORDEPTH_24B;
	/* Pixel format: 0=RGB444; 1=YCbCr422; 2=YCbCr444; 3=YCbCr420. */
	/* Pixel format: 0=RGB444; 1=YCbCr422; 2=YCbCr444; 3=YCbCr420. */
	u8 output_color_format = HDMI_COLORSPACE_YUV444;
	/* Number of active pixels per line */
	u32 active_pixels = 1920;
	/* Number of active lines per field */
	u32 active_lines = 1080;
	u8 scrambler_en = 0;
	u32 data32;
	u8 data8;
	u8 dp_color_depth = 0;

	if (para->tmds_clk > 340000) {
		para->scrambler_en = 1;
		para->tmds_clk_div40 = 1;
	} else {
		para->scrambler_en = 0;
		para->tmds_clk_div40 = 0;
	}
	color_depth = para->cd;
	output_color_format = para->cs;
	active_pixels = para->timing.h_active;
	active_lines = para->timing.v_active;
	scrambler_en = para->scrambler_en;
	dp_color_depth = (output_color_format == HDMI_COLORSPACE_YUV422) ?
				COLORDEPTH_24B : color_depth;
	if (para->dsc_en)
		dp_color_depth = COLORDEPTH_24B;

	pr_info("configure hdmitx21\n");
	hdmitx21_wr_reg(HDMITX_TOP_SW_RESET, 0);
	if (hdev->pxp_mode)
		hdmitx_set_div40(0);
	else
		hdmitx_set_div40(para->tmds_clk_div40);

	/*
	 * --------------------------------------------------------------------------
	 * Glitch-filter HPD and RxSense
	 * --------------------------------------------------------------------------
	 * [31:28] rxsense_glitch_width: Filter out glitch width <= hpd_glitch_width
	 * [27:16] rxsense_valid_width: Filter out signal stable width <= hpd_valid_width*1024
	 * [15:12] hpd_glitch_width: Filter out glitch width <= hpd_glitch_width
	 * [11: 0] hpd_valid_width: Filter out signal stable width <= hpd_valid_width*1024
	 */
	data32 = 0;
	data32 |= (8 << 28);
	data32 |= (0 << 16);
	data32 |= (7 << 12);
	data32 |= (0 << 0);
	hdmitx21_wr_reg(HDMITX_TOP_HPD_FILTER,    data32);

	/*
	 * -------------
	 * config video
	 * -------------
	 */
	hdmi_drm_infoframe_set(NULL);
	hdmi_vend_infoframe_rawset(NULL, NULL);

	hdmitx_soft_reset(RESET_SOFTWARE_LOGIC);
	data8 = 0;
	/* [1:0]color depth. 00:8bpp;01:10bpp;10:12bpp;11:16bpp */
	data8 |= (dp_color_depth & 0x03);
	/* [7]  deep color enable bit */
	data8 |= (((dp_color_depth != 4) ? 1 : 0) << 7);
	data8 |= (para->frl_rate ? 1 : 0) << 3;
	data8 |= (para->frl_rate ? 1 : 0) << 4;
	hdmitx21_wr_reg(P2T_CTRL_IVCTX, data8);
	if (hdev->chip_type == MESON_CPU_ID_A9) {
		/* reg_null_pkt_en,Null packet Enable. */
		hdmitx21_set_reg_bits(P2T_CTRL_IVCTX, 1, 6, 1);
		/* send packet as fixed slot */
		hdmitx21_set_reg_bits(TMDS_CTRL4_IVCTX, 1, 1, 1);
		pr_info("send packet as fixed slot\n");
	}
	hdmitx21_set_reg_bits(AON_CYP_CTL_IVCTX, 2, 0, 2);
	data32 = 0;
	/* [ 5] reg_hdmi2_on */
	data32 |= (1 << 5);
	/* [ 0] scrambler_en. */
	data32 |= (scrambler_en & 0x01 << 0);
	hdmitx21_wr_reg(SCRCTL_IVCTX, data32 & 0xff);

	hdmitx21_set_reg_bits(FRL_LINK_RATE_CONFIG_IVCTX, para->frl_rate, 0, 4);

	/* default value */
	hdmitx21_wr_reg(SW_RST_IVCTX, 0);
	hdmitx21_wr_reg(HT_DIG_CTL22_PHY_IVCTX, 0);
	hdmitx21_wr_reg(CLK_DIV_CNTRL_IVCTX, para->frl_rate ? 0 : 1);
	/* hdmitx21_wr_reg(H21TXSB_PKT_PRD_IVCTX, 0x1); */
	/* hdmitx21_wr_reg(HOST_CTRL2_IVCTX, 0x80); //INT active high */
	hdmitx21_wr_reg(CLKPWD_IVCTX, 0xf4);
	hdmitx21_wr_reg(SOC_FUNC_SEL_IVCTX, 0x01);
	/* hdmitx21_wr_reg(SYS_MISC_IVCTX, 0x00); config same with default */
	/* hdmitx21_wr_reg(DIPT_CNTL_IVCTX, 0x06); config same with default */
	hdmitx21_wr_reg(TEST_TXCTRL_IVCTX, 0x02); //[1] enable hdmi
	/* hdmitx21_wr_reg(TX_ZONE_CTL4_IVCTX, 0x04); config same with default */
	hdmitx21_wr_reg(CLKRATIO_IVCTX, 0x8a);

	/*
	 * ---------------
	 * config vp core
	 * ---------------
	 */
	/* some common register are configuration here TODO why config this value */
	hdmitx21_wr_reg(VP_CMS_CSC0_MULTI_CSC_CONFIG_IVCTX, 0x00);
	hdmitx21_wr_reg((VP_CMS_CSC0_MULTI_CSC_CONFIG_IVCTX + 1), 0x08);
	hdmitx21_wr_reg(VP_CMS_CSC1_MULTI_CSC_CONFIG_IVCTX, 0x00);
	hdmitx21_wr_reg((VP_CMS_CSC1_MULTI_CSC_CONFIG_IVCTX + 1), 0x08);
	if (output_color_format == HDMI_COLORSPACE_RGB) {
		hdmitx21_wr_reg(VP_CMS_CSC0_MULTI_CSC_CONFIG_IVCTX, 0x65);
		hdmitx21_wr_reg((VP_CMS_CSC0_MULTI_CSC_CONFIG_IVCTX + 1), 0x08);
	}
	/* [5:4] disable_lsbs_cr / [3:2] disable_lsbs_cb / [1:0] disable_lsbs_y */
	/* 0=12bit; 1=10bit(disable 2-LSB), 2=8bit(disable 4-LSB), 3=6bit(disable 6-LSB) */
	data8 = 0;
	data8 |= ((6 - color_depth) << 4);
	data8 |= ((6 - color_depth) << 2);
	data8 |= ((6 - color_depth) << 0);
	hdmitx21_wr_reg(VP_INPUT_MASK_IVCTX, data8);

	hdmitx21_wr_reg(VP_CMS_CSC1_C444_C422_CONFIG_IVCTX, 0x00);

	/* Output 422 */
	if (output_color_format == HDMI_COLORSPACE_YUV422) {
		/*
		 * [11: 9] select_cr: 0=y; 1=cb; 2=Cr; 3={cr[11:4],cb[7:4]};
		 *                    4={cr[3:0],y[3:0],cb[3:0]}; 5={y[3:0],cr[3:0],cb[3:0]};
		 *                    6={cb[3:0],y[3:0],cr[3:0]}; 7={y[3:0],cb[3:0],cr[3:0]}.
		 * [ 8: 6] select_cb: 0=y; 1=cb; 2=Cr; 3={cr[11:4],cb[7:4]};
		 *                    4={cr[3:0],y[3:0],cb[3:0]}; 5={y[3:0],cr[3:0],cb[3:0]};
		 *                    6={cb[3:0],y[3:0],cr[3:0]}; 7={y[3:0],cb[3:0],cr[3:0]}.
		 * [ 5: 3] select_y : 0=y; 1=cb; 2=Cr; 3={y[11:4],cb[7:4]};
		 *                    4={cb[3:0],cr[3:0],y[3:0]}; 5={cr[3:0],cb[3:0],y[3:0]};
		 *                    6={y[3:0],cb[3:0],cr[3:0]}; 7={y[3:0],cr[3:0],cb[3:0]}.
		 * [    2] reverse_cr
		 * [    1] reverse_cb
		 * [ 0] reverse_y
		 */
		data32 = 0;
		data32 |= (2 << 9);
		data32 |= (4 << 6);
		data32 |= (0 << 3);
		data32 |= (0 << 2);
		data32 |= (0 << 1);
		data32 |= (0 << 0);

		/* [5:4] disable_lsbs_cr / [3:2] disable_lsbs_cb / [1:0] disable_lsbs_y */
		/* 0=12bit; 1=10bit(disable 2-LSB), 2=8bit(disable 4-LSB), 3=6bit(disable 6-LSB) */
		data8 = 0;
		data8 |= (2 << 4);
		data8 |= (2 << 2);
		data8 |= (2 << 0);
		hdmitx21_wr_reg(VP_OUTPUT_MAPPING_IVCTX, data32 & 0xff);
		/* mapping for yuv422 12bit */
		hdmitx21_wr_reg(VP_OUTPUT_MAPPING_IVCTX + 1, (data32 >> 8) & 0xff);
		hdmitx21_wr_reg(VP_OUTPUT_MASK_IVCTX, data8);
	} else {
		/*
		 * [11: 9] select_cr: 0=y; 1=cb; 2=Cr; 3={cr[11:4],cb[7:4]};
		 *                    4={cr[3:0],y[3:0],cb[3:0]}; 5={y[3:0],cr[3:0],cb[3:0]};
		 *                    6={cb[3:0],y[3:0],cr[3:0]}; 7={y[3:0],cb[3:0],cr[3:0]}.
		 * [ 8: 6] select_cb: 0=y; 1=cb; 2=Cr; 3={cr[11:4],cb[7:4]};
		 *                    4={cr[3:0],y[3:0],cb[3:0]}; 5={y[3:0],cr[3:0],cb[3:0]};
		 *                    6={cb[3:0],y[3:0],cr[3:0]}; 7={y[3:0],cb[3:0],cr[3:0]}.
		 * [ 5: 3] select_y : 0=y; 1=cb; 2=Cr; 3={y[11:4],cb[7:4]};
		 *                    4={cb[3:0],cr[3:0],y[3:0]}; 5={cr[3:0],cb[3:0],y[3:0]};
		 *                    6={y[3:0],cb[3:0],cr[3:0]}; 7={y[3:0],cr[3:0],cb[3:0]}.
		 * [    2] reverse_cr
		 * [    1] reverse_cb
		 * [ 0] reverse_y
		 */
		data32 = 0;
		data32 |= (2 << 9);
		data32 |= (1 << 6);
		data32 |= (0 << 3);
		data32 |= (0 << 2);
		data32 |= (0 << 1);
		data32 |= (0 << 0);

		/* [5:4] disable_lsbs_cr / [3:2] disable_lsbs_cb / [1:0] disable_lsbs_y */
		/* 0=12bit; 1=10bit(disable 2-LSB), 2=8bit(disable 4-LSB), 3=6bit(disable 6-LSB) */
		data8 = 0;
		data8 |= (0 << 4);
		hdmitx21_wr_reg(VP_OUTPUT_MAPPING_IVCTX, data32 & 0xff);
		hdmitx21_wr_reg(VP_OUTPUT_MAPPING_IVCTX + 1, (data32 >> 8) & 0xff);
		hdmitx21_wr_reg(VP_OUTPUT_MASK_IVCTX, data8);
	}

	/*
	 * ---------------
	 * config I2S
	 * ---------------
	 */
	if (!hdev->pxp_mode)
		hdmitx_set_audmode(hdev);

	/*
	 * ---------------
	 * config Packet
	 * ---------------
	 */
	hdmitx21_wr_reg(VTEM_CTRL_IVCTX, 0x04); /* [2] reg_vtem_ctrl */
	hdmitx21_wr_reg(GEN5_CTRL_IVCTX, 0x04); /* [7:2] reg_gen5_ctrl */

	/* drm,emp pacekt */
	hdmitx21_wr_reg(HDMITX_TOP_HS_INTR_CNTL, 0x010); //set TX hs_int h_cnt
	/* tx_program_drm_emp(int_ext,active_lines,blank_lines,128); */

	/* --------------------------------------------------------------------------*/
	/* Configure HDCP*/
	/* --------------------------------------------------------------------------*/

	data32 = 0;
	data32 |= (0xef << 22); /* [29:20] channel2 override */
	data32 |= (0xcd << 12); /* [19:10] channel1 override */
	data32 |= (0xab << 2);  /* [ 9: 0] channel0 override */
	hdmitx21_wr_reg(HDMITX_TOP_SEC_VIDEO_OVR, data32);

	hdmitx21_wr_reg(HDMITX_TOP_HDCP14_MIN_SIZE, 0);
	hdmitx21_wr_reg(HDMITX_TOP_HDCP22_MIN_SIZE, 0);

	data32 = 0;
	data32 |= (active_lines << 16); /* [30:16] cntl_vactive */
	data32 |= (active_pixels << 0); /* [14: 0] cntl_hactive */
	hdmitx21_wr_reg(HDMITX_TOP_HV_ACTIVE, data32);
	hdmitx_soft_reset(RESET_18OR10TO20 | RESET_PFIFO);
	/* Select HDMI or DVI signaling according to the sink EDID. */
	if (hdev->RXCap.ieeeoui == HDMI_IEEE_OUI)
		hdmitx21_set_reg_bits(TPI_SC_IVCTX, 1, 0, 1);
	else
		hdmitx21_set_reg_bits(TPI_SC_IVCTX, 0, 0, 1);
	/*
	 * On Huawei TVs, HDR will cause a flickering screen,
	 * and HDR PKT needs to be moved behind VSYNC on S7 or S7D
	 */
	if (hdmitx_find_hdr_pkt_delay_to_vsync(hdev->rawedid))
		hdmi_move_hdr_pkt(true);
	else
		hdmi_move_hdr_pkt(false);
} /* config_hdmi21_tx */

#define GET_LOW8BIT(a)	((a) & 0xff)
#define GET_HIGH8BIT(a)	(((a) >> 8) & 0xff)
void hdmitx_set_drm_pkt(struct master_display_info_s *data)
{
	unsigned char drm_hb[3] = {0x87, 0x1, 26};
	unsigned char db[28] = {0x0};
	unsigned char *drm_db = &db[1];
	unsigned int hdr_transfer_feature = 0;
	unsigned int hdr_color_feature = 0;
	unsigned int hdr_mode = 0;
	char *hdr_status;
	/*
	 * hdr_color_feature: bit 23-16: color_primaries
	 * 1:bt709  0x9:bt2020
	 * hdr_transfer_feature: bit 15-8: transfer_characteristic
	 * 1:bt709 0xe:bt2020-10 0x10:smpte-st-2084 0x12:hlg(todo)
	 */
	if (!data)
		return;

	hdr_transfer_feature = (data->features >> 8) & 0xff;
	hdr_color_feature = (data->features >> 16) & 0xff;
	drm_db[1] = 0x0;
	drm_db[2] = GET_LOW8BIT(data->primaries[0][0]);
	drm_db[3] = GET_HIGH8BIT(data->primaries[0][0]);
	drm_db[4] = GET_LOW8BIT(data->primaries[0][1]);
	drm_db[5] = GET_HIGH8BIT(data->primaries[0][1]);
	drm_db[6] = GET_LOW8BIT(data->primaries[1][0]);
	drm_db[7] = GET_HIGH8BIT(data->primaries[1][0]);
	drm_db[8] = GET_LOW8BIT(data->primaries[1][1]);
	drm_db[9] = GET_HIGH8BIT(data->primaries[1][1]);
	drm_db[10] = GET_LOW8BIT(data->primaries[2][0]);
	drm_db[11] = GET_HIGH8BIT(data->primaries[2][0]);
	drm_db[12] = GET_LOW8BIT(data->primaries[2][1]);
	drm_db[13] = GET_HIGH8BIT(data->primaries[2][1]);
	drm_db[14] = GET_LOW8BIT(data->white_point[0]);
	drm_db[15] = GET_HIGH8BIT(data->white_point[0]);
	drm_db[16] = GET_LOW8BIT(data->white_point[1]);
	drm_db[17] = GET_HIGH8BIT(data->white_point[1]);
	drm_db[18] = GET_LOW8BIT(data->luminance[0]);
	drm_db[19] = GET_HIGH8BIT(data->luminance[0]);
	drm_db[20] = GET_LOW8BIT(data->luminance[1]);
	drm_db[21] = GET_HIGH8BIT(data->luminance[1]);
	drm_db[22] = GET_LOW8BIT(data->max_content);
	drm_db[23] = GET_HIGH8BIT(data->max_content);
	drm_db[24] = GET_LOW8BIT(data->max_frame_average);
	drm_db[25] = GET_HIGH8BIT(data->max_frame_average);

	/* SMPTE ST 2084 and (BT2020 or NON_STANDARD) */
	if (hdr_transfer_feature == T_SMPTE_ST_2084 &&
		hdr_color_feature == C_BT2020)
		hdr_mode = 1;
	else if (hdr_transfer_feature == T_SMPTE_ST_2084 &&
		hdr_color_feature != C_BT2020)
		hdr_mode = 2;

	/* HLG and BT2020 */
	if (hdr_color_feature == C_BT2020 &&
		(hdr_transfer_feature == T_BT2020_10 ||
		hdr_transfer_feature == T_HLG))
		hdr_mode = 3;

	switch (hdr_mode) {
	case 1:
		/* standard HDR */
		drm_db[0] = 0x02; /* SMPTE ST 2084 */
		hdmi_drm_infoframe_rawset(drm_hb, db);
		hdmi_avi_infoframe_config(CONF_AVI_BT2020, SET_AVI_BT2020);
		hdr_status = "HDR10-GAMMA_ST2084";
		break;
	case 2:
		/* non standard */
		drm_db[0] = 0x02; /* no standard SMPTE ST 2084 */
		hdmi_drm_infoframe_rawset(drm_hb, db);
		hdmi_avi_infoframe_config(CONF_AVI_BT2020, CLR_AVI_BT2020);
		hdr_status = "HDR10-others";
		break;
	case 3:
		/* HLG */
		drm_db[0] = 0x03;/* HLG is 0x03 */
		hdmi_drm_infoframe_rawset(drm_hb, db);
		hdmi_avi_infoframe_config(CONF_AVI_BT2020, SET_AVI_BT2020);
		hdr_status = "HDR10-GAMMA_HLG";
		break;
	case 0:
	default:
		/* other case, currently it's only for hdr.sdr sent by hdmitx driver iteslf */
		drm_db[0] = 0x0;
		hdmi_drm_infoframe_rawset(drm_hb, db);
		hdmi_avi_infoframe_config(CONF_AVI_BT2020, CLR_AVI_BT2020);
		hdr_status = "SDR";
		break;
	}

	pr_info("%s, tf=%d, cf=%d, hdmi_hdr_status: %s\n",
		__func__, hdr_transfer_feature, hdr_color_feature, hdr_status);
}

void hdmitx_set_vsif_pkt(enum eotf_type type,
	enum mode_type tunnel_mode, struct dv_vsif_para *data)
{
	struct hdmitx_dev *hdev = &hdmitx_device;
	struct dv_vsif_para para = {0};
	unsigned char VEN_HB[3] = {0x81, 0x01};
	unsigned char db1[28] = {0x00};
	unsigned char db2[28] = {0x00};
	unsigned char *VEN_DB1 = &db1[1];
	unsigned char *VEN_DB2 = &db2[1];
	unsigned char len = 0;
	unsigned int vic = hdev->vic;
	unsigned int hdmi_vic_4k_flag = 0;
	char *hdr_status = NULL;

	if (hdev->RXCap.dv_info.ieeeoui != DV_IEEE_OUI)
		return;

	hdev->hdmi_current_eotf_type = type;
	hdev->hdmi_current_tunnel_mode = tunnel_mode;
	/* ver0 and ver1_15 and ver1_12bit with ll= 0 use hdmi 1.4b VSIF */
	if (hdev->RXCap.dv_info.ver == 0 || (hdev->RXCap.dv_info.ver == 1 &&
		hdev->RXCap.dv_info.length == 0xE) || (hdev->RXCap.dv_info.ver == 1 &&
		hdev->RXCap.dv_info.length == 0xB && hdev->RXCap.dv_info.low_latency == 0)) {
		if (vic == HDMI_95_3840x2160p30_16x9 ||
		    vic == HDMI_94_3840x2160p25_16x9 ||
		    vic == HDMI_93_3840x2160p24_16x9 ||
		    vic == HDMI_98_4096x2160p24_256x135)
			hdmi_vic_4k_flag = 1;

		switch (type) {
		case EOTF_T_DOLBYVISION:
			len = 0x18;
			break;
		case EOTF_T_HDR10:
		case EOTF_T_SDR:
		case EOTF_T_NULL:
		default:
			len = 0x05;
			break;
		}

		VEN_HB[2] = len;
		VEN_DB1[0] = 0x03;
		VEN_DB1[1] = 0x0c;
		VEN_DB1[2] = 0x00;
		VEN_DB1[3] = 0x00;

		if (hdmi_vic_4k_flag) {
			VEN_DB1[3] = 0x20;
			if (vic == HDMI_95_3840x2160p30_16x9)
				VEN_DB1[4] = 0x1;
			else if (vic == HDMI_94_3840x2160p25_16x9)
				VEN_DB1[4] = 0x2;
			else if (vic == HDMI_93_3840x2160p24_16x9)
				VEN_DB1[4] = 0x3;
			else/* vic == HDMI_98_4096x2160p24_256x135 */
				VEN_DB1[4] = 0x4;
		}
		if (type == EOTF_T_DOLBYVISION) {
			hdmi_drm_infoframe_set(NULL);
			hdmi_vend_infoframe_rawset(VEN_HB, db1);
			/* Dolby Vision Source System-on-Chip Platform Kit Version 2.6:
			 * 4.4.1 Expected AVI-IF for Dolby Vision output, need BT2020 for DV
			 */
			hdmi_avi_infoframe_config(CONF_AVI_BT2020, SET_AVI_BT2020);/* BT2020 */
			if (tunnel_mode == RGB_8BIT) {
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_RGB);
				hdmi_avi_infoframe_config(CONF_AVI_Q01, RGB_RANGE_FUL);
			} else {
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_YUV422);
				hdmi_avi_infoframe_config(CONF_AVI_YQ01, YCC_RANGE_FUL);
			}
			hdev->dv_en = 1;
			hdr_status = "DolbyVision-Std";
		} else {
			if (hdmi_vic_4k_flag)
				hdmi_vend_infoframe_rawset(VEN_HB, db1);
			else
				hdmi_vend_infoframe_rawset(NULL, NULL);
			hdmi_avi_infoframe_config(CONF_AVI_CS, hdev->para->cs);
			hdmi_avi_infoframe_config(CONF_AVI_Q01, RGB_RANGE_LIM);
			hdmi_avi_infoframe_config(CONF_AVI_YQ01, YCC_RANGE_LIM);
			hdmi_avi_infoframe_config(CONF_AVI_BT2020, CLR_AVI_BT2020);/* BT709 */
			hdev->dv_en = 0;
			hdr_status = "SDR";
		}
	}
	/* ver1_12  with low_latency = 1 and ver2 use Dolby VSIF */
	if (hdev->RXCap.dv_info.ver == 2 || (hdev->RXCap.dv_info.ver == 1 &&
		hdev->RXCap.dv_info.length == 0xB &&
		hdev->RXCap.dv_info.low_latency == 1) || type == EOTF_T_LL_MODE) {
		if (!data)
			data = &para;
		/* 4k vsif package */
		if (vic == HDMI_95_3840x2160p30_16x9 ||
		    vic == HDMI_94_3840x2160p25_16x9 ||
		    vic == HDMI_93_3840x2160p24_16x9 ||
		    vic == HDMI_98_4096x2160p24_256x135)
			hdmi_vic_4k_flag = 1;

		switch (type) {
		case EOTF_T_DOLBYVISION:
		case EOTF_T_LL_MODE:
			len = 0x1b;
			break;
		case EOTF_T_HDR10:
		case EOTF_T_SDR:
		case EOTF_T_NULL:
		default:
			len = 0x5;
			break;
		}
		VEN_HB[2] = len;
		VEN_DB2[0] = 0x46;
		VEN_DB2[1] = 0xd0;
		VEN_DB2[2] = 0x00;
		VEN_DB2[3] = (data->vers.ver2.low_latency) |
			(data->vers.ver2.dobly_vision_signal << 1);
		VEN_DB2[4] = (data->vers.ver2.eff_tmax_PQ_hi)
			| (data->vers.ver2.auxiliary_MD_present << 6)
			| (data->vers.ver2.backlt_ctrl_MD_present << 7);
		VEN_DB2[5] = data->vers.ver2.eff_tmax_PQ_low;
		VEN_DB2[6] = data->vers.ver2.auxiliary_runmode;
		VEN_DB2[7] = data->vers.ver2.auxiliary_runversion;
		VEN_DB2[8] = data->vers.ver2.auxiliary_debug0;

		/*Dolby Vision standard case*/
		if (type == EOTF_T_DOLBYVISION) {
			hdmi_drm_infoframe_set(NULL);
			hdmi_vend_infoframe_rawset(VEN_HB, db2);
			/* Dolby Vision Source System-on-Chip Platform Kit Version 2.6:
			 * 4.4.1 Expected AVI-IF for Dolby Vision output, need BT2020 for DV
			 */
			hdmi_avi_infoframe_config(CONF_AVI_BT2020, SET_AVI_BT2020);/* BT2020 */
			if (tunnel_mode == RGB_8BIT) {
				/* RGB444 */
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_RGB);
				hdmi_avi_infoframe_config(CONF_AVI_Q01, RGB_RANGE_FUL);
			} else {
				/* YUV422 */
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_YUV422);
				hdmi_avi_infoframe_config(CONF_AVI_YQ01, YCC_RANGE_FUL);
			}
			if (hdmi_vic_4k_flag)
				hdmi_avi_infoframe_config(CONF_AVI_VIC, vic);
			hdev->dv_en = 1;
			hdr_status = "DolbyVision-Std";
		}
		/* Dolby Vision low-latency case */
		else if  (type == EOTF_T_LL_MODE) {
			hdmi_drm_infoframe_set(NULL);
			hdmi_vend_infoframe_rawset(VEN_HB, db2);
			/* Dolby vision HDMI Signaling Case25,
			 * UCD323 not declare bt2020 colorimetry,
			 * need to forcely send BT.2020
			 */
			hdmi_avi_infoframe_config(CONF_AVI_BT2020,
				SET_AVI_BT2020);/* BT2020 */
			if (tunnel_mode == RGB_10_12BIT) {
				/* 10/12bit RGB444 */
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_RGB);
				hdmi_avi_infoframe_config(CONF_AVI_Q01, RGB_RANGE_LIM);
			} else if (tunnel_mode == YUV444_10_12BIT) {
				/* 10/12bit YUV444 */
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_YUV444);
				hdmi_avi_infoframe_config(CONF_AVI_YQ01, YCC_RANGE_LIM);
			} else {
				/* YUV422 */
				hdmi_avi_infoframe_config(CONF_AVI_CS, HDMI_COLORSPACE_YUV422);
				hdmi_avi_infoframe_config(CONF_AVI_YQ01, YCC_RANGE_LIM);
			}
			if (hdmi_vic_4k_flag)
				hdmi_avi_infoframe_config(CONF_AVI_VIC, vic);
			hdev->dv_en = 1;
			hdr_status = "DolbyVision-Lowlatency";
		} else {
			/* SDR case */
			if (hdmi_vic_4k_flag) {
				VEN_HB[2] = 0x5;
				VEN_DB1[0] = 0x03;
				VEN_DB1[1] = 0x0c;
				VEN_DB1[2] = 0x00;
				VEN_DB1[3] = 0x20;
				if (vic == HDMI_95_3840x2160p30_16x9)
					VEN_DB1[4] = 0x1;
				else if (vic == HDMI_94_3840x2160p25_16x9)
					VEN_DB1[4] = 0x2;
				else if (vic == HDMI_93_3840x2160p24_16x9)
					VEN_DB1[4] = 0x3;
				else if (vic == HDMI_98_4096x2160p24_256x135)
					VEN_DB1[4] = 0x4;
				hdmi_vend_infoframe_rawset(VEN_HB, db1);
				/* clear vic from AVI*/
				hdmi_avi_infoframe_config(CONF_AVI_VIC, 0);
			} else {
				hdmi_vend_infoframe_rawset(NULL, NULL);
			}
			hdmi_avi_infoframe_config(CONF_AVI_CS, hdev->para->cs);
			hdmi_avi_infoframe_config(CONF_AVI_Q01, RGB_RANGE_LIM);
			hdmi_avi_infoframe_config(CONF_AVI_YQ01, YCC_RANGE_LIM);
			hdmi_avi_infoframe_config(CONF_AVI_BT2020, CLR_AVI_BT2020);/* BT709 */
			hdev->dv_en = 0;
			hdr_status = "SDR";
		}
	}
	hdmitx21_dither_config(hdev);
	pr_info("%s, eotf=%d, tunel_mode=%d, hdmi_hdr_status:%s\n",
		__func__, type, tunnel_mode, hdr_status ? hdr_status : "SDR");
}

void hdmitx_set_hdr10plus_pkt(unsigned int flag,
	struct hdr10plus_para *data)
{
	unsigned char VEN_HB[3] = {0x81, 0x01, 0x1b};
	unsigned char VEN_DB[28] = {0x00};
	struct hdmitx_dev *hdev = &hdmitx_device;
	unsigned int vic = hdev->vic;

	if (!data || !flag) {
		pr_info("%s: null vsif\n", __func__);
		hdmi_vend_infoframe_rawset(NULL, NULL);
		hdmi_avi_infoframe_config(CONF_AVI_BT2020, CLR_AVI_BT2020);
		return;
	}

	VEN_DB[0] = 0x8b;
	VEN_DB[1] = 0x84;
	VEN_DB[2] = 0x90;

	VEN_DB[3] = ((data->application_version & 0x3) << 6) |
		 ((data->targeted_max_lum & 0x1f) << 1);
	VEN_DB[4] = data->average_maxrgb;
	VEN_DB[5] = data->distribution_values[0];
	VEN_DB[6] = data->distribution_values[1];
	VEN_DB[7] = data->distribution_values[2];
	VEN_DB[8] = data->distribution_values[3];
	VEN_DB[9] = data->distribution_values[4];
	VEN_DB[10] = data->distribution_values[5];
	VEN_DB[11] = data->distribution_values[6];
	VEN_DB[12] = data->distribution_values[7];
	VEN_DB[13] = data->distribution_values[8];
	VEN_DB[14] = ((data->num_bezier_curve_anchors & 0xf) << 4) |
		((data->knee_point_x >> 6) & 0xf);
	VEN_DB[15] = ((data->knee_point_x & 0x3f) << 2) |
		((data->knee_point_y >> 8) & 0x3);
	VEN_DB[16] = data->knee_point_y  & 0xff;
	VEN_DB[17] = data->bezier_curve_anchors[0];
	VEN_DB[18] = data->bezier_curve_anchors[1];
	VEN_DB[19] = data->bezier_curve_anchors[2];
	VEN_DB[20] = data->bezier_curve_anchors[3];
	VEN_DB[21] = data->bezier_curve_anchors[4];
	VEN_DB[22] = data->bezier_curve_anchors[5];
	VEN_DB[23] = data->bezier_curve_anchors[6];
	VEN_DB[24] = data->bezier_curve_anchors[7];
	VEN_DB[25] = data->bezier_curve_anchors[8];
	VEN_DB[26] = ((data->graphics_overlay_flag & 0x1) << 7) |
		((data->no_delay_flag & 0x1) << 6);

	hdmi_vend_infoframe_rawset(VEN_HB, VEN_DB);
	hdmi_avi_infoframe_config(CONF_AVI_BT2020, SET_AVI_BT2020);
	if (vic == HDMI_95_3840x2160p30_16x9 ||
	vic == HDMI_94_3840x2160p25_16x9 ||
	vic == HDMI_93_3840x2160p24_16x9 ||
	vic == HDMI_98_4096x2160p24_256x135)
		hdmi_avi_infoframe_config(CONF_AVI_VIC, vic);
}

static void hdmitx_set_phy(struct hdmitx_dev *hdev)
{
	if (!hdev)
		return;
	u32 tmds_clk;

	tmds_clk = hdev->para->tmds_clk;
	if (tmds_clk > 450000)
		hdmitx_set_phypara(HDMI_PHYPARA_6G, tmds_clk);
	else if (tmds_clk > 380000)
		hdmitx_set_phypara(HDMI_PHYPARA_4p5G, tmds_clk);
	else if (tmds_clk > 300000)
		hdmitx_set_phypara(HDMI_PHYPARA_3p7G, tmds_clk);
	else if (tmds_clk > 150000)
		hdmitx_set_phypara(HDMI_PHYPARA_3G, tmds_clk);
	else if (tmds_clk > 40000)
		hdmitx_set_phypara(HDMI_PHYPARA_LT3G, tmds_clk);
	else
		hdmitx_set_phypara(HDMI_PHYPARA_DEF, tmds_clk);
	debug("hdmitx phy setting done\n");
}

static void hdmitx_set_hw(struct hdmitx_dev *hdev)
{
	/* --------------------------------------------------------*/
	/* Set up HDMI*/
	/* --------------------------------------------------------*/
	config_hdmi21_tx(hdev);
}

bool hdmitx_dv_en(struct hdmitx_dev *hdev)
{
	return hdev->dv_en;
}

void hdmitx21_dither_config(struct hdmitx_dev *hdev)
{
	struct hdmi_format_para *para = hdev->para;
	u32 vpu_hdmi_dith_cntl;

	if (hdev->chip_type == MESON_CPU_ID_A9)
		vpu_hdmi_dith_cntl = VPU_HDMI_DITH_CNTL_A9;
	else
		vpu_hdmi_dith_cntl = VPU_HDMI_DITH_CNTL;

	if (para->cd == COLORDEPTH_24B && !para->timing.pixel_repetition_factor &&
		hdmitx_dv_en(hdev) == 0)
		hd21_set_reg_bits(vpu_hdmi_dith_cntl, 1, 4, 1);
	else
		hd21_set_reg_bits(vpu_hdmi_dith_cntl, 0, 4, 1);
}

void hdmitx21_pxp_init(bool pxp_mode)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	printf("%s[%d]\n", __func__, __LINE__);
	hdev->pxp_mode = pxp_mode;
	hdev->clk_analog_path = 0;
}

void hdmitx21_chip_type_init(enum amhdmitx_chip_e type)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	hdev->chip_type = type;
}

#ifdef CONFIG_EFUSE_OBJ_API
static char *efuse_name_table[] = {"FEAT_DISABLE_HDMI_60HZ",
				   "FEAT_DISABLE_OUTPUT_4K",
				   "FEAT_DISABLE_HDCP_TX_22",
				   "FEAT_DISABLE_HDMI_TX_3D",
				   "FEAT_DISABLE_HDMITX",
				    NULL};
void get_hdmi_efuse(struct hdmitx_dev *hdev)
{
	efuse_obj_field_t efuse_field;
	u8 buff[32];
	u32 bufflen = sizeof(buff);
	char *efuse_field_name;
	u32 rc = 0;
	int i = 0;

	memset(&buff[0], 0, sizeof(buff));
	memset(&efuse_field, 0, sizeof(efuse_field));

	for (; efuse_name_table[i]; i++) {
		efuse_field_name = efuse_name_table[i];
		rc = efuse_obj_read(EFUSE_OBJ_EFUSE_DATA, efuse_field_name, buff, &bufflen);
		if (rc == EFUSE_OBJ_SUCCESS) {
			strncpy(efuse_field.name, efuse_field_name, sizeof(efuse_field.name) - 1);
			memcpy(efuse_field.data, buff, bufflen);
			efuse_field.size = bufflen;

			if (*efuse_field.data == 1) {
				switch (i) {
				case 0:
					hdev->tx_common.efuse_dis_hdmi_4k60 = 1;
					pr_info("get efuse FEAT_DISABLE_HDMI_60HZ = 1\n");
					break;
				case 1:
					hdev->tx_common.efuse_dis_output_4k = 1;
					pr_info("get efuse FEAT_DISABLE_OUTPUT_4K = 1\n");
					break;
				case 2:
					hdev->tx_common.efuse_dis_hdcp_tx22 = 1;
					pr_info("get efuse FEAT_DISABLE_HDCP_TX_22 = 1\n");
					break;
				case 3:
					hdev->tx_common.efuse_dis_hdmi_tx3d = 1;
					pr_info("get efuse FEAT_DISABLE_HDMI_TX_3D = 1\n");
					break;
				case 4:
					hdev->tx_common.efuse_dis_hdcp_tx14 = 1;
					pr_info("get efuse FEAT_DISABLE_HDMI = 1\n");
					break;
				default:
					break;
				}
			}
		}
	}
}
#endif

void pkt_send_position_change(u32 enable_all, enum pkt_op pkt, u8 mov_val)
{
	if (enable_all) {
		hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, 0); /* enable all */
		hdmitx21_wr_reg(PKT_AUTO_1_IVCTX, 0); /* enable all */
		if (enable_all & 0x1) {
			pr_info("enable to change AVI packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_AVI_IVCTX, mov_val);
			pr_info("enable to change AVI packet send position end\n");
		}
		if (enable_all & 0x2) {
			pr_info("enable to change GAMUT packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_GAMUT_IVCTX, mov_val);
			pr_info("enable to change GAMUT packet send position end\n");
		}
		if (enable_all & 0x4) {
			pr_info("enable to change AUD packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_AUD_IVCTX, mov_val);
			pr_info("enable to change AUD packet send position end\n");
		}
		if (enable_all & 0x8) {
			pr_info("enable to change SPD packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_SPD_IVCTX, mov_val);
			pr_info("enable to change SPD packet send position end\n");
		}
		if (enable_all & 0x10) {
			pr_info("enable to change MPEG packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_MPEG_IVCTX, mov_val);
			pr_info("enable to change MPEG packet send position end\n");
		}
		if (enable_all & 0x20) {
			pr_info("enable to change VSIF packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_VSIF_IVCTX, mov_val);
			pr_info("enable to change VSIF packet send position end\n");
		}
		if (enable_all & 0x40) {
			pr_info("enable to change GEN packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_GEN_IVCTX, mov_val);
			pr_info("enable to change GEN packet send position end\n");
		}
		if (enable_all & 0x80) {
			pr_info("enable to change GEN2 packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_GEN2_IVCTX, mov_val);
			pr_info("enable to change GEN2 packet send position end\n");
		}
		if (enable_all & 0x100) {
			pr_info("enable to change GEN3 packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_GEN3_IVCTX, mov_val);
			pr_info("enable to change GEN3 packet send position end\n");
		}
		if (enable_all & 0x200) {
			pr_info("enable to change GEN4 packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_GEN4_IVCTX, mov_val);
			pr_info("enable to change GEN4 packet send position end\n");
		}
		if (enable_all & 0x400) {
			pr_info("enable to change GEN5 packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_GEN5_IVCTX, mov_val);
			pr_info("enable to change GEN5 packet send position end\n");
		}
		if (enable_all & 0x800) {
			pr_info("enable to change VTEM packet send position begin\n");
			hdmitx21_wr_reg(PKT_LOC_VTEM_IVCTX, mov_val);
			pr_info("enable to change VTEM packet send position end\n");
		}
	} else {
		if (pkt == AVI_PKT) {
			pr_info("enable to change AVI packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xfe);
			hdmitx21_wr_reg(PKT_LOC_AVI_IVCTX, mov_val);
			pr_info("enable to change AVI packet send position end\n");
		}
		if (pkt == GAMUT_PKT) {
			pr_info("enable to change GAMUT packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xfd);
			hdmitx21_wr_reg(PKT_LOC_GAMUT_IVCTX, mov_val);
			pr_info("enable to change GAMUT packet send position end\n");
		}
		if (pkt == AUDIO_PKT) {
			pr_info("enable to change AUD packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xfb);
			hdmitx21_wr_reg(PKT_LOC_AUD_IVCTX, mov_val);
			pr_info("enable to change AUD packet send position end\n");
		}
		if (pkt == SPD_PKT) {
			pr_info("enable to change SPD packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xf7);
			hdmitx21_wr_reg(PKT_LOC_SPD_IVCTX, mov_val);
			pr_info("enable to change SPD packet send position end\n");
		}
		if (pkt == MPEG_PKT) {
			pr_info("enable to change MPEG packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xef);
			hdmitx21_wr_reg(PKT_LOC_MPEG_IVCTX, mov_val);
			pr_info("enable to change MPEG packet send position end\n");
		}
		if (pkt == VSIF_PKT) {
			pr_info("enable to change VSIF packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xdf);
			hdmitx21_wr_reg(PKT_LOC_VSIF_IVCTX, mov_val);
			pr_info("enable to change VSIF packet send position end\n");
		}
		if (pkt == GEN_PKT) {
			pr_info("enable to change GEN packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xbf);
			hdmitx21_wr_reg(PKT_LOC_GEN_IVCTX, mov_val);
			pr_info("enable to change GEN packet send position end\n");
		}
		if (pkt == GEN2_PKT) {
			pr_info("enable to change GEN2 packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_0_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0x7f);
			hdmitx21_wr_reg(PKT_LOC_GEN2_IVCTX, mov_val);
			pr_info("enable to change GEN2 packet send position end\n");
		}
		if (pkt == GEN3_PKT) {
			pr_info("enable to change GEN3 packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_1_IVCTX, hdmitx21_rd_reg(PKT_AUTO_0_IVCTX) & 0xe);
			hdmitx21_wr_reg(PKT_LOC_GEN3_IVCTX, mov_val);
			pr_info("enable to change GEN3 packet send position end\n");
		}
		if (pkt == GEN4_PKT) {
			pr_info("enable to change GEN4 packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_1_IVCTX, hdmitx21_rd_reg(PKT_AUTO_1_IVCTX) & 0xd);
			hdmitx21_wr_reg(PKT_LOC_GEN4_IVCTX, mov_val);
			pr_info("enable to change GEN4 packet send position end\n");
		}
		if (pkt == GEN5_PKT) {
			pr_info("enable to change GEN5 packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_1_IVCTX, hdmitx21_rd_reg(PKT_AUTO_1_IVCTX) & 0xb);
			hdmitx21_wr_reg(PKT_LOC_GEN5_IVCTX, mov_val);
			pr_info("enable to change GEN5 packet send position end\n");
		}
		if (pkt == VTEM_PKT) {
			pr_info("enable to change VTEM packet send position begin\n");
			hdmitx21_wr_reg(PKT_AUTO_1_IVCTX, hdmitx21_rd_reg(PKT_AUTO_1_IVCTX) & 0x7);
			hdmitx21_wr_reg(PKT_LOC_VTEM_IVCTX, mov_val);
			pr_info("enable to change VTEM packet send position end\n");
		}
	}
}


void hdmitx21_write_dhdr_sram(void)
{
	u32 data32;
	u8 data8;
	int i, h;

	//force reset
	data32 = hdmitx21_rd_reg(HDMITX_TOP_SW_RESET);
	hdmitx21_wr_reg(HDMITX_TOP_SW_RESET, data32 & 0xfffffffe);
	//open sel
	hdmitx21_wr_reg(HDMITX_TOP_SEC_SCRATCH, data32 | 0x00000001);
	hdmitx21_wr_reg(D_HDR_INSERT_PAYLOAD_1_IVCTX, 0xff); /* payload [15:8] ==> pb5 length msb */
	hdmitx21_wr_reg(D_HDR_INSERT_PAYLOAD_0_IVCTX, 0xff); /* payload [7:0] ==> pb6 length lsb */
	hdmitx21_wr_reg(D_HDR_GEN_CTL_IVCTX, 1); /* mux src path */
	hdmitx21_wr_reg(D_HDR_MEM_READ_EN_IVCTX, 1); /* open xfifo debug path */
	/* write */
	pr_info("write start\n");
	hdmitx21_wr_reg(D_HDR_INSERT_CTRL_IVCTX, 1); /* open register write enable */
	for (h = 0; h < 64; h++) {
		for (i = 0; i < 28; i++) {
			data8 = i + h;
			hdmitx21_wr_reg(D_HDR_MEM_WDATA_IVCTX, data8);
		}
	}
	pr_info("write end\n");
}

void hdmitx21_read_dhdr_sram(void) {
	u8 rd_data8;
	u32 data32;
	int i, h;

	pr_info("read start\n");
	/* force reset */
	data32 = hdmitx21_rd_reg(HDMITX_TOP_SW_RESET);
	hdmitx21_wr_reg(HDMITX_TOP_SW_RESET, data32 & 0xfffffffe);
	/* open sel */
	hdmitx21_wr_reg(HDMITX_TOP_SEC_SCRATCH, data32 | 0x00000001);

	hdmitx21_set_reg_bits(D_HDR_GEN_CTL_IVCTX, 1, 3, 1); /* reset */
	hdmitx21_wr_reg(D_HDR_GEN_CTL_IVCTX, 1); /* mux src path */
	hdmitx21_wr_reg(D_HDR_MEM_READ_EN_IVCTX, 1); /* open xfifo debug path */
	pr_info("read start1\n");
	for (h = 0; h < 64; h++) {
		/* read address, open reg_xfifo_rd, start read xdata; loop for raddr +1 */
		hdmitx21_rd_reg(D_HDR_MEM_XFIFO_IVCTX);
		for (i = 0; i < 28; i++) {
			/* loop read address, every read for addr + 1 */
			rd_data8 = hdmitx21_rd_reg(D_HDR_MEM_XDATA_IVCTX);
			pr_info("data[%d] = 0x%x\n", i, rd_data8);
		}
	}
	hdmitx21_wr_reg(D_HDR_MEM_READ_EN_IVCTX, 0);  /* close xfifo debug path */
	/*
	 * release rst
	 * data32 = hdmitx21_rd_reg(HDMITX_TOP_SW_RESET);
	 * hdmitx21_wr_reg(HDMITX_TOP_SW_RESET, data32 | 0x00000001);
	 * close sel
	 * data32 = hdmitx21_rd_reg(HDMITX_TOP_SEC_SCRATCH);
	 * hdmitx21_wr_reg(HDMITX_TOP_SEC_SCRATCH, data32 & 0xfffffffe);
	 */
	pr_info("read end\n");
}

/* SBTM PKT test */
void hdmitx21_send_sbtm_pkt(void)
{
	u8 hb[3] = {0x0};
	u8 pb[28] = {0x0};

	hb[0] = 0x7f; /* header[7:0] packet type; EMP packet = 0x7f */
	hb[1] = 0xc0; /* header[15:8]; [7]:first; [6]:last */
	hb[2] = 0x00; /* sequence_index; */

	pb[0] = 0x96; /* [7]:new; [6]:end; [5:4]:DS_type; [3]:AFR; [2]:VFR; */
	pb[1] = 0x00; /* reserved */
	pb[2] = 0x01; /* Organization_ID */
	pb[3] = 0x00; /* data_set_tag(msb) */
	pb[4] = 0x03; /* data_set_tag(lsb) */
	pb[5] = 0x00; /* data_set_length(msb) when ID>0, then length = 0 */
	pb[6] = 0x00; /* data_set_length(lsb) */

	pb[7] = 0x11;
	pb[8] = 0x12;
	pb[9] = 0x13;
	pb[10] = 0x14;
	pb[11] = 0x15;
	pb[12] = 0x16;
	pb[13] = 0x17;
	pb[14] = 0x18;
	pb[15] = 0x19;
	pb[16] = 0x1a;
	pb[17] = 0x1b;
	pb[18] = 0x1c;
	pb[19] = 0x1d;
	pb[20] = 0x1e;
	pb[21] = 0x1f;
	pb[22] = 0x20;
	pb[23] = 0x21;
	pb[24] = 0x22;
	pb[25] = 0x23;
	pb[26] = 0x24;
	pb[27] = 0x25;

	hdmi_sbtm_infoframe_rawset(hb, pb);
}

bool soc_resolution_limited(const struct hdmi_timing *timing, u32 res_v)
{
	if (!timing)
		return 0;

	if (timing->v_active > res_v)
		return 0;
	return 1;
}

bool soc_freshrate_limited(const struct hdmi_timing *timing, u32 vsync)
{
	if (!timing)
		return 0;

	if (timing->v_freq / 1000 > vsync)
		return 0;
	return 1;
}

/* VIC is supported by SOC/IP level */
int hdmitx_hw_validate_mode(struct hdmitx_hw_common *tx_hw, u32 vic, u32 max_refreshrate)
{
	int ret = 0;
	const struct hdmi_timing *timing;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (vic == HDMI_0_UNKNOWN ||
		(vic > HDMI_CEA_VIC_END && !hdev->tx_common.vesa_mode_en))
		return -EINVAL;

	timing = hdmitx_mode_vic_to_hdmi_timing(vic);
	if (!timing)
		return -EINVAL;

	if (vic >= HDMITX_VESA_OFFSET)
		return ret;

	switch (hdev->chip_type) {
	case MESON_CPU_ID_S5:
		/* for S5, the MAX capabilities are 8K60, and 4k120, and below */
		ret = (soc_resolution_limited(timing, 4320) && soc_freshrate_limited(timing, 60)) ||
		       (soc_resolution_limited(timing, 2160) &&
				soc_freshrate_limited(timing, max_refreshrate));
		break;
	case MESON_CPU_ID_S1A:
		ret = soc_resolution_limited(timing, 1080) && soc_freshrate_limited(timing, 60);
		break;
	default:
		ret = (soc_resolution_limited(timing, 2160) && soc_freshrate_limited(timing, 60)) ||
		       (soc_resolution_limited(timing, 1080) &&
				soc_freshrate_limited(timing, max_refreshrate));
		break;
	}

	return (ret == 1) ? 0 : -EINVAL;
}

u32 hdmitx_check_frac_rate(struct hdmitx_dev *hdev)
{
	struct hdmi_format_para *para = hdev->para;
	char *frac_rate_str = NULL;
	char *user_frac_rate_str = NULL;
	u32 frac_rate = 0;
	char ext_name[32];
	char *user_hdmimode = NULL;

	if (!para)
		return 0;
	memset(ext_name, 0, sizeof(ext_name));
	if (para->timing.sname)
		memcpy(ext_name, para->timing.sname, sizeof(ext_name));
	else if (para->timing.name)
		memcpy(ext_name, para->timing.name, sizeof(ext_name));
	frac_rate_str = env_get("frac_rate_policy");
	user_hdmimode = env_get("hdmimode");
	/*
	 * If the user-selected hdmimode differs from the currently output hdmimode,
	 * indicating that the best policy for output should be executed,
	 * the default frac_rate_policy value of 1 should be used for the output.
	 */
	if (user_hdmimode && !strstr(user_hdmimode, ext_name)) {
		if (frac_rate_str) {
			if (frac_rate_str[0] == '1' && hdmitx_likely_frac_rate_mode(ext_name))
				frac_rate = 1;
			else
				frac_rate = 0;
		} else {
			frac_rate = 0;
		}
	} else {
		user_frac_rate_str = env_get("user_frac_rate");
		if (user_frac_rate_str) {
			if (user_frac_rate_str[0] == '0')
				frac_rate = 0;
			else if (hdmitx_likely_frac_rate_mode(ext_name))
				frac_rate = 1;
		} else if (frac_rate_str) {
			if (frac_rate_str[0] == '0')
				frac_rate = 0;
			else if (hdmitx_likely_frac_rate_mode(ext_name))
				frac_rate = 1;
		} else {
			frac_rate = 0;
		}
	}

	/* when QMS is en, no need frac_rate */
	if (hdev->qms_en)
		frac_rate = 0;

	hdev->frac_rate_policy = frac_rate;
	/*
	 * "frac_rate_policy" saves user-selected settings and don't make changes.
	 * Use new environment variables "actual_frac_rateto" save the real frac_rate,
	 * and transfer it to the kernel in the env file as bootargs.
	 */
	env_set("actual_frac_rate", frac_rate ? "1" : "0");
	pr_info("%s: frac_rate:%d\n", __func__, frac_rate);
	return frac_rate;
}

void hdmitx21_send_ake_init(void)
{
	u8 ake_init_data[12] = {0x02, 0x0df, 0x0d, 0x48, 0xf4, 0xd8, 0x6b,
		0x11, 0xb5, 0x2, 0x0, 0x0};

	pr_info("hdmitx: send ake_init\n");
	hdmitx_ddcm_write(0, 0x74, 0x60, ake_init_data, 12);
}

#if 0
static int aml_hdmitx_suspend(void *pm_ops)
{
	struct dev_pm_ops *pm = (struct dev_pm_ops *)pm_ops;

	printf("hdmitx suspend: %s\n", pm->name);
	/* disable phy */
	hdmi_phy_suspend();
	/* disable PLL */
	hd21_write_reg(ANACTRL_HDMIPLL_CTRL0, 0x0);

	return 0;
}

/* resume needs to execute the complete uboot bootcmd */
static int aml_hdmitx_resume(void *pm_ops)
{
	struct dev_pm_ops *pm = (struct dev_pm_ops *)pm_ops;

	printf("hdmitx resume: %s\n", pm->name);
	return 0;
}

/* power on will execute the complete boot process */
static int aml_hdmitx_poweroff(void *pm_ops)
{
	struct dev_pm_ops *pm = (struct dev_pm_ops *)pm_ops;

	printf("hdmitx poweroff: %s\n", pm->name);
	/* disable phy */
	hdmi_phy_suspend();
	/* disable PLL */
	hd21_write_reg(ANACTRL_HDMIPLL_CTRL0, 0x0);
	return 0;
}

static void hdmitx_power_init(void)
{
	struct dev_pm_ops *pm_ops = NULL;

	pm_ops = dev_register_pm("hdmitx_ops", &aml_hdmitx_suspend,
		&aml_hdmitx_resume, &aml_hdmitx_poweroff, 0);
}
#endif
