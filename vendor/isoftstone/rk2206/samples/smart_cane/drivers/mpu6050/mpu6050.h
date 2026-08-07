/*
 * Copyright (c) 2026 SmartCane Team
 *
 * On-board MPU6050 driver (I2C address 0x68).
 */

#ifndef __MPU6050_H__
#define __MPU6050_H__

#include <stdbool.h>
#include <stdint.h>

/* Configure the on-board MPU6050 and run the stationary self-test. */
bool mpu6050_init(void);

/* Read raw acceleration: data[0]=ax, data[1]=ay, data[2]=az (+-4g). */
bool mpu6050_read_accel(short data[3]);

/* Read raw gyroscope values (+-250 degrees/s). */
void mpu6050_read_gyro(short data[3]);

/* Calculate pitch and roll from one acceleration sample. */
bool mpu6050_get_angles(float *pitch, float *roll);

float mpu6050_get_accel_scale(void);
bool mpu6050_get_stationary_reference(float unit[3]);

#endif /* __MPU6050_H__ */
