/*
 * Copyright (c) 2026 SmartCane Team
 *
 * MPU6050 六轴传感器驱动（I2C）
 * 基于 SDK 示例增强：加速度+角速度+姿态角
 */

#ifndef __MPU6050_H__
#define __MPU6050_H__

#include <stdint.h>

/* 寄存器地址 */
#define MPU6050_ACC_OUT     0x3B    // 加速度数据起始
#define MPU6050_GYRO_OUT    0x43    // 陀螺仪数据起始
#define MPU6050_SLAVE_ADDR  0x68    // I2C 器件地址

/* 初始化 MPU6050（I2C 100KHz） */
void mpu6050_init(void);

/* 读取加速度原始值 data[0]=ax, data[1]=ay, data[2]=az (±2g → 16384 LSB/g) */
void mpu6050_read_accel(short data[3]);

/* 读取陀螺仪原始值 data[0]=gx, data[1]=gy, data[2]=gz (±250°/s → 131 LSB/°/s) */
void mpu6050_read_gyro(short data[3]);

/*
 * 计算姿态角（基于加速度计）
 *   pitch: 俯仰角 (-90~+90°)
 *   roll:  横滚角 (-180~+180°)
 */
void mpu6050_get_angles(float *pitch, float *roll);

#endif /* __MPU6050_H__ */
