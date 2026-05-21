/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 蜂鸣器驱动实现 — PWM5_M0
 */

#include "buzzer.h"
#include "smart_cane.h"

#include "iot_errno.h"
#include "iot_pwm.h"

/* 通晓板蜂鸣器 PWM 端口 */
#define BUZZER_PWM_PORT     EPWMDEV_PWM5_M0
#define BUZZER_DEFAULT_DUTY 50      // 默认占空比 50%

static bool g_buzzer_inited = false;
static bool g_buzzer_on = false;

void buzzer_init(void)
{
    if (g_buzzer_inited) return;

    unsigned int ret = IoTPwmInit(BUZZER_PWM_PORT);
    if (ret != 0) {
        CANE_LOGE("Buzzer", "IoTPwmInit failed (%u)", ret);
        return;
    }
    g_buzzer_inited = true;
    CANE_LOGI("Buzzer", "init OK (PWM5_M0)");
}

void buzzer_on(uint32_t freq_hz, uint8_t duty)
{
    if (!g_buzzer_inited) return;
    if (duty > 99) duty = 99;
    if (duty == 0) duty = BUZZER_DEFAULT_DUTY;

    /* IoTPwmStart(port, duty, freq) — freq 参数实际是分频系数 */
    unsigned int ret = IoTPwmStart(BUZZER_PWM_PORT, duty, freq_hz);
    if (ret != 0) {
        CANE_LOGE("Buzzer", "IoTPwmStart(%u, %%u) failed (%u)", freq_hz, duty, ret);
        return;
    }
    g_buzzer_on = true;
}

void buzzer_off(void)
{
    if (!g_buzzer_inited || !g_buzzer_on) return;

    IoTPwmStop(BUZZER_PWM_PORT);
    g_buzzer_on = false;
}

bool buzzer_is_on(void)
{
    return g_buzzer_on;
}
