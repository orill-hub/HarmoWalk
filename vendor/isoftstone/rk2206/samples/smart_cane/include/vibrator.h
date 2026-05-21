/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 震动马达驱动 — PWM 控制板载电机/震动马达
 * PWM 端口：EPWMDEV_PWM6_M0
 */

#ifndef __VIBRATOR_H__
#define __VIBRATOR_H__

#include <stdint.h>
#include <stdbool.h>

/* 震动强度 */
#define VIBRATOR_DUTY_LIGHT    20    // 微震
#define VIBRATOR_DUTY_MEDIUM   50    // 中等
#define VIBRATOR_DUTY_STRONG   80    // 强震

void vibrator_init(void);
void vibrator_on(uint8_t duty);
void vibrator_off(void);
bool vibrator_is_on(void);

#endif /* __VIBRATOR_H__ */
