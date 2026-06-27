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
#define IMPACT_G            3.0f    // 撞击阈值 (g)   (±4g 量程可测到)
#define TILT_ANGLE          45.0f   // 倾斜角度阈值 (°)
#define CANCEL_ANGLE        30.0f   // 取消报警角度 (°)
#define CONFIRM_TICKS       100     // 2 秒确认窗口 (20ms × 100)
#define FREE_FALL_TIMEOUT   20      // 自由落体超时 (20 ticks = 0.4s)

/* ---------- 加速度灵敏度 (±4g → 8192 LSB/g) ---------- */
#define ACCEL_SCALE         8192.0f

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
    float       accelMag;       // 当前加速度模值 (g) — 滤波后（用于 FREE_FALL 判定）
    float       accelMagRaw;    // 当前加速度模值 (g) — 原始值（用于 IMPACT 判定）
    float       pitch, roll;    // 当前姿态角
    short       rawAccel[3];    // 最新的加速度原始值
    int         rawState;       // 当前状态编号 (用于外部显示)
} FallCtx;

static FallCtx g_fall = {
    .state  = ST_IDLE,
    .timer  = 0,
};

/* ---------- 工具函数 ---------- */

/* 一阶低通滤波系数 */
#define LP_ALPHA    0.3f        // 新读数权重
static float g_mag_filtered = 1.0f; // 滤波后的模值

/* 读取加速度并计算模值，同时保存滤波后和原始两个值 */
static void read_magnitude(void)
{
    mpu6050_read_accel(g_fall.rawAccel);

    float ax = (float)g_fall.rawAccel[0] / ACCEL_SCALE;
    float ay = (float)g_fall.rawAccel[1] / ACCEL_SCALE;
    float az = (float)g_fall.rawAccel[2] / ACCEL_SCALE;

    float raw = sqrtf(ax * ax + ay * ay + az * az);

    /* 一阶低通：g_filtered = α * raw + (1-α) * g_filtered */
    g_mag_filtered = LP_ALPHA * raw + (1.0f - LP_ALPHA) * g_mag_filtered;

    g_fall.accelMag    = g_mag_filtered;   // 滤波值 → FREE_FALL 判定
    g_fall.accelMagRaw = raw;              // 原始值 → IMPACT 判定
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
        g_fall.state = ST_ALARMED;
        CANE_LOGI("Fall", "TEST IMPACT: FREE_FALL (mag=%.2fg)", g_fall.accelMag);
        if (alarm_get_level() != ALARM_SOS) {
            alarm_set_level(ALARM_IMPACT);
        }
    } else if (g_fall.accelMagRaw > IMPACT_G) {
        g_fall.state = ST_IMPACT;
        g_fall.timer = 0;
        CANE_LOGI("Fall", "IMPACT direct (rawMag=%.2fg)", g_fall.accelMagRaw);
    }
}

static void process_free_fall(void)
{
    if (g_fall.accelMagRaw > IMPACT_G) {
        /* 自由落体后检测到撞击（用原始值，快速响应） */
        g_fall.state = ST_IMPACT;
        g_fall.timer = 0;
        CANE_LOGI("Fall", "IMPACT (rawMag=%.2fg)", g_fall.accelMagRaw);
        return;
    }

    /* 原始值回到正常范围 → 大概率是误触发，提前退出 */
    if (g_fall.accelMagRaw > 0.5f) {
        g_fall.state = ST_IDLE;
        g_fall.timer = 0;
        CANE_LOGI("Fall", "FREE_FALL false (rawMag=%.2fg), back to IDLE", g_fall.accelMagRaw);
        return;
    }

    /* 超时 — 可能只是扔了一下拐杖 */
    g_fall.timer++;
    if (g_fall.timer > FREE_FALL_TIMEOUT) {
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
        if (alarm_get_level() != ALARM_SOS) {
            alarm_set_level(ALARM_IMPACT);
        }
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
    CANE_LOGI("FallDetect", "init OK");
}

void fall_detect_tick(void)
{
    /* 每个 tick 更新加速度和姿态，供跌倒检测、LCD、防跌倒预警共用 */
    read_magnitude();
    read_angles();

    /* 状态机 */
    switch (g_fall.state) {
        case ST_IDLE:       process_idle();        break;
        case ST_FREE_FALL:  process_free_fall();   break;
        case ST_IMPACT:     process_impact();      break;
        case ST_PRE_ALARM:  process_pre_alarm();   break;
        case ST_ALARMED:    process_alarmed();     break;
    }

    g_fall.rawState = (int)g_fall.state;
}

bool fall_detect_is_fallen(void)
{
    return g_fall.state == ST_ALARMED;
}

/* 导出最新数据供显示和打印 */
/* 注意：mag 是滤波值，magRaw 是原始值（IMPACT 判定用） */
void fall_detect_get_data(short accel[3], float *mag, float *magRaw,
                          float *pitch, float *roll, int *state)
{
    if (accel)  { accel[0] = g_fall.rawAccel[0]; accel[1] = g_fall.rawAccel[1]; accel[2] = g_fall.rawAccel[2]; }
    if (mag)    *mag    = g_fall.accelMag;
    if (magRaw) *magRaw = g_fall.accelMagRaw;
    if (pitch)  *pitch  = g_fall.pitch;
    if (roll)   *roll   = g_fall.roll;
    if (state)  *state  = g_fall.rawState;
}
