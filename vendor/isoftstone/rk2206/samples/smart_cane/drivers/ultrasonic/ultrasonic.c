/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#include "ultrasonic.h"

#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "los_task.h"
#include "smart_cane.h"

#include <sys/time.h>
#include <unistd.h>

#define UPPER_TRIG_GPIO              GPIO0_PB0   /* B0 */
#define UPPER_ECHO_GPIO              GPIO0_PB1   /* B1, 5V -> 3.3V divider */
#define LOWER_TRIG_GPIO              GPIO0_PB4   /* B4, RGB blue channel released */
#define LOWER_ECHO_GPIO              GPIO0_PB7   /* B7, 5V -> 3.3V divider */
#define SERVO_PWM_PORT               EPWMDEV_PWM2_M1 /* B6 */
#define SERVO_PWM_HZ                 50U
#define SERVO_LEFT_DUTY              5U          /* Tune on the physical mount */
#define SERVO_FRONT_DUTY             8U
#define SERVO_RIGHT_DUTY             10U
#define SERVO_STEP_MS                120U
#define SERVO_SETTLE_MS              250U
#define SERVO_NORMAL_HOLD_MS         1000U
#define SERVO_OBSTACLE_HOLD_MS       2000U
#define SERVO_OBSTACLE_CM            100.0f
#define SONAR_GUARD_MS               60U
#define ULTRASONIC_TIMEOUT_US         30000U
#define ULTRASONIC_TASK_STACK        3072U

static const UltrasonicDirection g_scan_sequence[] = {
    ULTRASONIC_DIR_FRONT,
    ULTRASONIC_DIR_LEFT,
    ULTRASONIC_DIR_FRONT,
    ULTRASONIC_DIR_RIGHT,
};

static bool g_ultrasonic_started = false;
static volatile bool g_servo_enabled = true;
static UltrasonicStatus g_status = {0};

static unsigned int now_us(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (unsigned int)(tv.tv_sec * 1000000u + tv.tv_usec);
}

static bool wait_echo_level(unsigned int echo_gpio, IotGpioValue target,
                            unsigned int timeout_us, unsigned int *time_us)
{
    IotGpioValue value = IOT_GPIO_VALUE0;
    unsigned int start = now_us();

    while ((unsigned int)(now_us() - start) < timeout_us) {
        IoTGpioGetInputVal(echo_gpio, &value);
        if (value == target) {
            if (time_us != NULL) {
                *time_us = now_us();
            }
            return true;
        }
    }
    return false;
}

static bool ultrasonic_read_cm(unsigned int trig_gpio, unsigned int echo_gpio,
                               float *distance_cm)
{
    unsigned int echo_start;
    unsigned int echo_end;

    IoTGpioSetOutputVal(trig_gpio, IOT_GPIO_VALUE0);
    usleep(2);
    IoTGpioSetOutputVal(trig_gpio, IOT_GPIO_VALUE1);
    usleep(10);
    IoTGpioSetOutputVal(trig_gpio, IOT_GPIO_VALUE0);

    if (!wait_echo_level(echo_gpio, IOT_GPIO_VALUE1, ULTRASONIC_TIMEOUT_US, &echo_start) ||
        !wait_echo_level(echo_gpio, IOT_GPIO_VALUE0, ULTRASONIC_TIMEOUT_US, &echo_end)) {
        return false;
    }

    *distance_cm = (float)(echo_end - echo_start) / 58.0f;
    return true;
}

static unsigned short servo_duty(UltrasonicDirection direction)
{
    /* The servo is mounted in reverse: logical LEFT uses the former RIGHT duty. */
    switch (direction) {
        case ULTRASONIC_DIR_LEFT:  return SERVO_RIGHT_DUTY;
        case ULTRASONIC_DIR_RIGHT: return SERVO_LEFT_DUTY;
        default:                   return SERVO_FRONT_DUTY;
    }
}

static void servo_move_slow(unsigned short *current_duty, unsigned short target_duty)
{
    while (*current_duty != target_duty) {
        if (*current_duty < target_duty) {
            (*current_duty)++;
        } else {
            (*current_duty)--;
        }
        IoTPwmStart(SERVO_PWM_PORT, *current_duty, SERVO_PWM_HZ);
        LOS_Msleep(SERVO_STEP_MS);
    }
}

const char *ultrasonic_direction_name(UltrasonicDirection direction)
{
    switch (direction) {
        case ULTRASONIC_DIR_LEFT:  return "LEFT";
        case ULTRASONIC_DIR_RIGHT: return "RIGHT";
        default:                   return "FRONT";
    }
}

static UltrasonicReading *upper_reading(UltrasonicDirection direction)
{
    switch (direction) {
        case ULTRASONIC_DIR_LEFT:  return &g_status.upper_left;
        case ULTRASONIC_DIR_RIGHT: return &g_status.upper_right;
        default:                   return &g_status.upper_front;
    }
}

static void update_reading(UltrasonicReading *reading, bool valid, float distance_cm)
{
    reading->valid = valid;
    if (valid) {
        reading->distance_cm = distance_cm;
    } else {
        reading->timeout_count++;
    }
}

static void init_sonar_gpio(unsigned int trig_gpio, unsigned int echo_gpio)
{
    IoTGpioInit(trig_gpio);
    IoTGpioInit(echo_gpio);
    IoTGpioSetDir(trig_gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(echo_gpio, IOT_GPIO_DIR_IN);
    IoTGpioSetOutputVal(trig_gpio, IOT_GPIO_VALUE0);
}

static void ultrasonic_task(void *arg)
{
    unsigned int scan_index = 0;
    unsigned short current_duty = SERVO_FRONT_DUTY;
    bool servo_pwm_ready = true;

    (void)arg;
    init_sonar_gpio(UPPER_TRIG_GPIO, UPPER_ECHO_GPIO);
    init_sonar_gpio(LOWER_TRIG_GPIO, LOWER_ECHO_GPIO);

    if (IoTPwmInit(SERVO_PWM_PORT) != IOT_SUCCESS) {
        CANE_LOGE("US", "MG90S PWM init failed on B6");
        g_servo_enabled = false;
        servo_pwm_ready = false;
    } else {
        IoTPwmStart(SERVO_PWM_PORT, current_duty, SERVO_PWM_HZ);
    }

    g_status.started = true;
    CANE_LOGI("US", "upper TRIG=B0 ECHO=B1, lower TRIG=B4 ECHO=B7");
    CANE_LOGI("US", "MG90S B6/PWM2 slow scan: step=120ms hold=1s obstacle=2s");

    while (1) {
        float distance_cm = 0.0f;
        bool servo_enabled = g_servo_enabled;
        UltrasonicDirection direction = servo_enabled ?
            g_scan_sequence[scan_index] : ULTRASONIC_DIR_FRONT;

        if (servo_pwm_ready) {
            servo_move_slow(&current_duty, servo_duty(direction));
        }

        g_status.servo_enabled = servo_enabled;
        g_status.current_direction = direction;
        LOS_Msleep(SERVO_SETTLE_MS);

        bool upper_valid = ultrasonic_read_cm(UPPER_TRIG_GPIO, UPPER_ECHO_GPIO, &distance_cm);
        update_reading(upper_reading(direction), upper_valid, distance_cm);
        unsigned int hold_ms = upper_valid && distance_cm <= SERVO_OBSTACLE_CM ?
            SERVO_OBSTACLE_HOLD_MS : SERVO_NORMAL_HOLD_MS;

        LOS_Msleep(SONAR_GUARD_MS);
        distance_cm = 0.0f;
        bool lower_valid = ultrasonic_read_cm(LOWER_TRIG_GPIO, LOWER_ECHO_GPIO, &distance_cm);
        update_reading(&g_status.lower_front, lower_valid, distance_cm);

        g_status.scan_count++;
        if (servo_enabled) {
            scan_index = (scan_index + 1) %
                (sizeof(g_scan_sequence) / sizeof(g_scan_sequence[0]));
        } else {
            scan_index = 0;
        }

        LOS_Msleep(hold_ms);
    }
}

bool ultrasonic_start(void)
{
    unsigned int tid;
    TSK_INIT_PARAM_S task = {0};

    if (g_ultrasonic_started) {
        return true;
    }

    task.pfnTaskEntry = (TSK_ENTRY_FUNC)ultrasonic_task;
    task.uwStackSize = ULTRASONIC_TASK_STACK;
    task.pcName = "dual ultrasonic";
    task.usTaskPrio = TASK_PRIO_LOW;

    if (LOS_TaskCreate(&tid, &task) != LOS_OK) {
        CANE_LOGE("US", "Task create failed");
        return false;
    }

    g_ultrasonic_started = true;
    return true;
}

void ultrasonic_set_servo_enabled(bool enabled)
{
    g_servo_enabled = enabled;
    if (!enabled) {
        g_status.upper_left.valid = false;
        g_status.upper_right.valid = false;
    }
    CANE_LOGI("US", "servo scan %s", enabled ? "ON" : "OFF");
}

void ultrasonic_get_status(UltrasonicStatus *status)
{
    if (status != NULL) {
        *status = g_status;
    }
}
