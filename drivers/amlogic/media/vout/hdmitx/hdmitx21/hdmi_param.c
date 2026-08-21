// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/math64.h>
#include "hdmi_param.h"
#include <amlogic/media/vout/hdmitx21/hdmitx_module.h>
#include "../hdmitx_common/hdmitx_check_valid.h"

const struct hdmi_timing *hdmitx21_get_timing_para0(void)
{
	return &hdmi_timing_all[0];
}

const struct hdmi_timing *hdmitx21_get_timing_vesa_para(void)
{
	return &vesa_modes[0];
}

int hdmitx21_timing_size(void)
{
	return ARRAY_SIZE(hdmi_timing_all);
}

static struct parse_cd parse_cd_[] = {
	{COLORDEPTH_24B, "8bit",},
	{COLORDEPTH_30B, "10bit"},
	{COLORDEPTH_36B, "12bit"},
	{COLORDEPTH_48B, "16bit"},
};

static struct parse_cs parse_cs_[] = {
	{HDMI_COLORSPACE_RGB, "rgb",},
	{HDMI_COLORSPACE_YUV422, "422",},
	{HDMI_COLORSPACE_YUV444, "444",},
	{HDMI_COLORSPACE_YUV420, "420",},
};

static struct parse_cr parse_cr_[] = {
	{COLORRANGE_LIM, "limit",},
	{COLORRANGE_FUL, "full",},
};

/**
 * sync function drm_mode_vrefresh()
 */
static int hdmi_timing_vrefresh(const struct hdmi_timing *t)
{
	unsigned int num, den;

	if (t->h_total == 0 || t->v_total == 0)
		return 0;

	num = t->pixel_freq;
	den = t->h_total * t->v_total;

	/*interlace mode*/
	if (t->pi_mode == 0)
		num *= 2;

	return DIV_ROUND_CLOSEST_ULL(mul_u32_u32(num, 1000), den);
}

bool hdmitx_mode_have_alternate_clock(const struct hdmi_timing *t)
{
	/*to be confirm if VESA can support frac rate.*/
	if (t->vic == HDMI_0_UNKNOWN || t->vic >= HDMI_CEA_VIC_END)
		return false;

	if (hdmi_timing_vrefresh(t) % 6 != 0)
		return false;

	return true;
}

/* update pixel_clk and v_freq/h_freq according to frac_mode */
int hdmitx_mode_update_timing(struct hdmi_timing *t,
			      bool to_frac_mode)
{
	unsigned int alternate_clock = 0;
	bool frac_timing = t->v_freq % 1000 == 0 ? false : true;

	if (!hdmitx_mode_have_alternate_clock(t))
		return -EINVAL;

	if (!frac_timing && to_frac_mode)
		alternate_clock = DIV_ROUND_CLOSEST_ULL(mul_u32_u32(t->pixel_freq, 1000), 1001);
	else if (frac_timing && !to_frac_mode)
		alternate_clock = DIV_ROUND_CLOSEST_ULL(mul_u32_u32(t->pixel_freq, 1001), 1000);

	if (alternate_clock) {
		t->pixel_freq = alternate_clock;
		/*update vsync/hsync*/
		t->v_freq = DIV_ROUND_CLOSEST_ULL(mul_u32_u32(t->pixel_freq, 1000000),
						  mul_u32_u32(t->h_total, t->v_total));
		t->h_freq = DIV_ROUND_CLOSEST_ULL(mul_u32_u32(t->pixel_freq, 1000), t->h_total);

		/*HDMITX_INFO("Timing %s update frac_mode(%d):\n", t->name, to_frac_mode);
		 *HDMITX_INFO("\tPixel_freq(%d), h_freq (%d), v_freq(%d).\n",
		 *	t->pixel_freq, t->h_freq, t->v_freq);
		 */
	}

	return alternate_clock;
}

int hdmitx_format_para_reset(struct hdmi_format_para *para)
{
	memset(para, 0, sizeof(struct hdmi_format_para));
	para->vic = HDMI_0_UNKNOWN;
	para->name = "invalid";
	para->sname = "invalid";
	para->cs = HDMI_COLORSPACE_RESERVED4;
	para->cd = COLORDEPTH_RESERVED;
	para->cr = HDMI_QUANTIZATION_RANGE_RESERVED;
	para->frl_rate = FRL_NONE;
	para->dsc_en = false;

	return 0;
}

static int hdmitx21_calc_formatpara(struct hdmitx_dev *hdev,
				    struct hdmi_format_para *para)
{
	enum frl_rate_enum tx_max_frl_rate;
	u8 dsc_policy;

	if (!hdev || !para)
		return -EINVAL;
	tx_max_frl_rate = hdev->tx_max_frl_rate;
	dsc_policy = hdev->tx_common.tx_hw->hdmi_tx_cap.dsc_policy;
	/* check current tx para with TMDS mode */
	para->tmds_clk = hdmitx_calc_tmds_clk(para->timing.pixel_freq,
					      para->cs, para->cd);

	if (para->tmds_clk > 340000) { // TODO, if tmds_clk = 1180000, then ??
		para->scrambler_en = 1;
		para->tmds_clk_div40 = 1;
	} else {
		para->scrambler_en = 0;
		para->tmds_clk_div40 = 0;
	}

	if (para->tmds_clk > 600000 && tx_max_frl_rate == FRL_NONE)
		return -EINVAL;

	/* check current tx para with FRL mode */
	hdev->para->frl_rate = hdmitx_select_frl_rate(&para->dsc_en, dsc_policy,
						      para->timing.vic, para->cs, para->cd);

	return 0;
}

int hdmitx_format_para_init(struct hdmi_format_para *para,
			    enum hdmi_vic vic, u32 frac_rate_policy,
			    enum hdmi_colorspace cs, enum hdmi_color_depth cd,
			    enum hdmi_quantization_range cr)
{
	int ret = 0;
	const struct hdmi_timing *timing =
		hdmitx_mode_vic_to_hdmi_timing(vic);

	if (!timing) {
		pr_info("%s got unknown vic %d\n", __func__, vic);
		return -EINVAL;
	}

	/*reset to default value*/
	hdmitx_format_para_reset(para);

	para->timing = *timing;
	para->vic = timing->vic;
	para->name = timing->name;
	para->sname = timing->sname;
	para->tmds_clk = timing->pixel_freq;
	para->cs = cs;
	para->cd = cd;
	para->cr = cr;

	/*check fraction mode, and update pixel_freq*/
	ret = hdmitx_mode_update_timing(&para->timing, frac_rate_policy);
	if (ret < 0)
		para->frac_mode = 0;
	else
		para->frac_mode = frac_rate_policy;

	return 0;
}

int hdmitx_format_para_print(struct hdmi_format_para *para, char *log_buf)
{
	const char *conf;
	int i = 0;

	if (para->vic == HDMI_0_UNKNOWN) {
		printf("format_para: [INVALID] %px vic [0]", para);
	} else {
		printf("format_para: %px vic [%d]\n", para, para->vic);
		printf("format_para: name %s frac %d\n",
		       para->sname ? para->sname : para->name, para->frac_mode);

		conf = NULL;
		for (i = 0; i < sizeof(parse_cs_) / sizeof(struct parse_cs); i++) {
			if (para->cs == parse_cs_[i].cs) {
				conf = parse_cs_[i].name;
				break;
			}
		}
		if (!conf)
			conf = "reserved";
		printf("format_para: colorspace: %s, ", conf);

		conf = NULL;
		for (i = 0; i < sizeof(parse_cd_) / sizeof(struct parse_cd); i++) {
			if (para->cd == parse_cd_[i].cd) {
				conf = parse_cd_[i].name;
				break;
			}
		}
		if (!conf)
			conf = "reserved";
		printf("colordepth: %s\n", conf);

		printf("format_para: TMDS %d DIV40 %d,%d\n",
		       para->tmds_clk, para->tmds_clk_div40, para->scrambler_en);

		printf("format_para: frl_rate %d, dsc_en: %d\n",
		       para->frl_rate, para->dsc_en);
	}

	if (log_buf)
		printf("%s", log_buf);

	return 0;
}

/* build format para of current mode + cs/cd + frac */
int hdmitx_common_build_format_para(struct hdmitx_common *tx_comm,
				    struct hdmi_format_para *para, enum hdmi_vic vic,
				    u32 frac_rate_policy, enum hdmi_colorspace cs,
				    enum hdmi_color_depth cd, enum hdmi_quantization_range cr)
{
	int ret = 0;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	ret = hdmitx_format_para_init(para, vic, frac_rate_policy, cs, cd, cr);
	if (ret == 0)
		ret = hdmitx21_calc_formatpara(hdev, para);
	if (ret < 0)
		hdmitx_format_para_print(para, NULL);

	return ret;
}

/* parse the name string to cs/cd/cr */
static void _parse_hdmi_attr(char const *name,
	enum hdmi_colorspace *cs,
	enum hdmi_color_depth *cd,
	enum hdmi_quantization_range *cr)
{
	int i;

	if (!cs || !cd || !cr)
		return;
	if (!name) {
		/* assign defalut value*/
		*cs = HDMI_COLORSPACE_RGB;
		*cd = COLORDEPTH_24B;
		*cr = COLORRANGE_FUL;
		return;
	}

	/* parse color depth */
	for (i = 0; i < sizeof(parse_cd_) / sizeof(struct parse_cd); i++) {
		if (strstr(name, parse_cd_[i].name)) {
			*cd = parse_cd_[i].cd;
			break;
		}
	}
	/* set default value */
	if (i == sizeof(parse_cd_) / sizeof(struct parse_cd))
		*cd = COLORDEPTH_24B;

	/* parse color space */
	for (i = 0; i < sizeof(parse_cs_) / sizeof(struct parse_cs); i++) {
		if (strstr(name, parse_cs_[i].name)) {
			*cs = parse_cs_[i].cs;
			break;
		}
	}
	/* set default value */
	if (i == sizeof(parse_cs_) / sizeof(struct parse_cs))
		*cs = HDMI_COLORSPACE_RGB;

	/* parse color range */
	for (i = 0; i < sizeof(parse_cr_) / sizeof(struct parse_cr); i++) {
		if (strstr(name, parse_cr_[i].name)) {
			*cr = parse_cr_[i].cr;
			break;
		}
	}
	/* set default value */
	if (i == sizeof(parse_cr_) / sizeof(struct parse_cr))
		*cr = COLORRANGE_FUL;
}

static bool _tst_fmt_name(struct hdmi_format_para *para,
	char const *name, char const *attr)
{
	const struct hdmi_timing *timing = NULL;

	if (!para || !name || !attr)
		return 0;

	timing = hdmitx21_gettiming_from_name(name);
	if (!timing)
		return 0;

	para->timing = *timing;
	//there need copy vic to para
	para->vic = timing->vic;
	_parse_hdmi_attr(attr, &para->cs, &para->cd, &para->cr);

	para->tmds_clk = hdmitx_calc_tmds_clk(timing->pixel_freq, para->cs, para->cd);

	return 1;
}

const struct hdmi_timing *hdmitx21_match_dtd_timing(struct dtd *t)
{
	u32 i = 0;
	const struct hdmi_timing *timing;

	if (!t)
		return INVALID_HDMI_TIMING;

	/*
	 * Interlace mode:
	 * vertical timing parameters in the timing table are halved,
	 * while vactive/vtotal are doubled. Double vactive before compare.
	 */
	if (t->flags >> 7 == 0x1)
		t->v_active = t->v_active * 2;

	while (1) {
		/*
		 * Traverse the complete timing table:
		 * hdmi_timing_all[] + vesa_modes[].
		 */
		timing = hdmitx_mode_index_to_hdmi_timing(i++);
		if (!timing)
			break;

		/*
		 * Skip CEA VIC 1. This is consistent with Kernel behavior
		 * and prevents a 640x480 DTD from being consumed by the CEA
		 * entry before the VESA entry is checked.
		 */
		if (timing->vic == HDMI_1_640x480p60_4x3)
			continue;

		if ((abs(timing->pixel_freq / 10 - t->pixel_clock) <=
		     (t->pixel_clock + 1000) / 1000) &&
		    t->h_active == timing->h_active &&
		    t->h_blank == timing->h_blank &&
		    t->v_active == timing->v_active &&
		    t->v_blank == timing->v_blank &&
		    t->h_sync_offset == timing->h_front &&
		    t->h_sync == timing->h_sync &&
		    t->v_sync_offset == timing->v_front &&
		    t->v_sync == timing->v_sync)
			return timing;
	}

	return INVALID_HDMI_TIMING;
}

const struct hdmi_timing *hdmitx_mode_match_dtd_timing(struct dtd *t){
	const struct hdmi_timing *timing = NULL;

	timing = hdmitx21_match_dtd_timing(t);
	return timing;
}

struct hdmi_format_para *hdmitx21_tst_fmt_name(const char *name,
	const char *attr)
{
	static struct hdmi_format_para para;

	if (!name)
		return NULL;

	if (!attr)
		attr = "rgb,8bit";

	memset(&para, 0, sizeof(para));
	if (_tst_fmt_name(&para, name, attr))
		return &para;
	else
		return NULL;
}

const struct hdmi_timing *hdmitx_mode_vic_to_hdmi_timing(enum hdmi_vic vic)
{
	int i, offset;
	const struct hdmi_timing *timing = NULL;
	struct {
		enum hdmi_vic start;
		enum hdmi_vic end;
		const struct hdmi_timing *timing_start;
	} all_timing_list[] = {
		{HDMI_0_UNKNOWN, HDMI_219_4096x2160p120_256x135, hdmitx21_get_timing_para0()},
		{HDMITX_VESA_OFFSET, VESA_TIMING_END, hdmitx21_get_timing_vesa_para()},
	};

	for (i = 0; i < ARRAY_SIZE(all_timing_list); i++) {
		if (vic >= all_timing_list[i].start && vic <= all_timing_list[i].end) {
			/*double confirm*/
			offset = vic - all_timing_list[i].start;
			timing = &all_timing_list[i].timing_start[offset];
			if (timing->vic != vic)
				HDMITX_ERROR("vic %d, in table %d not Match!\n", vic, i);

			return timing;
		}
	}

	HDMITX_DEBUG_EDID("unknown vic [%d] in timing table\n", vic);
	return timing;
}

const struct hdmi_timing *hdmitx_mode_match_vesa_timing(struct vesa_standard_timing *t)
{
	int i;
	const struct hdmi_timing *timing;

	if (!t)
		return INVALID_HDMI_TIMING;

	for (i = 0; i < ARRAY_SIZE(vesa_modes); i++) {
		timing = &vesa_modes[i];

		if (t->hactive == timing->h_active &&
		    t->vactive == timing->v_active) {
			if (t->vsync) {
				unsigned int vsync = hdmi_timing_vrefresh(timing);

				if (t->vsync == vsync)
					return timing;
			}
			if (t->hblank &&
			    t->hblank == timing->h_blank &&
			    t->vblank &&
			    t->vblank == timing->v_blank &&
			    t->tmds_clk &&
			    t->tmds_clk == timing->pixel_freq / 10)
				return timing;
		}
	}

	return INVALID_HDMI_TIMING;
}

/* return NULL for invalid hdmi_timing */
const struct hdmi_timing *hdmitx_mode_index_to_hdmi_timing(u32 idx)
{
	u32 i = 0;
	struct {
		int size;
		const struct hdmi_timing *start;
	} all_timing_list[] = {
		{ARRAY_SIZE(hdmi_timing_all), hdmitx21_get_timing_para0()},
		{ARRAY_SIZE(vesa_modes), hdmitx21_get_timing_vesa_para()},
	};

	for (i = 0; i < ARRAY_SIZE(all_timing_list); i++) {
		if (idx >= all_timing_list[i].size)
			idx -= all_timing_list[i].size;
		else
			return &all_timing_list[i].start[idx];
	}
	return NULL;
}

/* check if timing t1 match with the given timing t2 */
bool hdmitx21_mode_compare(const struct hdmi_timing *t1, const struct hdmi_timing *t2)
{
	bool ret = false;

	/* pixel freq difference threshold 1Mhz */
	if ((abs(t2->pixel_freq - t1->pixel_freq) <= 1000) &&
		t1->h_total == t2->h_total &&
		t1->h_active == t2->h_active &&
		t1->h_blank == t2->h_blank &&
		t1->h_front == t2->h_front &&
		t1->h_sync == t2->h_sync &&
		t1->v_total == t2->v_total &&
		t1->v_active == t2->v_active &&
		t1->v_blank == t2->v_blank &&
		t1->v_front == t2->v_front &&
		t1->v_sync == t2->v_sync &&
		t1->h_pol == t2->h_pol &&
		t1->v_pol == t2->v_pol &&
		t1->pi_mode == t2->pi_mode)
		ret = true;

	return ret;
}

const struct hdmi_timing *hdmitx21_gettiming_from_name(const char *name)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	const struct hdmi_timing *timing;
	int i = 0;
	enum hdmi_vic prefer_vic = HDMI_UNKNOWN;

	if (!name)
		return NULL;

	while (1) {
		timing = hdmitx_mode_index_to_hdmi_timing(i);
		if (!timing)
			return NULL;

		/* check sname first */
		if (timing->sname && !strcmp(timing->sname, name))
			goto next;

		/* check name second */
		if (timing->name && !strcmp(timing->name, name))
			goto next;

		i++;
	}
next:
	if (hdev->pxp_mode)
		prefer_vic = timing->vic;
	else
		prefer_vic = hdmitx_get_prefer_vic(hdev, timing->vic);
	timing = hdmitx_mode_vic_to_hdmi_timing(prefer_vic);
	return timing;
}

/*
 * Parameter 'name' can should be full name as 1920x1080p60hz,
 * 3840x2160p60hz, etc
 * attr strings likes as '444,8bit'
 */
struct hdmi_format_para *hdmitx21_get_fmtpara(const char *mode,
	const char *attr)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	const struct hdmi_timing *timing;
	struct hdmi_format_para *para = hdev->para;

	if (!mode || !attr)
		return NULL;

	timing = hdmitx21_gettiming_from_name(mode);
	if (!timing)
		return NULL;

	para->timing = *timing;
	_parse_hdmi_attr(attr, &para->cs, &para->cd, &para->cr);

	para->tmds_clk = hdmitx_calc_tmds_clk(para->timing.pixel_freq,
					      para->cs, para->cd);
	para->vic = timing->vic;
	return hdev->para;
}

/* For check all format parameters only */
void check21_detail_fmt(void)
{
}

enum hdmi_vic hdmitx_edid_vic_tab_map_vic(const char *disp_mode)
{
	u32 i = 0;
	const struct hdmi_timing *timing;

	if (!disp_mode)
		return HDMI_UNKNOWN;

	while (1) {
		/*
		 * Traverse the complete timing table:
		 * hdmi_timing_all[] + vesa_modes[].
		 */
		timing = hdmitx_mode_index_to_hdmi_timing(i++);
		if (!timing)
			break;

		/* check sname first */
		if (timing->sname && !strcasecmp(timing->sname, disp_mode))
			return timing->vic;

		/* check full name first */
		if (timing->name && !strcasecmp(timing->name, disp_mode))
			return timing->vic;
	}

	printf("not find mapped vic for %s\n", disp_mode);

	return HDMI_UNKNOWN;
}

enum hdmi_vic hdmitx_get_prefer_vic(struct hdmitx_dev *hdev, enum hdmi_vic vic)
{
	int i = 0;
	const struct {
		u32 mode_prefer_vic;
		u32 mode_alternate_vic;
	} vic_pairs[] = {
		{HDMI_7_720x480i60_16x9, HDMI_6_720x480i60_4x3},
		{HDMI_3_720x480p60_16x9, HDMI_2_720x480p60_4x3},
		{HDMI_22_720x576i50_16x9, HDMI_21_720x576i50_4x3},
		{HDMI_18_720x576p50_16x9, HDMI_17_720x576p50_4x3},
	};

	for (i = 0; i < ARRAY_SIZE(vic_pairs); i++) {
		if (vic_pairs[i].mode_alternate_vic == vic || vic_pairs[i].mode_prefer_vic == vic) {
			if (hdmitx_edid_validate_mode(&hdev->RXCap,
						      vic_pairs[i].mode_prefer_vic))
				return vic_pairs[i].mode_prefer_vic;
			if (hdmitx_edid_validate_mode(&hdev->RXCap,
						      vic_pairs[i].mode_alternate_vic))
				return vic_pairs[i].mode_alternate_vic;
			return HDMI_0_UNKNOWN;
		}
	}

	return vic;
}

bool pre_process_str(char *name)
{
	int i;
	unsigned int flag = 0;
	char *color_format[4] = {"444", "422", "420", "rgb"};

	for (i = 0 ; i < 4 ; i++) {
		if (strstr(name, color_format[i]))
			flag++;
	}
	if (flag >= 2)
		return false;
	else
		return true;
}

bool hdmitx21_validate_mode(struct hdmitx_dev *hdev, struct hdmi_format_para *para)
{
	if (!hdev || !para)
		return false;

	if (!hdmitx_edid_validate_mode(&hdev->RXCap, para->vic)) {
		printf("edid invalid vic %d return failed\n", para->vic);
		return false;
	}
	if (hdmitx_common_validate_vic(&hdev->tx_common, para->vic)) {
		printf("soc not support vic %d return failed\n", para->vic);
		return false;
	}
	if (hdmitx_common_validate_format_para(&hdev->tx_common, para)) {
		printf("format_para check failed\n");
		return false;
	}
	return true;
}
//like is_supported_mode_attr
bool hdmitx_chk_mode_attr_sup(struct hdmitx_dev *hdev, const char *mode, char *attr)
{
	struct hdmi_format_para *para = NULL;

	if (!hdev || !mode || !attr)
		return false;

	if (attr[0]) {
		if (!pre_process_str(attr))
			return false;
		para = hdmitx21_tst_fmt_name(mode, attr);
	}
	/* if (para) { */
		/* printf("sname = %s\n", para->sname); */
		/* printf("char_clk = %d\n", para->tmds_clk); */
		/* printf("cd = %d\n", para->cd); */
		/* printf("cs = %d\n", para->cs); */
	/* } */
	if (para)
		return hdmitx21_validate_mode(hdev, para);
	else
		return false;
}

bool _is_hdmi14_4k(enum hdmi_vic vic)
{
	bool ret = 0;

	switch (vic) {
	case HDMI_93_3840x2160p24_16x9:
	case HDMI_94_3840x2160p25_16x9:
	case HDMI_95_3840x2160p30_16x9:
	case HDMI_98_4096x2160p24_256x135:
		ret = 1;
		break;
	default:
		ret = 0;
		break;
	}

	return ret;
}

bool _is_hdmi4k_420(enum hdmi_vic vic)
{
	return 0;
}

/*
 * From CTA-861 spec:
 * Picture Aspect Ratio - ratio of width to height dimension
 * of the Picture as delivered across the uncompressed digital
 * interface, including any top, bottom, or side Bars. Only four
 * Picture Aspect Ratios are specified for this interface:
 * 4:3, 16:9, 64:27, and 256:135;
 *
 * for VESA modes with aspect ratio not in 4:3, 16:9, 64:27, 256:135,
 * return HDMI_PICTURE_ASPECT_NONE
 */
enum hdmi_picture_aspect hdmitx_mode_get_vic_aspect_ratio(enum hdmi_vic vic)
{
	const struct hdmi_timing *timing = hdmitx_mode_vic_to_hdmi_timing(vic);
	enum hdmi_picture_aspect picture_ar = HDMI_PICTURE_ASPECT_NONE;

	if (vic == HDMI_0_UNKNOWN || !timing)
		return HDMI_PICTURE_ASPECT_NONE;

	if (timing->h_pict == 4 && timing->v_pict == 3)
		picture_ar = HDMI_PICTURE_ASPECT_4_3;
	else if (timing->h_pict == 16 && timing->v_pict == 9)
		picture_ar = HDMI_PICTURE_ASPECT_16_9;
	else if (timing->h_pict == 64 && timing->v_pict == 27)
		picture_ar = HDMI_PICTURE_ASPECT_64_27;
	else if (timing->h_pict == 256 && timing->v_pict == 135)
		picture_ar = HDMI_PICTURE_ASPECT_256_135;
	else
		picture_ar = HDMI_PICTURE_ASPECT_NONE;

	return picture_ar;
}

