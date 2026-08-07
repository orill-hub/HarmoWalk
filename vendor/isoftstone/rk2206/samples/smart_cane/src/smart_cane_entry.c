/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#include "smart_cane.h"
#include "alarm.h"
#include "bh1750.h"
#include "body_sensor.h"
#include "button.h"
#include "buzzer.h"
#include "cane_network.h"
#include "cane_profile.h"
#include "display.h"
#include "fall_detect.h"
#include "lcd.h"
#include "los_tick.h"
#include "nfc_tag.h"
#include "rgb_led.h"
#include "su03t.h"
#include "ultrasonic.h"
#include "vibrator.h"

#define US_SLOW_CM                  100.0f
#define US_MED_CM                   70.0f
#define US_FAST_CM                  40.0f
#define US_STRONG_CM                20.0f
#define SELF_TEST_TICKS             75U     /* 1.5s */
#define LIGHT_SAMPLE_TICKS          5U      /* 100ms */
#define NIGHT_BLINK_TICKS           10U     /* 200ms */
#define STAT_INTERVAL_MS            1000U
#define OBJ_SLOW_PERIOD_TICKS       50U
#define OBJ_MED_PERIOD_TICKS        25U
#define OBJ_FAST_PERIOD_TICKS       12U
#define OBJ_STRONG_PERIOD_TICKS     6U
#define OBJ_VIB_ON_TICKS            5U
#define BODY_BEEP_ON_TICKS          5U
#define FIND_CANE_TICKS             25U
#define OBSTACLE_VOICE_COOLDOWN     75U     /* 1.5s */
#define EMERGENCY_INTRO_DELAY_TICKS 25U     /* 0.5s */
#define EMERGENCY_REPEAT_TICKS      300U    /* 6s */

typedef enum {
    FEEDBACK_NONE = 0,
    FEEDBACK_SLOW,
    FEEDBACK_MED,
    FEEDBACK_FAST,
    FEEDBACK_STRONG,
} FeedbackLevel;

typedef enum {
    OBSTACLE_NONE = 0,
    OBSTACLE_UPPER_LEFT,
    OBSTACLE_UPPER_FRONT,
    OBSTACLE_UPPER_RIGHT,
    OBSTACLE_LOWER_FRONT,
} ObstacleSource;

typedef struct {
    ObstacleSource source;
    FeedbackLevel level;
    float distance_cm;
} SelectedObstacle;

static uint32_t g_find_cane_ticks = 0;
static uint32_t g_obstacle_voice_cooldown = 0;
static ObstacleSource g_last_obstacle_source = OBSTACLE_NONE;
static FeedbackLevel g_last_obstacle_level = FEEDBACK_NONE;
static bool g_last_obstacle_was_person = false;
static AlarmLevel g_last_alarm = ALARM_NONE;
static uint32_t g_emergency_prompt_ticks = 0;
static bool g_network_state_seen = false;
static bool g_last_mqtt_connected = false;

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

static FeedbackLevel reading_feedback_level(const UltrasonicReading *reading)
{
    if (reading == NULL || !reading->valid || reading->distance_cm > US_SLOW_CM) {
        return FEEDBACK_NONE;
    }
    if (reading->distance_cm <= US_STRONG_CM) {
        return FEEDBACK_STRONG;
    }
    if (reading->distance_cm <= US_FAST_CM) {
        return FEEDBACK_FAST;
    }
    if (reading->distance_cm <= US_MED_CM) {
        return FEEDBACK_MED;
    }
    return FEEDBACK_SLOW;
}

static const char *feedback_name(FeedbackLevel level)
{
    static const char *names[] = {"--", "SLOW", "MED", "FAST", "STRONG"};
    return level >= FEEDBACK_NONE && level <= FEEDBACK_STRONG ? names[level] : "?";
}

static int obstacle_priority(ObstacleSource source)
{
    return source == OBSTACLE_LOWER_FRONT ? 2 : 1;
}

static void consider_obstacle(SelectedObstacle *selected, ObstacleSource source,
                              const UltrasonicReading *reading)
{
    FeedbackLevel level = reading_feedback_level(reading);
    if (level == FEEDBACK_NONE) {
        return;
    }

    if (level > selected->level ||
        (level == selected->level && obstacle_priority(source) > obstacle_priority(selected->source)) ||
        (level == selected->level && obstacle_priority(source) == obstacle_priority(selected->source) &&
         reading->distance_cm < selected->distance_cm)) {
        selected->source = source;
        selected->level = level;
        selected->distance_cm = reading->distance_cm;
    }
}

static SelectedObstacle select_obstacle(const UltrasonicStatus *status)
{
    SelectedObstacle selected = {OBSTACLE_NONE, FEEDBACK_NONE, 9999.0f};
    consider_obstacle(&selected, OBSTACLE_LOWER_FRONT, &status->lower_front);
    consider_obstacle(&selected, OBSTACLE_UPPER_LEFT, &status->upper_left);
    consider_obstacle(&selected, OBSTACLE_UPPER_FRONT, &status->upper_front);
    consider_obstacle(&selected, OBSTACLE_UPPER_RIGHT, &status->upper_right);
    return selected;
}

static const char *obstacle_name(ObstacleSource source)
{
    static const char *names[] = {"NONE", "LEFT", "FRONT", "RIGHT", "LOW"};
    return source >= OBSTACLE_NONE && source <= OBSTACLE_LOWER_FRONT ? names[source] : "?";
}

static Su03tPrompt obstacle_prompt(ObstacleSource source)
{
    switch (source) {
        case OBSTACLE_UPPER_LEFT:  return SU03T_PROMPT_LEFT_OBSTACLE;
        case OBSTACLE_UPPER_RIGHT: return SU03T_PROMPT_RIGHT_OBSTACLE;
        case OBSTACLE_LOWER_FRONT: return SU03T_PROMPT_LOW_OBSTACLE;
        default:                   return SU03T_PROMPT_FRONT_OBSTACLE;
    }
}

static const char *fall_state_name(int state)
{
    static const char *names[] = {"IDLE", "FALL", "HIT", "CHK", "WAIT", "ALARM"};
    return state >= 0 && state <= 5 ? names[state] : "?";
}

static float display_distance(const UltrasonicReading *reading)
{
    return reading->valid ? reading->distance_cm : -1.0f;
}

static void print_status_line(double lux, KeyID key)
{
    short accel[3];
    float mag, mag_raw, pitch, roll;
    int state;
    UltrasonicStatus us;
    SelectedObstacle obstacle;

    fall_detect_get_data(accel, &mag, &mag_raw, &pitch, &roll, &state);
    ultrasonic_get_status(&us);
    obstacle = select_obstacle(&us);

    printf("[STAT] lux=%.1f light=%s acc=%.2fg pitch=%.1f roll=%.1f fall=%s mpu=%s "
           "us=L%.0f/F%.0f/R%.0f/LOW%.0f dir=%s servo=%s risk=%s/%s "
           "nfc=%s STATE=%s key=%s\n",
        lux, rgb_led_is_on() ? "ON" : "OFF", mag, pitch, roll, fall_state_name(state),
        fall_detect_sensor_ready() ? "OK" : "ERR",
        display_distance(&us.upper_left), display_distance(&us.upper_front),
        display_distance(&us.upper_right), display_distance(&us.lower_front),
        ultrasonic_direction_name(us.current_direction), us.servo_enabled ? "ON" : "OFF",
        obstacle_name(obstacle.source), feedback_name(obstacle.level),
        nfc_tag_has_ndef() ? "OK" : (nfc_tag_is_ready() ? "RAW" : "ERR"),
        system_state_name(alarm_get_level()), key_name(key));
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

static void handle_button_event(ButtonEvent button, KeyID key_id)
{
    static const char *names[] = {"", "K6(UP)", "K5(RIGHT)", "K4(DOWN)", "K3(LEFT)"};
    const char *name = key_id > 0 && key_id < 5 ? names[key_id] : "?";

    if (button == BUTTON_EVENT_SHORT_CLICK) {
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

static void handle_su03t_event(Su03tEvent event)
{
    switch (event) {
        case SU03T_EVENT_SOS:
            alarm_set_level(ALARM_SOS);
            break;
        case SU03T_EVENT_CANCEL_ALARM:
            if (is_critical_alarm(alarm_get_level())) {
                alarm_set_level(ALARM_NONE);
            }
            break;
        case SU03T_EVENT_FIND_CANE:
            g_find_cane_ticks = FIND_CANE_TICKS;
            su03t_play_prompt(SU03T_PROMPT_REMOTE_LOCATE);
            break;
        case SU03T_EVENT_SPEAK_FAMILY:
            su03t_play_prompt(SU03T_PROMPT_FAMILY);
            break;
        case SU03T_EVENT_SPEAK_PHONE:
            su03t_play_prompt(SU03T_PROMPT_PHONE);
            break;
        case SU03T_EVENT_SPEAK_ADDRESS:
            su03t_play_prompt(SU03T_PROMPT_ADDRESS);
            break;
        case SU03T_EVENT_DEVICE_STATUS:
            su03t_play_prompt(SU03T_PROMPT_DEVICE_STATUS);
            break;
        default:
            break;
    }
}

static void handle_remote_command(const CaneRemoteCommand *command)
{
    bool success = true;

    switch (command->type) {
        case CANE_REMOTE_LOCATE:
            g_find_cane_ticks = FIND_CANE_TICKS;
            su03t_play_prompt(SU03T_PROMPT_REMOTE_LOCATE);
            cane_network_reply("locate", true, "locating");
            break;
        case CANE_REMOTE_STATUS:
            cane_network_reply_status();
            break;
        case CANE_REMOTE_SPEAK_FAMILY:
            success = su03t_play_prompt(SU03T_PROMPT_FAMILY);
            cane_network_reply("speak", success, success ? "guardian prompt played" : "prompt failed");
            break;
        case CANE_REMOTE_SPEAK_PHONE:
            success = su03t_play_prompt(SU03T_PROMPT_PHONE);
            cane_network_reply("speak", success, success ? "phone prompt played" : "prompt failed");
            break;
        case CANE_REMOTE_SPEAK_ADDRESS:
            success = su03t_play_prompt(SU03T_PROMPT_ADDRESS);
            cane_network_reply("speak", success, success ? "address prompt played" : "prompt failed");
            break;
        case CANE_REMOTE_SERVO:
            ultrasonic_set_servo_enabled(command->enabled);
            cane_network_reply("servo", true, command->enabled ? "enabled" : "disabled");
            break;
        default:
            cane_network_reply("unknown", false, "unsupported");
            break;
    }
}

static uint32_t feedback_period_ticks(FeedbackLevel level)
{
    switch (level) {
        case FEEDBACK_SLOW:   return OBJ_SLOW_PERIOD_TICKS;
        case FEEDBACK_MED:    return OBJ_MED_PERIOD_TICKS;
        case FEEDBACK_FAST:   return OBJ_FAST_PERIOD_TICKS;
        case FEEDBACK_STRONG: return OBJ_STRONG_PERIOD_TICKS;
        default:              return 0;
    }
}

static uint8_t feedback_vibrator_duty(FeedbackLevel level)
{
    switch (level) {
        case FEEDBACK_SLOW:   return VIBRATOR_DUTY_LIGHT;
        case FEEDBACK_MED:    return VIBRATOR_DUTY_MEDIUM;
        case FEEDBACK_FAST:
        case FEEDBACK_STRONG: return VIBRATOR_DUTY_STRONG;
        default:              return 0;
    }
}

static uint32_t feedback_buzzer_freq(FeedbackLevel level)
{
    switch (level) {
        case FEEDBACK_SLOW:   return BUZZER_FREQ_LOW;
        case FEEDBACK_MED:    return BUZZER_FREQ_MED;
        case FEEDBACK_FAST:
        case FEEDBACK_STRONG: return BUZZER_FREQ_HIGH;
        default:              return 0;
    }
}

static void handle_distance_vibration(FeedbackLevel level, uint32_t tick)
{
    uint32_t period = feedback_period_ticks(level);
    uint8_t duty = feedback_vibrator_duty(level);

    if (period == 0 || duty == 0) {
        vibrator_off();
    } else if ((tick % period) < OBJ_VIB_ON_TICKS) {
        vibrator_on(duty);
    } else {
        vibrator_off();
    }
}

static void handle_body_beep(bool body_active, FeedbackLevel level, uint32_t tick)
{
    uint32_t period = feedback_period_ticks(level);
    uint32_t frequency = feedback_buzzer_freq(level);

    if (!body_active || period == 0 || frequency == 0) {
        buzzer_off();
    } else if ((tick % period) < BODY_BEEP_ON_TICKS) {
        buzzer_on(frequency, 50);
    } else {
        buzzer_off();
    }
}

static void handle_ultrasonic_feedback(bool body_active, uint32_t tick)
{
    UltrasonicStatus status;
    ultrasonic_get_status(&status);

    if (is_critical_alarm(alarm_get_level())) {
        return;
    }

    SelectedObstacle selected = select_obstacle(&status);
    handle_distance_vibration(selected.level, tick);
    handle_body_beep(body_active, selected.level, tick);

    if (selected.level == FEEDBACK_NONE) {
        g_last_obstacle_source = OBSTACLE_NONE;
        g_last_obstacle_level = FEEDBACK_NONE;
        g_last_obstacle_was_person = false;
        g_obstacle_voice_cooldown = 0;
        return;
    }

    bool new_obstacle = g_last_obstacle_source == OBSTACLE_NONE;
    bool source_changed = (selected.source != g_last_obstacle_source &&
                           g_last_obstacle_source != OBSTACLE_NONE &&
                           selected.source != OBSTACLE_NONE);
    bool changed_to_person = body_active && !g_last_obstacle_was_person;
    bool risk_increased = selected.level > g_last_obstacle_level;
    if (new_obstacle || source_changed || changed_to_person || risk_increased || g_obstacle_voice_cooldown == 0) {
        su03t_play_prompt(body_active ? SU03T_PROMPT_PERSON : obstacle_prompt(selected.source));
        g_obstacle_voice_cooldown = OBSTACLE_VOICE_COOLDOWN;
    }
    g_last_obstacle_source = selected.source;
    g_last_obstacle_level = selected.level;
    g_last_obstacle_was_person = body_active;
}

static void handle_find_cane_feedback(void)
{
    if (g_find_cane_ticks == 0 || is_critical_alarm(alarm_get_level())) {
        return;
    }
    buzzer_on(BUZZER_FREQ_MED, 50);
    vibrator_on(VIBRATOR_DUTY_MEDIUM);
    g_find_cane_ticks--;
}

static void handle_alarm_prompt(void)
{
    AlarmLevel current = alarm_get_level();
    bool current_critical = is_critical_alarm(current);
    bool previous_critical = is_critical_alarm(g_last_alarm);

    if (!current_critical) {
        g_emergency_prompt_ticks = 0;
        g_last_alarm = current;
        return;
    }

    if (!previous_critical) {
        CANE_LOGI("SU03T", "emergency voice start alarm=%s", system_state_name(current));
        su03t_play_prompt(SU03T_PROMPT_SOS_START);
        g_emergency_prompt_ticks = EMERGENCY_INTRO_DELAY_TICKS;
    } else if (g_emergency_prompt_ticks > 0) {
        g_emergency_prompt_ticks--;
    } else {
        CANE_LOGI("SU03T", "emergency voice detail repeat alarm=%s next=%us",
            system_state_name(current), EMERGENCY_REPEAT_TICKS / 50U);
        su03t_play_prompt(SU03T_PROMPT_SOS_SENT);
        g_emergency_prompt_ticks = EMERGENCY_REPEAT_TICKS;
    }
    g_last_alarm = current;
}

static void handle_network_prompt(void)
{
    CaneNetworkStatus status;
    cane_network_get_status(&status);

    if (!g_network_state_seen) {
        g_network_state_seen = true;
        g_last_mqtt_connected = status.mqtt_connected;
        return;
    }
    if (status.mqtt_connected != g_last_mqtt_connected) {
        if (!is_critical_alarm(alarm_get_level())) {
            su03t_play_prompt(status.mqtt_connected ?
                SU03T_PROMPT_DEVICE_CONNECTED : SU03T_PROMPT_NETWORK_FAILED);
        }
        g_last_mqtt_connected = status.mqtt_connected;
    }
}

static void update_network_snapshot(void)
{
    UltrasonicStatus us;
    CaneNetworkSnapshot snapshot;
    ultrasonic_get_status(&us);

    snapshot.servo_enabled = us.servo_enabled;
    snapshot.direction = us.current_direction;
    snapshot.alarm_level = alarm_get_level();
    snapshot.left_valid = us.upper_left.valid;
    snapshot.front_valid = us.upper_front.valid;
    snapshot.right_valid = us.upper_right.valid;
    snapshot.lower_valid = us.lower_front.valid;
    snapshot.left_cm = us.upper_left.distance_cm;
    snapshot.front_cm = us.upper_front.distance_cm;
    snapshot.right_cm = us.upper_right.distance_cm;
    snapshot.lower_cm = us.lower_front.distance_cm;
    cane_network_update_snapshot(&snapshot);
}

static void handle_night_light(uint32_t tick)
{
    bool blink_on = ((tick / NIGHT_BLINK_TICKS) % 2) == 0;
    if (alarm_get_level() != ALARM_NONE) {
        return;
    }
    if (!bh1750_is_night()) {
        if (rgb_led_is_on()) {
            rgb_led_set_color(0, 0, 0);
        }
        return;
    }
    if (blink_on && !rgb_led_is_on()) {
        rgb_led_set_color(RGB_LED_NIGHT_DUTY,
                          RGB_LED_NIGHT_DUTY - 5,
                          RGB_LED_NIGHT_DUTY - 15);
    } else if (!blink_on && rgb_led_is_on()) {
        rgb_led_set_color(0, 0, 0);
    }
}

static void cane_main_task(void *arg)
{
    uint32_t ret;
    double lux = 0.0;
    int error_count = 0;
    uint32_t tick = 0;
    UINT64 last_stat_tick = 0;

    (void)arg;
    CANE_LOGI("Cane", "=== Smart Cane v0.7 servo-dual-us-voice-mqtt ===");
    CANE_LOGI("Profile", "personal profile configured; values redacted");

    bh1750_init();
    rgb_led_init();
    button_init();
    alarm_init();
    display_init();
    fall_detect_init();
    body_sensor_init();
    su03t_init();
    ultrasonic_start();
    if (nfc_tag_init()) {
        nfc_tag_write_default_ndef();
    }
    cane_network_start();

    run_startup_self_test();
    last_stat_tick = LOS_TickCountGet();

    while (1) {
        if (tick % LIGHT_SAMPLE_TICKS == 0) {
            ret = bh1750_read_lux(&lux);
            if (ret == BH1750_OK) {
                error_count = 0;
            } else if (++error_count > 10) {
                CANE_LOGE("Cane", "BH1750 failed >10 times, stopping");
                break;
            }
        }

        KeyID key_id = KEY_NONE;
        ButtonEvent button = button_scan(&key_id);
        Su03tEvent voice_event;
        CaneRemoteCommand remote_command;

        su03t_tick();
        if (button != BUTTON_EVENT_NONE) {
            handle_button_event(button, key_id);
        }
        if (su03t_take_event(&voice_event)) {
            handle_su03t_event(voice_event);
        }
        if (cane_network_take_command(&remote_command)) {
            handle_remote_command(&remote_command);
        }

        fall_detect_tick();
        if (body_sensor_check()) {
            CANE_LOGI("Cane", "Body detected! (total: %u)", body_sensor_get_count());
        }

        update_network_snapshot();
        handle_alarm_prompt();
        handle_network_prompt();
        handle_ultrasonic_feedback(body_sensor_is_active(), tick);
        handle_find_cane_feedback();
        handle_night_light(tick);

        if (g_obstacle_voice_cooldown > 0) {
            g_obstacle_voice_cooldown--;
        }

        if (tick % 10 == 0) {
            short accel[3];
            float mag, mag_raw, pitch, roll;
            int state;
            static const char *states[] = {"IDLE", "FALL", "HIT", "CHK", "WAIT", "ALARM"};
            fall_detect_get_data(accel, &mag, &mag_raw, &pitch, &roll, &state);
            display_show_accel(mag, pitch, roll,
                state >= 0 && state <= 5 ? states[state] : "?");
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
    task.uwStackSize = 10240;
    task.pcName = "smart cane";
    task.usTaskPrio = TASK_PRIO_NORMAL;
    if (LOS_TaskCreate(&tid, &task) != LOS_OK) {
        CANE_LOGE("Cane", "Task create failed!");
        return;
    }
    CANE_LOGI("Cane", "Started, tid=%u", tid);
}

APP_FEATURE_INIT(smart_cane_entry);
