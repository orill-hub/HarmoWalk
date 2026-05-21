/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * RGB LED 驱动 — 智能拐杖夜间照明
 *
 * 通晓开发板 RGB LED 使用 PWM 控制：
 *   R: EPWMDEV_PWM1_M1 (GPIO_PB5)
 *   G: EPWMDEV_PWM7_M1 (GPIO_PD0)
 *   B: EPWMDEV_PWM0_M1 (GPIO_PB4)
 */

#ifndef __SMART_CANE_RGB_LED_H__
#define __SMART_CANE_RGB_LED_H__

#include <stdint.h>
#include <stdbool.h>

/* 夜间照明亮度（PWM 占空比 1~99） */
#define RGB_LED_NIGHT_DUTY   30    // 夜间亮度
#define RGB_LED_MAX_DUTY     99    // 最大亮度

/**
 * 初始化 RGB LED
 * - 初始化三个 PWM 通道
 */
void rgb_led_init(void);

/**
 * 开启夜间照明（暖白光）
 */
void rgb_led_night_on(void);

/**
 * 关闭夜间照明
 */
void rgb_led_night_off(void);

/**
 * 设置 RGB 颜色
 * @param r g b 各通道 PWM 占空比（0 = 关，1~99 = 亮度）
 */
void rgb_led_set_color(uint8_t r, uint8_t g, uint8_t b);

/**
 * 判断当前照明是否开启
 */
bool rgb_led_is_on(void);

#endif /* __SMART_CANE_RGB_LED_H__ */
