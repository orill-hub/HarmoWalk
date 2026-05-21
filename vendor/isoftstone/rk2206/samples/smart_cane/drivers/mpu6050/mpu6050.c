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
#include <math.h>

#include "iot_i2c.h"
#include "iot_errno.h"
#include "los_task.h"

#define MPU6050_I2C_PORT    EI2C0_M2

/* 加速度灵敏度：±2g → 16384 LSB/g */
#define ACCEL_SCALE          16384.0f

/*
 * I2C 读取一段寄存器
 */
static uint8_t mpu6050_read_buf(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t cmd = reg;
    uint32_t ret = IoTI2cWrite(MPU6050_I2C_PORT, MPU6050_SLAVE_ADDR, &cmd, 1);
    if (ret != IOT_SUCCESS) {
        return ret;
    }
    return IoTI2cRead(MPU6050_I2C_PORT, MPU6050_SLAVE_ADDR, buf, len);
}

/*
 * I2C 写入寄存器
 */
static void mpu6050_write_reg(uint8_t reg, uint8_t data)
{
    uint8_t buf[2] = {reg, data};
    IoTI2cWrite(MPU6050_I2C_PORT, MPU6050_SLAVE_ADDR, buf, 2);
}

void mpu6050_init(void)
{
    IoTI2cInit(MPU6050_I2C_PORT, EI2C_FRE_100K);
    LOS_Msleep(100);

    mpu6050_write_reg(0x6B, 0x80);  // 复位
    LOS_Msleep(200);
    mpu6050_write_reg(0x6B, 0x00);  // 唤醒
    mpu6050_write_reg(0x1A, 0x04);  // 低通滤波
    mpu6050_write_reg(0x1B, 0x00);  // 陀螺仪 ±250°/s
    mpu6050_write_reg(0x1C, 0x00);  // 加速度 ±2g

    printf("[MPU6050] Init OK\n");
}

void mpu6050_read_accel(short data[3])
{
    uint8_t buf[6];
    mpu6050_read_buf(MPU6050_ACC_OUT, buf, 6);
    data[0] = (int16_t)((buf[0] << 8) | buf[1]);
    data[1] = (int16_t)((buf[2] << 8) | buf[3]);
    data[2] = (int16_t)((buf[4] << 8) | buf[5]);
}

void mpu6050_read_gyro(short data[3])
{
    uint8_t buf[6];
    mpu6050_read_buf(MPU6050_GYRO_OUT, buf, 6);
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
