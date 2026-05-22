/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 跌倒检测模块 — 基于 MPU6050 加速度计
 *
 * 算法：自由落体 → 撞击 → 倾斜确认 → 2 秒防误报 → 触发报警
 * 主循环每 20ms 调用 fall_detect_tick()，内部降采样到 ~50ms
 */

#ifndef __FALL_DETECT_H__
#define __FALL_DETECT_H__

#include <stdbool.h>
#include <stdint.h>

void fall_detect_init(void);
void fall_detect_tick(void);    // 每 20ms 调用一次
bool fall_detect_is_fallen(void);  // 是否已确认跌倒

/* 导出最新传感器数据（供显示和串口打印） */
void fall_detect_get_data(short accel[3], float *mag, float *magRaw,
                          float *pitch, float *roll, int *state);

#endif /* __FALL_DETECT_H__ */
