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
 * 智能拐杖 — 主入口 v0.6
 *
 * 功能：
 *   - BH1750 光照 + RGB LED 自动照明
 *   - ADC 按键（K3/K4/K5/K6）：短按=状态查询 / 长按=SOS 报警
 *   - 蜂鸣器 + 震动马达 + 分级报警（alarm_tick 驱动）
 *   - LCD 状态显示（光照/加速度/姿态/报警状态）
 *   - MPU6050 跌倒检测（加速度+姿态+防误报）
 *   - 人体感应传感器（有人检测 + 联动灯光）
 *   - 防跌倒预警（有人+倾斜→提前低级别报警）
 *   - SOS 报警持续循环，松开不取消，新按键按下立即取消
 */

#include "smart_cane.h"
#include "bh1750.h"
#include "rgb_led.h"
#include "button.h"
#include "alarm.h"
#include "display.h"
#include "fall_detect.h"
#include "body_sensor.h"

/* 防跌倒：人体感应触发 + 倾斜角度过大 → 提前预警 */
#define PREVENT_TILT_ANGLE  35.0f   // 倾斜超过此角度且有人 → 预警

static void cane_main_task(void *arg)
{
    uint32_t ret;
    double lux = 0.0;
    int error_count = 0;
    uint32_t tick = 0;
    bool sos_wait_release = false;      // 等待 SOS 触发按键松开
    uint32_t sos_release_timer = 0;     // 松开计时（连续 KEY_NONE 次数）

    CANE_LOGI("Cane", "=== Smart Cane v0.6 ===");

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
        }

        /* --- 按键扫描 --- */
        KeyID key_id = KEY_NONE;
        ButtonEvent btn = button_scan(&key_id);

        if (btn != BUTTON_EVENT_NONE) {
            const char *key_names[] = {"", "K6(UP)", "K5(RIGHT)", "K4(DOWN)", "K3(LEFT)"};
            const char *key_name = key_id > 0 && key_id < 5 ? key_names[key_id] : "?";

            if (btn == BUTTON_EVENT_SHORT_CLICK) {
                /* 短按：取消 LOW/MED/HIGH 报警 */
                if (alarm_get_level() != ALARM_NONE && alarm_get_level() != ALARM_SOS) {
                    CANE_LOGI("Key", "%s cancel alarm", key_name);
                    alarm_set_level(ALARM_NONE);
                } else if (alarm_get_level() == ALARM_NONE) {
                    CANE_LOGI("Key", "%s short press", key_name);
                }
            } else {
                CANE_LOGI("Key", "%s LONG PRESS - SOS!", key_name);
                alarm_set_level(ALARM_SOS);
                /* SOS 触发后进入等待松开状态，防止本次按压尚未结束就被 button_was_new_press() 误取消 */
                sos_wait_release = true;
                sos_release_timer = 0;
            }
        }

        /* SOS 触发后，先等当前按键完全松开（连续 30 次 KEY_NONE ≈ 600ms） */
        if (sos_wait_release) {
            if (key_id == KEY_NONE) {
                sos_release_timer++;
                if (sos_release_timer >= 30) {
                    sos_wait_release = false;
                }
            } else {
                sos_release_timer = 0;  // 还没松完，继续等
            }
        }

        /* 新按键按下取消报警（仅当不在等待松开状态） */
        if (alarm_get_level() != ALARM_NONE && !sos_wait_release && button_was_new_press()) {
            alarm_set_level(ALARM_NONE);
            CANE_LOGI("Key", "Alarm cancelled by new key press");
        }

        /* 报警已取消 → 复位等待标志 */
        if (alarm_get_level() == ALARM_NONE) {
            sos_wait_release = false;
        }

        /* --- 跌倒检测（每个 tick 执行） --- */
        fall_detect_tick();

        /* --- 人体感应 + 防跌倒预警 --- */
        if (body_sensor_check()) {
            CANE_LOGI("Cane", "Body detected! (total: %u)", body_sensor_get_count());
            if (bh1750_is_night() && !rgb_led_is_on()) {
                rgb_led_night_on();
            }
        }

        /* 防跌倒：检测到人且倾斜角度大 → 提前预警（MED） */
        if (alarm_get_level() == ALARM_NONE && body_sensor_get_count() > 0) {
            short accel[3];
            float mag, magRaw, pitch, roll;
            int state;
            fall_detect_get_data(accel, &mag, &magRaw, &pitch, &roll, &state);

            if (fabsf(pitch) > PREVENT_TILT_ANGLE || fabsf(roll) > PREVENT_TILT_ANGLE) {
                /* 有人+倾斜大 → 轻度预警 */
                alarm_set_level(ALARM_LOW);
                CANE_LOGI("Cane", "Fall prevent: tilt %.1f/%.1f", pitch, roll);
            }
        }

        /* --- 串口实时输出加速度（每 200ms = 每 10 tick） --- */
        if (tick % 10 == 0) {
            short accel[3];
            float mag, magRaw, pitch, roll;
            int state;
            fall_detect_get_data(accel, &mag, &magRaw, &pitch, &roll, &state);

            const char *st[] = {"IDLE","FALL","HIT","CHK","WAIT","ALARM"};
            const char *sn = state >= 0 && state <= 5 ? st[state] : "?";

            printf("[ACC] ax=%4d ay=%4d az=%4d | mag=%.2fg(raw=%.2fg) | pitch=%.1f roll=%.1f | %s\n",
                accel[0], accel[1], accel[2], mag, magRaw, pitch, roll, sn);

            /* 更新 LCD */
            display_show_accel(mag, pitch, roll, sn);
        }

        /* 更新 LCD 基础状态（每秒） */
        if (tick % 50 == 0) {
            display_show_status((float)lux, rgb_led_is_on());
        }

        /* --- 报警 tick --- */
        alarm_tick();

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
