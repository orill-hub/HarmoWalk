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
 *
 * 按键驱动 — ADC 电阻分压式（通晓开发板）
 *
 * 通晓板 4 个按键共用一个 ADC 通道（CH7），通过不同电压区分：
 *   K6 (UP):    ~0.0V  — 短按=状态查询 / 长按=SOS
 *   K5 (RIGHT): ~0.7V  — 预留
 *   K4 (DOWN):  ~1.2V  — 预留
 *   K3 (LEFT):  ~2.5V  — 预留
 */

#ifndef __SMART_CANE_BUTTON_H__
#define __SMART_CANE_BUTTON_H__

#include <stdint.h>
#include <stdbool.h>

/* 按键编号 */
typedef enum {
    KEY_NONE    = 0,
    KEY_UP      = 1,    // K6 (~0V)
    KEY_RIGHT   = 2,    // K5 (~0.7V)
    KEY_DOWN    = 3,    // K4 (~1.2V)
    KEY_LEFT    = 4,    // K3 (~2.5V)
} KeyID;

/* 按键事件 */
typedef enum {
    BUTTON_EVENT_NONE        = 0,
    BUTTON_EVENT_SHORT_CLICK,    // 短按（< 3s）
    BUTTON_EVENT_LONG_PRESS,     // 长按（>= 3s）
} ButtonEvent;

/* 长按判定时间（主循环次数，主循环 ~20ms/次） */
#define LONG_PRESS_LOOP_COUNT   150     // 150 * 20ms = 3s

/**
 * 初始化 ADC 按键
 */
void button_init(void);

/**
 * 按键扫描（需每 ~20ms 调用一次）
 * @param key_id 输出：被按下的按键编号
 * @return 按键事件
 */
ButtonEvent button_scan(KeyID *key_id);

/**
 * 查询当前是否有按键被按住（由驱动内部状态机跟踪，不受 ADC 噪声影响）
 * @return true=有键按住, false=空闲
 */
bool button_is_pressed(void);

/**
 * 检测新按键按下事件（从空闲到确认按下的边缘，每按一次只返回一次 true）
 * 用于需要"新按键按下时立即响应"的场景，如 SOS 取消
 */
bool button_was_new_press(void);

#endif /* __SMART_CANE_BUTTON_H__ */
