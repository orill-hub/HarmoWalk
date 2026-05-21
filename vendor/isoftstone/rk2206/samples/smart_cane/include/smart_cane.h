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
 * 智能拐杖 — 主头文件
 * Smart Cane for OpenHarmony (RK2206)
 *
 * 功能模块：
 *   阶段1：LED 照明 + 按键 + 蜂鸣器 + LCD
 *   阶段2：BH1750 + MPU6050 + 超声波 + GPS
 *   阶段3：语音交互
 *   阶段4：指纹/NFC 身份识别
 *   阶段5：WiFi + MQTT + SOS
 */

#ifndef __SMART_CANE_H__
#define __SMART_CANE_H__

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "los_task.h"
#include "ohos_init.h"
#include "cmsis_os.h"

/* 板级引脚定义 */
/* TODO: 根据实际接线补充 */

/* 任务栈大小 */
#define TASK_STACK_SMALL     2048    // 简单任务
#define TASK_STACK_MEDIUM    4096    // 传感器读取
#define TASK_STACK_LARGE     10240   // 网络任务

/* 任务优先级 */
#define TASK_PRIO_LOW        28
#define TASK_PRIO_NORMAL     24
#define TASK_PRIO_HIGH       20

/* 调试打印开关 */
#define SMART_CANE_DEBUG     1

#if SMART_CANE_DEBUG
    #define CANE_LOGI(tag, fmt, ...)         printf("[%s] " fmt "\n", tag, ##__VA_ARGS__)
    #define CANE_LOGE(tag, fmt, ...)         printf("[%s] ERROR: " fmt "\n", tag, ##__VA_ARGS__)
#else
    #define CANE_LOGI(tag, fmt, ...)
    #define CANE_LOGE(tag, fmt, ...)
#endif

#endif /* __SMART_CANE_H__ */
