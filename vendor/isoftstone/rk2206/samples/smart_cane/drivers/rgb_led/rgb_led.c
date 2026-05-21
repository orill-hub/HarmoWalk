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
 * RGB LED 驱动实现
 *
 * 通晓开发板 RGB LED 接口：
 *   R: EPWMDEV_PWM1_M1  (GPIO_PB5)
 *   G: EPWMDEV_PWM7_M1  (GPIO_PD0)
 *   B: EPWMDEV_PWM0_M1  (GPIO_PB4)
 */

#include <stdio.h>
#include "rgb_led.h"
#include "iot_pwm.h"
#include "iot_errno.h"

/* PWM 通道号 */
#define RGB_R_PORT  EPWMDEV_PWM1_M1
#define RGB_G_PORT  EPWMDEV_PWM7_M1
#define RGB_B_PORT  EPWMDEV_PWM0_M1

/* PWM 频率 */
#define RGB_PWM_FREQ  1000

/* 照明状态 */
static bool g_led_on = false;

/***************************************************************
 * rgb_led_init
 ***************************************************************/
void rgb_led_init(void)
{
    IoTPwmInit(RGB_R_PORT);
    IoTPwmInit(RGB_G_PORT);
    IoTPwmInit(RGB_B_PORT);

    /* 初始状态为关 */
    rgb_led_night_off();
    g_led_on = false;

    printf("[RGB] Init OK\n");
}

/***************************************************************
 * rgb_led_set_color
 ***************************************************************/
void rgb_led_set_color(uint8_t r, uint8_t g, uint8_t b)
{
    if (r > 0) {
        IoTPwmStart(RGB_R_PORT, r, RGB_PWM_FREQ);
    } else {
        IoTPwmStop(RGB_R_PORT);
    }

    if (g > 0) {
        IoTPwmStart(RGB_G_PORT, g, RGB_PWM_FREQ);
    } else {
        IoTPwmStop(RGB_G_PORT);
    }

    if (b > 0) {
        IoTPwmStart(RGB_B_PORT, b, RGB_PWM_FREQ);
    } else {
        IoTPwmStop(RGB_B_PORT);
    }

    g_led_on = (r > 0 || g > 0 || b > 0);
}

/***************************************************************
 * rgb_led_night_on
 ***************************************************************/
void rgb_led_night_on(void)
{
    /* 暖白光 */
    rgb_led_set_color(RGB_LED_NIGHT_DUTY,
                      RGB_LED_NIGHT_DUTY - 5,
                      RGB_LED_NIGHT_DUTY - 15);
    printf("[RGB] Night light ON\n");
}

/***************************************************************
 * rgb_led_night_off
 ***************************************************************/
void rgb_led_night_off(void)
{
    IoTPwmStop(RGB_R_PORT);
    IoTPwmStop(RGB_G_PORT);
    IoTPwmStop(RGB_B_PORT);
    g_led_on = false;
    printf("[RGB] Night light OFF\n");
}

/***************************************************************
 * rgb_led_is_on
 ***************************************************************/
bool rgb_led_is_on(void)
{
    return g_led_on;
}
