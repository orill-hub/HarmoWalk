/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 分级报警模块实现
 *
 * 使用 tick 驱动（每 20ms 由主循环调用 alarm_tick），
 * 无需额外任务。每个模式定义"开-关-重复-间隔"时序，
 * 在主循环时间片中逐拍执行。
 */

#include "alarm.h"
#include "buzzer.h"
#include "vibrator.h"
#include "rgb_led.h"
#include "smart_cane.h"

/* 报警时 LED 闪烁红色 */
#define ALARM_LED_R    99
#define ALARM_LED_G    0
#define ALARM_LED_B    0

#define TICK_MS         20      // 主循环周期
#define MS_TO_TICKS(ms) ((ms) / TICK_MS)

/* ---------- 预定义报警模式 ---------- */

/* 轻微 — 每 2 秒短鸣一次，无震动 */
static const AlarmPattern PATTERN_LOW = {
    .beepOnMs       = 120,
    .beepOffMs      = 1880,
    .repeatCount    = 0,         // 无限
    .buzzerFreq     = 1500,
    .buzzerDuty     = 50,
    .vibratorDuty   = 0,
    .loopIntervalMs = 0,         // 单次模式直接循环
};

/* 中等 — 每秒短鸣两次 + 微震 */
static const AlarmPattern PATTERN_MED = {
    .beepOnMs       = 100,
    .beepOffMs      = 900,
    .repeatCount    = 0,
    .buzzerFreq     = 2000,
    .buzzerDuty     = 60,
    .vibratorDuty   = 0,
    .loopIntervalMs = 0,
};

/* 紧急 — 连续长鸣 + 强震 */
static const AlarmPattern PATTERN_HIGH = {
    .beepOnMs       = 200,
    .beepOffMs      = 300,
    .repeatCount    = 0,
    .buzzerFreq     = 2400,
    .buzzerDuty     = 60,
    .vibratorDuty   = 0,
    .loopIntervalMs = 0,
};

static const AlarmPattern PATTERN_IMPACT = {
    .beepOnMs       = 500,
    .beepOffMs      = 200,
    .repeatCount    = 0,
    .buzzerFreq     = 3000,
    .buzzerDuty     = 70,
    .vibratorDuty   = 80,
    .loopIntervalMs = 0,
};

/*
 * SOS — 国际求救信号
 *   ··· --- ···
 *   点 = 200ms, 划 = 600ms, 字符间隔 = 200ms, 字间隔 = 600ms
 *   完整 SOS: (200+200)*3 + (600+200)*3 + (200+200)*3 + 600 = 5400ms
 *   重复间隔 = 3000ms
 */
#define SOS_DOT_MS      200
#define SOS_DASH_MS     600
#define SOS_GAP_MS      200     // 字符内间隔
#define SOS_CHAR_GAP_MS 600     // 字母间隔（3点后、3划后）
#define SOS_END_GAP_MS  3000    // 重复间隔

static const AlarmPattern PATTERN_SOS = {
    .beepOnMs       = SOS_DOT_MS,
    .beepOffMs      = SOS_GAP_MS,
    .repeatCount    = 3,        // ···
    .buzzerFreq     = 2500,
    .buzzerDuty     = 60,
    .vibratorDuty   = 50,
    .loopIntervalMs = 0,        // SOS 有自己的时序, 见 alarm_tick 特殊处理
};

/* ---------- 状态 ---------- */

typedef enum {
    PHASE_ON,       // 蜂鸣器开 + 震动开
    PHASE_OFF,      // 蜂鸣器关 + 震动关
    PHASE_GAP,      // SOS 字符间间隔
    PHASE_DONE,     // 单次模式结束
} TickPhase;

typedef struct {
    AlarmLevel      level;
    const AlarmPattern *pattern;

    TickPhase       phase;
    int             remainTicks;    // 当前相位剩余 ticks
    int             repeatCounter;  // 已完成重复次数

    /* SOS 专用状态机阶段 */
    int             sosPhase;       // 0=点, 1=划, 2=结束
    int             sosRepeat;      // 当前是第几次点/划 (0~2)
} AlarmCtx;

static AlarmCtx g_alarm = {
    .level      = ALARM_NONE,
    .pattern    = NULL,
    .phase      = PHASE_DONE,
};

/* ---------- 静态函数 ---------- */

static void alarm_stop_output(void)
{
    buzzer_off();
    vibrator_off();
    rgb_led_set_color(0, 0, 0);   // 关灯（报警期间由报警模块控制）
}

/* 打开报警灯光（红色） */
static void alarm_led_on(void)
{
    rgb_led_set_color(ALARM_LED_R, ALARM_LED_G, ALARM_LED_B);
}

/* 进入 ON 相位 */
static void phase_enter_on(const AlarmPattern *p)
{
    if (p->buzzerFreq > 0 && p->buzzerDuty > 0) {
        buzzer_on(p->buzzerFreq, p->buzzerDuty);
    }
    if (p->vibratorDuty > 0) {
        vibrator_on(p->vibratorDuty);
    }
    alarm_led_on();                             // 红灯亮
    g_alarm.phase = PHASE_ON;
    g_alarm.remainTicks = MS_TO_TICKS(p->beepOnMs);
    if (g_alarm.remainTicks < 1) g_alarm.remainTicks = 1;
}

/* 进入 OFF 相位 */
static void phase_enter_off(const AlarmPattern *p)
{
    alarm_stop_output();
    g_alarm.phase = PHASE_OFF;
    g_alarm.remainTicks = MS_TO_TICKS(p->beepOffMs);
    if (g_alarm.remainTicks < 1) g_alarm.remainTicks = 1;
}

/* 进入 SOS 点相位 */
static void phase_enter_sos_dot(void)
{
    buzzer_on(PATTERN_SOS.buzzerFreq, PATTERN_SOS.buzzerDuty);
    if (PATTERN_SOS.vibratorDuty > 0) {
        vibrator_on(PATTERN_SOS.vibratorDuty);
    }
    alarm_led_on();                             // 红灯亮
    g_alarm.phase = PHASE_ON;
    g_alarm.remainTicks = MS_TO_TICKS(SOS_DOT_MS);
}

/* 进入 SOS 划相位 */
static void phase_enter_sos_dash(void)
{
    buzzer_on(PATTERN_SOS.buzzerFreq, PATTERN_SOS.buzzerDuty);
    if (PATTERN_SOS.vibratorDuty > 0) {
        vibrator_on(PATTERN_SOS.vibratorDuty);
    }
    alarm_led_on();                             // 红灯亮
    g_alarm.phase = PHASE_ON;
    g_alarm.remainTicks = MS_TO_TICKS(SOS_DASH_MS);
}

/* 进入 SOP 间隔相位 */
static void phase_enter_sos_gap(void)
{
    alarm_stop_output();
    g_alarm.phase = PHASE_GAP;
}

/* 处理 SOS 状态机 */
static void tick_sos(void)
{
    const int dotTicks   = MS_TO_TICKS(SOS_DOT_MS);
    const int dashTicks  = MS_TO_TICKS(SOS_DASH_MS);
    const int gapTicks   = MS_TO_TICKS(SOS_GAP_MS);
    const int charGapTicks = MS_TO_TICKS(SOS_CHAR_GAP_MS);
    const int endGapTicks  = MS_TO_TICKS(SOS_END_GAP_MS);

    if (g_alarm.remainTicks > 0) {
        g_alarm.remainTicks--;
        return;
    }

    switch (g_alarm.phase) {
        case PHASE_ON:
            /* 鸣响结束 → 进入间隔 */
            g_alarm.sosRepeat++;
            if (g_alarm.sosPhase == 0 && g_alarm.sosRepeat >= 3) {
                /* 3个点打完 → 长间隔切换到划 */
                g_alarm.sosPhase = 1;
                g_alarm.sosRepeat = 0;
                g_alarm.remainTicks = charGapTicks;
                alarm_stop_output();
                g_alarm.phase = PHASE_GAP;
            } else if (g_alarm.sosPhase == 1 && g_alarm.sosRepeat >= 3) {
                /* 3个划打完 → 长间隔切换到点 */
                g_alarm.sosPhase = 2;
                g_alarm.sosRepeat = 0;
                g_alarm.remainTicks = charGapTicks;
                alarm_stop_output();
                g_alarm.phase = PHASE_GAP;
            } else {
                g_alarm.remainTicks = gapTicks;
                alarm_stop_output();
                g_alarm.phase = PHASE_GAP;
            }
            break;

        case PHASE_GAP:
            /* 间隔结束 → 发射下一个符号 */
            if (g_alarm.sosPhase == 0) {
                phase_enter_sos_dot();
            } else if (g_alarm.sosPhase == 1) {
                phase_enter_sos_dash();
            } else {
                /* 完整 SOS 结束 → 长间隔后重复 */
                g_alarm.sosPhase = 0;
                g_alarm.sosRepeat = 0;
                g_alarm.remainTicks = endGapTicks;
                alarm_stop_output();
                g_alarm.phase = PHASE_OFF;
            }
            break;

        case PHASE_OFF:
            /* 结束间隔 → 重新开始 SOS */
            phase_enter_sos_dot();
            break;

        default:
            break;
    }
}

/* 处理标准模式（非 SOS） */
static void tick_normal(void)
{
    if (g_alarm.remainTicks > 0) {
        g_alarm.remainTicks--;
        return;
    }

    const AlarmPattern *p = g_alarm.pattern;

    switch (g_alarm.phase) {
        case PHASE_ON:
            /* 鸣响结束 → 关闭 */
            phase_enter_off(p);
            break;

        case PHASE_OFF:
            /* 沉默结束 → 计数 + 判断是否继续 */
            g_alarm.repeatCounter++;
            if (p->repeatCount > 0 && g_alarm.repeatCounter >= p->repeatCount) {
                /* 达到重复次数 */
                alarm_stop_output();
                g_alarm.phase = PHASE_DONE;
            } else {
                phase_enter_on(p);
            }
            break;

        default:
            break;
    }
}

/* ---------- 公开 API ---------- */

void alarm_init(void)
{
    buzzer_init();
    vibrator_init();
    g_alarm.level = ALARM_NONE;
    g_alarm.phase = PHASE_DONE;
    CANE_LOGI("Alarm", "init OK");
}

const AlarmPattern* alarm_get_pattern(AlarmLevel level)
{
    switch (level) {
        case ALARM_LOW:     return &PATTERN_LOW;
        case ALARM_MED:     return &PATTERN_MED;
        case ALARM_HIGH:    return &PATTERN_HIGH;
        case ALARM_IMPACT:  return &PATTERN_IMPACT;
        case ALARM_SOS:     return &PATTERN_SOS;
        default:            return NULL;
    }
}

void alarm_set_level(AlarmLevel level)
{
    if (level == g_alarm.level) return;

    alarm_stop_output();

    g_alarm.level = level;
    g_alarm.pattern = alarm_get_pattern(level);
    g_alarm.repeatCounter = 0;
    g_alarm.sosPhase = 0;
    g_alarm.sosRepeat = 0;

    if (level == ALARM_NONE || g_alarm.pattern == NULL) {
        g_alarm.phase = PHASE_DONE;
        return;
    }

    /* SOS 从点开始 */
    if (level == ALARM_SOS) {
        phase_enter_sos_dot();
    } else {
        phase_enter_on(g_alarm.pattern);
    }
}

AlarmLevel alarm_get_level(void)
{
    return g_alarm.level;
}

/*
 * 每 20ms 在主循环中调用一次
 * 驱动报警状态机前进
 */
void alarm_tick(void)
{
    if (g_alarm.level == ALARM_NONE) {
        return;
    }
    if (g_alarm.phase == PHASE_DONE) {
        /* 单次模式结束 → 回到 NONE */
        g_alarm.level = ALARM_NONE;
        return;
    }

    if (g_alarm.level == ALARM_SOS) {
        tick_sos();
    } else {
        tick_normal();
    }
}
