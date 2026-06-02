/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __SUSPEND_ERR_H__
#define __SUSPEND_ERR_H__

#ifdef __cplusplus
extern "C" {
#endif //__cplusplus

#define ERRNO_PWR_START 0

/* bl30 str power error codes */
enum{
	PWR_ERROR = ERRNO_PWR_START,	// Unspecified error
	PWR_ERROR_VDDEE,		// Invalid access VDDEE
	PWR_ERROR_VDDCPU,		// Invalid access VDDCPU
	PWR_ERROR_VCC5V,		// Invalid access VCC5V
	PWR_ERROR_VCC3V3,		// Invalid access VCC3V3
	PWR_ERROR_VDDQ,			// Invalid access VDDQ
	PWR_ERROR_VDDGPU,		// Invalid access VDDGPU
	PWR_ERROR_VDDDOS,		// Invalid access VDDDOS
	PWR_ERROR_WOL_EN,		// Invalid access WOL_EN
	PWR_ERROR_HDMI_PW,		// Invalid access HDMI_PW
	//...
	//other error add up line.
	PWR_ERROR_DDR_EN = 100,		// Invalid access DDR_EN
	PWR_ERROR_FLAG_STEP = 1000,	// Invalid access ERROR STEP FLAG
};

#ifdef __cplusplus
}
#endif //__cplusplus

#endif /* __SUSPEND_ERR_H__ */

