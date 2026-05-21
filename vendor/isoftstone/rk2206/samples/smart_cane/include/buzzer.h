/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 蜂鸣器驱动 — PWM 控制板载蜂鸣器
 * PWM 端口：EPWMDEV_PWM5_M0
 */

#ifndef __BUZZER_H__
#define __BUZZER_H__

#include <stdint.h>
#include <stdbool.h>

/* 预定义频率 (Hz) */
#define BUZZER_FREQ_LOW     1000    // 低沉
#define BUZZER_FREQ_MED     2000    // 中等
#define BUZZER_FREQ_HIGH    4000    // 尖锐

void buzzer_init(void);
void buzzer_on(uint32_t freq_hz, uint8_t duty);
void buzzer_off(void);
bool buzzer_is_on(void);

#endif /* __BUZZER_H__ */
