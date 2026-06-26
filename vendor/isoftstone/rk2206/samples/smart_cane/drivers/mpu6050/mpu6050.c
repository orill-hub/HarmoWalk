/*
 * Copyright (c) 2026 SmartCane Team
 *
 * MPU6050 六轴传感器驱动实现
 * I2C 接口，读取加速度+陀螺仪，计算姿态角
 *
 * 基于 SDK 示例改造：
 *   - 去掉 read_data 中的 LOS_Msleep(500) 阻塞
 *   - 增加陀螺仪读取
 *   - 增加加速度计姿态解算
 */

#include "mpu6050.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "iot_i2c.h"
#include "iot_errno.h"
#include "los_task.h"

#define MPU6050_I2C_PORT    EI2C0_M2
#define MPU6050_ADDR_ALT    0x69
#define MPU6050_WHO_AM_I    0x75

/* 加速度灵敏度：±4g → 8192 LSB/g */
#define ACCEL_SCALE          8192.0f

static uint8_t g_mpu6050_addr = MPU6050_SLAVE_ADDR;
static bool g_mpu6050_ready = false;
static uint32_t g_read_fail_count = 0;

/*
 * I2C 读取一段寄存器
 */
static uint8_t mpu6050_read_buf(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t cmd = reg;
    uint32_t ret = IoTI2cWrite(MPU6050_I2C_PORT, g_mpu6050_addr, &cmd, 1);
    if (ret != IOT_SUCCESS) {
        return ret;
    }
    return IoTI2cRead(MPU6050_I2C_PORT, g_mpu6050_addr, buf, len);
}

/*
 * I2C 写入寄存器
 */
static uint32_t mpu6050_write_reg(uint8_t reg, uint8_t data)
{
    uint8_t buf[2] = {reg, data};
    return IoTI2cWrite(MPU6050_I2C_PORT, g_mpu6050_addr, buf, 2);
}

static bool mpu6050_probe_addr(uint8_t addr)
{
    uint8_t cmd = MPU6050_WHO_AM_I;
    uint8_t who = 0;

    if (IoTI2cWrite(MPU6050_I2C_PORT, addr, &cmd, 1) != IOT_SUCCESS) {
        return false;
    }
    if (IoTI2cRead(MPU6050_I2C_PORT, addr, &who, 1) != IOT_SUCCESS) {
        return false;
    }

    printf("[MPU6050] addr=0x%02X WHO_AM_I=0x%02X\n", addr, who);
    return who == 0x68;
}

void mpu6050_init(void)
{
    IoTI2cInit(MPU6050_I2C_PORT, EI2C_FRE_100K);
    LOS_Msleep(100);

    if (mpu6050_probe_addr(MPU6050_SLAVE_ADDR)) {
        g_mpu6050_addr = MPU6050_SLAVE_ADDR;
    } else if (mpu6050_probe_addr(MPU6050_ADDR_ALT)) {
        g_mpu6050_addr = MPU6050_ADDR_ALT;
    } else {
        g_mpu6050_ready = false;
        printf("[MPU6050] ERROR: no chip found at 0x68/0x69, check wiring or I2C address conflict\n");
        return;
    }

    mpu6050_write_reg(0x6B, 0x80);  // 复位
    LOS_Msleep(200);
    mpu6050_write_reg(0x6B, 0x00);  // 唤醒
    mpu6050_write_reg(0x1A, 0x04);  // 低通滤波
    mpu6050_write_reg(0x1B, 0x00);  // 陀螺仪 ±250°/s
    mpu6050_write_reg(0x1C, 0x08);  // 加速度 ±4g

    g_mpu6050_ready = true;
    printf("[MPU6050] Init OK addr=0x%02X\n", g_mpu6050_addr);
}

void mpu6050_read_accel(short data[3])
{
    uint8_t buf[6] = {0};
    if (!g_mpu6050_ready || mpu6050_read_buf(MPU6050_ACC_OUT, buf, 6) != IOT_SUCCESS) {
        data[0] = 0;
        data[1] = 0;
        data[2] = 0;
        if ((g_read_fail_count++ % 50) == 0) {
            printf("[MPU6050] read accel failed, ready=%d\n", g_mpu6050_ready ? 1 : 0);
        }
        return;
    }

    data[0] = (int16_t)((buf[0] << 8) | buf[1]);
    data[1] = (int16_t)((buf[2] << 8) | buf[3]);
    data[2] = (int16_t)((buf[4] << 8) | buf[5]);
}

void mpu6050_read_gyro(short data[3])
{
    uint8_t buf[6] = {0};
    if (!g_mpu6050_ready || mpu6050_read_buf(MPU6050_GYRO_OUT, buf, 6) != IOT_SUCCESS) {
        data[0] = 0;
        data[1] = 0;
        data[2] = 0;
        return;
    }

    data[0] = (int16_t)((buf[0] << 8) | buf[1]);
    data[1] = (int16_t)((buf[2] << 8) | buf[3]);
    data[2] = (int16_t)((buf[4] << 8) | buf[5]);
}

/*
 * 基于加速度计计算俯仰角和横滚角
 *   pitch = atan2(-ax, sqrt(ay² + az²))
 *   roll  = atan2(ay, az)
 * 结果单位：度
 */
void mpu6050_get_angles(float *pitch, float *roll)
{
    short accel[3];
    mpu6050_read_accel(accel);

    float ax = (float)accel[0] / ACCEL_SCALE;
    float ay = (float)accel[1] / ACCEL_SCALE;
    float az = (float)accel[2] / ACCEL_SCALE;

    *pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 180.0f / 3.14159f;
    *roll  = atan2f(ay, az) * 180.0f / 3.14159f;
}
