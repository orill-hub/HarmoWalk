/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 人体感应传感器驱动 — 通晓板板载（GPIO0_PA3）
 *
 * 当检测到人体靠近时，输出上升沿中断。
 * 配合 BH1750 夜间照明：有人+暗 → 自动开灯
 */

#ifndef __BODY_SENSOR_H__
#define __BODY_SENSOR_H__

#include <stdint.h>
#include <stdbool.h>

/* 人体感应回调函数类型 */
typedef void (*body_callback_t)(bool detected);

/* 初始化人体感应（GPIO 中断模式，上升沿触发） */
void body_sensor_init(void);

/* 设置检测回调（可选，每次检测到人调用一次） */
void body_sensor_set_callback(body_callback_t cb);

/* 直接读取当前电平（true=有人，false=无人） */
bool body_sensor_check(void);

/* 获取累计检测次数 */
uint32_t body_sensor_get_count(void);

#endif /* __BODY_SENSOR_H__ */
