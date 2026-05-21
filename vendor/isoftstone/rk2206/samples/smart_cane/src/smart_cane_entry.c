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
 * 智能拐杖 — 主入口 v0.5
 *
 * 功能：
 *   - BH1750 光照 + RGB LED 自动照明
 *   - ADC 按键（K3/K4/K5/K6）：短按=状态查询 / 长按=SOS 报警
 *   - 蜂鸣器 + 震动马达 + 分级报警（alarm_tick 驱动）
 *   - LCD 状态显示（电量/WiFi/光照/距离）
 *   - MPU6050 跌倒检测（加速度+姿态+防误报）
 *   - 人体感应传感器（有人检测 + 联动灯光）
 */

#include "smart_cane.h"
#include "bh1750.h"
#include "rgb_led.h"
#include "button.h"
#include "alarm.h"
#include "display.h"
#include "fall_detect.h"
#include "body_sensor.h"

static void cane_main_task(void *arg)
{
    uint32_t ret;
    double lux = 0.0;
    int error_count = 0;
    uint32_t tick = 0;

    CANE_LOGI("Cane", "=== Smart Cane v0.5 ===");

    /* 初始化所有模块 */
    bh1750_init();
    rgb_led_init();
    button_init();
    alarm_init();
    display_init();
    fall_detect_init();
    body_sensor_init();

    while (1) {
        /* --- 传感器（每秒） --- */
        if (tick % 50 == 0) {
            ret = bh1750_read_lux(&lux);
            if (ret == BH1750_OK) {
                error_count = 0;
                if (bh1750_is_night()) {
                    if (!rgb_led_is_on()) rgb_led_night_on();
                } else {
                    if (rgb_led_is_on()) rgb_led_night_off();
                }
            } else {
                error_count++;
                if (error_count > 10) {
                    CANE_LOGE("Cane", "BH1750 failed >10 times, stopping");
                    break;
                }
            }

            /* 更新 LCD 显示 */
            display_show_status((float)lux, rgb_led_is_on());
        }

        /* --- 按键扫描 --- */
        KeyID key_id = KEY_NONE;
        ButtonEvent btn = button_scan(&key_id);

        if (btn != BUTTON_EVENT_NONE) {
            const char *key_names[] = {"", "K6(UP)", "K5(RIGHT)", "K4(DOWN)", "K3(LEFT)"};
            const char *key_name = key_id > 0 && key_id < 5 ? key_names[key_id] : "?";

            if (btn == BUTTON_EVENT_SHORT_CLICK) {
                if (alarm_get_level() != ALARM_NONE) {
                    /* 报警中 → 短按取消 */
                    CANE_LOGI("Key", "%s cancel alarm", key_name);
                    alarm_set_level(ALARM_NONE);
                } else {
                    CANE_LOGI("Key", "%s short press - Lux: %.1f LED:%s",
                        key_name, lux, rgb_led_is_on() ? "ON" : "OFF");
                }
            } else {
                CANE_LOGI("Key", "%s LONG PRESS - SOS!", key_name);
                alarm_set_level(ALARM_SOS);
            }
        }

        /* --- 报警 tick --- */
        alarm_tick();

        /* --- 跌倒检测 --- */
        fall_detect_tick();

        /* --- 人体感应 --- */
        if (body_sensor_check()) {
            CANE_LOGI("Cane", "Body detected! (total: %u)", body_sensor_get_count());
            /* 暗 → 有人时立即开灯（不用等 BH1750 轮询） */
            if (bh1750_is_night() && !rgb_led_is_on()) {
                rgb_led_night_on();
            }
        }

        LOS_Msleep(20);
        tick++;
    }
}

void smart_cane_entry(void)
{
    unsigned int tid;
    TSK_INIT_PARAM_S task = {0};

    task.pfnTaskEntry = (TSK_ENTRY_FUNC)cane_main_task;
    task.uwStackSize  = 8192;
    task.pcName       = "smart cane";
    task.usTaskPrio   = TASK_PRIO_NORMAL;

    if (LOS_TaskCreate(&tid, &task) != LOS_OK) {
        CANE_LOGE("Cane", "Task create failed!");
        return;
    }
    CANE_LOGI("Cane", "Started, tid=%u", tid);
}

APP_FEATURE_INIT(smart_cane_entry);
