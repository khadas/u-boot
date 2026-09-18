// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

/* #define DEBUG */
/*
 * uboot has __UBOOT__ macro and __KERNEL__ macro.
 * kernel only has __KERNEL__ macro
 */
#ifdef __UBOOT__
#include <linux/kernel.h>
#include <linux/compat.h>
#include <linux/types.h>
#include <linux/stddef.h>
#include <amlogic/media/vout/aml_vinfo.h>
#include <amlogic/media/vout/hdmitx_common/hdmitx_edid.h>
#include "hdmitx_log.h"
#include <amlogic/media/vout/dsc.h>
#include "hdmitx_check_valid.h"
#include <stdio.h>
#include <vsprintf.h>
#elif __KERNEL__
#include <linux/version.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/interrupt.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/device.h>
#include <linux/mm.h>
#include <linux/major.h>
#include <linux/platform_device.h>
#include <linux/mutex.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/crypto.h>
#include <linux/scatterlist.h>
#include <linux/delay.h>
#include <linux/amlogic/media/vout/vinfo.h>
#include <linux/amlogic/media/vout/vout_notify.h>
#include <linux/amlogic/media/vout/hdmi_tx_repeater.h>
#include <linux/amlogic/media/vout/hdmitx_common/hdmitx_edid.h>
#include "hdmitx_log.h"
#include "hdmitx_check_valid.h"
#endif

#define CEA_DATA_BLOCK_COLLECTION_ADDR_1STP 0x04
#define VIDEO_TAG 0x40
#define AUDIO_TAG 0x20
#define VENDOR_TAG 0x60
#define SPEAKER_TAG 0x80
#define EXTENSION_IFDB_TAG	0x20

#define HDMI_EDID_BLOCK_TYPE_RESERVED	 0
#define HDMI_EDID_BLOCK_TYPE_AUDIO		1
#define HDMI_EDID_BLOCK_TYPE_VIDEO		2
#define HDMI_EDID_BLOCK_TYPE_VENDER	        3
#define HDMI_EDID_BLOCK_TYPE_SPEAKER	        4
#define HDMI_EDID_BLOCK_TYPE_VESA		5
#define HDMI_EDID_BLOCK_TYPE_RESERVED2	        6
#define HDMI_EDID_BLOCK_TYPE_EXTENDED_TAG       7

#define EXTENSION_VIDEO_CAPABILITY_TAG 0x0
#define EXTENSION_VENDOR_SPECIFIC_TAG 0x1
#define EXTENSION_COLORMETRY_TAG 0x5
/* DRM stands for "Dynamic Range and Mastering " */
#define EXTENSION_DRM_STATIC_TAG    0x6
#define EXTENSION_DRM_DYNAMIC_TAG   0x7
   #define TYPE_1_HDR_METADATA_TYPE    0x0001
   #define TS_103_433_SPEC_TYPE        0x0002
   #define ITU_T_H265_SPEC_TYPE        0x0003
   #define TYPE_4_HDR_METADATA_TYPE    0x0004
/* Video Format Preference Data block */
#define EXTENSION_VFPDB_TAG	0xd
#define EXTENSION_Y420_VDB_TAG	0xe
#define EXTENSION_Y420_CMDB_TAG	0xf
#define EXTENSION_DOLBY_VSADB	0x11
/* HDMI Forum Sink Capability Data Block */
#define EXTENSION_SCDB_EXT_TAG	0x79
/* 122 */
#define EXTENSION_SBTM_EXT_TAG	0x7a

#define EDID_DETAILED_TIMING_DES_BLOCK0_POS 0x36
#define EDID_DETAILED_TIMING_DES_BLOCK1_POS 0x48
#define EDID_DETAILED_TIMING_DES_BLOCK2_POS 0x5A
#define EDID_DETAILED_TIMING_DES_BLOCK3_POS 0x6C

/* EDID Descriptor Tag */
#define TAG_PRODUCT_SERIAL_NUMBER 0xFF
#define TAG_ALPHA_DATA_STRING 0xFE
#define TAG_RANGE_LIMITS 0xFD
/* MONITOR NAME */
#define TAG_DISPLAY_PRODUCT_NAME_STRING 0xFC
#define TAG_COLOR_POINT_DATA 0xFB
#define TAG_STANDARD_TIMINGS 0xFA
#define TAG_DISPLAY_COLOR_MANAGEMENT 0xF9
#define TAG_CVT_TIMING_CODES 0xF8
#define TAG_ESTABLISHED_TIMING_III 0xF7
#define TAG_DUMMY_DES 0x10

#define GET_BITS_FILED(val, start, len) \
	(((val) >> (start)) & ((1 << (len)) - 1))

const struct hdmi_timing *hdmitx_mode_match_timing_name(const char *name);
static void edid_dtd_parsing(struct rx_cap *prxcap, unsigned char *data);
static void hdmitx_edid_set_default_aud(struct rx_cap *prxcap);
static void edid_check_pcm_declare(struct rx_cap *prxcap);

/*
 * cec_get_edid_spa_location() - find location of the Source Physical Address
 *
 * @edid: the EDID
 * @size: the size of the EDID
 *
 * This EDID is expected to be a CEA-861 compliant, which means that there are
 * at least two blocks and one or more of the extensions blocks are CEA-861
 * blocks.
 *
 * The returned location is guaranteed to be <= size-2.
 *
 * This is an inline function since it is used by both CEC and V4L2.
 * Ideally this would go in a module shared by both, but it is overkill to do
 * that for just a single function.
 */
static unsigned int cec_get_edid_spa_location(const u8 *edid, unsigned int size)
{
	unsigned int blocks = size / 128;
	unsigned int block;
	u8 d;

	/* Sanity check: at least 2 blocks and a multiple of the block size */
	if (blocks < 2 || size % 128)
		return 0;

	/*
	 * If there are fewer extension blocks than the size, then update
	 * 'blocks'. It is allowed to have more extension blocks than the size,
	 * since some hardware can only read e.g. 256 bytes of the EDID, even
	 * though more blocks are present. The first CEA-861 extension block
	 * should normally be in block 1 anyway.
	 */
	if (edid[0x7e] + 1 < blocks)
		blocks = edid[0x7e] + 1;

	for (block = 1; block < blocks; block++) {
		unsigned int offset = block * 128;

		/* Skip any non-CEA-861 extension blocks */
		if (edid[offset] != 0x02 || edid[offset + 1] != 0x03)
			continue;

		/*
		 * When the descriptor offset is greater than 127,
		 * the CTA block needs to parse 127 bytes of valid data
		 */
		d = (edid[offset + 2] > 0x7f) ? 0x7f : (edid[offset + 2] & 0x7f);
		/* Check if there are Data Blocks */
		if (d <= 4)
			continue;

		/* search Vendor Specific Data Block (tag 3) */
		if (d > 4) {
			unsigned int i = offset + 4;
			unsigned int end = offset + d;

			/* Note: 'end' is always < 'size' */
			do {
				u8 tag = edid[i] >> 5;
				u8 len = edid[i] & 0x1f;

				if (tag == 3 && len >= 5 && i + len <= end &&
				    edid[i + 1] == 0x03 &&
				    edid[i + 2] == 0x0c &&
				    edid[i + 3] == 0x00)
					return i + 4;
				i += len + 1;
			} while (i < end);
		}
	}
	return 0;
}

static u16 hdmitx_cec_get_edid_phys_addr(const u8 *edid, unsigned int size)
{
	unsigned int loc = cec_get_edid_spa_location(edid, size);

	if (loc == 0)
		return 0xffff;
	return (edid[loc] << 8) | edid[loc + 1];
}

void hdmitx_cec_phy_addr_parse(struct rx_cap *prxcap, u8 *edid_buf)
{
	u16 pa = 0xffff;
	unsigned char edid_check = 0;

	if (!prxcap || !edid_buf)
		return;

	edid_check = prxcap->edid_check;
	if (hdmitx_edid_check_data_valid(edid_check, edid_buf) == false)
		return;

	if (edid_buf && edid_buf[0x7e]) {
		pa = hdmitx_cec_get_edid_phys_addr((const u8 *)edid_buf,
				128 * (edid_buf[0x7e] + 1));
		prxcap->vsdb_phy_addr.a = (pa >> 12) & 0xf;
		prxcap->vsdb_phy_addr.b = (pa >> 8) & 0xf;
		prxcap->vsdb_phy_addr.c = (pa >> 4) & 0xf;
		prxcap->vsdb_phy_addr.d = (pa >> 0) & 0xf;
		if (pa != 0xffff)
			prxcap->vsdb_phy_addr.valid = 1;
	}
}

static bool hdmitx_edid_header_invalid(u8 edid_check, const u8 *buf)
{
	int i = 0;

	if (!buf)
		return true;

	if (edid_check & 0x01)
		return false;

	if (buf[0] != 0 || buf[7] != 0)
		return true;
	for (i = 1; i < 7; i++) {
		if (buf[i] != 0xff)
			return true;
	}

	return false;
}

/* return the blocks of extension CTA */
static unsigned char hdmitx_edid_get_cta_block_count(const u8 *edid_buf)
{
	unsigned char cta_block_count = 0;

	if (!edid_buf)
		return 0;

	cta_block_count = edid_buf[0x7E];
	/* HFR-EEODB */
	if (cta_block_count && edid_buf[128 + 4] == EXTENSION_EEODB_EXT_TAG &&
		edid_buf[128 + 5] == EXTENSION_EEODB_EXT_CODE)
		cta_block_count = edid_buf[128 + 6];
	/* limit cta_block_count to EDID_MAX_BLOCK - 1 */
	if (cta_block_count > EDID_MAX_BLOCK - 1)
		cta_block_count = EDID_MAX_BLOCK - 1;

	return cta_block_count;
}

/* return all the blocks of the EDID */
static unsigned char hdmitx_edid_get_block_count(const u8 *edid_buf)
{
	if (!edid_buf)
		return 0;

	return hdmitx_edid_get_cta_block_count(edid_buf) + 1;
}

bool hdmitx_edid_is_all_zeros(u8 *rawedid)
{
	unsigned int i = 0, j = 0;
	unsigned int chksum = 0;
	unsigned char block_count = 1;

	if (!rawedid)
		return false;

	block_count = hdmitx_edid_get_block_count(rawedid);
	for (j = 0; j < block_count; j++) {
		chksum = 0;
		for (i = 0; i < 128; i++)
			chksum += rawedid[i + j * 128];
		if (chksum != 0)
			return false;
	}
	return true;
}

/* check the checksum for each sub block */
static bool _check_edid_blk_chksum(u8 edid_check, unsigned char *block)
{
	unsigned int chksum = 0;
	unsigned int i = 0;

	if (!block)
		return false;

	if (edid_check & 0x02)
		return true;

	for (chksum = 0, i = 0; i < 0x80; i++)
		chksum += block[i];
	if ((chksum & 0xff) != 0)
		return false;
	else
		return true;
}

/* check the first edid block */
static bool _check_base_structure(u8 edid_check, unsigned char *buf)
{
	unsigned int i = 0;

	if (!buf)
		return false;

	if (!(edid_check & 0x01)) {
		/* check block 0 first 8 bytes */
		if (buf[0] != 0 || buf[7] != 0)
			return false;

		for (i = 1; i < 7; i++) {
			if (buf[i] != 0xff)
				return false;
		}
	}

	if (_check_edid_blk_chksum(edid_check, buf) == false)
		return false;

	return true;
}

/*
 * check the EDID validity
 * base structure: header, checksum
 * extension: the first non-zero byte, checksum
 */
bool hdmitx_edid_check_data_valid(u8 edid_check, unsigned char *buf)
{
	int i;
	int blk_cnt = 1;

	if (!buf)
		return false;

	blk_cnt = hdmitx_edid_get_block_count(buf);

	/* check block 0 */
	if (_check_base_structure(edid_check, &buf[0]) == 0)
		return false;

	if (blk_cnt == 1)
		return true;
	/* check block 1 extension tag */
	if (!(edid_check & 0x01)) {
		if (!(buf[0x80] == 0x2 || buf[0x80] == 0xf0))
			return false;
	}
	/* check extension block 1 and more */
	for (i = 1; i < blk_cnt; i++) {
		if (!(edid_check & 0x01)) {
			if (buf[i * 0x80] == 0)
				return false;
		}
		if (_check_edid_blk_chksum(edid_check, &buf[i * 0x80]) == false)
			return false;
	}

	return true;
}

static void _show_pcm_ch(struct rx_cap *prxcap, int i,
			 int *ppos, char *buf)
{
	const char * const aud_sample_size[] = {"ReferToStreamHeader",
		"16", "20", "24", NULL};
	int j = 0;

	for (j = 0; j < 3; j++) {
		if (prxcap->RxAudioCap[i].cc3 & (1 << j))
			*ppos += snprintf(buf + *ppos, PAGE_SIZE, "%s/",
				aud_sample_size[j + 1]);
	}
	*ppos += snprintf(buf + *ppos - 1, PAGE_SIZE, " bit\n") - 1;
}

ssize_t _show_aud_cap(struct rx_cap *prxcap, char *buf, int size)
{
	int i, pos = 0, j;
	struct dolby_vsadb_cap *cap = &prxcap->dolby_vsadb_cap;

	static const char * const aud_ct[] =  {
		"ReferToStreamHeader", "PCM", "AC-3", "MPEG1", "MP3",
		"MPEG2", "AAC", "DTS", "ATRAC",	"OneBitAudio",
		"Dolby_Digital+", "DTS-HD", "MAT", "DST", "WMA_Pro",
		"Reserved", NULL};
	static const char * const aud_sampling_frequency[] = {
		"ReferToStreamHeader", "32", "44.1", "48", "88.2", "96",
		"176.4", "192", NULL};

	pos += snprintf(buf + pos, size - pos,
		"CodingType MaxChannels SamplingFreq SampleSize\n");
	for (i = 0; i < prxcap->AUD_count; i++) {
		if (prxcap->RxAudioCap[i].audio_format_code == CT_CXT) {
			if ((prxcap->RxAudioCap[i].cc3 >> 3) == 0xb) {
				pos += snprintf(buf + pos, size - pos, "MPEG-H, 8ch, ");
				for (j = 0; j < 7; j++) {
					if (prxcap->RxAudioCap[i].freq_cc & (1 << j))
						pos += snprintf(buf + pos, size - pos, "%s/",
							aud_sampling_frequency[j + 1]);
				}
				pos += snprintf(buf + pos - 1, size - pos, " kHz\n");
			}
			continue;
		}
		pos += snprintf(buf + pos, size - pos, "%s",
			aud_ct[prxcap->RxAudioCap[i].audio_format_code]);
		if (prxcap->RxAudioCap[i].audio_format_code == CT_DD_P &&
		    (prxcap->RxAudioCap[i].cc3 & 1))
			pos += snprintf(buf + pos, size - pos, "/ATMOS");
		if (prxcap->RxAudioCap[i].audio_format_code != CT_CXT)
			pos += snprintf(buf + pos, size - pos, ", %d ch, ",
				prxcap->RxAudioCap[i].channel_num_max + 1);
		for (j = 0; j < 7; j++) {
			if (prxcap->RxAudioCap[i].freq_cc & (1 << j))
				pos += snprintf(buf + pos, size - pos, "%s/",
					aud_sampling_frequency[j + 1]);
		}
		pos += snprintf(buf + pos - 1, size - pos, " kHz, ") - 1;
		switch (prxcap->RxAudioCap[i].audio_format_code) {
		case CT_PCM:
			_show_pcm_ch(prxcap, i, &pos, buf);
			break;
		case CT_AC_3:
		case CT_MPEG1:
		case CT_MP3:
		case CT_MPEG2:
		case CT_AAC:
		case CT_DTS:
		case CT_ATRAC:
		case CT_ONE_BIT_AUDIO:
			pos += snprintf(buf + pos, size - pos,
				"MaxBitRate %dkHz\n",
				prxcap->RxAudioCap[i].cc3 * 8);
			break;
		case CT_DD_P:
		case CT_DTS_HD:
		case CT_MAT:
		case CT_DST:
			pos += snprintf(buf + pos, size - pos, "DepValue 0x%x\n",
				prxcap->RxAudioCap[i].cc3);
			break;
		case CT_WMA:
		default:
			break;
		}
	}

	if (cap->ieeeoui == DOVI_IEEEOUI) {
		/*
		 * Dolby Vendor Specific:
		 *  headphone_playback_only:0,
		 *  center_speaker:1,
		 *  surround_speaker:1,
		 *  height_speaker:1,
		 *  Ver:1.0,
		 *  MAT_PCM_48kHz_only:1,
		 *  e61146d0007001,
		 */
		pos += snprintf(buf + pos, size - pos,
				"Dolby Vendor Specific:\n");
		if (cap->dolby_vsadb_ver == 0)
			pos += snprintf(buf + pos, size - pos, "  Ver:1.0,\n");
		else
			pos += snprintf(buf + pos, size - pos,
				"  Ver:Reversed,\n");
		pos += snprintf(buf + pos, size - pos,
			"  center_speaker:%d,\n", cap->spk_center);
		pos += snprintf(buf + pos, size - pos,
			"  surround_speaker:%d,\n", cap->spk_surround);
		pos += snprintf(buf + pos, size - pos,
			"  height_speaker:%d,\n", cap->spk_height);
		pos += snprintf(buf + pos, size - pos,
			"  headphone_playback_only:%d,\n", cap->headphone_only);
		pos += snprintf(buf + pos, size - pos,
			"  MAT_PCM_48kHz_only:%d,\n", cap->mat_48k_pcm_only);

		pos += snprintf(buf + pos, size - pos, "  ");
		for (i = 0; i < 7; i++)
			pos += snprintf(buf + pos, size - pos, "%02x",
				cap->rawdata[i]);
		pos += snprintf(buf + pos, size - pos, ",\n");
	}
	return pos;
}

/* index is hdmi 1.4 vic in vsif, value is hdmi2.0 vic */
static const u32 hdmi14_4k_vics[] = {
/* 0 - dummy */
	0,
/* 1 - 3840x2160@30Hz */
	95,
/* 2 - 3840x2160@25Hz */
	94,
/* 3 - 3840x2160@24Hz */
	93,
/* 4 - 4096x2160@24Hz (SMPTE) */
	98,
};

/*
 * HDMI 1.4 introduces the 4 types of 4K resolutions
 * 3840x2160@30/25/24Hz and 4096x2160@24Hz
 * but no corresponding CEA-861-D VIC.
 * so it uses VSIF.hdmi_vic as 1/2/3/4 to represent 4 types
 * In CEA-861-F, here assigns the VIC 95/94/93/98 later
 * this function converts 861-F 4k vic to VSIF.hdmi_vic
 */
u32 hdmitx_edid_get_hdmi14_4k_vic(u32 vic)
{
	u32 ret = 0;
	int i;

	for (i = 0; i < ARRAY_SIZE(hdmi14_4k_vics); i++) {
		if (vic == hdmi14_4k_vics[i]) {
			ret = i;
			break;
		}
	}

	return ret;
}

static void edid_parsing_id_manufacturer_name(struct rx_cap *prxcap,
					   u8 *data)
{
	int i;
	u8 uppercase[26] = { 0 };
	u8 brand[3];

	if (!prxcap || !data)
		return;

	/* Fill array uppercase with 'A' to 'Z' */
	for (i = 0; i < 26; i++)
		uppercase[i] = 'A' + i;

	brand[0] = data[0] >> 2;
	brand[1] = ((data[0] & 0x3) << 3) + (data[1] >> 5);
	brand[2] = data[1] & 0x1f;

	if (brand[0] > 26 || brand[0] == 0 ||
	    brand[1] > 26 || brand[1] == 0 ||
	    brand[2] > 26 || brand[2] == 0)
		return;
	for (i = 0; i < 3; i++)
		prxcap->IDManufacturerName[i] = uppercase[brand[i] - 1];
}

static void edid_parsing_id_product_code(struct rx_cap *prxcap,
				      u8 *data)
{
	if (!prxcap || !data)
		return;

	prxcap->IDProductCode[0] = data[1];
	prxcap->IDProductCode[1] = data[0];
}

static void edid_parsing_id_serial_number(struct rx_cap *prxcap,
				       u8 *data)
{
	int i;

	if (!prxcap || !data)
		return;

	for (i = 0; i < 4; i++)
		prxcap->IDSerialNumber[i] = data[3 - i];
}

/*
 * store the idx of vesa_timing[32], which is 0
 * note: only save vesa mode, for compliance with uboot.
 * uboot not parse standard timing, or CVT block.
 * as disp_cap will check all mode in rx_cap->VIC[],
 * and all mode in vesa_timing[], if CEA mode is
 * stored in vesa_timing[], it will cause kernel
 * support more CEA mode than uboot.
 */
static void store_vesa_idx(struct rx_cap *prxcap, enum hdmi_vic vesa_timing)
{
	int i;
	int already = 0;

	if (!prxcap)
		return;

	for (i = 0; i < VESA_MAX_TIMING && prxcap->vesa_timing[i]; i++) {
		if (prxcap->vesa_timing[i] == vesa_timing) {
			already = 1;
			break;
		}
	}

	if (!already && i != VESA_MAX_TIMING)
		prxcap->vesa_timing[i] = vesa_timing;
}

/* Store a VESA DTD resolved against the common timing table. */
static void store_vesa_timing(struct rx_cap *prxcap,
			       const struct hdmi_timing *timing)
{
	int i;

	if (!prxcap || !timing || timing->vic < HDMITX_VESA_OFFSET)
		return;

	for (i = 0; i < prxcap->dtd_vesa_timing_count; i++) {
		if (prxcap->dtd_vesa_timing[i].vic == timing->vic ||
		    hdmitx21_mode_compare(&prxcap->dtd_vesa_timing[i], timing))
			return;
	}

	if (i >= MAX_DTD_COUNT)
		return;

	prxcap->dtd_vesa_timing[i] = *timing;
	prxcap->dtd_vesa_timing_count++;
}

static void store_cea_idx(struct rx_cap *prxcap, enum hdmi_vic vic)
{
	int i;
	int already = 0;

	if (!prxcap)
		return;

	/* don't support 64:27 aspect ratio */
	if (hdmitx_mode_get_vic_aspect_ratio(vic) == HDMI_PICTURE_ASPECT_64_27) {
		HDMITX_DEBUG_EDID("aspect ratio is 64:27, vic=%d bypass\n", vic);
		return;
	}

	for (i = 0; (i < VIC_MAX_NUM) && (i < prxcap->VIC_count); i++) {
		if (vic == prxcap->VIC[i]) {
			already = 1;
			break;
		}
	}
	if (!already) {
		prxcap->VIC[prxcap->VIC_count] = vic;
		prxcap->VIC_count++;
	}
}

static void store_y420_idx(struct rx_cap *prxcap, enum hdmi_vic vic)
{
	int i;
	int already = 0;

	if (!prxcap)
		return;

	/* don't support 64:27 aspect ratio */
	if (hdmitx_mode_get_vic_aspect_ratio(vic) == HDMI_PICTURE_ASPECT_64_27) {
		HDMITX_DEBUG_EDID("aspect ratio is 64:27, vic=%d bypass\n", vic);
		return;
	}

	/* Y420 is claimed in Y420VDB, y420_vic[] will list in dc_cap */
	for (i = 0; i < Y420_VIC_MAX_NUM; i++) {
		if (vic == prxcap->y420_vic[i]) {
			already = 1;
			break;
		}
	}
	if (!already) {
		for (i = 0; i < Y420_VIC_MAX_NUM; i++) {
			if (prxcap->y420_vic[i] == 0) {
				prxcap->y420_vic[i] = vic;
				break;
			}
		}
	}
}

static void edid_established_timings(struct rx_cap *prxcap, u8 *data)
{
	if (!prxcap || !data)
		return;

	if (data[0] & (1 << 0))
		store_vesa_idx(prxcap, HDMIV_800x600p60hz);
	if (data[1] & (1 << 3))
		store_vesa_idx(prxcap, HDMIV_1024x768p60hz);
}

static void edid_standard_timing_iii(struct rx_cap *prxcap, u8 *data)
{
	if (!prxcap || !data)
		return;

	if (data[0] & (1 << 0))
		store_vesa_idx(prxcap, HDMIV_1152x864p75hz);
	if (data[1] & (1 << 6))
		store_vesa_idx(prxcap, HDMIV_1280x768p60hz);
	if (data[1] & (1 << 3))
		store_vesa_idx(prxcap, HDMIV_1280x960p60hz);
	if (data[1] & (1 << 1))
		store_vesa_idx(prxcap, HDMIV_1280x1024p60hz);
	if (data[2] & (1 << 7))
		store_vesa_idx(prxcap, HDMIV_1360x768p60hz);
	if (data[2] & (1 << 1))
		store_vesa_idx(prxcap, HDMIV_1400x1050p60hz);
	if (data[3] & (1 << 5))
		store_vesa_idx(prxcap, HDMIV_1680x1050p60hz);
	if (data[3] & (1 << 2))
		store_vesa_idx(prxcap, HDMIV_1600x1200p60hz);
	if (data[4] & (1 << 0))
		store_vesa_idx(prxcap, HDMIV_1920x1200p60hz);
}

static void calc_timing(struct rx_cap *prxcap, u8 *data, struct vesa_standard_timing *t)
{
	const struct hdmi_timing *standard_timing = NULL;

	if (!prxcap || !data || !t)
		return;
	if (data[0] < 2 && data[1] < 2)
		return;

	t->hactive = (data[0] + 31) * 8;
	switch ((data[1] >> 6) & 0x3) {
	case 0:
		t->vactive = t->hactive * 5 / 8;
		break;
	case 1:
		t->vactive = t->hactive * 3 / 4;
		break;
	case 2:
		t->vactive = t->hactive * 4 / 5;
		break;
	case 3:
	default:
		t->vactive = t->hactive * 9 / 16;
		break;
	}
	t->vsync = (data[1] & 0x3f) + 60;
	standard_timing = hdmitx_mode_match_vesa_timing(t);
	if (standard_timing) {
		/* prefer 16x9 mode */
		if (standard_timing->vic == HDMI_6_720x480i60_4x3 ||
			standard_timing->vic == HDMI_2_720x480p60_4x3 ||
			standard_timing->vic == HDMI_21_720x576i50_4x3 ||
			standard_timing->vic == HDMI_17_720x576p50_4x3)
			t->vesa_timing = standard_timing->vic + 1;
		else
			t->vesa_timing = standard_timing->vic;

		if (t->vesa_timing < HDMITX_VESA_OFFSET) {
			/*
			 * for compliance with uboot, don't
			 * save CEA mode in standard_timing block.
			 * uboot don't parse standard_timing block
			 */
			/* store_cea_idx(prxcap, t->vesa_timing); */
		} else {
			store_vesa_idx(prxcap, t->vesa_timing);
		}
	}
}

static void edid_standardtiming(struct rx_cap *prxcap, u8 *data,
				int max_num)
{
	int i;
	struct vesa_standard_timing timing;

	if (!prxcap || !data)
		return;
	for (i = 0; i < max_num; i++) {
		memset(&timing, 0, sizeof(struct vesa_standard_timing));
		calc_timing(prxcap, &data[i * 2], &timing);
	}
}

static void edid_receiverproductnameparse(struct rx_cap *prxcap,
					  u8 *data)
{
	int i = 0;

	if (!prxcap || !data)
		return;

	/*
	 * ASCII coded monitor name (13 bytes max)
	 * if name < 13 bytes, terminate name with 0x0A and fill remainder of 13 bytes with 0x20
	 */
	while ((i < 13) && (data[i] != 0x0a)) {
		prxcap->ReceiverProductName[i] = data[i];
		i++;
	}
	prxcap->ReceiverProductName[i] = '\0';
}

/* ----------------------------------------------------------- */
static void edid_parseceatiming(struct rx_cap *prxcap,
	unsigned char *buff)
{
	int i;
	unsigned char *dtd_base = buff;

	if (!prxcap || !buff)
		return;

	for (i = 0; i < 4; i++) {
		edid_dtd_parsing(prxcap, dtd_base);
		dtd_base += 0x12;
	}
}

static void set_vsdb_dc_cap(struct rx_cap *prxcap)
{
	if (!prxcap)
		return;

	prxcap->dc_y444 = !!(prxcap->ColorDeepSupport & (1 << 3));
	prxcap->dc_30bit = !!(prxcap->ColorDeepSupport & (1 << 4));
	prxcap->dc_36bit = !!(prxcap->ColorDeepSupport & (1 << 5));
	prxcap->dc_48bit = !!(prxcap->ColorDeepSupport & (1 << 6));
}

static void set_vsdb_dc_420_cap(struct rx_cap *prxcap,
				u8 *edid_offset)
{
	if (!prxcap || !edid_offset)
		return;

	prxcap->dc_30bit_420 = !!(edid_offset[6] & (1 << 0));
	prxcap->dc_36bit_420 = !!(edid_offset[6] & (1 << 1));
	prxcap->dc_48bit_420 = !!(edid_offset[6] & (1 << 2));
}

static void _edid_parsingvendspec(struct dv_info *dv,
				  struct hdr10_plus_info *hdr10_plus,
				  struct cuva_info *cuva,
				 u8 *buf)
{
	u8 *dat = buf;
	u8 *cuva_dat = buf;
	u8 pos = 0;
	u32 ieeeoui = 0;
	u8 length = 0;

	if (!dv || !hdr10_plus || !cuva || !buf)
		return;

	length = dat[pos] & 0x1f;
	pos++;

	if (dat[pos] != 1) {
		HDMITX_ERROR("edid: parsing fail %s[%d]\n", __func__,
			__LINE__);
		return;
	}

	pos++;
	ieeeoui = dat[pos++];
	ieeeoui += dat[pos++] << 8;
	ieeeoui += dat[pos++] << 16;
	HDMITX_DEBUG_EDID("Edid_ParsingVendSpec:ieeeoui=0x%x,len=%u\n", ieeeoui, length);

	/* HDR10+ use vsvdb */
	if (ieeeoui == HDR10_PLUS_IEEE_OUI) {
		memset(hdr10_plus, 0, sizeof(struct hdr10_plus_info));
		hdr10_plus->length = length;
		hdr10_plus->ieeeoui = ieeeoui;
		hdr10_plus->application_version = dat[pos] & 0x3;
		pos++;
		return;
	}
	if (ieeeoui == CUVA_IEEEOUI) {
		/* 15, fixed length */
		memcpy(cuva->rawdata, cuva_dat, 15);
		cuva->length = cuva_dat[0] & 0x1f;
		cuva->ieeeoui = cuva_dat[2] |
				(cuva_dat[3] << 8) |
				(cuva_dat[4] << 16);
		cuva->system_start_code = cuva_dat[5];
		cuva->version_code = cuva_dat[6] >> 4;
		cuva->display_max_lum = cuva_dat[7] |
					(cuva_dat[8] << 8) |
					(cuva_dat[9] << 16) |
					(cuva_dat[10] << 24);
		cuva->display_min_lum = cuva_dat[11] | (cuva_dat[12] << 8);
		cuva->rx_mode_sup = (cuva_dat[13] >> 6) & 0x1;
		cuva->monitor_mode_sup = (cuva_dat[13] >> 7) & 0x1;
		return;
	}

	if (ieeeoui == DV_IEEE_OUI) {
		/* it is a Dovi block */
		memset(dv, 0, sizeof(struct dv_info));
		dv->block_flag = CORRECT;
		dv->length = length;
		memcpy(dv->rawdata, dat, dv->length + 1);
		dv->ieeeoui = ieeeoui;
		dv->ver = (dat[pos] >> 5) & 0x7;
		if (dv->ver > 2) {
			dv->block_flag = ERROR_VER;
			return;
		}
		/* Refer to DV 2.9 Page 27 */
		if (dv->ver == 0) {
			if (dv->length == 0x19) {
				dv->sup_yuv422_12bit = dat[pos] & 0x1;
				dv->sup_2160p60hz = (dat[pos] >> 1) & 0x1;
				dv->sup_global_dimming = (dat[pos] >> 2) & 0x1;
				pos++;
				dv->Rx =
					(dat[pos + 1] << 4) | (dat[pos] >> 4);
				dv->Ry =
					(dat[pos + 2] << 4) | (dat[pos] & 0xf);
				pos += 3;
				dv->Gx =
					(dat[pos + 1] << 4) | (dat[pos] >> 4);
				dv->Gy =
					(dat[pos + 2] << 4) | (dat[pos] & 0xf);
				pos += 3;
				dv->Bx =
					(dat[pos + 1] << 4) | (dat[pos] >> 4);
				dv->By =
					(dat[pos + 2] << 4) | (dat[pos] & 0xf);
				pos += 3;
				dv->Wx =
					(dat[pos + 1] << 4) | (dat[pos] >> 4);
				dv->Wy =
					(dat[pos + 2] << 4) | (dat[pos] & 0xf);
				pos += 3;
				dv->tminPQ =
					(dat[pos + 1] << 4) | (dat[pos] >> 4);
				dv->tmaxPQ =
					(dat[pos + 2] << 4) | (dat[pos] & 0xf);
				pos += 3;
				dv->dm_major_ver = dat[pos] >> 4;
				dv->dm_minor_ver = dat[pos] & 0xf;
				pos++;
				HDMITX_DEBUG_EDID("v0 VSVDB: len=%d, sup_2160p60hz=%d\n",
					dv->length, dv->sup_2160p60hz);
			} else {
				dv->block_flag = ERROR_LENGTH;
			}
		}

		if (dv->ver == 1) {
			if (dv->length == 0x0B) {
				/* Refer to DV 2.9 Page 33 */
				dv->dm_version = (dat[pos] >> 2) & 0x7;
				dv->sup_yuv422_12bit = dat[pos] & 0x1;
				dv->sup_2160p60hz = (dat[pos] >> 1) & 0x1;
				pos++;
				dv->sup_global_dimming = dat[pos] & 0x1;
				dv->tmax_lum = dat[pos] >> 1;
				pos++;
				dv->colorimetry = dat[pos] & 0x1;
				dv->tmin_lum = dat[pos] >> 1;
				pos++;
				dv->low_latency = dat[pos] & 0x3;
				dv->Bx = 0x20 | ((dat[pos] >> 5) & 0x7);
				dv->By = 0x08 | ((dat[pos] >> 2) & 0x7);
				pos++;
				dv->Gx = 0x00 | (dat[pos] >> 1);
				dv->Ry = 0x40 | ((dat[pos] & 0x1) |
					((dat[pos + 1] & 0x1) << 1) |
					((dat[pos + 2] & 0x3) << 2));
				pos++;
				dv->Gy = 0x80 | (dat[pos] >> 1);
				pos++;
				dv->Rx = 0xA0 | (dat[pos] >> 3);
				pos++;
				HDMITX_DEBUG_EDID("v1 VSVDB: len=%d, sup_2160p60hz=%d, ll=%d\n",
					dv->length, dv->sup_2160p60hz, dv->low_latency);
			} else if (dv->length == 0x0E) {
				dv->dm_version = (dat[pos] >> 2) & 0x7;
				dv->sup_yuv422_12bit = dat[pos] & 0x1;
				dv->sup_2160p60hz = (dat[pos] >> 1) & 0x1;
				pos++;
				dv->sup_global_dimming = dat[pos] & 0x1;
				dv->tmax_lum = dat[pos] >> 1;
				pos++;
				dv->colorimetry = dat[pos] & 0x1;
				dv->tmin_lum = dat[pos] >> 1;
				/* byte8 is reserved as 0 */
				pos += 2;
				dv->Rx = dat[pos++];
				dv->Ry = dat[pos++];
				dv->Gx = dat[pos++];
				dv->Gy = dat[pos++];
				dv->Bx = dat[pos++];
				dv->By = dat[pos++];
				HDMITX_DEBUG_EDID("v1 VSVDB: len=%d, sup_2160p60hz=%d\n",
					dv->length, dv->sup_2160p60hz);
			} else {
				dv->block_flag = ERROR_LENGTH;
			}
		}
		if (dv->ver == 2) {
			/*
			 * v2 VSVDB length could be greater than 0xB
			 * and should not be treated as unrecognized
			 * block. Instead, we should parse it as a regular
			 * v2 VSVDB using just the remaining 11 bytes here
			 */
			if (dv->length >= 0x0B) {
				/* default */
				dv->sup_2160p60hz = 0x1;
				dv->dm_version = (dat[pos] >> 2) & 0x7;
				dv->sup_yuv422_12bit = dat[pos] & 0x1;
				dv->sup_backlight_control = (dat[pos] >> 1) & 0x1;
				pos++;
				dv->sup_global_dimming = (dat[pos] >> 2) & 0x1;
				dv->backlt_min_luma = dat[pos] & 0x3;
				dv->tminPQ = dat[pos] >> 3;
				pos++;
				dv->Interface = dat[pos] & 0x3;
				dv->parity = (dat[pos] >> 2) & 0x1;
				/* if parity = 0, then not support > 60hz nor 8k */
				dv->sup_1080p120hz = dv->parity;
				dv->tmaxPQ = dat[pos] >> 3;
				pos++;
				dv->sup_10b_12b_444 = ((dat[pos] & 0x1) << 1) |
					(dat[pos + 1] & 0x1);
				dv->Gx = 0x00 | (dat[pos] >> 1);
				pos++;
				dv->Gy = 0x80 | (dat[pos] >> 1);
				pos++;
				dv->Rx = 0xA0 | (dat[pos] >> 3);
				dv->Bx = 0x20 | (dat[pos] & 0x7);
				pos++;
				dv->Ry = 0x40  | (dat[pos] >> 3);
				dv->By = 0x08  | (dat[pos] & 0x7);
				pos++;
				HDMITX_DEBUG_EDID("v2 VSVDB: len=%d, 2160p60hz=%d, Interface=%d\n",
					dv->length, dv->sup_2160p60hz, dv->Interface);
			} else {
				dv->block_flag = ERROR_LENGTH;
			}
		}

		if (pos > (dv->length + 1))
			HDMITX_DEBUG_EDID("hdmitx: edid: maybe invalid dv%d data\n", dv->ver);
		return;
	}
	/* future: other new VSVDB add here: */
}

static void edid_parsingvendspec(struct rx_cap *prxcap, u8 *buf)
{
	struct dv_info *dv;
	struct dv_info *dv2;
	struct hdr10_plus_info *hdr10_plus;
	struct hdr10_plus_info *hdr10_plus2;
	struct cuva_info *cuva;
	struct cuva_info *cuva2;
	u8 pos = 0;
	u32 ieeeoui = 0;

	if (!prxcap || !buf)
		return;

	dv = &prxcap->dv_info;
	dv2 = &prxcap->dv_info2;
	hdr10_plus = &prxcap->hdr_info.hdr10plus_info;
	hdr10_plus2 = &prxcap->hdr_info2.hdr10plus_info;
	cuva = &prxcap->hdr_info.cuva_info;
	cuva2 = &prxcap->hdr_info2.cuva_info;

	pos++;

	if (buf[pos] != 1) {
		HDMITX_ERROR("edid: parsing fail %s[%d]\n", __func__, __LINE__);
		return;
	}

	pos++;
	ieeeoui = buf[pos++];
	ieeeoui += buf[pos++] << 8;
	ieeeoui += buf[pos++] << 16;

	_edid_parsingvendspec(dv, hdr10_plus, cuva, buf);
	_edid_parsingvendspec(dv2, hdr10_plus2, cuva2, buf);
}

/* ----------------------------------------------------------- */
static int edid_parsingy420vdb(struct rx_cap *prxcap, u8 *buf)
{
	u8 tag = 0, ext_tag = 0, data_end = 0;
	u32 pos = 0;

	if (!prxcap || !buf)
		return -1;

	tag = (buf[pos] >> 5) & 0x7;
	data_end = (buf[pos] & 0x1f) + 1;
	pos++;
	ext_tag = buf[pos];

	if (tag != 0x7 || ext_tag != 0xe)
		goto INVALID_Y420VDB;

	pos++;
	while (pos < data_end) {
		if (prxcap->VIC_count < VIC_MAX_NUM) {
			if (hdmitx_mode_validate_y420_vic(buf[pos])) {
				store_cea_idx(prxcap, buf[pos]);
				store_y420_idx(prxcap, buf[pos]);
			}
		}
		pos++;
	}

	return 0;

INVALID_Y420VDB:
	HDMITX_ERROR("[%s] it's not a valid y420vdb!\n", __func__);
	return -1;
}

static int _edid_parsedrmsb(struct hdr_info *info, u8 *buf)
{
	u8 tag = 0, ext_tag = 0, data_end = 0;
	u32 pos = 0;

	if (!info || !buf)
		return -1;

	tag = (buf[pos] >> 5) & 0x7;
	data_end = (buf[pos] & 0x1f);
	memset(info->rawdata, 0, 7);
	memcpy(info->rawdata, buf, data_end + 1);
	pos++;
	ext_tag = buf[pos];
	if (tag != HDMI_EDID_BLOCK_TYPE_EXTENDED_TAG ||
	    ext_tag != EXTENSION_DRM_STATIC_TAG)
		goto INVALID_DRM_STATIC;
	pos++;
	info->hdr_support = buf[pos];
	pos++;
	info->static_metadata_type1 = buf[pos] & 0x1;
	pos++;
	if (data_end == 3)
		return 0;
	if (data_end == 4) {
		info->lumi_max = buf[pos];
		return 0;
	}
	if (data_end == 5) {
		info->lumi_max = buf[pos];
		info->lumi_avg = buf[pos + 1];
		return 0;
	}
	if (data_end == 6) {
		info->lumi_max = buf[pos];
		info->lumi_avg = buf[pos + 1];
		info->lumi_min = buf[pos + 2];
		return 0;
	}
	return 0;
INVALID_DRM_STATIC:
	HDMITX_ERROR("[%s] it's not a valid DRM STATIC BLOCK\n", __func__);
	return -1;
}

static int edid_parsedrmsb(struct rx_cap *prxcap, u8 *buf)
{
	struct hdr_info *hdr;
	struct hdr_info *hdr2;

	if (!prxcap || !buf)
		return -1;

	hdr = &prxcap->hdr_info;
	hdr2 = &prxcap->hdr_info2;
	_edid_parsedrmsb(hdr, buf);
	_edid_parsedrmsb(hdr2, buf);
	return 0;
}

static int _edid_parsedrmdb(struct hdr_info *info, u8 *buf)
{
	u8 tag = 0, ext_tag = 0, data_end = 0;
	u32 pos = 0;
	u32 type;
	u32 type_length;
	u32 i;
	u32 num;

	if (!info || !buf)
		return -1;

	tag = (buf[pos] >> 5) & 0x7;
	data_end = (buf[pos] & 0x1f);
	pos++;
	ext_tag = buf[pos];
	if (tag != HDMI_EDID_BLOCK_TYPE_EXTENDED_TAG ||
	    ext_tag != EXTENSION_DRM_DYNAMIC_TAG)
		goto INVALID_DRM_DYNAMIC;
	pos++;
	data_end--;

	while (data_end) {
		type_length = buf[pos];
		pos++;
		type = (buf[pos + 1] << 8) | buf[pos];
		pos += 2;
		switch (type) {
		case TS_103_433_SPEC_TYPE:
			num = 1;
			break;
		case ITU_T_H265_SPEC_TYPE:
			num = 2;
			break;
		case TYPE_4_HDR_METADATA_TYPE:
			num = 3;
			break;
		case TYPE_1_HDR_METADATA_TYPE:
		default:
			num = 0;
			break;
		}
		info->dynamic_info[num].of_len = type_length;
		info->dynamic_info[num].type = type;
		info->dynamic_info[num].support_flags = buf[pos];
		pos++;
		/* some type maybe no optional_fields */
		if (type_length >= 3) {
			for (i = 0; i < type_length - 3; i++) {
				info->dynamic_info[num].optional_fields[i] =
				buf[pos];
				pos++;
			}
		}
		if (data_end >= (type_length + 1))
			data_end = data_end - (type_length + 1);
		else
			data_end = 0;
	}

	return 0;
INVALID_DRM_DYNAMIC:
	HDMITX_ERROR("[%s] it's not a valid DRM DYNAMIC BLOCK\n", __func__);
	return -1;
}

static int edid_parsedrmdb(struct rx_cap *prxcap, u8 *buf)
{
	struct hdr_info *hdr;
	struct hdr_info *hdr2;

	if (!prxcap || !buf)
		return -1;

	hdr = &prxcap->hdr_info;
	hdr2 = &prxcap->hdr_info2;
	_edid_parsedrmdb(hdr, buf);
	_edid_parsedrmdb(hdr2, buf);
	return 0;
}

static int edid_parsingvfpdb(struct rx_cap *prxcap, u8 *buf)
{
	u32 len;
	enum hdmi_vic svr = HDMI_0_UNKNOWN;

	if (!prxcap || !buf)
		return 0;

	len = buf[0] & 0x1f;
	if (buf[1] != EXTENSION_VFPDB_TAG)
		return 0;
	if (len < 2)
		return 0;

	svr = buf[2];
	if ((svr >= 1 && svr <= 127) ||
	    (svr >= 193 && svr <= 253)) {
		prxcap->flag_vfpdb = 1;
		prxcap->preferred_mode = svr;
		HDMITX_DEBUG("preferred mode 0 srv %d\n", prxcap->preferred_mode);
		return 1;
	}
	if (svr >= 129 && svr <= 144) {
		prxcap->flag_vfpdb = 1;
		prxcap->preferred_mode = prxcap->dtd[svr - 129].vic;
		HDMITX_DEBUG("preferred mode 0 dtd %d\n", prxcap->preferred_mode);
		return 1;
	}
	return 0;
}

/* ----------------------------------------------------------- */
static int edid_parsingy420cmdb(struct rx_cap *prxcap, u8 *buf)
{
	u8 tag = 0, ext_tag = 0, length = 0, data_end = 0;
	u32 pos = 0, i = 0;

	if (!prxcap || !buf)
		return -1;

	tag = (buf[pos] >> 5) & 0x7;
	length = buf[pos] & 0x1f;
	data_end = length + 1;
	pos++;
	ext_tag = buf[pos];

	if (tag != 0x7 || ext_tag != 0xf)
		goto INVALID_Y420CMDB;

	if (length == 1) {
		prxcap->y420_all_vic = 1;
		return 0;
	}

	prxcap->bitmap_length = 0;
	prxcap->bitmap_valid = 0;
	memset(prxcap->y420cmdb_bitmap, 0x00, Y420CMDB_MAX);

	pos++;
	if (pos < data_end) {
		prxcap->bitmap_length = data_end - pos;
		prxcap->bitmap_valid = 1;
	}
	while (pos < data_end) {
		if (i < Y420CMDB_MAX)
			prxcap->y420cmdb_bitmap[i] = buf[pos];
		pos++;
		i++;
	}

	return 0;

INVALID_Y420CMDB:
	HDMITX_ERROR("[%s] it's not a valid y420cmdb!\n", __func__);
	return -1;
}

static void edid_parsingdolbyvsadb(struct rx_cap *prxcap, unsigned char *buf)
{
	unsigned char length = 0;
	unsigned char pos = 0;
	unsigned int ieeeoui;
	struct dolby_vsadb_cap *cap;

	if (!prxcap || !buf)
		return;

	cap = &prxcap->dolby_vsadb_cap;
	memset(cap->rawdata, 0, sizeof(cap->rawdata));
	/* fixed 7 bytes */
	memcpy(cap->rawdata, buf, 7);

	pos = 0;
	length = buf[pos] & 0x1f;
	if (length != 0x06)
		HDMITX_DEBUG("%s[%d]: the length is %d, should be 6 bytes\n",
			__func__, __LINE__, length);

	cap->length = length;
	pos += 2;
	ieeeoui = buf[pos] + (buf[pos + 1] << 8) + (buf[pos + 2] << 16);
	if (ieeeoui != DOVI_IEEEOUI)
		HDMITX_DEBUG("%s[%d]: the ieeeoui is 0x%x, should be 0x%x\n",
			__func__, __LINE__, ieeeoui, DOVI_IEEEOUI);
	cap->ieeeoui = ieeeoui;

	pos += 3;
	cap->dolby_vsadb_ver = buf[pos] & 0x7;
	if (cap->dolby_vsadb_ver)
		HDMITX_DEBUG("%s[%d]: the version is 0x%x, should be 0x0\n",
			__func__, __LINE__, cap->dolby_vsadb_ver);

	cap->spk_center = (buf[pos] >> 4) & 1;
	cap->spk_surround = (buf[pos] >> 5) & 1;
	cap->spk_height = (buf[pos] >> 6) & 1;
	cap->headphone_only = (buf[pos] >> 7) & 1;

	pos++;
	cap->mat_48k_pcm_only = (buf[pos] >> 0) & 1;
}

static bool edid_y420cmdb_fill_all_vic(struct rx_cap *rxcap)
{
	u32 count;
	u32 a, b;

	if (!rxcap)
		return false;

	count = rxcap->SVD_VIC_count;

	if (rxcap->y420_all_vic != 1)
		return false;

	a = count / 8;
	a = (a >= Y420CMDB_MAX) ? Y420CMDB_MAX : a;
	b = count % 8;

	if (a > 0)
		memset(&rxcap->y420cmdb_bitmap[0], 0xff, a);

	if (b != 0 && a < Y420CMDB_MAX)
		rxcap->y420cmdb_bitmap[a] = (1 << b) - 1;

	rxcap->bitmap_length = (b == 0) ? a : (a + 1);
	rxcap->bitmap_valid = (rxcap->bitmap_length != 0) ? 1 : 0;

	return true;
}

static bool edid_y420cmdb_postprocess(struct rx_cap *rxcap)
{
	u32 i = 0, j = 0, valid = 0;
	u8 *p = NULL;
	enum hdmi_vic vic;

	if (!rxcap)
		return false;

	if (rxcap->y420_all_vic == 1)
		edid_y420cmdb_fill_all_vic(rxcap);

	if (rxcap->bitmap_valid == 0)
		goto PROCESS_END;

	for (i = 0; i < rxcap->bitmap_length; i++) {
		p = &rxcap->y420cmdb_bitmap[i];
		for (j = 0; j < 8; j++) {
			valid = ((*p >> j) & 0x1);
			vic = rxcap->SVD_VIC[i * 8 + j];
			if (valid != 0 &&
			    hdmitx_mode_validate_y420_vic(vic)) {
				store_y420_idx(rxcap, vic);
			}
		}
	}
	return true;
PROCESS_END:
	return false;
}

static void edid_y420cmdb_reset(struct rx_cap *prxcap)
{
	if (!prxcap)
		return;

	prxcap->bitmap_valid = 0;
	prxcap->bitmap_length = 0;
	prxcap->y420_all_vic = 0;
	memset(prxcap->y420cmdb_bitmap, 0x00, Y420CMDB_MAX);
}

/* ----------------------------------------------------------- */
static void hdmitx_3d_update(struct rx_cap *prxcap)
{
	int j = 0;

	if (!prxcap)
		return;

	for (j = 0; j < 16; j++) {
		if ((prxcap->threeD_MASK_15_0 >> j) & 0x1) {
			/* frame packing */
			if (prxcap->threeD_Structure_ALL_15_0
				& (1 << 0))
				prxcap->support_3d_format[prxcap->VIC[j]]
				.frame_packing = 1;
			/* top and bottom */
			if (prxcap->threeD_Structure_ALL_15_0
				& (1 << 6))
				prxcap->support_3d_format[prxcap->VIC[j]]
				.top_and_bottom = 1;
			/* top and bottom */
			if (prxcap->threeD_Structure_ALL_15_0
				& (1 << 8))
				prxcap->support_3d_format[prxcap->VIC[j]]
				.side_by_side = 1;
		}
	}
}

/* parse Sink 3D information */
static bool hdmitx_edid_3d_parse(struct rx_cap *prxcap, u8 *dat,
				u32 size)
{
	int j = 0;
	u32 base = 0;
	u32 pos = base + 1;
	u32 index = 0;

	if (!prxcap || !dat)
		return false;

	if (dat[base] & (1 << 7))
		pos += 2;
	if (dat[base] & (1 << 6))
		pos += 2;
	if (dat[base] & (1 << 5)) {
		prxcap->threeD_present = dat[pos] >> 7;
		prxcap->threeD_Multi_present = (dat[pos] >> 5) & 0x3;
		pos += 1;
		prxcap->hdmi_vic_LEN = dat[pos] >> 5;
		prxcap->HDMI_3D_LEN = dat[pos] & 0x1f;
		pos += prxcap->hdmi_vic_LEN + 1;

		if (prxcap->threeD_Multi_present == 0x01) {
			prxcap->threeD_Structure_ALL_15_0 =
				(dat[pos] << 8) + dat[pos + 1];
			prxcap->threeD_MASK_15_0 = 0;
			pos += 2;
		}
		if (prxcap->threeD_Multi_present == 0x02) {
			prxcap->threeD_Structure_ALL_15_0 =
				(dat[pos] << 8) + dat[pos + 1];
			pos += 2;
			prxcap->threeD_MASK_15_0 =
			(dat[pos] << 8) + dat[pos + 1];
			pos += 2;
		}
	}
	while (pos < size) {
		if ((dat[pos] & 0xf) < 0x8) {
			/* frame packing */
			if ((dat[pos] & 0xf) == T3D_FRAME_PACKING)
				prxcap->support_3d_format[prxcap->VIC[((dat[pos]
					& 0xf0) >> 4)]].frame_packing = 1;
			/* top and bottom */
			if ((dat[pos] & 0xf) == T3D_TAB)
				prxcap->support_3d_format[prxcap->VIC[((dat[pos]
					& 0xf0) >> 4)]].top_and_bottom = 1;
			pos += 1;
		} else {
			/* SidebySide */
			if ((dat[pos] & 0xf) == T3D_SBS_HALF &&
			    (dat[pos + 1] >> 4) < 0xb) {
				index = (dat[pos] & 0xf0) >> 4;
				prxcap->support_3d_format[prxcap->VIC[index]]
				.side_by_side = 1;
			}
			pos += 2;
		}
	}
	if (prxcap->threeD_MASK_15_0 == 0) {
		for (j = 0; (j < 16) && (j < prxcap->VIC_count); j++) {
			prxcap->support_3d_format[prxcap->VIC[j]]
			.frame_packing = 1;
			prxcap->support_3d_format[prxcap->VIC[j]]
			.top_and_bottom = 1;
			prxcap->support_3d_format[prxcap->VIC[j]]
			.side_by_side = 1;
		}
	} else {
		hdmitx_3d_update(prxcap);
	}
	return true;
}

/* parse Sink 4k2k information */
static void hdmitx_edid_4k2k_parse(struct rx_cap *prxcap, u8 *dat,
				   u32 size)
{
	if (!prxcap || !dat)
		return;

	if (size > 4 || size == 0) {
		HDMITX_DEBUG("4k2k in edid out of range, SIZE = %d\n", size);
		return;
	}
	while (size--) {
		if (*dat == 1)
			store_cea_idx(prxcap, HDMI_95_3840x2160p30_16x9);
		else if (*dat == 2)
			store_cea_idx(prxcap, HDMI_94_3840x2160p25_16x9);
		else if (*dat == 3)
			store_cea_idx(prxcap, HDMI_93_3840x2160p24_16x9);
		else if (*dat == 4)
			store_cea_idx(prxcap, HDMI_98_4096x2160p24_256x135);
		dat++;
	}
}

static void get_latency(struct rx_cap *prxcap, u8 *val)
{
	if (!prxcap || !val)
		return;

	if (val[0] == 0)
		prxcap->vLatency = LATENCY_INVALID_UNKNOWN;
	else if (val[0] == 0xFF)
		prxcap->vLatency = LATENCY_NOT_SUPPORT;
	else
		prxcap->vLatency = (val[0] - 1) * 2;

	if (val[1] == 0)
		prxcap->aLatency = LATENCY_INVALID_UNKNOWN;
	else if (val[1] == 0xFF)
		prxcap->aLatency = LATENCY_NOT_SUPPORT;
	else
		prxcap->aLatency = (val[1] - 1) * 2;
}

static void get_ilatency(struct rx_cap *prxcap, u8 *val)
{
	if (!prxcap || !val)
		return;

	if (val[0] == 0)
		prxcap->i_vLatency = LATENCY_INVALID_UNKNOWN;
	else if (val[0] == 0xFF)
		prxcap->i_vLatency = LATENCY_NOT_SUPPORT;
	else
		prxcap->i_vLatency = val[0] * 2 - 1;

	if (val[1] == 0)
		prxcap->i_aLatency = LATENCY_INVALID_UNKNOWN;
	else if (val[1] == 0xFF)
		prxcap->i_aLatency = LATENCY_NOT_SUPPORT;
	else
		prxcap->i_aLatency = val[1] * 2 - 1;
}

static void hdmitx_edid_parse_hdmi14(struct rx_cap *prxcap,
	u8 *block_buf, u8 count)
{
	int idx = 0, tmp = 0;

	if (!prxcap || !block_buf)
		return;

	prxcap->ieeeoui = HDMI_IEEE_OUI;

	prxcap->ColorDeepSupport = (count > 5) ? block_buf[5] : 0;
	set_vsdb_dc_cap(prxcap);
	prxcap->Max_TMDS_Clock1 =
		(count > 6) ? block_buf[6] : DEFAULT_MAX_TMDS_CLK;
	if (count > 7) {
		tmp = block_buf[7];
		idx = 8;
		if (tmp & (1 << 6)) {
			u8 val[2];

			val[0] = block_buf[idx];
			val[1] = block_buf[idx + 1];
			get_latency(prxcap, val);
			idx += 2;
			val[0] = block_buf[idx];
			val[1] = block_buf[idx + 1];
			get_ilatency(prxcap, val);
			idx += 2;
		} else if (tmp & (1 << 7)) {
			unsigned char val[2];

			val[0] = block_buf[idx];
			val[1] = block_buf[idx + 1];
			get_latency(prxcap, val);
			idx += 2;
		}
		prxcap->cnc0 = (tmp >> 0) & 1;
		prxcap->cnc1 = (tmp >> 1) & 1;
		prxcap->cnc2 = (tmp >> 2) & 1;
		prxcap->cnc3 = (tmp >> 3) & 1;
		if (tmp & (1 << 5)) {
			idx += 1;
			/* valid 4k */
			if (block_buf[idx] & 0xe0) {
				hdmitx_edid_4k2k_parse(prxcap,
						       &block_buf[idx + 1],
				block_buf[idx] >> 5);
			}
			/* valid 3D */
			if (block_buf[idx - 1] & 0xe0) {
				hdmitx_edid_3d_parse(prxcap, &block_buf[7],
				count - 7);
			}
		}
	}
}

static void hdmitx_edid_parse_ifdb(struct rx_cap *prxcap, u8 *blockbuf)
{
	u8 payload_len;
	u8 len;
	u8 sum_len = 0;

	if (!prxcap || !blockbuf)
		return;

	payload_len = blockbuf[0] & 0x1f;
	/* no additional bytes after extended tag code */
	if (payload_len <= 1)
		return;

	/* begin with an InfoFrame Processing Descriptor */
	if ((blockbuf[2] & 0x1f) != 0)
		HDMITX_ERROR("ERR: IFDB not begin with InfoFrame Processing Descriptor\n");
	/* Extended Tag Code len */
	sum_len = 1;

	len = (blockbuf[2] >> 5) & 0x7;
	sum_len += (len + 2);
	if (payload_len < sum_len) {
		HDMITX_ERROR("ERR: IFDB length abnormal: %d exceed playload len %d\n",
			sum_len, payload_len);
		return;
	}

	prxcap->additional_vsif_num = blockbuf[3];
	if (payload_len == sum_len)
		return;

	while (sum_len < payload_len) {
		if ((blockbuf[sum_len + 1] & 0x1f) == 1) {
			/* Short Vendor-Specific InfoFrame Descriptor */
			/* HDMITX_INFO(EDID "InfoFrame Type Code: 0x1, len: %d, IEEE: %x\n", */
				/* len, blockbuf[sum_len + 4] << 16 | */
				/* blockbuf[sum_len + 3] << 8 | blockbuf[sum_len + 2]); */
			/* number of additional bytes following the 3-byte OUI */
			len = (blockbuf[sum_len + 1] >> 5) & 0x7;
			sum_len += (len + 1 + 3);
		} else {
			/* Short InfoFrame Descriptor */
			/* HDMITX_INFO(EDID "InfoFrame Type Code: %x, len: %d\n", */
				/* blockbuf[sum_len + 1] & 0x1f, len); */
			len = (blockbuf[sum_len + 1] >> 5) & 0x7;
			sum_len += (len + 1);
		}
	}
}

static void hdmitx_edid_parse_hfscdb(struct rx_cap *prxcap,
	u8 *blockbuf, u8 count)
{
	if (!prxcap || !blockbuf)
		return;

	prxcap->hf_ieeeoui = HDMI_FORUM_IEEE_OUI;
	prxcap->Max_TMDS_Clock2 = blockbuf[4];
	prxcap->scdc_present = !!(blockbuf[5] & (1 << 7));
	prxcap->scdc_rr_capable = !!(blockbuf[5] & (1 << 6));
	prxcap->lte_340mcsc_scramble = !!(blockbuf[5] & (1 << 3));
	prxcap->max_frl_rate = (blockbuf[6] & 0xf0) >> 4;
	set_vsdb_dc_420_cap(prxcap, &blockbuf[0]);

	if (count < 8)
		return;
	prxcap->allm = !!(blockbuf[7] & (1 << 1));
	prxcap->fva = !!(blockbuf[7] & (1 << 2));
	prxcap->neg_mvrr = !!(blockbuf[7] & (1 << 3));
	prxcap->mdelta = !!(blockbuf[7] & (1 << 5));
	prxcap->qms = !!(blockbuf[7] & (1 << 6));
	prxcap->fapa_end_extended = !!(blockbuf[7] & (1 << 7));

	if (count < 9)
		return;
	/*
	 * HDMI_Spec_V2.1b. Chapter 6.5.1.4.5
	 * Values of 49~63 are reserved.
	 * Source shall interpret non-zero values higher than 48 as a value of 48
	 */
	/*
	 * GCTS 2.1j for HDMI 2.1 Sources r8.docx Table 4-145
	 * BVRR50-60:Bad VRRMIN; VRR disabled.
	 * The HDMI_Spec_V2.1b standard is used here
	 */
	prxcap->vrr_min = (blockbuf[8] & 0x3f);
	if (prxcap->vrr_min > 48) {
		HDMITX_INFO("edid: vrr_min is reserved value %d\n", prxcap->vrr_min);
		prxcap->vrr_min = 48;
	}

	if (count < 10)
		return;
	prxcap->vrr_max = (((blockbuf[8] & 0xc0) >> 6) << 8) +
				blockbuf[9];
	/*
	 * HDMI_Spec_V2.1b. Chapter 6.5.1.4.5
	 * Values of 1~99 are reserved.
	 * Source shall interpret non-zero values less than 100 as a value of 100
	 */
	/*
	 * GCTS 2.1j for HDMI 2.1 Sources r8.docx Table 4-145
	 * BVRR48-85:Bad VRRMAX -ignored. Range=48-BRR.
	 * The HDMI_Spec_V2.1b standard is used here
	 */
	if (prxcap->vrr_max > 0 && prxcap->vrr_max < 100) {
		HDMITX_INFO("edid: vrr_max is reserved value %d\n", prxcap->vrr_max);
		prxcap->vrr_max = 100;
	}
	prxcap->fapa_start_loc = !!(blockbuf[7] & (1 << 0));

	if (count < 11)
		return;
	prxcap->dsc_10bpc = !!(blockbuf[10] & (1 << 0));
	prxcap->dsc_12bpc = !!(blockbuf[10] & (1 << 1));
	prxcap->dsc_16bpc = !!(blockbuf[10] & (1 << 2));
	prxcap->dsc_all_bpp = !!(blockbuf[10] & (1 << 3));
	prxcap->qms_tfr_min = !!(blockbuf[10] & (1 << 4));
	prxcap->qms_tfr_max = !!(blockbuf[10] & (1 << 5));
	prxcap->dsc_native_420 = !!(blockbuf[10] & (1 << 6));
	prxcap->dsc_1p2 = !!(blockbuf[10] & (1 << 7));
	/*
	 * dsc_1p2 shall be cleared (=0) for devices that
	 * do not support FRL (i.e. Max_FRL_Rate=0).
	 */
	if (prxcap->max_frl_rate == 0)
		prxcap->dsc_1p2 = 0;
	if (prxcap->dsc_1p2) {
		if (count < 13) {
			HDMITX_INFO("error: dsc_1p2 support, but dsc not complete\n");
			prxcap->dsc_1p2 = 0;
			return;
		}
		/*
		 * 3: up to 4 slices and up to (340 MHz/K SliceAdjust)
		 * pixel clock per slice
		 * 4: up to 8 slices and up to (340 MHz/K SliceAdjust)
		 * pixel clock per slice
		 */
		prxcap->dsc_max_slices = blockbuf[11] & 0xf;
		/*
		 * This is value shall be the same or lower than
		 * the physical maximum rate specified by the
		 * Max_FRL_Rate field.
		 */
		prxcap->dsc_max_frl_rate = (blockbuf[11] >> 4) & 0xf;
		/*
		 * The number of bytes is computed as:
		 * 1024 x (1+DSC_ TotalChunkKBytes)
		 */
		prxcap->dsc_total_chunk_bytes = blockbuf[12] & 0x3f;
	}
}

static inline unsigned short get_2_bytes(u8 *addr)
{
	if (!addr)
		return 0;
	return addr[0] | (addr[1] << 8);
}

static void _edid_parse_sbtmdb(struct sbtm_info *info, u8 *blockbuf, u8 len)
{
	if (!info  || !blockbuf || !len)
		return;
	if (len < 2)
		return;
	/* length should be 2, 3, 5, 7, ... or 29 */
	if (!(len == 2 || (len <= 29 && ((len % 2) == 1))))
		HDMITX_INFO("%s[%d] len is %d\n", __func__, __LINE__, len);

	blockbuf++;
	len--;
	if (blockbuf[0])
		info->sbtm_support = 1;
	if (!info->sbtm_support)
		return;
	info->max_sbtm_ver = GET_BITS_FILED(blockbuf[0], 0, 4);
	info->grdm_support = GET_BITS_FILED(blockbuf[0], 5, 2);
	info->drdm_ind = GET_BITS_FILED(blockbuf[0], 7, 1);
	if (info->drdm_ind == 0 || len < 2)
		return;
	info->hgig_cat_drdm_sel = GET_BITS_FILED(blockbuf[1], 0, 3);
	info->use_hgig_drdm = GET_BITS_FILED(blockbuf[1], 4, 1);
	info->maxrgb = GET_BITS_FILED(blockbuf[1], 5, 1);
	info->gamut = GET_BITS_FILED(blockbuf[1], 6, 2);

	blockbuf += 2;
	len -= 2;

	if (info->drdm_ind && !info->gamut && len >= 16) {
		info->red_x = get_2_bytes(&blockbuf[0]);
		info->red_y = get_2_bytes(&blockbuf[2]);
		info->green_x = get_2_bytes(&blockbuf[4]);
		info->green_y = get_2_bytes(&blockbuf[6]);
		info->blue_x = get_2_bytes(&blockbuf[8]);
		info->blue_y = get_2_bytes(&blockbuf[10]);
		info->white_x = get_2_bytes(&blockbuf[12]);
		info->white_y = get_2_bytes(&blockbuf[14]);
		len -= 16;
		blockbuf += 16;
	}
	if (info->drdm_ind && !info->use_hgig_drdm && len >= 2) {
		info->min_bright_10 = blockbuf[0];
		info->peak_bright_100 = blockbuf[1];
		len -= 2;
		blockbuf += 2;
		if (len >= 2) {
			info->p0_exp = GET_BITS_FILED(blockbuf[0], 0, 2);
			info->p0_mant = GET_BITS_FILED(blockbuf[0], 2, 6);
			info->peak_bright_p0 = blockbuf[1];
			len -= 2;
			blockbuf += 2;
		}
		if (len >= 2) {
			info->p1_exp = GET_BITS_FILED(blockbuf[0], 0, 2);
			info->p1_mant = GET_BITS_FILED(blockbuf[0], 2, 6);
			info->peak_bright_p1 = blockbuf[1];
			len -= 2;
			blockbuf += 2;
		}
		if (len >= 2) {
			info->p2_exp = GET_BITS_FILED(blockbuf[0], 0, 2);
			info->p2_mant = GET_BITS_FILED(blockbuf[0], 2, 6);
			info->peak_bright_p2 = blockbuf[1];
			len -= 2;
			blockbuf += 2;
		}
		if (len >= 2) {
			info->p3_exp = GET_BITS_FILED(blockbuf[0], 0, 2);
			info->p3_mant = GET_BITS_FILED(blockbuf[0], 2, 6);
			info->peak_bright_p3 = blockbuf[1];
			/* end parsing */
		}
	}
}

static int edid_parse_sbtmdb(struct rx_cap *prxcap, u8 *buf, u8 len)
{
	struct sbtm_info *sbtm;
	struct sbtm_info *sbtm2;

	if (!prxcap || !buf)
		return -1;

	sbtm = &prxcap->hdr_info.sbtm_info;
	sbtm2 = &prxcap->hdr_info2.sbtm_info;
	_edid_parse_sbtmdb(sbtm, buf, len);
	_edid_parse_sbtmdb(sbtm2, buf, len);
	return 0;
}

/* refer to CEA-861-G 7.5.1 video data block */
static void _store_vics(struct rx_cap *prxcap, u8 vic_dat)
{
	u8 vic_bit6_0 = vic_dat & (~0x80);
	u8 vic_bit7 = !!(vic_dat & 0x80);

	if (!prxcap)
		return;

	if (vic_bit6_0 >= 1 && vic_bit6_0 <= 64) {
		prxcap->SVD_VIC[prxcap->SVD_VIC_count] = vic_bit6_0;
		prxcap->SVD_VIC_count++;
		/* don't support 640x480p60 */
		if (vic_bit6_0 > 1)
			store_cea_idx(prxcap, vic_bit6_0);
		if (vic_bit7) {
			if (prxcap->native_vic && !prxcap->native_vic2)
				prxcap->native_vic2 = vic_bit6_0;
			if (!prxcap->native_vic)
				prxcap->native_vic = vic_bit6_0;
		}
	} else {
		prxcap->SVD_VIC[prxcap->SVD_VIC_count] = vic_dat;
		prxcap->SVD_VIC_count++;
		store_cea_idx(prxcap, vic_dat);
	}
}

static int hdmitx_edid_audio_block_parse(struct rx_cap *prxcap, u8 *block_buf)
{
	u8 offset, end;
	u8 count;
	u8 tag;
	int i, tmp, idx;

	if (!prxcap || !block_buf)
		return -1;

	/*
	 * CEA description
	 * When the descriptor offset is greater than 127,
	 * the CTA block needs to parse 127 bytes of valid data
	 */
	end = (block_buf[2] > 0x7f) ? 0x7f : (block_buf[2] & 0x7f);

	/* this loop should be parsing when revision number is larger than 2 */
	for (offset = 4 ; offset < end ; ) {
		tag = block_buf[offset] >> 5;
		count = block_buf[offset] & 0x1f;
		/* The maximum offset address range of cta data blocks is 4~126 */
		if (offset + count > 126)
			break;

		switch (tag) {
		case HDMI_EDID_BLOCK_TYPE_AUDIO:
			tmp = count / 3;
			idx = prxcap->AUD_count;
			prxcap->AUD_count += tmp;
			offset++;
			for (i = 0; i < tmp; i++) {
				prxcap->RxAudioCap[idx + i].audio_format_code =
					(block_buf[offset + i * 3] >> 3) & 0xf;
				prxcap->RxAudioCap[idx + i].channel_num_max =
					block_buf[offset + i * 3] & 0x7;
				prxcap->RxAudioCap[idx + i].freq_cc =
					block_buf[offset + i * 3 + 1] & 0x7f;
				prxcap->RxAudioCap[idx + i].cc3 =
					block_buf[offset + i * 3 + 2];
			}
			offset += count;
			break;
		default:
			offset++;
			offset += count;
			break;
		}
	}

	return 0;
}

int hdmitx_audio_parse(struct rx_cap *prxcap, u8 *block_buf)
{
	int i;
	unsigned char cta_block_count;
	unsigned char edid_check = 0;

	edid_check = prxcap->edid_check;
	if (hdmitx_edid_check_data_valid(edid_check, block_buf) == false)
		return 0;

	cta_block_count = hdmitx_edid_get_cta_block_count(block_buf);
	for (i = 1; i <= cta_block_count; i++) {
		if (block_buf[i * 0x80] == 0x02 || (edid_check & 0x01 &&
			block_buf[i * 0x80] != 0x70))
			hdmitx_edid_audio_block_parse(prxcap, &block_buf[i * 0x80]);
	}
	/*
	 * CEA-861F 7.5.2  If only Basic Audio is supported,
	 * no Short Audio Descriptors are necessary.
	 */
	if (!prxcap->AUD_count)
		hdmitx_edid_set_default_aud(prxcap);
	edid_check_pcm_declare(prxcap);

	return 0;
}

static int hdmitx_edid_cta_block_parse(struct rx_cap *prxcap, u8 *block_buf)
{
	u8 offset, end;
	u8 count;
	u8 tag;
	int i;
	u8 *vfpdb_offset = NULL;

	if (!prxcap || !block_buf)
		return -1;

	/*
	 * CEA description
	 * When the descriptor offset is greater than 127,
	 * the CTA block needs to parse 127 bytes of valid data
	 */
	end = (block_buf[2] > 0x7f) ? 0x7f : (block_buf[2] & 0x7f);
	prxcap->native_Mode = block_buf[1] >= 2 ? block_buf[3] : 0;
	prxcap->underscan = (prxcap->native_Mode & CAP_BIT7_UNDERSCAN_MASK) >> 7;
	prxcap->number_of_dtd += block_buf[1] >= 2 ? (block_buf[3] & CAP_LOWER_4BITS_DTD_MASK) : 0;
	/* Initialize SVD_VIC used for SVD storage in the video data block */
	prxcap->SVD_VIC_count = 0;
	memset(prxcap->SVD_VIC, 0, sizeof(prxcap->SVD_VIC));
	/*
	 * do not reset anything during parsing as there could be
	 * more than one block. Below variable should be reset once
	 * before parsing and are already being reset before parse
	 * call
	 */
	/* prxcap->native_vic = 0;*/
	/* prxcap->native_vic2 = 0;*/
	/* prxcap->AUD_count = 0;*/

	edid_y420cmdb_reset(prxcap);

	if (block_buf[1] <= 2) {
		/* skip below for loop */
		goto next;
	}
	/* this loop should be parsing when revision number is larger than 2 */
	for (offset = 4 ; offset < end ; ) {
		tag = block_buf[offset] >> 5;
		count = block_buf[offset] & 0x1f;
		/* The maximum offset address range of cta data blocks is 4~126 */
		if (offset + count > 126)
			break;

		switch (tag) {
		case HDMI_EDID_BLOCK_TYPE_AUDIO:
			/* The audio data block is parsed outside here */
			offset++;
			offset += count;
			break;

		case HDMI_EDID_BLOCK_TYPE_VIDEO:
			offset++;
			for (i = 0; i < count ; i++) {
				/*
				 * The SVD in the video data block is stored in SVD_VIC
				 * and mapped with 420 CMDB
				 */
				_store_vics(prxcap, block_buf[offset + i]);
			}
			offset += count;
			break;

		case HDMI_EDID_BLOCK_TYPE_VENDER:
			offset++;
			if (block_buf[offset] == 0x03 &&
			    block_buf[offset + 1] == 0x0c &&
			    block_buf[offset + 2] == 0x00) {
				hdmitx_edid_parse_hdmi14(prxcap,
					&block_buf[offset], count);
			} else if ((block_buf[offset] == 0xd8) &&
				(block_buf[offset + 1] == 0x5d) &&
				(block_buf[offset + 2] == 0xc4))
				hdmitx_edid_parse_hfscdb(prxcap,
					&block_buf[offset], count);
			if (prxcap->qms)
				HDMITX_INFO("qms: qms/tfr_min/max/vrr_min/max %d %d %d %d %d\n",
					prxcap->qms,
					prxcap->qms_tfr_min, prxcap->qms_tfr_max,
					prxcap->vrr_min, prxcap->vrr_max);
			/* ignore the remains. */
			offset += count;
			break;

		case HDMI_EDID_BLOCK_TYPE_SPEAKER:
			offset++;
			prxcap->RxSpeakerAllocation = block_buf[offset];
			offset += count;
			break;

		case HDMI_EDID_BLOCK_TYPE_VESA:
			offset++;
			offset += count;
			break;

		case HDMI_EDID_BLOCK_TYPE_EXTENDED_TAG:
			{
				u8 ext_tag = 0;

				ext_tag = block_buf[offset + 1];
				switch (ext_tag) {
				case EXTENSION_VIDEO_CAPABILITY_TAG:
					prxcap->video_capability_data = block_buf[offset + 2];
					break;
				case EXTENSION_VENDOR_SPECIFIC_TAG:
					edid_parsingvendspec(prxcap, &block_buf[offset]);
					break;
				case EXTENSION_COLORMETRY_TAG:
					prxcap->colorimetry_data =
						block_buf[offset + 2];
					prxcap->colorimetry_data2 =
						block_buf[offset + 2];
					break;
				case EXTENSION_DRM_STATIC_TAG:
					edid_parsedrmsb(prxcap,
							&block_buf[offset]);
					rx_set_hdr_lumi(&block_buf[offset],
							(block_buf[offset] &
							 0x1f) + 1);
					break;
				case EXTENSION_DRM_DYNAMIC_TAG:
					edid_parsedrmdb(prxcap, &block_buf[offset]);
					break;
				case EXTENSION_VFPDB_TAG:
/*
 * Just record VFPDB offset address, call Edid_ParsingVFPDB() after DTD
 * parsing, in case that
 * SVR >=129 and SVR <=144, Interpret as the Kth DTD in the EDID,
 * where K = SVR C 128 (for K=1 to 16)
 */
					vfpdb_offset = &block_buf[offset];
					break;
				case EXTENSION_Y420_VDB_TAG:
					edid_parsingy420vdb(prxcap, &block_buf[offset]);
					break;
				case EXTENSION_Y420_CMDB_TAG:
					edid_parsingy420cmdb(prxcap, &block_buf[offset]);
					break;
				case EXTENSION_SCDB_EXT_TAG:
					hdmitx_edid_parse_hfscdb(prxcap,
						&block_buf[offset + 1], count);
					break;
				case EXTENSION_SBTM_EXT_TAG:
					edid_parse_sbtmdb(prxcap, &block_buf[offset + 1], count);
					break;
				case EXTENSION_DOLBY_VSADB:
					edid_parsingdolbyvsadb(prxcap, &block_buf[offset]);
					break;
				case EXTENSION_IFDB_TAG:
					prxcap->ifdb_present = true;
					hdmitx_edid_parse_ifdb(prxcap, &block_buf[offset]);
					break;
				default:
					HDMITX_INFO("warn: Unknown extended tag: %d, offset: %d\n",
						ext_tag, offset);
					break;
				}
			}
			offset += count + 1;
			break;

		case HDMI_EDID_BLOCK_TYPE_RESERVED:
		case HDMI_EDID_BLOCK_TYPE_RESERVED2:
		default:
			HDMITX_INFO("warn: Unknown EDID block type. tag: %d, offset: %d\n",
				tag, offset);
			offset++;
			offset += count;
			break;
		}
	}
next:
	edid_y420cmdb_postprocess(prxcap);

	/* dtds in extended blocks */
	i = 0;
	offset = block_buf[2] + i * 18;
	for ( ; (offset + 18) < 0x7f; i++) {
		edid_dtd_parsing(prxcap, &block_buf[offset]);
		offset += 18;
	}

	if (vfpdb_offset)
		edid_parsingvfpdb(prxcap, vfpdb_offset);

	return 0;
}

static void hdmitx_edid_set_default_aud(struct rx_cap *prxcap)
{
	/* if AUD_count not equal to 0, no need default value */
	if (!prxcap || prxcap->AUD_count)
		return;

	prxcap->AUD_count = 1;
	/* PCM */
	prxcap->RxAudioCap[0].audio_format_code = 1;
	/* 2ch */
	prxcap->RxAudioCap[0].channel_num_max = 1;
	/* 32/44.1/48 kHz */
	prxcap->RxAudioCap[0].freq_cc = 7;
	/* 16bit */
	prxcap->RxAudioCap[0].cc3 = 1;
}

/*
 * for below cases:
 * for exception process: no CEA vic in parse result
 * DVI case(only one block), HDMI/HDCP CTS(TODO)
 */
static void hdmitx_edid_set_default_vic(struct rx_cap *prxcap)
{
	if (!prxcap)
		return;

	prxcap->VIC_count = 0x4;
	prxcap->VIC[0] = HDMI_3_720x480p60_16x9;
	prxcap->VIC[1] = HDMI_4_1280x720p60_16x9;
	prxcap->VIC[2] = HDMI_5_1920x1080i60_16x9;
	prxcap->VIC[3] = HDMI_16_1920x1080p60_16x9;
	prxcap->native_vic = HDMI_3_720x480p60_16x9;
	HDMITX_INFO("set default vic\n");
}

static bool hdmitx_edid_search_IEEEOUI(char *buf)
{
	int i;

	if (!buf)
		return false;

	for (i = 0; i < (EDID_MAX_BLOCK - 1) * EDID_BLK_SIZE - 2; i++) {
		if (buf[i] == 0x03 && buf[i + 1] == 0x0c &&
		    buf[i + 2] == 0x00)
			return true;
	}
	return false;
}

static void edid_manufacture_date_parse(struct rx_cap *prxcap,
				      u8 *data)
{
	if (!data)
		return;

	/*
	 * week:
	 *	0: not specified
	 *	0x1~0x35: valid week
	 *	0x37~0xfe: reserved
	 *	0xff: model year is specified
	 */
	if (data[0] == 0 || (data[0] >= 0x36 && data[0] <= 0xfe))
		prxcap->manufacture_week = 0;
	else
		prxcap->manufacture_week = data[0];

	/*
	 * year:
	 *	0x0~0xf: reserved
	 *	0x10~0xff: year of manufacture,
	 *		or model year(if specified by week=0xff)
	 */
	prxcap->manufacture_year =
		(data[1] <= 0xf) ? 0 : data[1];
}

static void edid_version_parse(struct rx_cap *prxcap,
			      u8 *data)
{
	if (!data)
		return;

	/*
	 *	0x1: edid version 1
	 *	0x0,0x2~0xff: reserved
	 */
	prxcap->edid_version = (data[0] == 0x1) ? 1 : 0;

	/*
	 *	0x0~0x4: revision number
	 *	0x5~0xff: reserved
	 */
	prxcap->edid_revision = (data[1] < 0x5) ? data[1] : 0;
}

static void edid_physical_size_parse(struct rx_cap *prxcap,
				   u8 *data)
{
	if (!prxcap || !data)
		return;

	if (data[0] != 0 && data[1] != 0) {
		/* Here the unit is cm, transfer to mm */
		prxcap->physical_width  = data[0] * 10;
		prxcap->physical_height = data[1] * 10;
	}
}

/* if edid block 0 are all zeros, then consider RX as HDMI device */
static bool edid_zero_data(u8 *buf)
{
	int sum = 0;
	int i = 0;

	if (!buf)
		return false;

	for (i = 0; i < 128; i++)
		sum += buf[i];

	if (sum == 0)
		return true;
	else
		return false;
}

static void dump_dtd_info(struct dtd *t)
{
	if (!t)
		return;

	if (0) {
		HDMITX_DEBUG("%s[%d]\n", __func__, __LINE__);
		HDMITX_DEBUG("pixel_clock: %d\n", t->pixel_clock);
		HDMITX_DEBUG("h_active: %d\n", t->h_active);
		HDMITX_DEBUG("v_active: %d\n", t->v_active);
		HDMITX_DEBUG("v_blank: %d\n", t->v_blank);
		HDMITX_DEBUG("h_sync_offset: %d\n", t->h_sync_offset);
		HDMITX_DEBUG("h_sync: %d\n", t->h_sync);
		HDMITX_DEBUG("v_sync_offset: %d\n", t->v_sync_offset);
		HDMITX_DEBUG("v_sync: %d\n", t->v_sync);
	}
}

static void edid_dtd_parsing(struct rx_cap *prxcap, u8 *data)
{
	const struct hdmi_timing *timing = NULL;
	struct dtd *t;

	if (!prxcap || !data)
		return;

	if (prxcap->dtd_idx >= MAX_DTD_COUNT) {
		HDMITX_DEBUG_EDID("dtd_idx must be less than MAX_DTD_COUNT\n");
		return;
	}
	t = &prxcap->dtd[prxcap->dtd_idx];
	/* if data[0-2] are zeroes, no need parse, and skip */
	if (data[0] == 0 && data[1] == 0 && data[2] == 0)
		return;
	memset(t, 0, sizeof(struct dtd));
	t->pixel_clock = data[0] + (data[1] << 8);
	t->h_active = (((data[4] >> 4) & 0xf) << 8) + data[2];
	t->h_blank = ((data[4] & 0xf) << 8) + data[3];
	t->v_active = (((data[7] >> 4) & 0xf) << 8) + data[5];
	t->v_blank = ((data[7] & 0xf) << 8) + data[6];
	t->h_sync_offset = (((data[11] >> 6) & 0x3) << 8) + data[8];
	t->h_sync = (((data[11] >> 4) & 0x3) << 8) + data[9];
	t->v_sync_offset = (((data[11] >> 2) & 0x3) << 4) +
		((data[10] >> 4) & 0xf);
	t->v_sync = (((data[11] >> 0) & 0x3) << 4) + ((data[10] >> 0) & 0xf);
	t->h_image_size = (((data[14] >> 4) & 0xf) << 8) + data[12];
	t->v_image_size = ((data[14] & 0xf) << 8) + data[13];
	t->flags = data[17];
/*
 * Special handling of 1080i60hz, 1080i50hz
 */
	if (t->pixel_clock == 7425 && t->h_active == 1920 &&
	    t->v_active == 1080) {
		t->v_active = t->v_active / 2;
		t->v_blank = t->v_blank / 2;
	}
/*
 * Special handling of 480i60hz, 576i50hz
 */
	if ((((t->flags >> 1) & 0x3) == 0) && t->h_active == 1440) {
		/* 576i50hz */
		if (t->pixel_clock == 2700)
			goto next;
		/* 480i60hz */
		if ((t->pixel_clock - 2700) < 10)
			t->pixel_clock = 2702;
next:
		t->v_active = t->v_active / 2;
		t->v_blank = t->v_blank / 2;
	}
/*
 * call hdmitx_mode_match_dtd_timing() to check t is matched with VIC
 */
	timing = hdmitx_mode_match_dtd_timing(t);
	if (timing->vic != HDMI_0_UNKNOWN) {
		/* diff 4x3 and 16x9 mode */
		if (timing->vic == HDMI_6_720x480i60_4x3 ||
			timing->vic == HDMI_2_720x480p60_4x3 ||
			timing->vic == HDMI_21_720x576i50_4x3 ||
			timing->vic == HDMI_17_720x576p50_4x3) {
			if (abs(t->v_image_size * 100 / t->h_image_size - 3 * 100 / 4) <= 2)
				t->vic = timing->vic;
			else
				t->vic = timing->vic + 1;
		} else {
			t->vic = timing->vic;
		}
		/* Select dtd0 */
		prxcap->preferred_mode = prxcap->dtd[0].vic;
		HDMITX_DEBUG("get dtd%d vic: %d\n",
			prxcap->dtd_idx, t->vic);
		prxcap->dtd_idx++;
		if (t->vic < HDMITX_VESA_OFFSET)
			store_cea_idx(prxcap, t->vic);
		else
			store_vesa_timing(prxcap, timing);
	} else {
		dump_dtd_info(t);
	}
}

static void edid_check_pcm_declare(struct rx_cap *prxcap)
{
	bool pcm = false;
	int i;

	if (!prxcap || !prxcap->AUD_count)
		return;

	/* Try to find more than 1 PCMs */
	for (i = 0; i < prxcap->AUD_count; i++) {
		if (prxcap->RxAudioCap[i].audio_format_code == CT_PCM) {
			pcm = true;
			break;
		}
	}

	/* not have pcm, add basic pcm cap */
	if (!pcm) {
		/* PCM */
		prxcap->RxAudioCap[prxcap->AUD_count].audio_format_code = 1;
		/* 2ch */
		prxcap->RxAudioCap[prxcap->AUD_count].channel_num_max = 1;
		/* 32/44.1/48 kHz */
		prxcap->RxAudioCap[prxcap->AUD_count].freq_cc = 7;
		/* 16bit */
		prxcap->RxAudioCap[prxcap->AUD_count].cc3 = 1;
		prxcap->AUD_count++;
	}
}

static bool is_4k60_supported(struct rx_cap *prxcap)
{
	int i = 0;

	if (!prxcap)
		return false;

	for (i = 0; (i < prxcap->VIC_count) && (i < VIC_MAX_NUM); i++) {
		if (((prxcap->VIC[i] & 0xff) == HDMI_96_3840x2160p50_16x9) ||
		    ((prxcap->VIC[i] & 0xff) == HDMI_97_3840x2160p60_16x9)) {
			return true;
		}
	}
	return false;
}

bool is_support_y422(struct rx_cap *prxcap)
{
	if (!prxcap)
		return false;

	if (prxcap->native_Mode & CAP_BIT4_YCBCR_422_MASK)
		return true;

	return false;
}

static void edid_descriptor_pmt(struct rx_cap *prxcap,
				struct vesa_standard_timing *t,
				u8 *data)
{
	const struct hdmi_timing *timing = NULL;

	if (!prxcap || !t || !data)
		return;

	t->tmds_clk = data[0] + (data[1] << 8);
	t->hactive = data[2] + (((data[4] >> 4) & 0xf) << 8);
	t->hblank = data[3] + ((data[4] & 0xf) << 8);
	t->vactive = data[5] + (((data[7] >> 4) & 0xf) << 8);
	t->vblank = data[6] + ((data[7] & 0xf) << 8);

	timing = hdmitx_mode_match_vesa_timing(t);
	if (timing && (timing->vic < (HDMI_107_3840x2160p60_64x27 + 1))) {
		prxcap->native_vic = timing->vic;
		HDMITX_DEBUG("hdmitx: get PMT vic: %d\n", timing->vic);
	}
	if (timing && timing->vic >= HDMITX_VESA_OFFSET)
		store_vesa_timing(prxcap, timing);
}

static void edid_descriptor_pmt2(struct rx_cap *prxcap,
				 struct vesa_standard_timing *t,
				 u8 *data)
{
	const struct hdmi_timing *timing = NULL;

	if (!prxcap || !t || !data)
		return;

	t->tmds_clk = data[0] + (data[1] << 8);
	t->hactive = data[2] + (((data[4] >> 4) & 0xf) << 8);
	t->hblank = data[3] + ((data[4] & 0xf) << 8);
	t->vactive = data[5] + (((data[7] >> 4) & 0xf) << 8);
	t->vblank = data[6] + ((data[7] & 0xf) << 8);

	timing = hdmitx_mode_match_vesa_timing(t);
	if (timing && timing->vic >= HDMITX_VESA_OFFSET)
		store_vesa_timing(prxcap, timing);
}

static void edid_cvt_timing_3bytes(struct rx_cap *prxcap,
				   struct vesa_standard_timing *t,
				   const u8 *data)
{
	const struct hdmi_timing *timing = NULL;

	if (!prxcap || !t || !data)
		return;

	t->hactive = ((data[0] + (((data[1] >> 4) & 0xf) << 8)) + 1) * 2;
	switch ((data[1] >> 2) & 0x3) {
	case 0:
		t->vactive = t->hactive * 3 / 4;
		break;
	case 1:
		t->vactive = t->hactive * 9 / 16;
		break;
	case 2:
		t->vactive = t->hactive * 5 / 8;
		break;
	case 3:
	default:
		t->vactive = t->hactive * 3 / 5;
		break;
	}
	switch ((data[2] >> 5) & 0x3) {
	case 0:
		t->vsync = 50;
		break;
	case 1:
		t->vsync = 60;
		break;
	case 2:
		t->vsync = 75;
		break;
	case 3:
	default:
		t->vsync = 85;
		break;
	}
	timing = hdmitx_mode_match_vesa_timing(t);
	if (timing->vic != HDMI_0_UNKNOWN)
		t->vesa_timing = timing->vic;
}

static void edid_cvt_timing(struct rx_cap *prxcap, u8 *data)
{
	int i;
	struct vesa_standard_timing t;

	if (!prxcap || !data)
		return;

	for (i = 0; i < 4; i++) {
		memset(&t, 0, sizeof(struct vesa_standard_timing));
		edid_cvt_timing_3bytes(prxcap, &t, &data[i * 3]);
		if (t.vesa_timing) {
			if (t.vesa_timing >= HDMITX_VESA_OFFSET)
				store_vesa_idx(prxcap, t.vesa_timing);
		}
	}
}

static void check_dv_truly_support(struct rx_cap *prxcap, struct dv_info *dv)
{
	u32 max_tmds_clk = 0;

	if (!prxcap || !dv)
		return;

	if (dv->ieeeoui == DV_IEEE_OUI && dv->ver <= 2) {
		/*
		 * check max tmds rate to determine if 4k60 DV can truly be
		 * supported.
		 */
		if (prxcap->Max_TMDS_Clock2) {
			max_tmds_clk = prxcap->Max_TMDS_Clock2 * 5;
		} else {
			/* Default min is 74.25 / 5 */
			if (prxcap->Max_TMDS_Clock1 < 0xf)
				prxcap->Max_TMDS_Clock1 = DEFAULT_MAX_TMDS_CLK;
			max_tmds_clk = prxcap->Max_TMDS_Clock1 * 5;
		}
		if (dv->ver == 0)
			dv->sup_2160p60hz = dv->sup_2160p60hz &&
						(max_tmds_clk >= 594);

		if (dv->ver == 1 && dv->length == 0xB) {
			if (dv->low_latency == 0x00) {
				/* standard mode */
				dv->sup_2160p60hz = dv->sup_2160p60hz &&
							(max_tmds_clk >= 594);
			} else if (dv->low_latency == 0x01) {
				/*
				 * both standard and LL are supported. 4k60 LL
				 * DV support should/can be determined using
				 * video formats supported in the E-EDID as flag
				 * sup_2160p60hz might not be set.
				 */
				if ((dv->sup_2160p60hz ||
				     is_4k60_supported(prxcap)) &&
				    max_tmds_clk >= 594)
					dv->sup_2160p60hz = 1;
				else
					dv->sup_2160p60hz = 0;
			}
		}

		if (dv->ver == 1 && dv->length == 0xE)
			dv->sup_2160p60hz = dv->sup_2160p60hz &&
						(max_tmds_clk >= 594);

		if (dv->ver == 2) {
			/*
			 * 4k60 DV support should be determined using video
			 * formats supported in the EEDID as flag sup_2160p60hz
			 * is not applicable for VSVDB V2.
			 */
			if (is_4k60_supported(prxcap) && max_tmds_clk >= 594)
				dv->sup_2160p60hz = 1;
			else
				dv->sup_2160p60hz = 0;
		}
	}
}

/*
 * if the EDID is invalid, then set the fallback mode
 * Resolution & RefreshRate:
 *   1920x1080p60hz 16:9
 *   1280x720p60hz 16:9 (default)
 *   720x480p 16:9
 * ColorSpace: RGB
 * ColorDepth: 8bit
 */
static void edid_set_fallback_mode(struct rx_cap *prxcap)
{
	struct vsdb_phyaddr *phyaddr;

	if (!prxcap)
		return;

	/* EDID extended blk chk error, set the 720p60, rgb,8bit */
	phyaddr = &prxcap->vsdb_phy_addr;
	prxcap->ieeeoui = HDMI_IEEE_OUI;

	/* set the default cec physical address as 0xffff */
	phyaddr->a = 0xf;
	phyaddr->b = 0xf;
	phyaddr->c = 0xf;
	phyaddr->d = 0xf;
	phyaddr->valid = 0;

	/* 165MHZ / 5 */
	prxcap->Max_TMDS_Clock1 = DEFAULT_MAX_TMDS_CLK;
	/* only RGB */
	prxcap->native_Mode = 0;
	/* only 8bit */
	prxcap->dc_y444 = 0;
	prxcap->VIC_count = 0x3;
	prxcap->VIC[0] = HDMI_16_1920x1080p60_16x9;
	prxcap->VIC[1] = HDMI_4_1280x720p60_16x9;
	prxcap->VIC[2] = HDMI_3_720x480p60_16x9;
	prxcap->native_vic = HDMI_4_1280x720p60_16x9;
	HDMITX_INFO("set default vic 720p60hz\n");

	hdmitx_edid_set_default_aud(prxcap);
}

static void _edid_parse_base_structure(struct rx_cap *prxcap, unsigned char *EDID_buf)
{
	unsigned char checksum;
	unsigned char zero_numbers;
	unsigned char cta_block_count;
	int i;

	if (!prxcap || !EDID_buf)
		return;

	edid_parsing_id_manufacturer_name(prxcap, &EDID_buf[8]);
	edid_parsing_id_product_code(prxcap, &EDID_buf[0x0A]);
	edid_parsing_id_serial_number(prxcap, &EDID_buf[0x0C]);

	edid_established_timings(prxcap, &EDID_buf[0x23]);

	edid_manufacture_date_parse(prxcap, &EDID_buf[16]);

	edid_version_parse(prxcap, &EDID_buf[18]);

	edid_physical_size_parse(prxcap, &EDID_buf[21]);
	prxcap->blk0_chksum = EDID_buf[0x7F];

	cta_block_count = hdmitx_edid_get_cta_block_count(EDID_buf);

	/*
	 * only one block, need parse continue, at the end of parse, it will determine
	 * whether to use the default vic
	 */
	if (cta_block_count == 0) {
		HDMITX_INFO("EDID BlockCount=0\n");
		/*
		 * DVI case judgement: only contains one block and
		 * checksum valid
		 */
		checksum = 0;
		zero_numbers = 0;
		for (i = 0; i < 128; i++) {
			checksum += EDID_buf[i];
			if (EDID_buf[i] == 0)
				zero_numbers++;
		}
		HDMITX_DEBUG_EDID("edid blk0 checksum:%d ext_flag:%d\n",
			checksum, EDID_buf[0x7e]);
		if ((checksum & 0xff) == 0)
			prxcap->ieeeoui = 0;
		else
			prxcap->ieeeoui = HDMI_IEEE_OUI;
		if (zero_numbers > 120)
			prxcap->ieeeoui = HDMI_IEEE_OUI;
	}
}

static int xtochar(u8 value, u8 *checksum)
{
	if (!checksum)
		return 0;
	if (((value  >> 4) & 0xf) <= 9)
		checksum[0] = ((value  >> 4) & 0xf) + '0';
	else
		checksum[0] = ((value  >> 4) & 0xf) - 10 + 'a';

	if ((value & 0xf) <= 9)
		checksum[1] = (value & 0xf) + '0';
	else
		checksum[1] = (value & 0xf) - 10 + 'a';

	return 0;
}

static int update_edid_chksum(struct rx_cap *prxcap, u8 *edid_buf)
{
	u32 i;
	unsigned char tmp_chksum[4] = {0};

	if (!prxcap || !edid_buf)
		return -EINVAL;

	memset(prxcap->hdmichecksum, 0, sizeof(prxcap->hdmichecksum));

	/* get the first 4 sub-blocks chksum */
	for (i = 0; i < 4; i++)
		tmp_chksum[i] = edid_buf[i * 128 + 127];

	prxcap->hdmichecksum[0] = '0';
	prxcap->hdmichecksum[1] = 'x';

	for (i = 0; i < 4; i++)
		xtochar(tmp_chksum[i], &prxcap->hdmichecksum[2 * i + 2]);

	return 0;
}

static int hdmitx_edid_parse_ieeeoui(u8 *edid_buf)
{
	u32 ieeeoui;

	/* strictly DVI device judgement */
	/* valid EDID & no audio tag & no IEEEOUI */
	if (hdmitx_edid_check_data_valid(0, &edid_buf[0]) &&
		!hdmitx_edid_search_IEEEOUI(&edid_buf[128])) {
		ieeeoui = 0x0;
		HDMITX_INFO(EDID "sink is DVI device\n");
	} else {
		ieeeoui = HDMI_IEEE_OUI;
	}

	return ieeeoui;
}

int hdmitx_edid_parse(struct rx_cap *prxcap, u8 *edid_buf)
{
	unsigned char cta_block_count;
	unsigned char block_count;
	int i;
	int idx[4];
	struct dv_info *dv;
	u8 edid_check = 0;

	if (!edid_buf || !prxcap)
		return -1;

	edid_check = prxcap->edid_check;
	cta_block_count = hdmitx_edid_get_cta_block_count(edid_buf);
	block_count = hdmitx_edid_get_block_count(edid_buf);
	dv = &prxcap->dv_info;
	prxcap->edid_parsing = hdmitx_edid_check_data_valid(edid_check, edid_buf);

	prxcap->head_err = hdmitx_edid_header_invalid(edid_check, &edid_buf[0]);
	for (i = 0; i < block_count; i++) {
		if (_check_edid_blk_chksum(edid_check, edid_buf + i * 128) == 0) {
			prxcap->chksum_err = 1;
			break;
		}
	}

	HDMITX_DEBUG("EDID Parser:\n");

	if (hdmitx_edid_check_data_valid(edid_check, edid_buf) == false) {
		edid_set_fallback_mode(prxcap);
		HDMITX_INFO("set fallback mode\n");
		return 0;
	}
	if (_check_base_structure(edid_check, edid_buf))
		_edid_parse_base_structure(prxcap, edid_buf);

	for (i = 1; i <= cta_block_count; i++) {
		if (edid_buf[i * 0x80] == 0x02 || (edid_check & 0x01 &&
			edid_buf[i * 0x80] != 0x70))
			hdmitx_edid_cta_block_parse(prxcap, &edid_buf[i * 0x80]);
	}

	/*
	 * move parts that may contain cea timing parse behind
	 * VDB parse, so that to not affect VDB index which
	 * will be used in Y420CMDB map
	 */
	edid_standardtiming(prxcap, &edid_buf[0x26], 8);
	edid_parseceatiming(prxcap, &edid_buf[0x36]);
/*
 * Because DTDs are not able to represent some Video Formats, which can be
 * represented as SVDs and might be preferred by Sinks, the first DTD in the
 * base EDID data structure and the first SVD in the first CEA Extension can
 * differ. When the first DTD and SVD do not match and the total number of
 * DTDs defining Native Video Formats in the whole EDID is zero, the first
 * SVD shall take precedence.
 */
	if (!prxcap->flag_vfpdb && prxcap->VIC_count &&
	    prxcap->preferred_mode != prxcap->VIC[0] &&
	    prxcap->number_of_dtd == 0) {
		HDMITX_DEBUG("change preferred_mode from %d to %d\n",
			prxcap->preferred_mode,	prxcap->VIC[0]);
		prxcap->preferred_mode = prxcap->VIC[0];
	}

	idx[0] = EDID_DETAILED_TIMING_DES_BLOCK0_POS;
	idx[1] = EDID_DETAILED_TIMING_DES_BLOCK1_POS;
	idx[2] = EDID_DETAILED_TIMING_DES_BLOCK2_POS;
	idx[3] = EDID_DETAILED_TIMING_DES_BLOCK3_POS;
	for (i = 0; i < 4; i++) {
		if ((edid_buf[idx[i]]) && (edid_buf[idx[i] + 1])) {
			struct vesa_standard_timing t;

			memset(&t, 0, sizeof(struct vesa_standard_timing));
			if (i == 0)
				edid_descriptor_pmt(prxcap, &t, &edid_buf[idx[i]]);
			if (i == 1)
				edid_descriptor_pmt2(prxcap, &t, &edid_buf[idx[i]]);
			continue;
		}
		switch (edid_buf[idx[i] + 3]) {
		case TAG_STANDARD_TIMINGS:
			edid_standardtiming(prxcap, &edid_buf[idx[i] + 5], 6);
			break;
		case TAG_CVT_TIMING_CODES:
			edid_cvt_timing(prxcap, &edid_buf[idx[i] + 6]);
			break;
		case TAG_ESTABLISHED_TIMING_III:
			edid_standard_timing_iii(prxcap, &edid_buf[idx[i] + 6]);
			break;
		case TAG_RANGE_LIMITS:
			break;
		case TAG_DISPLAY_PRODUCT_NAME_STRING:
			edid_receiverproductnameparse(prxcap, &edid_buf[idx[i] + 5]);
			break;
		default:
			break;
		}
	}

	prxcap->ieeeoui = hdmitx_edid_parse_ieeeoui(edid_buf);
	update_edid_chksum(prxcap, edid_buf);

	/* EDID parsing complete - check if 4k60/50 DV can be truly supported */
	dv = &prxcap->dv_info;
	check_dv_truly_support(prxcap, dv);
	dv = &prxcap->dv_info2;
	check_dv_truly_support(prxcap, dv);
	/*
	 * For some receivers, they don't claim the screen size
	 * and re-calculate it from the h/v image size from dtd
	 * the unit of screen size is cm, but the unit of image size is mm
	 */
	if (prxcap->physical_width == 0 || prxcap->physical_height == 0) {
		struct dtd *t = &prxcap->dtd[0];

		prxcap->physical_width  = t->h_image_size;
		prxcap->physical_height = t->v_image_size;
	}

	/* Fall back only when neither CEA nor VESA modes were found. */
	if (edid_zero_data(edid_buf) ||
	    (!prxcap->VIC_count && !prxcap->vesa_timing[0] &&
	     !prxcap->dtd_vesa_timing_count))
		hdmitx_edid_set_default_vic(prxcap);

	return 0;
}
EXPORT_SYMBOL(hdmitx_edid_parse);

void hdmitx_edid_buffer_clear(u8 *edid_buf, int size)
{
	if (!edid_buf)
		return;

	memset(edid_buf, 0, size);
}

/* Clear the Parse result of HDMI Sink's EDID. */
void hdmitx_edid_rxcap_clear(struct rx_cap *prxcap)
{
	char tmp[2] = {0};
	u8 ret = 0;

	if (!prxcap)
		return;

	ret = prxcap->edid_check;
	memset(prxcap, 0, sizeof(struct rx_cap));
	prxcap->edid_check = ret;

	/*
	 * Note: in most cases, we think that rx is tv and the default
	 * IEEEOUI is HDMI Identifier
	 */
	prxcap->ieeeoui = HDMI_IEEE_OUI;

	prxcap->edid_parsing = 0;
	rx_set_hdr_lumi(&tmp[0], 2);
	/* rx_set_receiver_edid(&tmp[0], 2); */
}

/*
 * print one block data of edid
 */
#define TMP_EDID_BUF_SIZE	(256 + 8)
static void hdmitx_edid_blk_print(unsigned char *blk, unsigned int blk_idx)
{
	unsigned int i, pos;
	unsigned char *tmp_buf = NULL;

	if (!blk)
		return;

	tmp_buf = kmalloc(TMP_EDID_BUF_SIZE, GFP_KERNEL);
	if (!tmp_buf)
		return;

	memset(tmp_buf, 0, TMP_EDID_BUF_SIZE);
	HDMITX_DEBUG_EDID("edid: blk%d raw data\n", blk_idx);
	for (i = 0, pos = 0; i < 128; i++) {
		pos += sprintf(tmp_buf + pos, "%02x", blk[i]);
		/* print 64 bytes a line */
		if (((i + 1) & 0x3f) == 0)
			pos += sprintf(tmp_buf + pos, "\n");
	}
	HDMITX_INFO("%s", tmp_buf);
	kfree(tmp_buf);
}

/*
 * check EDID buf contains valid block numbers
 */
unsigned int hdmitx_edid_valid_block_num(unsigned char *edid_buf)
{
	unsigned int valid_blk_no = 0;
	unsigned int i = 0, j = 0;
	unsigned int tmp_chksum = 0;

	if (!edid_buf)
		return 0;

	for (j = 0; j < EDID_MAX_BLOCK; j++) {
		for (i = 0; i < 128; i++)
			tmp_chksum += edid_buf[i + j * 128];
		if (tmp_chksum != 0) {
			valid_blk_no++;
			if ((tmp_chksum & 0xff) == 0)
				HDMITX_DEBUG("check sum valid\n");
			else
				HDMITX_ERROR("check sum invalid\n");
		}
		tmp_chksum = 0;
	}
	/* EEODB case */
	if (edid_buf[128 + 4] == EXTENSION_EEODB_EXT_TAG &&
		edid_buf[128 + 5] == EXTENSION_EEODB_EXT_CODE)
		valid_blk_no = edid_buf[128 + 6] + 1;
	return valid_blk_no;
}

/*
 * CE Video Format: Any Video Format listed in Table 1, or listed in
 * Table 11 and Table 12, except the 640x480p Video Format
 *
 * From CTA-861-I Page 26
 */
static bool is_ce_video_format(enum hdmi_vic vic)
{
	bool ret = false;

	if ((vic > HDMI_1_640x480p60_4x3 && vic <= HDMI_127_5120x2160p100_64x27) ||
		(vic >= HDMI_193_5120x2160p120_64x27 && vic <= HDMI_219_4096x2160p120_256x135))
		ret = true;

	/* TODO: RID is also CE video format, need to add in the future */
	return ret;
}

enum hdmi_scan_mode hdmitx_check_scan_info(struct rx_cap *prxcap,
		enum hdmi_scan_mode val, enum hdmi_vic vic)
{
	enum hdmi_scan_mode scan_mode = val;
	u8 vcdb = 0;

	if (!prxcap)
		return scan_mode;

	vcdb = prxcap->video_capability_data;
	/*
	 * If the display does not provide a VCDB then the Source should assume that
	 * CE Video Formats are overscanned by the display and that IT Video Format
	 * behavior is indicated by CEA Extension byte 3 bit 7 (underscan).
	 * If underscan=1 then the Source should assume that IT Video Formats are
	 * underscanned and if underscan=0, that IT Video Formats are overscanned
	 */
	if (!vcdb && !is_ce_video_format(vic)) {
		if (prxcap->underscan)
			scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
		else
			scan_mode = HDMI_SCAN_MODE_OVERSCAN;
	}

	if (vcdb) {
		/*
		 * If the display declares a non-zero value for the S_PT (preferred timing
		 * overscan/underscan behavior) field, and the Source outputs that Video
		 * Format, then the S_PT declaration shall take precedence over both S_CE
		 * and S_IT declarations
		 */
		if (((vcdb & 0x30) != PT_VIDEO_FORMAT_NO_DATA) &&
				prxcap->flag_vfpdb && vic == prxcap->preferred_mode) {
			if ((vcdb & 0x30) == PT_VIDEO_FORMAT_ALWAYS_OVERSCAN)
				scan_mode = HDMI_SCAN_MODE_OVERSCAN;
			if ((vcdb & 0x30) == PT_VIDEO_FORMAT_ALWAYS_UNDERSCANSCAN)
				scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
		} else {
			/*
			 * If the S_PT field is 0 then the overscan/underscan behavior of this
			 * format is indicated by either the S_CE or S_IT fields, depending on
			 * whether the Preferred Video Format is a CE or IT Video Format
			 */
			if (is_ce_video_format(vic)) {
				if ((vcdb & 0x3) == CE_VIDEO_FORMAT_NOT_SUPPORT)
					scan_mode = HDMI_SCAN_MODE_NONE;
				else if ((vcdb & 0x3) == CE_VIDEO_FORMAT_ALWAYS_OVERSCAN)
					scan_mode = HDMI_SCAN_MODE_OVERSCAN;
				else if ((vcdb & 0x3) == CE_VIDEO_FORMAT_ALWAYS_UNDERSCANSCAN)
					scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
			} else {
				if ((vcdb & 0xC) == IT_VIDEO_FORMAT_NOT_SUPPORT)
					scan_mode = HDMI_SCAN_MODE_NONE;
				else if ((vcdb & 0xC) == IT_VIDEO_FORMAT_ALWAYS_OVERSCAN)
					scan_mode = HDMI_SCAN_MODE_OVERSCAN;
				else if ((vcdb & 0xC) == IT_VIDEO_FORMAT_ALWAYS_UNDERSCANSCAN)
					scan_mode = HDMI_SCAN_MODE_UNDERSCAN;
			}
		}
	}
	return scan_mode;
}

/*
 * print out EDID_buf
 */
void hdmitx_edid_print(u8 *edid_buf)
{
	u32 valid_blk_no = 0;
	u32 blk_idx = 0;

	if (!edid_buf)
		return;

	/* calculate valid edid block numbers */
	valid_blk_no = hdmitx_edid_valid_block_num(edid_buf);

	if (valid_blk_no == 0) {
		HDMITX_DEBUG("raw data are all zeroes\n");
	} else {
		for (blk_idx = 0; blk_idx < valid_blk_no; blk_idx++)
			hdmitx_edid_blk_print(&edid_buf[blk_idx * 128], blk_idx);
	}
}

int hdmitx_edid_print_sink_cap(const struct rx_cap *prxcap,
		char *buffer, int buffer_len)
{
	int i, pos = 0;

	pos += snprintf(buffer + pos, buffer_len - pos,
		"Rx Manufacturer Name: %s\n", prxcap->IDManufacturerName);
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Rx Product Code: %02x%02x\n",
		prxcap->IDProductCode[0], prxcap->IDProductCode[1]);
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Rx Serial Number: %02x%02x%02x%02x\n",
		prxcap->IDSerialNumber[0],
		prxcap->IDSerialNumber[1],
		prxcap->IDSerialNumber[2],
		prxcap->IDSerialNumber[3]);
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Rx Product Name: %s\n", prxcap->ReceiverProductName);

	pos += snprintf(buffer + pos, buffer_len - pos,
		"Manufacture Week: %d\n", prxcap->manufacture_week);
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Manufacture Year: %d\n", prxcap->manufacture_year + 1990);

	pos += snprintf(buffer + pos, buffer_len - pos,
		"Physical size(mm): %d x %d\n",
		prxcap->physical_width, prxcap->physical_height);

	pos += snprintf(buffer + pos, buffer_len - pos,
		"EDID Version: %d.%d\n",
		prxcap->edid_version, prxcap->edid_revision);

/*
 *	pos += snprintf(buffer + pos, buffer_len - pos,
 *		"EDID block number: 0x%x\n", tx_comm->EDID_buf[0x7e]);
 */

	pos += snprintf(buffer + pos, buffer_len - pos,
		"Source Physical Address[a.b.c.d]: %x.%x.%x.%x\n",
		prxcap->vsdb_phy_addr.a,
		prxcap->vsdb_phy_addr.b,
		prxcap->vsdb_phy_addr.c,
		prxcap->vsdb_phy_addr.d);

	pos += snprintf(buffer + pos, buffer_len - pos,
		"native Mode %x, VIC (native %d):\n",
		prxcap->native_Mode, prxcap->native_vic);

	pos += snprintf(buffer + pos, buffer_len - pos,
		"ColorDeepSupport %x\n", prxcap->ColorDeepSupport);

	for (i = 0; i < prxcap->VIC_count ; i++) {
		pos += snprintf(buffer + pos, buffer_len - pos, "%d ",
		prxcap->VIC[i]);
	}
	pos += snprintf(buffer + pos, buffer_len - pos, "\n");
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Audio {format, channel, freq, cce}\n");
	for (i = 0; i < prxcap->AUD_count; i++) {
		pos += snprintf(buffer + pos, buffer_len - pos,
			"{%d, %d, %x, %x}\n",
			prxcap->RxAudioCap[i].audio_format_code,
			prxcap->RxAudioCap[i].channel_num_max,
			prxcap->RxAudioCap[i].freq_cc,
			prxcap->RxAudioCap[i].cc3);
	}
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Speaker Allocation: %x\n", prxcap->RxSpeakerAllocation);
	pos += snprintf(buffer + pos, buffer_len - pos,
		"Vendor: 0x%x ( %s device)\n",
		prxcap->ieeeoui, (prxcap->ieeeoui) ? "HDMI" : "DVI");

	pos += snprintf(buffer + pos, buffer_len - pos,
		"MaxTMDSClock1 %d MHz\n", prxcap->Max_TMDS_Clock1 * 5);

	if (prxcap->hf_ieeeoui) {
		pos += snprintf(buffer + pos, buffer_len - pos, "Vendor2: 0x%x\n",
			prxcap->hf_ieeeoui);
		pos += snprintf(buffer + pos, buffer_len - pos, "MaxTMDSClock2 %d MHz\n",
			prxcap->Max_TMDS_Clock2 * 5);
	}

	pos += snprintf(buffer + pos, buffer_len - pos, "MaxFRLRate: %d\n",
		prxcap->max_frl_rate);

	if (prxcap->allm)
		pos += snprintf(buffer + pos, buffer_len - pos, "ALLM: %x\n",
				prxcap->allm);

	if (prxcap->cnc3)
		pos += snprintf(buffer + pos, buffer_len - pos, "Game/CNC3: %x\n",
				prxcap->cnc3);

	pos += snprintf(buffer + pos, buffer_len - pos, "vLatency: ");
	if (prxcap->vLatency == LATENCY_INVALID_UNKNOWN)
		pos += snprintf(buffer + pos, buffer_len - pos,
				" Invalid/Unknown\n");
	else if (prxcap->vLatency == LATENCY_NOT_SUPPORT)
		pos += snprintf(buffer + pos, buffer_len - pos,
			" UnSupported\n");
	else
		pos += snprintf(buffer + pos, buffer_len - pos,
			" %d\n", prxcap->vLatency);

	pos += snprintf(buffer + pos, buffer_len - pos, "aLatency: ");
	if (prxcap->aLatency == LATENCY_INVALID_UNKNOWN)
		pos += snprintf(buffer + pos, buffer_len - pos,
				" Invalid/Unknown\n");
	else if (prxcap->aLatency == LATENCY_NOT_SUPPORT)
		pos += snprintf(buffer + pos, buffer_len - pos,
			" UnSupported\n");
	else
		pos += snprintf(buffer + pos, buffer_len - pos, " %d\n",
			prxcap->aLatency);

	pos += snprintf(buffer + pos, buffer_len - pos, "i_vLatency: ");
	if (prxcap->i_vLatency == LATENCY_INVALID_UNKNOWN)
		pos += snprintf(buffer + pos, buffer_len - pos,
				" Invalid/Unknown\n");
	else if (prxcap->i_vLatency == LATENCY_NOT_SUPPORT)
		pos += snprintf(buffer + pos, buffer_len - pos,
			" UnSupported\n");
	else
		pos += snprintf(buffer + pos, buffer_len - pos, " %d\n",
			prxcap->i_vLatency);

	pos += snprintf(buffer + pos, buffer_len - pos, "i_aLatency: ");
	if (prxcap->i_aLatency == LATENCY_INVALID_UNKNOWN)
		pos += snprintf(buffer + pos, buffer_len - pos,
				" Invalid/Unknown\n");
	else if (prxcap->i_aLatency == LATENCY_NOT_SUPPORT)
		pos += snprintf(buffer + pos, buffer_len - pos,
			" UnSupported\n");
	else
		pos += snprintf(buffer + pos, buffer_len - pos, " %d\n",
			prxcap->i_aLatency);

	if (prxcap->video_capability_data) {
		pos += snprintf(buffer + pos, buffer_len - pos,
				"Video_Capability_Data: 0x%x\n", prxcap->video_capability_data);

		pos += snprintf(buffer + pos, buffer_len - pos, "PT over/underscan\n");
		if ((prxcap->video_capability_data & 0x30) == PT_VIDEO_FORMAT_NO_DATA)
			pos += snprintf(buffer + pos, buffer_len - pos, " refer to S_CE or S_IT\n");
		if ((prxcap->video_capability_data & 0x30) == PT_VIDEO_FORMAT_ALWAYS_OVERSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos, " always overscan\n");
		if ((prxcap->video_capability_data & 0x30) == PT_VIDEO_FORMAT_ALWAYS_UNDERSCANSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos, " always underscan\n");
		if ((prxcap->video_capability_data & 0x30) == PT_VIDEO_FORMAT_BOTH_OVER_UNDERSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos,
					" both over-and underscan\n");

		pos += snprintf(buffer + pos, buffer_len - pos, "IT over/underscan\n");
		if ((prxcap->video_capability_data & 0xC) == IT_VIDEO_FORMAT_NOT_SUPPORT)
			pos += snprintf(buffer + pos, buffer_len - pos, " IT not support\n");
		if ((prxcap->video_capability_data & 0xC) == IT_VIDEO_FORMAT_ALWAYS_OVERSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos, " always overscan\n");
		if ((prxcap->video_capability_data & 0xC) == IT_VIDEO_FORMAT_ALWAYS_UNDERSCANSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos, " always underscan\n");
		if ((prxcap->video_capability_data & 0xC) == IT_VIDEO_FORMAT_BOTH_OVER_UNDERSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos,
					" both over-and underscan\n");

		pos += snprintf(buffer + pos, buffer_len - pos, "CT over/underscan\n");
		if ((prxcap->video_capability_data & 0x3) == CE_VIDEO_FORMAT_NOT_SUPPORT)
			pos += snprintf(buffer + pos, buffer_len - pos, " CE not support\n");
		if ((prxcap->video_capability_data & 0x3) == CE_VIDEO_FORMAT_ALWAYS_OVERSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos, " always overscan\n");
		if ((prxcap->video_capability_data & 0x3) == CE_VIDEO_FORMAT_ALWAYS_UNDERSCANSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos, " always underscan\n");
		if ((prxcap->video_capability_data & 0x3) == CE_VIDEO_FORMAT_BOTH_OVER_UNDERSCAN)
			pos += snprintf(buffer + pos, buffer_len - pos,
					" both over-and underscan\n");
	}

	if (prxcap->colorimetry_data)
		pos += snprintf(buffer + pos, buffer_len - pos,
			"ColorMetry: 0x%x\n", prxcap->colorimetry_data);

	pos += snprintf(buffer + pos, buffer_len - pos, "SCDC: %x\n",
		prxcap->scdc_present);

	pos += snprintf(buffer + pos, buffer_len - pos, "RR_Cap: %x\n",
		prxcap->scdc_rr_capable);
	pos += snprintf(buffer + pos, buffer_len - pos, "LTE_340M_Scramble: %x\n",
		prxcap->lte_340mcsc_scramble);

	/* dsc capability */
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_10bpc: %d\n",
		 prxcap->dsc_10bpc);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_12bpc: %d\n",
		 prxcap->dsc_12bpc);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_16bpc: %d\n",
		 prxcap->dsc_16bpc);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_all_bpp: %d\n",
		 prxcap->dsc_all_bpp);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_native_420: %d\n",
		 prxcap->dsc_native_420);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_1p2: %d\n",
		 prxcap->dsc_1p2);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_max_slices: 0x%x(%d slices)\n",
		 prxcap->dsc_max_slices, dsc_max_slices_num[prxcap->dsc_max_slices]);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_max_frl_rate: 0x%x\n",
		 prxcap->dsc_max_frl_rate);
	pos += snprintf(buffer + pos, buffer_len - pos, "dsc_total_chunk_bytes: 0x%x\n",
		 prxcap->dsc_total_chunk_bytes);

	if (prxcap->dv_info.ieeeoui == DOVI_IEEEOUI)
		pos += snprintf(buffer + pos, buffer_len - pos,
			"  DolbyVision%d", prxcap->dv_info.ver);

	if (prxcap->hdr_info2.hdr_support)
		pos += snprintf(buffer + pos, buffer_len - pos, "  HDR/%d",
			prxcap->hdr_info2.hdr_support);
	if (prxcap->hdr_info.sbtm_info.sbtm_support)
		pos += snprintf(buffer + pos, buffer_len - pos, "  SBTM");
	if (prxcap->dc_y444 || prxcap->dc_30bit || prxcap->dc_30bit_420)
		pos += snprintf(buffer + pos, buffer_len - pos, "  DeepColor");
	pos += snprintf(buffer + pos, buffer_len - pos, "\n");
	pos += snprintf(buffer + pos, buffer_len - pos, "additional_vsif_num: %d\n",
			prxcap->additional_vsif_num);
	pos += snprintf(buffer + pos, buffer_len - pos, "ifdb_present: %d\n",
			prxcap->ifdb_present);
	/*
	 * for checkvalue which maybe used by application to adjust
	 * whether edid is changed
	 */
	pos += snprintf(buffer + pos, buffer_len - pos,
			"checkvalue: %s\n", prxcap->hdmichecksum);

	return pos;
}

