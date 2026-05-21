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
 * 按键驱动 — ADC 电阻分压
 *
 * 通晓板 4 个按键通过电阻分压接 ADC CH7：
 *   K6 (UP):    ~0V     → 电压 < 0.5V
 *   K5 (RIGHT): ~0.7V   → 0.5V ~ 1.0V
 *   K4 (DOWN):  ~1.2V   → 1.0V ~ 1.5V
 *   K3 (LEFT):  ~2.5V   → 1.5V ~ 3.2V
 *   无按键:              → > 3.2V
 */

#include <stdio.h>
#include "button.h"
#include "iot_adc.h"
#include "iot_errno.h"

#define KEY_ADC_CHANNEL     7   // 按键 ADC 通道
#define ADC_REF_VOLTAGE     3.3 // 参考电压
#define ADC_RESOLUTION      1024 // ADC 分辨率 10bit

/* 电压阈值 */
#define V_NO_KEY     3.20
#define V_LEFT_MIN   1.50
#define V_DOWN_MIN   1.00
#define V_RIGHT_MIN  0.50
#define V_UP_MAX     0.50

/* 按键状态 */
static KeyID g_current_key = KEY_NONE;
static uint32_t g_press_count = 0;  // 按下持续次数
static bool g_long_triggered = false;

/***************************************************************
 * adc_get_voltage
 * 说明: 读取 ADC 通道电压
 ***************************************************************/
static float adc_get_voltage(void)
{
    unsigned int data = 0;
    uint32_t ret = IoTAdcGetVal(KEY_ADC_CHANNEL, &data);
    if (ret != IOT_SUCCESS) {
        return -1.0;
    }
    return (float)data * ADC_REF_VOLTAGE / (float)ADC_RESOLUTION;
}

/***************************************************************
 * adc_get_key
 * 说明: 根据电压值判断哪个按键被按下
 ***************************************************************/
static KeyID adc_get_key(float voltage)
{
    if (voltage < 0) return KEY_NONE;
    if (voltage > V_NO_KEY) return KEY_NONE;
    if (voltage > V_LEFT_MIN) return KEY_LEFT;   // K3: 1.5~3.2V
    if (voltage > V_DOWN_MIN) return KEY_DOWN;   // K4: 1.0~1.5V
    if (voltage > V_RIGHT_MIN) return KEY_RIGHT; // K5: 0.5~1.0V
    return KEY_UP;                                // K6: <0.5V
}

/***************************************************************
 * button_init
 ***************************************************************/
void button_init(void)
{
    IoTAdcInit(KEY_ADC_CHANNEL);
    printf("[Button] ADC key init OK (CH%d)\n", KEY_ADC_CHANNEL);
}

/***************************************************************
 * button_scan
 * 说明: 轮询按键状态
 *       每次调用读取 ADC → 判断按键 → 消抖 → 计时
 *       返回事件类型，key_id 输出按键编号
 ***************************************************************/
ButtonEvent button_scan(KeyID *key_id)
{
    ButtonEvent event = BUTTON_EVENT_NONE;

    float voltage = adc_get_voltage();
    KeyID key = adc_get_key(voltage);

    if (key_id != NULL) {
        *key_id = key;
    }

    if (key == KEY_NONE) {
        /* 无按键按下 */
        if (g_current_key != KEY_NONE) {
            /* 之前有按键，刚松开 */
            if (!g_long_triggered) {
                /* 短按 */
                event = BUTTON_EVENT_SHORT_CLICK;
            }
            g_current_key = KEY_NONE;
            g_press_count = 0;
            g_long_triggered = false;
        }
        return event;
    }

    /* 有按键按下 */
    if (key != g_current_key) {
        /* 新按键（或从无到有），重置计时 */
        g_current_key = key;
        g_press_count = 0;
        g_long_triggered = false;
        return BUTTON_EVENT_NONE;  // 等待消抖
    }

    /* 同一个按键持续按下 */
    g_press_count++;

    if (!g_long_triggered && g_press_count >= LONG_PRESS_LOOP_COUNT) {
        /* 达到长按条件 */
        g_long_triggered = true;
        event = BUTTON_EVENT_LONG_PRESS;
    }

    return event;
}
