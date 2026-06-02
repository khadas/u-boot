/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __LEDS_H
#define __LEDS_H

#include <pwm.h>
#ifdef __cplusplus
extern "C" {
#endif

#define DRIVER_NAME "[AOCPU Led]"

#define MS_TO_NS(MS)				((MS) * 1000000)
#define LED_TASK_TIME_MS 50
#define LED_PWM_CHAN_CNT 2
#define LED_REEOR_CNT 1
#define LED_BLINK_SHIFT_FACTOR			3 // scaling-down for stcikmem insertion

/* Limit on pwm blink register*/
#define LED_MAX_TIMES_CNT			255
#define LED_MAX_HIGH_MS				((LED_MAX_TIMES_CNT * led_period) / 1000000)
#define LED_MAX_LOW_MS				((LED_MAX_TIMES_CNT * led_period) / 1000000)
#define LED_MAX_BLINK_CNT 15

#define STICK_LED_STATE_MASK GENMASK(3, 0) //4
#define STICK_LED_BRIGHTNESS_MASK GENMASK(11, 4)
#define STICK_LED_BREATH_ID_MASK GENMASK(13, 12)
#define STICK_LED_BLINK_TIMES_MASK GENMASK(17, 14)
#define STICK_LED_BLINK_HIHG_MASK GENMASK(23, 18)
#define STICK_LED_BLINK_LOW_MASK GENMASK(29, 24)

enum StickMemLedIdx {
	STICK_LED_STATE,
	STICK_LED_BRIGHTNESS,
	STICK_LED_BREATH_ID,
	STICK_LED_BLINK_TIMES,
	STICK_LED_BLINK_HIHG,
	STICK_LED_BLINK_LOW,
	STICK_LED_INVAIL,
};

enum LedState {
	LED_STATE_DEFAULT = 0,
	LED_STATE_BRIGHTNESS,
	LED_STATE_BREATH,
	LED_STATE_BLINK_ON,
	LED_STATE_BLINK_OFF,
	LED_STATE_BLINK_BREATH,
	LED_STATE_PERIDO,
	/* */
	LED_STATE_BLINK_ON_HANDLE,
	LED_STATE_BLINK_OFF_HANDLE,
	LED_STATE_BLINK_BREATH_HANDLE,
	LED_STATE_INVALID,
};

enum LedBrightness {
	LED_OFF = 0,
	LED_HALF = 127,
	LED_FULL = 255,
};

enum LedType {
	LED_TYPE_GPIO = 0,
	LED_TYPE_PWM,
};

enum LedPolarity {
	LED_POLARITY_POSITIVE = 0,
	LED_POLARITY_INVERT,
};

struct LedCoord {
	uint32_t x;
	uint32_t y;
};

#define LED_BLINK_FLAG BIT(0)

struct LedDevice {
	const char *name;
	uint32_t curr_led_state;
	uint32_t last_led_state;
	uint32_t breathtime;
	uint32_t id;
	uint32_t hardware_id;
	uint32_t pwm_chip_id;//after s7 soc, only use chip id
	uint32_t brightness;
	uint32_t polarity;
	uint32_t led_flags;
	struct xPwmMesondevice *pwm;
	struct xPwmMesondevice *pwm_sub;
	enum LedType type;
};

extern struct LedCoord *BreathInflections[];

int32_t xLedsStateInit(void);
int32_t xLedsStateSetBreath(uint32_t id, uint32_t breath_id);
int32_t xLedsStateSetBrightness(uint32_t id, uint32_t brightness);
int32_t xLedsStateSetBlinkBreath(uint32_t id, uint32_t times, uint32_t high_ms, uint32_t low_ms,
				 uint32_t high_br, uint32_t low_br);
int32_t xLedsStateSetBlinkOn(uint32_t id, uint32_t times, uint32_t high_ms, uint32_t low_ms,
			     uint32_t high_br, uint32_t low_br);
int32_t xLedsStateSetBlinkOff(uint32_t id, uint32_t times, uint32_t high_ms, uint32_t low_ms,
			      uint32_t high_br, uint32_t low_br);
#ifdef __cplusplus
}
#endif
#endif
