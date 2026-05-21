/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 震动马达驱动实现 — PWM6_M0
 */

#include "vibrator.h"
#include "smart_cane.h"

#include "iot_errno.h"
#include "iot_pwm.h"

/* 通晓板电机 PWM 端口 */
#define VIBRATOR_PWM_PORT   EPWMDEV_PWM6_M0
#define VIBRATOR_FREQ       1000    // 震动马达固定频率 1KHz

static bool g_vibrator_inited = false;
static bool g_vibrator_on = false;

void vibrator_init(void)
{
    if (g_vibrator_inited) return;

    unsigned int ret = IoTPwmInit(VIBRATOR_PWM_PORT);
    if (ret != 0) {
        CANE_LOGE("Vibrator", "IoTPwmInit failed (%u)", ret);
        return;
    }
    g_vibrator_inited = true;
    CANE_LOGI("Vibrator", "init OK (PWM6_M0)");
}

void vibrator_on(uint8_t duty)
{
    if (!g_vibrator_inited) return;
    if (duty > 99) duty = 99;

    unsigned int ret = IoTPwmStart(VIBRATOR_PWM_PORT, duty, VIBRATOR_FREQ);
    if (ret != 0) {
        CANE_LOGE("Vibrator", "IoTPwmStart(%%%u) failed (%u)", duty, ret);
        return;
    }
    g_vibrator_on = true;
}

void vibrator_off(void)
{
    if (!g_vibrator_inited || !g_vibrator_on) return;

    IoTPwmStop(VIBRATOR_PWM_PORT);
    g_vibrator_on = false;
}

bool vibrator_is_on(void)
{
    return g_vibrator_on;
}
