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
 *
 * 消抖策略：
 *   按下/切换：连续 PRESS_CONFIRM 次非 KEY_NONE 才确认
 *   松开：连续 RELEASE_DEBOUNCE 次 KEY_NONE 才确认
 *   按住中切到另一按键：连续 PRESS_CONFIRM 次不同按键立即切换（绕过松开消抖）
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

/* 消抖参数 */
#define PRESS_CONFIRM       3   // 连续 3 次非 KEY_NONE 确认按下或切换按键
#define RELEASE_DEBOUNCE    50  // 连续 50 次 KEY_NONE 才算松开 (1000ms)

/* 按键状态 */
static KeyID g_current_key = KEY_NONE;
static uint32_t g_press_count = 0;      // 按住累计 tick
static int g_press_confirm = 0;         // 按下/切换消抖计数
static bool g_long_triggered = false;
static int g_release_count = 0;         // 松开消抖计数
static bool g_new_press_flag = false;   // 新按键按下标记（每按一次只置位一次）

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
 * button_is_pressed
 * 说明: 返回当前按键状态机是否处于"按住"状态
 ***************************************************************/
bool button_is_pressed(void)
{
    return g_current_key != KEY_NONE;
}

/***************************************************************
 * button_was_new_press
 * 说明: 返回自上次调用以来是否有新按键被确认按下（单次有效）
 *       用于检测"用户新按了一个键"的边缘事件
 ***************************************************************/
bool button_was_new_press(void)
{
    bool ret = g_new_press_flag;
    g_new_press_flag = false;  // 读取后自动清除
    return ret;
}

/***************************************************************
 * button_scan
 * 说明: 每 ~20ms 调用一次，驱动按键状态机
 ***************************************************************/
ButtonEvent button_scan(KeyID *key_id)
{
    ButtonEvent event = BUTTON_EVENT_NONE;

    float voltage = adc_get_voltage();
    KeyID key = adc_get_key(voltage);

    if (key_id != NULL) {
        *key_id = key;
    }

    if (g_current_key != KEY_NONE) {
        /* === 已确认有键按住 === */

        if (key == KEY_NONE) {
            /* 当前 tick 读到 KEY_NONE → 累计松开计数 */
            g_release_count++;
            if (g_release_count >= RELEASE_DEBOUNCE) {
                /* 确认松开 */
                if (!g_long_triggered) {
                    event = BUTTON_EVENT_SHORT_CLICK;
                }
                g_current_key = KEY_NONE;
                g_press_count = 0;
                g_long_triggered = false;
                g_release_count = 0;
                g_press_confirm = 0;
                return event;
            }
        } else if (key != g_current_key) {
            /* 读到不同按键 → 用 PRESS_CONFIRM 消抖后立即切换 */
            g_press_confirm++;
            if (g_press_confirm >= PRESS_CONFIRM) {
                /* 确认切到新按键 */
                g_current_key = KEY_NONE;   // 先释放旧键
                g_press_count = 0;
                g_long_triggered = false;
                g_release_count = 0;
                g_press_confirm = 0;
                /* 下一 tick 从空闲态重新进入，自动识别新键 */
            }
            /* 消抖中：不计数（不算按住），防止噪声打到错误按键导致计数器涨 */
            return BUTTON_EVENT_NONE;
        } else {
            /* 同一按键 → 清零松开和切换计数 */
            g_release_count = 0;
            g_press_confirm = 0;
        }

        /* 按住期间每 tick 都计数（不受 KEY_NONE 噪声影响） */
        g_press_count++;
        if (!g_long_triggered && g_press_count >= LONG_PRESS_LOOP_COUNT) {
            g_long_triggered = true;
            event = BUTTON_EVENT_LONG_PRESS;
        }
        return event;
    }

    /* === 空闲态：等待按键按下 === */
    if (key != KEY_NONE) {
        g_press_confirm++;
        if (g_press_confirm >= PRESS_CONFIRM) {
            g_current_key = key;        // 锁定当前按键
            g_press_count = 0;
            g_long_triggered = false;
            g_release_count = 0;
            g_press_confirm = 0;
            g_new_press_flag = true;    // 标记新按键按下
        }
    } else {
        g_press_confirm = 0;
    }

    return BUTTON_EVENT_NONE;
}
