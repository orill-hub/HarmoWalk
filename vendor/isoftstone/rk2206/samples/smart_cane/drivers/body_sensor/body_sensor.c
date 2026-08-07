/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 人体感应传感器驱动实现
 * GPIO0_PA3 — 检测到人时输出高电平
 * 带防抖：触发后 3 秒内忽略重复中断
 */

#include "body_sensor.h"
#include "smart_cane.h"

#include "iot_errno.h"
#include "iot_gpio.h"

#define BODY_SENSOR_GPIO    GPIO0_PA3
#define DEBOUNCE_TICKS      50      // 防抖：50 × 20ms = 1 秒
#define ACTIVE_HOLD_TICKS   50      // 短检测脉冲锁存 1 秒

static body_callback_t g_body_callback = NULL;
static volatile bool g_irq_pending = false;
static uint32_t g_detect_count = 0;
static uint32_t g_debounce_timer = 0;
static uint32_t g_active_hold_timer = 0;

/* 中断服务函数 */
static void body_isr_func(void *arg)
{
    (void)arg;
    g_irq_pending = true;
}

void body_sensor_init(void)
{
    IoTGpioInit(BODY_SENSOR_GPIO);
    IoTGpioSetDir(BODY_SENSOR_GPIO, IOT_GPIO_DIR_IN);

    unsigned int ret = IoTGpioRegisterIsrFunc(
        BODY_SENSOR_GPIO,
        IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_RISE_LEVEL_HIGH,
        body_isr_func, NULL);

    if (ret != IOT_SUCCESS) {
        CANE_LOGE("BodySensor", "RegisterIsrFunc failed (%u)", ret);
        return;
    }

    IoTGpioSetIsrMask(BODY_SENSOR_GPIO, FALSE);
    CANE_LOGI("BodySensor", "init OK (GPIO0_PA3)");
}

void body_sensor_set_callback(body_callback_t cb)
{
    g_body_callback = cb;
}

/*
 * 主循环每 20ms 调用
 * 防抖逻辑：触发后 3 秒内不再上报检测事件
 */
bool body_sensor_check(void)
{
    if (g_active_hold_timer > 0) {
        g_active_hold_timer--;
    }

    if (g_debounce_timer > 0) {
        g_debounce_timer--;
    }

    if (g_irq_pending) {
        g_irq_pending = false;
        g_active_hold_timer = ACTIVE_HOLD_TICKS;

        if (g_debounce_timer > 0) {
            return false;
        }

        g_detect_count++;
        g_debounce_timer = DEBOUNCE_TICKS;

        if (g_body_callback) {
            g_body_callback(true);
        }
        return true;
    }
    return false;
}

bool body_sensor_is_active(void)
{
    IotGpioValue val = IOT_GPIO_VALUE0;
    IoTGpioGetInputVal(BODY_SENSOR_GPIO, &val);
    return val == IOT_GPIO_VALUE1 || g_active_hold_timer > 0;
}

uint32_t body_sensor_get_count(void)
{
    return g_detect_count;
}
