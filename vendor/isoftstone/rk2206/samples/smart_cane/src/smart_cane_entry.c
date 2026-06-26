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
 *   - SOS 报警持续循环，松开不取消，再次短按取消
 */

#include "smart_cane.h"
#include "bh1750.h"
#include "rgb_led.h"
#include "button.h"
#include "alarm.h"
#include "display.h"
#include "lcd.h"
#include "fall_detect.h"
#include "body_sensor.h"
#include "gps.h"
#include "ultrasonic.h"
#include "cane_network.h"
#include "los_tick.h"

/* Fall prevention and periodic task settings. */
#define PREVENT_TILT_ANGLE  35.0f
#define BODY_ACTIVE_TICKS   150      // 150 * 20ms = 3s
#define LOW_BLOCK_TICKS     150      // 短按取消 LOW 后，3s 内不再重触发 LOW
#define SELF_TEST_TICKS     75       // 75 * 20ms = 1.5s
#define LIGHT_SAMPLE_TICKS  5        // 5 * 20ms = 100ms
#define STAT_INTERVAL_MS    1000U

static const char *key_name(KeyID key)
{
    static const char *names[] = {"-", "K6", "K5", "K4", "K3"};
    return key >= KEY_NONE && key <= KEY_LEFT ? names[key] : "?";
}

static const char *alarm_name(AlarmLevel level)
{
    static const char *names[] = {"OFF", "LOW", "MED", "HIGH", "SOS"};
    return level >= ALARM_NONE && level <= ALARM_SOS ? names[level] : "?";
}

static float cane_absf(float value)
{
    return value < 0.0f ? -value : value;
}

static const char *fall_state_name(int state)
{
    static const char *names[] = {"IDLE", "FALL", "HIT", "CHK", "WAIT", "ALARM"};
    return state >= 0 && state <= 5 ? names[state] : "?";
}

static void print_status_line(double lux, KeyID key)
{
    short accel[3];
    float mag, magRaw, pitch, roll;
    int state;
    GpsStatus gps;
    UltrasonicStatus us;

    fall_detect_get_data(accel, &mag, &magRaw, &pitch, &roll, &state);
    gps_get_status(&gps);
    ultrasonic_get_status(&us);

    if (us.valid) {
        printf("[STAT] lux=%.1f light=%s acc=%.2fg pitch=%.1f roll=%.1f fall=%s us=%.0fcm obs=%s gps=%c/%02u alarm=%s key=%s\n",
            lux, rgb_led_is_on() ? "ON" : "OFF", mag, pitch, roll,
            fall_state_name(state), us.distance_cm, us.obstacle ? "YES" : "NO",
            gps.status, gps.sats, alarm_name(alarm_get_level()), key_name(key));
    } else {
        printf("[STAT] lux=%.1f light=%s acc=%.2fg pitch=%.1f roll=%.1f fall=%s us=-- obs=? gps=%c/%02u alarm=%s key=%s\n",
            lux, rgb_led_is_on() ? "ON" : "OFF", mag, pitch, roll,
            fall_state_name(state), gps.status, gps.sats,
            alarm_name(alarm_get_level()), key_name(key));
    }
}

static void run_startup_self_test(void)
{
    display_show_text(80, "HW Test: LCD OK   ", LCD_GREEN);
    display_show_text(100, "Buzzer+Vibrator  ", LCD_DARKBLUE);
    display_show_alarm("SELF TEST");

    CANE_LOGI("Cane", "Startup self-test: buzzer + vibrator + LCD");
    alarm_set_level(ALARM_MED);
    for (uint32_t i = 0; i < SELF_TEST_TICKS; i++) {
        alarm_tick();
        LOS_Msleep(20);
    }
    alarm_set_level(ALARM_NONE);

    display_show_alarm("OFF");
}

static void cane_main_task(void *arg)
{
    uint32_t ret;
    double lux = 0.0;
    int error_count = 0;
    uint32_t tick = 0;
    uint32_t body_active_ticks = 0;
    uint32_t low_block_ticks = 0;
    UINT64 last_stat_tick = 0;

    CANE_LOGI("Cane", "=== Smart Cane v0.6 ===");

    /* 初始化所有模块 */
    bh1750_init();
    rgb_led_init();
    button_init();
    alarm_init();
    display_init();
    fall_detect_init();
    body_sensor_init();
    gps_init();
    ultrasonic_start();
    cane_network_start();

    run_startup_self_test();
    last_stat_tick = LOS_TickCountGet();

    while (1) {
        /* --- 传感器（100ms） --- */
        if (tick % LIGHT_SAMPLE_TICKS == 0) {
            ret = bh1750_read_lux(&lux);
            if (ret == BH1750_OK) {
                error_count = 0;
                if (alarm_get_level() == ALARM_NONE) {
                    if (bh1750_is_night()) {
                        if (!rgb_led_is_on()) rgb_led_night_on();
                    } else {
                        if (rgb_led_is_on()) rgb_led_night_off();
                    }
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
        gps_tick();

        if (btn != BUTTON_EVENT_NONE) {
            const char *key_names[] = {"", "K6(UP)", "K5(RIGHT)", "K4(DOWN)", "K3(LEFT)"};
            const char *key_name = key_id > 0 && key_id < 5 ? key_names[key_id] : "?";

            if (btn == BUTTON_EVENT_SHORT_CLICK) {
                /* 短按：取消当前报警。长按触发 SOS 后不会产生短按事件，需松开后再次短按取消。 */
                if (alarm_get_level() != ALARM_NONE) {
                    if (alarm_get_level() == ALARM_LOW) {
                        body_active_ticks = 0;
                        low_block_ticks = LOW_BLOCK_TICKS;
                    }
                    CANE_LOGI("Key", "%s cancel alarm", key_name);
                    alarm_set_level(ALARM_NONE);
                } else if (alarm_get_level() == ALARM_NONE) {
                    CANE_LOGI("Key", "%s short press", key_name);
                }
            } else {
                CANE_LOGI("Key", "%s LONG PRESS - SOS!", key_name);
                alarm_set_level(ALARM_SOS);
            }
        }

        /* --- 跌倒检测（每个 tick 执行） --- */
        fall_detect_tick();

        /* --- 人体感应 + 防跌倒预警 --- */
        if (body_sensor_check()) {
            CANE_LOGI("Cane", "Body detected! (total: %u)", body_sensor_get_count());
            body_active_ticks = BODY_ACTIVE_TICKS;
            if (alarm_get_level() == ALARM_NONE && bh1750_is_night() && !rgb_led_is_on()) {
                rgb_led_night_on();
            }
        }
        if (body_active_ticks > 0) {
            body_active_ticks--;
        }
        if (low_block_ticks > 0) {
            low_block_ticks--;
        }

        /* 防跌倒：人体感应触发后的短窗口内，倾斜角度大 → 提前预警 */
        if (alarm_get_level() == ALARM_NONE && body_active_ticks > 0 && low_block_ticks == 0) {
            short accel[3];
            float mag, magRaw, pitch, roll;
            int state;
            fall_detect_get_data(accel, &mag, &magRaw, &pitch, &roll, &state);

            if (cane_absf(pitch) > PREVENT_TILT_ANGLE || cane_absf(roll) > PREVENT_TILT_ANGLE) {
                /* 有人+倾斜大 → 轻度预警 */
                alarm_set_level(ALARM_LOW);
                CANE_LOGI("Cane", "Fall prevent: tilt %.1f/%.1f", pitch, roll);
            }
        }

        /* --- LCD 姿态显示（每 200ms = 每 10 tick） --- */
        if (tick % 10 == 0) {
            short accel[3];
            float mag, magRaw, pitch, roll;
            int state;
            fall_detect_get_data(accel, &mag, &magRaw, &pitch, &roll, &state);

            const char *st[] = {"IDLE","FALL","HIT","CHK","WAIT","ALARM"};
            const char *sn = state >= 0 && state <= 5 ? st[state] : "?";

            /* 更新 LCD */
            display_show_accel(mag, pitch, roll, sn);
        }

        /* 更新 LCD 基础状态（100ms） */
        if (tick % LIGHT_SAMPLE_TICKS == 0) {
            display_show_status((float)lux, rgb_led_is_on());
        }

        if (LOS_Tick2MS((UINT32)(LOS_TickCountGet() - last_stat_tick)) >= STAT_INTERVAL_MS) {
            print_status_line(lux, key_id);
            last_stat_tick = LOS_TickCountGet();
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
