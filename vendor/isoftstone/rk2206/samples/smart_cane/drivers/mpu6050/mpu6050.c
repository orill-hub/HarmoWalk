/*
 * Copyright (c) 2026 SmartCane Team
 *
 * On-board MPU6050 accelerometer driver.
 */

#include "mpu6050.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "iot_errno.h"
#include "iot_i2c.h"
#include "los_task.h"
#include "lz_hardware/i2c.h"

#define MPU6050_I2C_PORT             EI2C0_M2
#define MPU6050_ADDR                 0x68
#define MPU6050_WHO_AM_I_REG         0x75
#define MPU6050_WHO_AM_I_VALUE       0x68

#define MPU6050_PWR_MGMT_1           0x6B
#define MPU6050_CONFIG               0x1A
#define MPU6050_GYRO_CONFIG          0x1B
#define MPU6050_ACCEL_CONFIG         0x1C
#define MPU6050_ACCEL_DATA           0x3B
#define MPU6050_GYRO_DATA            0x43

#define MPU6050_ACCEL_SCALE_4G       8192.0f
#define SELF_TEST_SAMPLES            50U
#define SELF_TEST_INTERVAL_MS        20U
#define SELF_TEST_MIN_G              0.80f
#define SELF_TEST_MAX_G              1.20f
#define SELF_TEST_MIN_COHERENCE      0.85f

static bool g_mpu6050_ready = false;
static float g_stationary_reference[3] = {0.0f, 0.0f, 1.0f};
static bool g_stationary_reference_valid = false;
static uint32_t g_read_fail_count = 0;
static uint32_t g_diag_read_count = 0;

static uint8_t mpu6050_read_buf(uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint8_t cmd = reg;
    return LzI2cReadReg(MPU6050_I2C_PORT, MPU6050_ADDR, &cmd, 1, buf, len);
}

static uint32_t mpu6050_write_reg(uint8_t reg, uint8_t data)
{
    uint8_t buf[2] = {reg, data};
    return IoTI2cWrite(MPU6050_I2C_PORT, MPU6050_ADDR, buf, 2);
}

static bool mpu6050_read_xyz(uint8_t data_reg, short data[3])
{
    uint8_t buf[6] = {0};

    if (mpu6050_read_buf(data_reg, buf, sizeof(buf)) != IOT_SUCCESS) {
        data[0] = 0;
        data[1] = 0;
        data[2] = 0;
        return false;
    }

    data[0] = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    data[1] = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    data[2] = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
    return !(data[0] == 0 && data[1] == 0 && data[2] == 0);
}

static bool mpu6050_probe(void)
{
    uint8_t cmd = MPU6050_WHO_AM_I_REG;
    uint8_t who = 0;

    if (IoTI2cWrite(MPU6050_I2C_PORT, MPU6050_ADDR, &cmd, 1) != IOT_SUCCESS ||
        IoTI2cRead(MPU6050_I2C_PORT, MPU6050_ADDR, &who, 1) != IOT_SUCCESS) {
        printf("[MPU6050] ERROR: no response at I2C addr 0x68\n");
        return false;
    }

    printf("[MPU6050] addr=0x%02X WHO_AM_I=0x%02X\n", MPU6050_ADDR, who);
    if (who != MPU6050_WHO_AM_I_VALUE) {
        printf("[MPU6050] ERROR: expected WHO_AM_I=0x68; disconnect external IMU\n");
        return false;
    }
    return true;
}

static bool mpu6050_configure(void)
{
    uint8_t pwr = 0;
    uint8_t gyro_cfg = 0;
    uint8_t accel_cfg = 0;

    if (mpu6050_write_reg(MPU6050_PWR_MGMT_1, 0x80) != IOT_SUCCESS) {
        return false;
    }
    LOS_Msleep(100);
    if (mpu6050_write_reg(MPU6050_PWR_MGMT_1, 0x00) != IOT_SUCCESS ||
        mpu6050_write_reg(MPU6050_CONFIG, 0x04) != IOT_SUCCESS ||
        mpu6050_write_reg(MPU6050_GYRO_CONFIG, 0x00) != IOT_SUCCESS ||
        mpu6050_write_reg(MPU6050_ACCEL_CONFIG, 0x08) != IOT_SUCCESS) {
        return false;
    }
    LOS_Msleep(10);

    if (mpu6050_read_buf(MPU6050_PWR_MGMT_1, &pwr, 1) != IOT_SUCCESS ||
        mpu6050_read_buf(MPU6050_GYRO_CONFIG, &gyro_cfg, 1) != IOT_SUCCESS ||
        mpu6050_read_buf(MPU6050_ACCEL_CONFIG, &accel_cfg, 1) != IOT_SUCCESS) {
        return false;
    }

    printf("[MPU6050] cfg pwr=0x%02X gyro=0x%02X accel=0x%02X\n",
        pwr, gyro_cfg, accel_cfg);
    return pwr == 0x00 && gyro_cfg == 0x00 && accel_cfg == 0x08;
}

static bool mpu6050_stationary_self_test(void)
{
    float sum_mag_raw = 0.0f;
    float sum_x = 0.0f;
    float sum_y = 0.0f;
    float sum_z = 0.0f;

    for (uint32_t i = 0; i < SELF_TEST_SAMPLES; ++i) {
        short raw[3];
        if (!mpu6050_read_xyz(MPU6050_ACCEL_DATA, raw)) {
            printf("[MPU6050] self-test read failed at sample %u\n",
                (unsigned)i + 1U);
            return false;
        }

        float raw_x = (float)raw[0];
        float raw_y = (float)raw[1];
        float raw_z = (float)raw[2];
        sum_x += raw_x;
        sum_y += raw_y;
        sum_z += raw_z;
        sum_mag_raw += sqrtf(raw_x * raw_x + raw_y * raw_y + raw_z * raw_z);
        LOS_Msleep(SELF_TEST_INTERVAL_MS);
    }

    float mean_mag_raw = sum_mag_raw / (float)SELF_TEST_SAMPLES;
    float mean_x_raw = sum_x / (float)SELF_TEST_SAMPLES;
    float mean_y_raw = sum_y / (float)SELF_TEST_SAMPLES;
    float mean_z_raw = sum_z / (float)SELF_TEST_SAMPLES;
    float mean_vector_raw = sqrtf(mean_x_raw * mean_x_raw +
        mean_y_raw * mean_y_raw + mean_z_raw * mean_z_raw);
    float mean_mag = mean_mag_raw / MPU6050_ACCEL_SCALE_4G;
    float coherence = mean_mag_raw > 1.0f ? mean_vector_raw / mean_mag_raw : 0.0f;

    printf("[MPU6050] self-test mean=%.2fg coherence=%.2f vector=(%.2f,%.2f,%.2f)\n",
        mean_mag, coherence,
        mean_x_raw / MPU6050_ACCEL_SCALE_4G,
        mean_y_raw / MPU6050_ACCEL_SCALE_4G,
        mean_z_raw / MPU6050_ACCEL_SCALE_4G);

    if (mean_mag < SELF_TEST_MIN_G || mean_mag > SELF_TEST_MAX_G ||
        coherence < SELF_TEST_MIN_COHERENCE || mean_vector_raw <= 1.0f) {
        return false;
    }

    g_stationary_reference[0] = mean_x_raw / mean_vector_raw;
    g_stationary_reference[1] = mean_y_raw / mean_vector_raw;
    g_stationary_reference[2] = mean_z_raw / mean_vector_raw;
    g_stationary_reference_valid = true;
    return true;
}

bool mpu6050_init(void)
{
    g_mpu6050_ready = false;
    g_stationary_reference_valid = false;
    g_read_fail_count = 0;
    g_diag_read_count = 0;

    LOS_Msleep(100); /* BH1750 already initialized the shared A0/A1 I2C bus. */
    if (!mpu6050_probe()) {
        return false;
    }
    if (!mpu6050_configure()) {
        printf("[MPU6050] ERROR: configuration did not persist\n");
        return false;
    }

    printf("[MPU6050] data_reg=0x3B range=+-4g scale=8192LSB/g odr=1kHz\n");
    if (!mpu6050_stationary_self_test()) {
        printf("[MPU6050] ERROR: stationary self-test failed; keep cane upright and still\n");
        return false;
    }

    g_mpu6050_ready = true;
    printf("[MPU6050] Init OK addr=0x68\n");
    return true;
}

bool mpu6050_read_accel(short data[3])
{
    if (!g_mpu6050_ready || !mpu6050_read_xyz(MPU6050_ACCEL_DATA, data)) {
        data[0] = 0;
        data[1] = 0;
        data[2] = 0;
        if ((g_read_fail_count++ % 50U) == 0U) {
            printf("[MPU6050] read accel failed, ready=%d\n",
                g_mpu6050_ready ? 1 : 0);
        }
        return false;
    }

    if ((++g_diag_read_count % 50U) == 0U) {
        float ax = (float)data[0] / MPU6050_ACCEL_SCALE_4G;
        float ay = (float)data[1] / MPU6050_ACCEL_SCALE_4G;
        float az = (float)data[2] / MPU6050_ACCEL_SCALE_4G;
        printf("[MPU6050] raw=%d,%d,%d g=%.2f,%.2f,%.2f mag=%.2f\n",
            data[0], data[1], data[2], ax, ay, az,
            sqrtf(ax * ax + ay * ay + az * az));
    }
    return true;
}

void mpu6050_read_gyro(short data[3])
{
    if (!g_mpu6050_ready || !mpu6050_read_xyz(MPU6050_GYRO_DATA, data)) {
        data[0] = 0;
        data[1] = 0;
        data[2] = 0;
    }
}

bool mpu6050_get_angles(float *pitch, float *roll)
{
    short accel[3];
    if (!mpu6050_read_accel(accel)) {
        *pitch = 0.0f;
        *roll = 0.0f;
        return false;
    }

    float ax = (float)accel[0] / MPU6050_ACCEL_SCALE_4G;
    float ay = (float)accel[1] / MPU6050_ACCEL_SCALE_4G;
    float az = (float)accel[2] / MPU6050_ACCEL_SCALE_4G;
    *pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 180.0f / 3.14159f;
    *roll = atan2f(ay, az) * 180.0f / 3.14159f;
    return true;
}

float mpu6050_get_accel_scale(void)
{
    return MPU6050_ACCEL_SCALE_4G;
}

bool mpu6050_get_stationary_reference(float unit[3])
{
    if (!g_mpu6050_ready || !g_stationary_reference_valid || unit == NULL) {
        return false;
    }
    unit[0] = g_stationary_reference[0];
    unit[1] = g_stationary_reference[1];
    unit[2] = g_stationary_reference[2];
    return true;
}
