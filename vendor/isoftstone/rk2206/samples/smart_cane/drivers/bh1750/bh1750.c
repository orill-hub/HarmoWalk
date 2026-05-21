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
 * BH1750 光照传感器驱动
 *
 * 功能：
 *   - I2C 初始化与 BH1750 配置
 *   - 连续高分辨率模式读取光照值
 *   - 夜间模式自动判断（带迟滞）
 *   - 阈值可配置
 *
 * 接线：
 *   BH1750 SDA → RK2206 GPIO0_PA0 (I2C0)
 *   BH1750 SCL → RK2206 GPIO0_PA1 (I2C0)
 *   BH1750 ADDR → GND（地址 0x23）
 *   BH1750 VCC → 3.3V
 *   BH1750 GND → GND
 */

#include <stdio.h>
#include <string.h>
#include "bh1750.h"
#include "iot_i2c.h"
#include "iot_errno.h"

/* I2C 总线号（通晓开发板 I2C0） */
#define I2C_BUS EI2C0_M2

/* 夜间照明模式阈值（带迟滞防止频繁切换） */
static struct {
    double night_threshold;  // 低于此值进入夜间模式
    double day_threshold;    // 高于此值退出夜间模式
} g_bh1750_config = {
    .night_threshold = BH1750_NIGHT_THRESHOLD,
    .day_threshold   = BH1750_DAY_THRESHOLD,
};

/* 当前是否为夜间模式 */
static bool g_is_night = false;

/***************************************************************
 * bh1750_init
 * 说明: 初始化 I2C 总线并配置 BH1750
 *       使用连续高分辨率模式，分辨率 1lx，测量时间约 120ms
 * 参数: 无
 * 返回: BH1750_OK 成功，BH1750_ERR_I2C 失败
 ***************************************************************/
uint32_t bh1750_init(void)
{
    uint32_t ret;

    /* 初始化 I2C 总线，速率 400KHz */
    ret = IoTI2cInit(I2C_BUS, EI2C_FRE_400K);
    if (ret != IOT_SUCCESS) {
        printf("[BH1750] I2C init failed! ret=%u\n", ret);
        return BH1750_ERR_I2C;
    }

    /* 发送上电命令 */
    uint8_t cmd_power = BH1750_POWER_ON;
    ret = IoTI2cWrite(I2C_BUS, BH1750_ADDR, &cmd_power, 1);
    if (ret != IOT_SUCCESS) {
        printf("[BH1750] Power on failed! ret=%u\n", ret);
        return BH1750_ERR_I2C;
    }

    /* 等待 10ms 稳定 */
    LOS_Msleep(10);

    /* 配置为连续高分辨率模式 */
    uint8_t cmd_mode = BH1750_CONT_H_RES;
    ret = IoTI2cWrite(I2C_BUS, BH1750_ADDR, &cmd_mode, 1);
    if (ret != IOT_SUCCESS) {
        printf("[BH1750] Set mode failed! ret=%u\n", ret);
        return BH1750_ERR_I2C;
    }

    /* 等待首次测量完成（高分辨率模式需 120ms） */
    LOS_Msleep(180);

    printf("[BH1750] Init OK\n");
    return BH1750_OK;
}

/***************************************************************
 * bh1750_read_lux
 * 说明: 读取当前光照强度
 *       连续模式下直接读取 2 字节数据，转换为 lux 值
 * 参数: lux 输出参数，光照度值（勒克斯）
 * 返回: BH1750_OK 成功，BH1750_ERR_I2C 失败
 ***************************************************************/
uint32_t bh1750_read_lux(double *lux)
{
    uint8_t buf[2] = {0};
    uint32_t ret;

    if (lux == NULL) {
        return BH1750_ERR_I2C;
    }

    /* 从 BH1750 读取 2 字节数据 */
    ret = IoTI2cRead(I2C_BUS, BH1750_ADDR, buf, 2);
    if (ret != IOT_SUCCESS) {
        printf("[BH1750] Read failed! ret=%u\n", ret);
        *lux = -1.0;
        return BH1750_ERR_I2C;
    }

    /* 计算光照值：原始值 / 1.2 */
    uint16_t raw = ((uint16_t)buf[0] << 8) | buf[1];
    *lux = (double)raw / 1.2;

    /* 更新夜间模式状态 */
    if (*lux < g_bh1750_config.night_threshold) {
        g_is_night = true;
    } else if (*lux > g_bh1750_config.day_threshold) {
        g_is_night = false;
    }
    /* 在 night_threshold ~ day_threshold 之间保持原状态（迟滞） */

    return BH1750_OK;
}

/***************************************************************
 * bh1750_is_night
 * 说明: 判断当前是否为夜间环境
 *       使用迟滞比较防止频繁切换
 * 返回: true=夜间（需开启照明），false=白天
 ***************************************************************/
bool bh1750_is_night(void)
{
    return g_is_night;
}

/***************************************************************
 * bh1750_set_threshold
 * 说明: 设置夜间模式切换阈值
 * 参数: night_thr 夜间阈值，day_thr 白天阈值
 *       注意：day_thr 应 > night_thr，否则交换
 * 返回: 无
 ***************************************************************/
void bh1750_set_threshold(double night_thr, double day_thr)
{
    if (night_thr > day_thr) {
        /* 交换确保 day_thr > night_thr（迟滞） */
        double tmp = night_thr;
        night_thr = day_thr;
        day_thr = tmp;
    }

    g_bh1750_config.night_threshold = night_thr;
    g_bh1750_config.day_threshold = day_thr;

    printf("[BH1750] Threshold set: night=%.1flx, day=%.1flx\n",
        night_thr, day_thr);
}

/***************************************************************
 * bh1750_get_threshold
 * 说明: 获取当前阈值配置
 * 返回: 无
 ***************************************************************/
void bh1750_get_threshold(double *night_thr, double *day_thr)
{
    if (night_thr != NULL) *night_thr = g_bh1750_config.night_threshold;
    if (day_thr != NULL)   *day_thr = g_bh1750_config.day_threshold;
}
