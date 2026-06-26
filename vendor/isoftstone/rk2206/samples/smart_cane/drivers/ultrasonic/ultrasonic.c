/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#include "ultrasonic.h"

#include "iot_gpio.h"
#include "los_task.h"
#include "smart_cane.h"

#include <sys/time.h>
#include <unistd.h>

#define ULTRASONIC_TRIG_GPIO      GPIO0_PB2   /* B2 */
#define ULTRASONIC_ECHO_GPIO      GPIO0_PB3   /* B3 */
#define ULTRASONIC_INTERVAL_MS    500
#define ULTRASONIC_TIMEOUT_US     30000       /* about 5m max range */
#define ULTRASONIC_WARN_CM        80
#define ULTRASONIC_TASK_STACK     2048

static bool g_ultrasonic_started = false;
static UltrasonicStatus g_ultrasonic_status = {0};

static unsigned int now_us(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (unsigned int)(tv.tv_sec * 1000000u + tv.tv_usec);
}

static bool wait_echo_level(IotGpioValue target, unsigned int timeout_us, unsigned int *time_us)
{
    IotGpioValue val = IOT_GPIO_VALUE0;
    unsigned int start = now_us();

    while ((unsigned int)(now_us() - start) < timeout_us) {
        IoTGpioGetInputVal(ULTRASONIC_ECHO_GPIO, &val);
        if (val == target) {
            if (time_us != NULL) {
                *time_us = now_us();
            }
            return true;
        }
    }
    return false;
}

static bool ultrasonic_read_cm(float *distance_cm)
{
    unsigned int echo_start;
    unsigned int echo_end;
    unsigned int pulse_us;

    IoTGpioSetOutputVal(ULTRASONIC_TRIG_GPIO, IOT_GPIO_VALUE0);
    usleep(2);
    IoTGpioSetOutputVal(ULTRASONIC_TRIG_GPIO, IOT_GPIO_VALUE1);
    usleep(10);
    IoTGpioSetOutputVal(ULTRASONIC_TRIG_GPIO, IOT_GPIO_VALUE0);

    if (!wait_echo_level(IOT_GPIO_VALUE1, ULTRASONIC_TIMEOUT_US, &echo_start)) {
        return false;
    }
    if (!wait_echo_level(IOT_GPIO_VALUE0, ULTRASONIC_TIMEOUT_US, &echo_end)) {
        return false;
    }

    pulse_us = echo_end - echo_start;
    *distance_cm = (float)pulse_us / 58.0f;
    return true;
}

static void ultrasonic_task(void *arg)
{
    (void)arg;

    IoTGpioInit(ULTRASONIC_TRIG_GPIO);
    IoTGpioInit(ULTRASONIC_ECHO_GPIO);
    IoTGpioSetDir(ULTRASONIC_TRIG_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(ULTRASONIC_ECHO_GPIO, IOT_GPIO_DIR_IN);
    IoTGpioSetOutputVal(ULTRASONIC_TRIG_GPIO, IOT_GPIO_VALUE0);

    CANE_LOGI("US", "ready: TRIG=B2(GPIO0_PB2), ECHO=B3(GPIO0_PB3)");

    while (1) {
        float distance_cm = 0.0f;
        if (ultrasonic_read_cm(&distance_cm)) {
            g_ultrasonic_status.valid = true;
            g_ultrasonic_status.distance_cm = distance_cm;
            g_ultrasonic_status.obstacle = distance_cm <= ULTRASONIC_WARN_CM;
        } else {
            g_ultrasonic_status.valid = false;
            g_ultrasonic_status.obstacle = false;
            g_ultrasonic_status.timeout_count++;
        }
        LOS_Msleep(ULTRASONIC_INTERVAL_MS);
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
    task.pcName = "ultrasonic";
    task.usTaskPrio = TASK_PRIO_LOW;

    if (LOS_TaskCreate(&tid, &task) != LOS_OK) {
        CANE_LOGE("US", "Task create failed");
        return false;
    }

    g_ultrasonic_started = true;
    return true;
}

void ultrasonic_get_status(UltrasonicStatus *status)
{
    if (status == NULL) {
        return;
    }

    *status = g_ultrasonic_status;
}
