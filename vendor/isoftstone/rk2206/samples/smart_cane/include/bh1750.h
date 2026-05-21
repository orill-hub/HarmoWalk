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
 */

#ifndef __SMART_CANE_BH1750_H__
#define __SMART_CANE_BH1750_H__

#include <stdint.h>
#include <stdbool.h>

/* BH1750 I2C 地址（ADDR 引脚接 GND 时） */
#define BH1750_ADDR         0x23

/* BH1750 测量模式 */
#define BH1750_POWER_ON     0x01    // 上电
#define BH1750_POWER_OFF    0x00    // 断电
#define BH1750_RESET        0x07    // 重置
#define BH1750_CONT_H_RES   0x10    // 连续高分辨率模式 (1lx, 120ms)
#define BH1750_CONT_H_RES2  0x11    // 连续高分辨率模式2 (0.5lx, 120ms)
#define BH1750_CONT_L_RES   0x13    // 连续低分辨率模式 (4lx, 16ms)
#define BH1750_ONCE_H_RES   0x20    // 单次高分辨率模式
#define BH1750_ONCE_H_RES2  0x21    // 单次高分辨率模式2
#define BH1750_ONCE_L_RES   0x23    // 单次低分辨率模式

/* 夜间模式光照阈值（单位：lux） */
#define BH1750_NIGHT_THRESHOLD  15.0    // 低于此值自动开启夜间照明
#define BH1750_DAY_THRESHOLD    30.0    // 高于此值关闭夜间照明（含迟滞）

/* 返回码 */
#define BH1750_OK       0
#define BH1750_ERR_I2C  1

/**
 * 初始化 BH1750 传感器
 * - 初始化 I2C 总线
 * - 配置为连续高分辨率模式
 * - 返回 0 成功，非 0 失败
 */
uint32_t bh1750_init(void);

/**
 * 读取光照强度
 * @param lux 输出：光照度（勒克斯）
 * @return BH1750_OK 或 BH1750_ERR_I2C
 */
uint32_t bh1750_read_lux(double *lux);

/**
 * 判断是否为夜间环境（光照低于阈值）
 */
bool bh1750_is_night(void);

/**
 * 设置夜间模式切换阈值
 * @param night_thr 夜间阈值（低于此值开灯）
 * @param day_thr 白天阈值（高于此值关灯）
 */
void bh1750_set_threshold(double night_thr, double day_thr);

/**
 * 获取当前阈值配置
 */
void bh1750_get_threshold(double *night_thr, double *day_thr);

#endif /* __SMART_CANE_BH1750_H__ */
