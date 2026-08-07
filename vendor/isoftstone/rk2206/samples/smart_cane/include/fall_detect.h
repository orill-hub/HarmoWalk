/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 跌倒检测模块 - 基于启动姿态和持续倒地姿态判断。
 * 自由落体/冲击用于加快确认，持续倒地用于兜底。
 */

#ifndef __FALL_DETECT_H__
#define __FALL_DETECT_H__

#include <stdbool.h>
#include <stdint.h>

void fall_detect_init(void);
void fall_detect_tick(void);    // 主循环周期调用，内部使用真实时间
bool fall_detect_is_fallen(void);  // 是否已确认跌倒
bool fall_detect_sensor_ready(void);

/* 导出最新传感器数据（供显示和串口打印） */
void fall_detect_get_data(short accel[3], float *mag, float *magRaw,
                          float *pitch, float *roll, int *state);

#endif /* __FALL_DETECT_H__ */
