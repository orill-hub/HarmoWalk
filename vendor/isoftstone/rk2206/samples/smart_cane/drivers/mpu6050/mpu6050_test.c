/*
 * Copyright (c) 2026 SmartCane Team
 *
 * MPU6050 六轴传感器 — 独立测试程序 v1.0
 *
 * 使用方式：
 *   1. 同步到 WSL 对应路径
 *   2. 临时修改 BUILD.gn：将 src/smart_cane_entry.c 替换为本文件路径
 *   3. hb build -f → 烧录 → PuTTY 串口查看输出
 *
 * 输出：
 *   ax/ay/az     — 加速度原始值（±4g → 8192 LSB/g）
 *   g-force      — 加速度幅值（静止时 ≈1.00g）
 *   gx/gy/gz     — 陀螺仪角速度（°/s，±250°/s → 131 LSB/°/s）
 *   pitch/roll   — 姿态角（度，基于加速度计）
 *   TEMP         — 芯片温度（°C）
 */

#include "mpu6050.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "los_task.h"
#include "ohos_init.h"
#include "iot_i2c.h"
#include "iot_errno.h"

/* ── 量程常量 ── */
#define ACCEL_SCALE      8192.0f    /* ±4g */
#define GYRO_SCALE       131.0f     /* ±250°/s */
#define GYRO_SENSITIVITY 131.0f     /* LSB / (°/s) */

/* ── 测试间隔 ── */
#define TEST_INTERVAL_MS  200       /* 5Hz */

/* ── 读取温度（0x41 寄存器） ── */
static float mpu6050_read_temp(void)
{
    uint8_t buf[2];
    uint8_t cmd = 0x41;
    IoTI2cWrite(EI2C0_M2, MPU6050_SLAVE_ADDR, &cmd, 1);
    IoTI2cRead(EI2C0_M2, MPU6050_SLAVE_ADDR, buf, 2);
    short raw = (int16_t)((buf[0] << 8) | buf[1]);
    return (float)raw / 340.0f + 36.53f;
}

/* ── 自检：验证 WHO_AM_I（0x75 寄存器，应返回 0x68） ── */
static bool mpu6050_self_test(void)
{
    uint8_t cmd = 0x75;
    uint8_t who_am_i = 0;
    uint32_t ret;

    ret = IoTI2cWrite(EI2C0_M2, MPU6050_SLAVE_ADDR, &cmd, 1);
    if (ret != IOT_SUCCESS) {
        printf("[MPU6050] I2C write failed (ret=%lu) - check wiring!\n", (unsigned long)ret);
        return false;
    }

    ret = IoTI2cRead(EI2C0_M2, MPU6050_SLAVE_ADDR, &who_am_i, 1);
    if (ret != IOT_SUCCESS) {
        printf("[MPU6050] I2C read failed (ret=%lu) - check wiring!\n", (unsigned long)ret);
        return false;
    }

    printf("[MPU6050] WHO_AM_I = 0x%02X (expected 0x68)\n", who_am_i);

    if (who_am_i != 0x68) {
        printf("[MPU6050] FAIL: unexpected device ID!\n");
        return false;
    }

    printf("[MPU6050] I2C OK, chip detected\n");
    return true;
}

/* ── 主测试任务 ── */
static void mpu6050_test_task(void *arg)
{
    (void)arg;
    uint32_t tick = 0;

    printf("\n");
    printf("╔══════════════════════════════════════════╗\n");
    printf("║   MPU6050 六轴传感器 — 独立测试 v1.0   ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("\n");

    /* 1. I2C 自检 */
    IoTI2cInit(EI2C0_M2, EI2C_FRE_100K);
    LOS_Msleep(50);

    if (!mpu6050_self_test()) {
        printf("[MPU6050] ABORT: chip not responding\n");
        while (1) {
            LOS_Msleep(1000);
        }
    }

    /* 2. 初始化 MPU6050 */
    mpu6050_init();
    LOS_Msleep(100);
    printf("[MPU6050] Accel range: ±4g (8192 LSB/g)\n");
    printf("[MPU6050] Gyro  range: ±250°/s (131 LSB/°/s)\n");
    printf("[MPU6050] Sample rate: 5Hz (200ms)\n");
    printf("\n");

    /* 打印表头 */
    printf("┌──────────┬─────────────────────────────┬──────────────────────┬────────────────┐\n");
    printf("│  Tick    │  Accel (ax/ay/az)   g-force │  Gyro (gx/gy/gz) °/s │  Pitch / Roll  │\n");
    printf("├──────────┼─────────────────────────────┼──────────────────────┼────────────────┤\n");

    /* 3. 主循环 */
    while (1) {
        short accel[3], gyro[3];
        float pitch, roll;
        float temp;

        mpu6050_read_accel(accel);
        mpu6050_read_gyro(gyro);
        mpu6050_get_angles(&pitch, &roll);
        temp = mpu6050_read_temp();

        /* 加速度 → g */
        float ax_g = (float)accel[0] / ACCEL_SCALE;
        float ay_g = (float)accel[1] / ACCEL_SCALE;
        float az_g = (float)accel[2] / ACCEL_SCALE;
        float mag = sqrtf(ax_g * ax_g + ay_g * ay_g + az_g * az_g);

        /* 陀螺仪 → °/s */
        float gx_dps = (float)gyro[0] / GYRO_SCALE;
        float gy_dps = (float)gyro[1] / GYRO_SCALE;
        float gz_dps = (float)gyro[2] / GYRO_SCALE;

        printf("│ %5u    │ %+5d %+5d %+5d  %5.2fg │ "
               "%+6.1f %+6.1f %+6.1f    │ "
               "%+6.1f° %+6.1f° │\n",
               tick,
               accel[0], accel[1], accel[2], mag,
               gx_dps, gy_dps, gz_dps,
               pitch, roll);

        /* 每 25 行（5 秒）重复表头 */
        if (++tick % 25 == 0) {
            printf("├──────────┼─────────────────────────────┼──────────────────────┼────────────────┤\n");
        }

        /* 每秒打印温度 */
        if (tick % 5 == 0) {
            printf("│  TEMP: %.1f°C\n", temp);
        }

        LOS_Msleep(TEST_INTERVAL_MS);
    }
}

/* ── 入口 ── */
void mpu6050_test_entry(void)
{
    unsigned int tid;
    TSK_INIT_PARAM_S task = {0};

    task.pfnTaskEntry = (TSK_ENTRY_FUNC)mpu6050_test_task;
    task.uwStackSize  = 4096;
    task.pcName       = "mpu6050 test";
    task.usTaskPrio   = 24;

    if (LOS_TaskCreate(&tid, &task) != LOS_OK) {
        printf("[MPU6050] Task create failed!\n");
        return;
    }
}

APP_FEATURE_INIT(mpu6050_test_entry);
