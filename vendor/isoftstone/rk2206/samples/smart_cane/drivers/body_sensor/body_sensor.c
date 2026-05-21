/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 人体感应传感器驱动实现
 * GPIO0_PA3 — 检测到人时输出高电平
 */

#include "body_sensor.h"
#include "smart_cane.h"

#include "iot_errno.h"
#include "iot_gpio.h"

/* 通晓板载人体感应引脚 */
#define BODY_SENSOR_GPIO    GPIO0_PA3

static body_callback_t g_body_callback = NULL;
static volatile bool g_body_detected = false;
static uint32_t g_detect_count = 0;

/*
 * GPIO 中断服务函数
 * 由 IoTGpioRegisterIsrFunc 注册，上升沿触发
 */
static void body_isr_func(void *arg)
{
    (void)arg;
    g_body_detected = true;
    g_detect_count++;
}

void body_sensor_init(void)
{
    /* 初始化 GPIO */
    IoTGpioInit(BODY_SENSOR_GPIO);
    IoTGpioSetDir(BODY_SENSOR_GPIO, IOT_GPIO_DIR_IN);

    /* 注册上升沿中断 */
    unsigned int ret = IoTGpioRegisterIsrFunc(
        BODY_SENSOR_GPIO,
        IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_RISE_LEVEL_HIGH,
        body_isr_func,
        NULL);

    if (ret != IOT_SUCCESS) {
        CANE_LOGE("BodySensor", "RegisterIsrFunc failed (%u)", ret);
        return;
    }

    /* 使能中断 */
    IoTGpioSetIsrMask(BODY_SENSOR_GPIO, FALSE);

    CANE_LOGI("BodySensor", "init OK (GPIO0_PA3)");
}

void body_sensor_set_callback(body_callback_t cb)
{
    g_body_callback = cb;
}

/*
 * 在主循环中调用，检查中断标志并执行回调
 * 返回 true 表示本次 tick 检测到有人
 */
bool body_sensor_check(void)
{
    if (g_body_detected) {
        g_body_detected = false;
        if (g_body_callback) {
            g_body_callback(true);
        }
        return true;
    }
    return false;
}

uint32_t body_sensor_get_count(void)
{
    return g_detect_count;
}
