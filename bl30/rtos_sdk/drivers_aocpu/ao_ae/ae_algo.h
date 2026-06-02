/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AE_ALGO_H__
#define __AE_ALGO_H__

#include <stdint.h>

#define AE_HISTOGRAM_SIZE 256
#define FRAME_INTERVAL 4

struct ae_stats_info {
	uint32_t frm_cnt;
	uint32_t hist[AE_HISTOGRAM_SIZE];
};

struct sensor_info {
	uint32_t min_expos_line;
	uint32_t max_expos_line;
	uint32_t max_gain;
	uint32_t expos_line;
	uint32_t gain;
};

struct ae_res {
	uint32_t expos_line;
	uint32_t gain;
};

#ifdef __cplusplus
extern "C" {
#endif

int libae_process(struct ae_stats_info *ae_stats,
				struct sensor_info *sns_info,
				struct ae_res *ae_res);

#ifdef __cplusplus
}
#endif
#endif
