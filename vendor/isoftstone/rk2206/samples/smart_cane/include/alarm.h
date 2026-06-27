/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 分级报警模块 — 协调蜂鸣器 + 震动马达
 *
 * 报警级别：
 *   ALARM_LOW   — 轻微：慢速短鸣 + 无/微震动（提示/通知）
 *   ALARM_MED   — 中等：快速短鸣 + 中等震动（远距离障碍警告）
 *   ALARM_HIGH  - ultrasonic near obstacle warning
 *   ALARM_IMPACT - impact/fall event, uses the old HIGH pattern
 *   ALARM_SOS   — SOS：··· --- ··· 国际求救信号
 *
 * 用法：在主循环中每 20ms 调用 alarm_tick()
 */

#ifndef __ALARM_H__
#define __ALARM_H__

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ALARM_NONE = 0,
    ALARM_LOW,
    ALARM_MED,
    ALARM_HIGH,
    ALARM_IMPACT,
    ALARM_SOS,
} AlarmLevel;

/* 报警模式 — 用于配置具体的鸣响节奏 */
typedef struct {
    uint16_t beepOnMs;      // 每次鸣响时长 (ms)
    uint16_t beepOffMs;     // 鸣响间隔 (ms)
    uint16_t repeatCount;   // 重复次数 (0 = 无限循环)
    uint32_t buzzerFreq;    // 蜂鸣器频率 (Hz)
    uint8_t  buzzerDuty;    // 蜂鸣器占空比 (%)
    uint8_t  vibratorDuty;  // 震动马达占空比 (0=关闭)
    uint16_t loopIntervalMs;// 整体循环间隔 (ms)
} AlarmPattern;

void alarm_init(void);
void alarm_set_level(AlarmLevel level);
AlarmLevel alarm_get_level(void);
void alarm_tick(void);

/* 获取预定义报警模式 */
const AlarmPattern* alarm_get_pattern(AlarmLevel level);

#endif /* __ALARM_H__ */
