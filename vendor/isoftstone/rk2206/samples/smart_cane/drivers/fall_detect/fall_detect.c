/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 跌倒检测实现
 *
 * 状态机：
 *   IDLE → FREE_FALL → IMPACT → TILT_CHECK → PRE_ALARM → ALARMED
 *                      ↑           ↓             ↓
 *                      +--- timeout ---+    cancel if upright
 *
 * 阈值说明（可调）：
 *   FREE_FALL  < 0.35g     — 失重（自由落体）
 *   IMPACT     > 3.0g      — 撞击（加速度突增）
 *   TILT       > 45°       — 倾斜（姿态变化）
 *   CONFIRM_MS = 2000ms    — 2 秒确认窗口
 */

#include "fall_detect.h"
#include "mpu6050.h"
#include "alarm.h"
#include "smart_cane.h"

#include <math.h>

/* ---------- 可调阈值 ---------- */
#define FREE_FALL_G         0.35f   // 自由落体阈值 (g)
#define IMPACT_G            3.0f    // 撞击阈值 (g)
#define TILT_ANGLE          45.0f   // 倾斜角度阈值 (°)
#define CANCEL_ANGLE        30.0f   // 取消报警角度 (°)
#define CONFIRM_TICKS       100     // 2 秒确认窗口 (20ms × 100)
#define SAMPLE_INTERVAL     3       // 每 3 个 tick 采样一次 (~60Hz)

/* ---------- 加速度灵敏度 ---------- */
#define ACCEL_SCALE         16384.0f

/* ---------- 状态机 ---------- */
typedef enum {
    ST_IDLE,
    ST_FREE_FALL,
    ST_IMPACT,
    ST_TILT_CHECK,
    ST_PRE_ALARM,
    ST_ALARMED,
} FallState;

static const char *FALL_STATE_NAMES[] = {
    "IDLE", "FREE_FALL", "IMPACT", "TILT_CHECK", "PRE_ALARM", "ALARMED",
};

typedef struct {
    FallState   state;
    int         timer;          // 当前状态计时
    int         sampleTick;     // 降采样计数器
    float       accelMag;       // 当前加速度模值 (g)
    float       pitch, roll;    // 当前姿态角
} FallCtx;

static FallCtx g_fall = {
    .state  = ST_IDLE,
    .timer  = 0,
};

/* ---------- 工具函数 ---------- */

/* 读取加速度并计算模值 */
static float read_magnitude(void)
{
    short accel[3];
    mpu6050_read_accel(accel);

    float ax = (float)accel[0] / ACCEL_SCALE;
    float ay = (float)accel[1] / ACCEL_SCALE;
    float az = (float)accel[2] / ACCEL_SCALE;

    return sqrtf(ax * ax + ay * ay + az * az);
}

/* 读取姿态角 */
static void read_angles(void)
{
    mpu6050_get_angles(&g_fall.pitch, &g_fall.roll);
}

/* ---------- 状态机处理 ---------- */

static void process_idle(void)
{
    g_fall.timer = 0;

    if (g_fall.accelMag < FREE_FALL_G) {
        g_fall.state = ST_FREE_FALL;
        CANE_LOGI("Fall", "FREE_FALL (mag=%.2fg)", g_fall.accelMag);
    }
}

static void process_free_fall(void)
{
    if (g_fall.accelMag > IMPACT_G) {
        /* 自由落体后检测到撞击 */
        g_fall.state = ST_IMPACT;
        g_fall.timer = 0;
        CANE_LOGI("Fall", "IMPACT (mag=%.2fg)", g_fall.accelMag);
        return;
    }

    /* 超时 — 可能只是扔了一下拐杖 */
    g_fall.timer++;
    if (g_fall.timer > 50) {  // ~1秒 (50×20ms)
        g_fall.state = ST_IDLE;
        CANE_LOGI("Fall", "FREE_FALL timeout, back to IDLE");
    }
}

static void process_impact(void)
{
    /* 撞击后等几拍让加速度计稳定 */
    g_fall.timer++;
    if (g_fall.timer < 10) {  // ~200ms
        return;
    }

    /* 检查倾斜角度 */
    read_angles();
    float tilt = fmaxf(fabsf(g_fall.pitch), fabsf(g_fall.roll));

    if (tilt > TILT_ANGLE) {
        g_fall.state = ST_PRE_ALARM;
        g_fall.timer = 0;
        CANE_LOGI("Fall", "TILT confirmed (pitch=%.1f roll=%.1f) → PRE_ALARM",
            g_fall.pitch, g_fall.roll);
    } else {
        /* 撞击后姿态正常 — 不是跌倒 */
        g_fall.state = ST_IDLE;
        CANE_LOGI("Fall", "Impact but upright (tilt=%.1f), back to IDLE", tilt);
    }
}

static void process_pre_alarm(void)
{
    /* 每秒检查一次姿态 */
    if (g_fall.timer % 25 == 0) {
        read_angles();
        float tilt = fmaxf(fabsf(g_fall.pitch), fabsf(g_fall.roll));

        if (tilt < CANCEL_ANGLE) {
            /* 用户重新站起来了 → 取消报警 */
            g_fall.state = ST_IDLE;
            g_fall.timer = 0;
            CANE_LOGI("Fall", "User recovered, alarm cancelled");
            return;
        }
    }

    /* 2 秒后确认跌倒 */
    g_fall.timer++;
    if (g_fall.timer >= CONFIRM_TICKS) {
        g_fall.state = ST_ALARMED;
        CANE_LOGI("Fall", "FALL CONFIRMED! Triggering alarm");
        alarm_set_level(ALARM_HIGH);
    }
}

static void process_alarmed(void)
{
    /* 由用户按键取消报警后自动重置 */
    if (alarm_get_level() == ALARM_NONE) {
        g_fall.state = ST_IDLE;
        g_fall.timer = 0;
        CANE_LOGI("Fall", "Alarm cleared, back to IDLE");
    }
}

/* ---------- 公开 API ---------- */

void fall_detect_init(void)
{
    mpu6050_init();
    g_fall.state = ST_IDLE;
    g_fall.timer = 0;
    g_fall.sampleTick = 0;
    CANE_LOGI("FallDetect", "init OK");
}

void fall_detect_tick(void)
{
    /* 降采样：每 3 个 tick 读一次传感器 (~60Hz) */
    g_fall.sampleTick++;
    if (g_fall.sampleTick < SAMPLE_INTERVAL) {
        return;
    }
    g_fall.sampleTick = 0;

    /* 读取加速度模值 */
    g_fall.accelMag = read_magnitude();

#if SMART_CANE_DEBUG
    /* 每隔一段时间打印状态 */
    static int printTick = 0;
    printTick++;
    if (printTick >= 100) {  // 每 ~2 秒打印一次
        printTick = 0;
        read_angles();
        CANE_LOGI("Fall", "state=%s mag=%.2fg pitch=%.1f roll=%.1f",
            FALL_STATE_NAMES[g_fall.state],
            g_fall.accelMag, g_fall.pitch, g_fall.roll);
    }
#endif

    /* 状态机 */
    switch (g_fall.state) {
        case ST_IDLE:       process_idle();        break;
        case ST_FREE_FALL:  process_free_fall();   break;
        case ST_IMPACT:     process_impact();      break;
        case ST_PRE_ALARM:  process_pre_alarm();   break;
        case ST_ALARMED:    process_alarmed();     break;
    }
}

bool fall_detect_is_fallen(void)
{
    return g_fall.state == ST_ALARMED;
}
