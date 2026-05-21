/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 智能拐杖显示模块 — LCD 状态信息展示
 *
 * 在 320x240 横屏 LCD 上显示：
 *   - 标题行
 *   - 光照值 + LED 状态
 *   - 报警状态
 *   - 电池/WiFi 等信息（预留）
 */

#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#include <stdint.h>
#include <stdbool.h>

void display_init(void);
void display_show_status(float lux, bool led_on);
void display_show_accel(float mag, float pitch, float roll, const char *state);
void display_show_alarm(const char *alarm_name);
void display_show_text(uint16_t y, const char *str, uint16_t color);
void display_clear(void);

#endif /* __DISPLAY_H__ */
