/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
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

#define NIGHT_LIGHT_HOLD_TICKS 500     /* 500 * 20ms = 10s */
#define US_CLEAR_TICKS         50      /* 50 * 20ms = 1s */
#define US_LOW_CM              120.0f
#define US_MED_CM              80.0f
#define US_HIGH_CM             40.0f
#define SELF_TEST_TICKS        75      /* 75 * 20ms = 1.5s */
#define LIGHT_SAMPLE_TICKS     5       /* 5 * 20ms = 100ms */
#define STAT_INTERVAL_MS       1000U

static const char *key_name(KeyID key)
{
    static const char *names[] = {"-", "K6", "K5", "K4", "K3"};
    return key >= KEY_NONE && key <= KEY_LEFT ? names[key] : "?";
}

static const char *system_state_name(AlarmLevel level)
{
    if (level == ALARM_SOS) {
        return "SOS";
    }
    if (level == ALARM_IMPACT) {
        return "IMPACT";
    }
    return "SAFE";
}

static bool is_critical_alarm(AlarmLevel level)
{
    return level == ALARM_IMPACT || level == ALARM_SOS;
}

static bool is_obstacle_alarm(AlarmLevel level)
{
    return level == ALARM_LOW || level == ALARM_MED || level == ALARM_HIGH;
}

static AlarmLevel ultrasonic_alarm_level(const UltrasonicStatus *us)
{
    if (us == NULL || !us->valid || us->distance_cm > US_LOW_CM) {
        return ALARM_NONE;
    }
    if (us->distance_cm <= US_HIGH_CM) {
        return ALARM_HIGH;
    }
    if (us->distance_cm <= US_MED_CM) {
        return ALARM_MED;
    }
    return ALARM_LOW;
}

static const char *ultrasonic_alarm_name(AlarmLevel level)
{
    switch (level) {
        case ALARM_LOW:  return "LOW";
        case ALARM_MED:  return "MED";
        case ALARM_HIGH: return "HIGH";
        default:         return "--";
    }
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

    AlarmLevel us_alarm = ultrasonic_alarm_level(&us);
    AlarmLevel current_alarm = alarm_get_level();

    if (us.valid) {
        printf("[STAT] lux=%.1f light=%s acc=%.2fg pitch=%.1f roll=%.1f fall=%s us=%.0fcm obs=%s gps=%c/%02u STATE=%s key=%s\n",
            lux, rgb_led_is_on() ? "ON" : "OFF", mag, pitch, roll,
            fall_state_name(state), us.distance_cm, ultrasonic_alarm_name(us_alarm),
            gps.status, gps.sats, system_state_name(current_alarm), key_name(key));
    } else {
        printf("[STAT] lux=%.1f light=%s acc=%.2fg pitch=%.1f roll=%.1f fall=%s us=-- obs=? gps=%c/%02u STATE=%s key=%s\n",
            lux, rgb_led_is_on() ? "ON" : "OFF", mag, pitch, roll,
            fall_state_name(state), gps.status, gps.sats,
            system_state_name(current_alarm), key_name(key));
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

static void handle_button_event(ButtonEvent btn, KeyID key_id)
{
    const char *key_names[] = {"", "K6(UP)", "K5(RIGHT)", "K4(DOWN)", "K3(LEFT)"};
    const char *name = key_id > 0 && key_id < 5 ? key_names[key_id] : "?";

    if (btn == BUTTON_EVENT_SHORT_CLICK) {
        CANE_LOGI("Key", "%s short press", name);
        return;
    }

    AlarmLevel level = alarm_get_level();
    if (is_critical_alarm(level)) {
        CANE_LOGI("Key", "%s LONG PRESS - clear %s", name, system_state_name(level));
        alarm_set_level(ALARM_NONE);
    } else {
        CANE_LOGI("Key", "%s LONG PRESS - SOS!", name);
        alarm_set_level(ALARM_SOS);
    }
}

static void handle_ultrasonic_alarm(uint32_t *clear_ticks, bool body_active)
{
    UltrasonicStatus us;
    ultrasonic_get_status(&us);

    AlarmLevel current = alarm_get_level();
    if (is_critical_alarm(current)) {
        return;
    }

    if (!body_active) {
        if (is_obstacle_alarm(current)) {
            alarm_set_level(ALARM_NONE);
        }
        *clear_ticks = 0;
        return;
    }

    AlarmLevel target = ultrasonic_alarm_level(&us);
    if (target != ALARM_NONE) {
        *clear_ticks = 0;
        if (current != target) {
            alarm_set_level(target);
        }
        return;
    }

    if (is_obstacle_alarm(current)) {
        if (*clear_ticks < US_CLEAR_TICKS) {
            (*clear_ticks)++;
        }
        if (*clear_ticks >= US_CLEAR_TICKS) {
            alarm_set_level(ALARM_NONE);
            *clear_ticks = 0;
        }
    } else {
        *clear_ticks = 0;
    }
}

static void handle_night_light(uint32_t night_light_ticks)
{
    if (alarm_get_level() != ALARM_NONE) {
        return;
    }

    if (bh1750_is_night() && night_light_ticks > 0) {
        if (!rgb_led_is_on()) {
            rgb_led_night_on();
        }
    } else if (rgb_led_is_on()) {
        rgb_led_night_off();
    }
}

static void cane_main_task(void *arg)
{
    uint32_t ret;
    double lux = 0.0;
    int error_count = 0;
    uint32_t tick = 0;
    uint32_t night_light_ticks = 0;
    uint32_t us_clear_ticks = 0;
    UINT64 last_stat_tick = 0;

    (void)arg;
    CANE_LOGI("Cane", "=== Smart Cane v0.6 ===");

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
        if (tick % LIGHT_SAMPLE_TICKS == 0) {
            ret = bh1750_read_lux(&lux);
            if (ret == BH1750_OK) {
                error_count = 0;
            } else {
                error_count++;
                if (error_count > 10) {
                    CANE_LOGE("Cane", "BH1750 failed >10 times, stopping");
                    break;
                }
            }
        }

        KeyID key_id = KEY_NONE;
        ButtonEvent btn = button_scan(&key_id);
        gps_tick();

        if (btn != BUTTON_EVENT_NONE) {
            handle_button_event(btn, key_id);
        }

        fall_detect_tick();

        if (body_sensor_check()) {
            CANE_LOGI("Cane", "Body detected! (total: %u)", body_sensor_get_count());
            night_light_ticks = NIGHT_LIGHT_HOLD_TICKS;
        }
        if (night_light_ticks > 0) {
            night_light_ticks--;
        }

        handle_ultrasonic_alarm(&us_clear_ticks, body_sensor_is_active());
        handle_night_light(night_light_ticks);

        if (tick % 10 == 0) {
            short accel[3];
            float mag, magRaw, pitch, roll;
            int state;
            fall_detect_get_data(accel, &mag, &magRaw, &pitch, &roll, &state);

            const char *st[] = {"IDLE","FALL","HIT","CHK","WAIT","ALARM"};
            const char *sn = state >= 0 && state <= 5 ? st[state] : "?";
            display_show_accel(mag, pitch, roll, sn);
        }

        if (tick % LIGHT_SAMPLE_TICKS == 0) {
            display_show_status((float)lux, rgb_led_is_on());
        }

        if (LOS_Tick2MS((UINT32)(LOS_TickCountGet() - last_stat_tick)) >= STAT_INTERVAL_MS) {
            print_status_line(lux, key_id);
            last_stat_tick = LOS_TickCountGet();
        }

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
