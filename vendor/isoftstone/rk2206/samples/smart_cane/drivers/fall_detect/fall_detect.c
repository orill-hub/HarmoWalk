/*
 * Copyright (c) 2026 SmartCane Team
 *
 * Fall detection based on final cane posture. Free fall and impact events
 * accelerate confirmation, but neither event can trigger an alarm alone.
 */

#include "fall_detect.h"
#include "mpu6050.h"
#include "alarm.h"
#include "smart_cane.h"

#include <math.h>

#include "los_task.h"

#define MAG_FILTER_ALPHA            0.30f
#define GRAVITY_FILTER_ALPHA        0.35f

#define FREE_FALL_G                 0.55f
#define FREE_FALL_CONFIRM_MS        60U
#define FREE_FALL_IMPACT_G          1.25f
#define DIRECT_IMPACT_G             1.80f
#define FREE_FALL_WAIT_MS           1000U
#define IMPACT_SETTLE_MS            200U
#define EVENT_WINDOW_MS             3000U

#define STABLE_MIN_G                0.55f
#define STABLE_MAX_G                1.35f
#define EVENT_TILT_DEG              45.0f
#define EVENT_CONFIRM_MS            1500U
#define FALLBACK_TILT_DEG           60.0f
#define FALLBACK_CONFIRM_MS         1500U
#define UPRIGHT_DEG                 30.0f
#define UPRIGHT_CANCEL_MS           500U
#define CONTINUITY_GRACE_MS         500U
#define REARM_UPRIGHT_MS            800U
#define MAX_ELAPSED_MS              250U
#define INVALID_SAMPLE_GRACE_MS     500U
#define MAX_PLAUSIBLE_MAG_G         6.50f
#define DIAG_INTERVAL_SAMPLES       50U

typedef enum {
    ST_IDLE,
    ST_FREE_FALL,
    ST_IMPACT,
    ST_TILT_CHECK,
    ST_PRE_ALARM,
    ST_ALARMED,
} FallState;

typedef struct {
    FallState state;
    float accelMag;
    float accelMagRaw;
    float pitch;
    float roll;
    float postureDelta;
    short rawAccel[3];
    int rawState;
    uint32_t stateElapsedMs;
    uint32_t freeFallMs;
    uint32_t eventTiltMs;
    uint32_t fallbackTiltMs;
    uint32_t eventGapMs;
    uint32_t fallbackGapMs;
    uint32_t uprightMs;
} FallCtx;

static FallCtx g_fall = {.state = ST_IDLE};
static bool g_mpu_initialized = false;
static bool g_sensor_ready = false;
static bool g_posture_reference_ready = false;
static float g_upright_unit[3] = {0.0f, 0.0f, 1.0f};
static float g_gravity_unit[3] = {0.0f, 0.0f, 1.0f};
static float g_mag_filtered = 1.0f;
static uint32_t g_last_tick = 0;
static uint32_t g_zero_sample_count = 0;
static uint32_t g_invalid_sample_ms = 0;
static uint32_t g_diag_sample_count = 0;
static bool g_rearm_required = false;
static uint32_t g_rearm_upright_ms = 0;

static float clamp_unit(float value)
{
    if (value > 1.0f) {
        return 1.0f;
    }
    if (value < -1.0f) {
        return -1.0f;
    }
    return value;
}

static uint32_t elapsed_ms(void)
{
    uint32_t now = LOS_TickCountGet();
    uint32_t elapsed = LOS_Tick2MS((UINT32)(now - g_last_tick));
    g_last_tick = now;
    return elapsed > MAX_ELAPSED_MS ? MAX_ELAPSED_MS : elapsed;
}

static void decay_time(uint32_t *value, uint32_t elapsed)
{
    *value = *value > elapsed ? *value - elapsed : 0U;
}

static void clear_event_candidate(void)
{
    g_fall.state = ST_IDLE;
    g_fall.stateElapsedMs = 0;
    g_fall.freeFallMs = 0;
    g_fall.eventTiltMs = 0;
    g_fall.eventGapMs = 0;
    g_fall.uprightMs = 0;
}

static void reset_all_candidates(void)
{
    clear_event_candidate();
    g_fall.fallbackTiltMs = 0;
    g_fall.fallbackGapMs = 0;
}

static void confirm_fall(const char *reason)
{
    g_fall.state = ST_ALARMED;
    g_fall.stateElapsedMs = 0;
    g_fall.freeFallMs = 0;
    g_fall.eventTiltMs = 0;
    g_fall.fallbackTiltMs = 0;
    g_fall.uprightMs = 0;
    CANE_LOGI("Fall", "FALL CONFIRMED path=%s delta=%.1f mag=%.2f",
        reason, g_fall.postureDelta, g_fall.accelMagRaw);
    if (alarm_get_level() != ALARM_SOS) {
        alarm_set_level(ALARM_IMPACT);
    }
}

static bool read_sample(void)
{
    if (!mpu6050_read_accel(g_fall.rawAccel)) {
        return false;
    }
    if (g_fall.rawAccel[0] == 0 && g_fall.rawAccel[1] == 0 &&
        g_fall.rawAccel[2] == 0) {
        if ((g_zero_sample_count++ % 50U) == 0U) {
            CANE_LOGE("Fall", "all-zero acceleration sample rejected");
        }
        return false;
    }

    float accel_scale = mpu6050_get_accel_scale();
    float ax = (float)g_fall.rawAccel[0] / accel_scale;
    float ay = (float)g_fall.rawAccel[1] / accel_scale;
    float az = (float)g_fall.rawAccel[2] / accel_scale;
    float raw_mag = sqrtf(ax * ax + ay * ay + az * az);
    if (!isfinite(raw_mag) || raw_mag > MAX_PLAUSIBLE_MAG_G) {
        CANE_LOGE("Fall", "invalid acceleration raw=%d,%d,%d mag=%.2f",
            g_fall.rawAccel[0], g_fall.rawAccel[1], g_fall.rawAccel[2], raw_mag);
        return false;
    }

    g_fall.pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 180.0f / 3.14159f;
    g_fall.roll = atan2f(ay, az) * 180.0f / 3.14159f;
    g_fall.accelMagRaw = raw_mag;
    g_mag_filtered = MAG_FILTER_ALPHA * raw_mag +
        (1.0f - MAG_FILTER_ALPHA) * g_mag_filtered;
    g_fall.accelMag = g_mag_filtered;

    if (raw_mag >= STABLE_MIN_G && raw_mag <= STABLE_MAX_G) {
        float unit_x = ax / raw_mag;
        float unit_y = ay / raw_mag;
        float unit_z = az / raw_mag;
        g_gravity_unit[0] = GRAVITY_FILTER_ALPHA * unit_x +
            (1.0f - GRAVITY_FILTER_ALPHA) * g_gravity_unit[0];
        g_gravity_unit[1] = GRAVITY_FILTER_ALPHA * unit_y +
            (1.0f - GRAVITY_FILTER_ALPHA) * g_gravity_unit[1];
        g_gravity_unit[2] = GRAVITY_FILTER_ALPHA * unit_z +
            (1.0f - GRAVITY_FILTER_ALPHA) * g_gravity_unit[2];

        float filtered_mag = sqrtf(g_gravity_unit[0] * g_gravity_unit[0] +
            g_gravity_unit[1] * g_gravity_unit[1] +
            g_gravity_unit[2] * g_gravity_unit[2]);
        if (filtered_mag > 0.01f) {
            g_gravity_unit[0] /= filtered_mag;
            g_gravity_unit[1] /= filtered_mag;
            g_gravity_unit[2] /= filtered_mag;
        }
        float dot = g_gravity_unit[0] * g_upright_unit[0] +
            g_gravity_unit[1] * g_upright_unit[1] +
            g_gravity_unit[2] * g_upright_unit[2];
        g_fall.postureDelta = acosf(clamp_unit(dot)) * 180.0f / 3.14159f;
    }

    if ((++g_diag_sample_count % DIAG_INTERVAL_SAMPLES) == 0U) {
        CANE_LOGI("FallDiag",
            "raw=%d,%d,%d mag=%.2f delta=%.1f event=%ums fallback=%ums state=%d",
            g_fall.rawAccel[0], g_fall.rawAccel[1], g_fall.rawAccel[2],
            g_fall.accelMagRaw, g_fall.postureDelta,
            (unsigned)g_fall.eventTiltMs, (unsigned)g_fall.fallbackTiltMs,
            (int)g_fall.state);
    }
    return true;
}

static bool stable_gravity(void)
{
    return g_fall.accelMagRaw >= STABLE_MIN_G &&
        g_fall.accelMagRaw <= STABLE_MAX_G;
}

static void process_fallback(uint32_t elapsed)
{
    bool stable = stable_gravity();

    if (stable && g_fall.postureDelta >= FALLBACK_TILT_DEG) {
        if (g_fall.fallbackTiltMs == 0U) {
            CANE_LOGI("Fall", "DOWN posture candidate delta=%.1f", g_fall.postureDelta);
        }
        g_fall.fallbackGapMs = 0;
        g_fall.fallbackTiltMs += elapsed;
    } else if (g_fall.fallbackTiltMs > 0U) {
        g_fall.fallbackGapMs += elapsed;
        if (g_fall.fallbackGapMs > CONTINUITY_GRACE_MS) {
            CANE_LOGI("Fall", "DOWN posture continuity lost after %ums gap",
                (unsigned)g_fall.fallbackGapMs);
            g_fall.fallbackTiltMs = 0;
            g_fall.fallbackGapMs = 0;
        }
    }

    if (stable && g_fall.postureDelta <= UPRIGHT_DEG) {
        g_fall.uprightMs += elapsed;
        if (g_fall.uprightMs >= UPRIGHT_CANCEL_MS) {
            if (g_fall.state != ST_IDLE || g_fall.fallbackTiltMs > 0U) {
                CANE_LOGI("Fall", "candidate cancelled after %ums upright",
                    (unsigned)g_fall.uprightMs);
            }
            clear_event_candidate();
            g_fall.fallbackTiltMs = 0;
            g_fall.fallbackGapMs = 0;
        }
    } else {
        decay_time(&g_fall.uprightMs, elapsed);
    }

    if (g_fall.fallbackTiltMs >= FALLBACK_CONFIRM_MS) {
        confirm_fall("DOWN_1.5S");
    }
}

static void process_idle(uint32_t elapsed)
{
    if (g_fall.accelMagRaw < FREE_FALL_G) {
        g_fall.freeFallMs += elapsed;
        if (g_fall.freeFallMs >= FREE_FALL_CONFIRM_MS) {
            g_fall.state = ST_FREE_FALL;
            g_fall.stateElapsedMs = 0;
            g_fall.freeFallMs = 0;
            CANE_LOGI("Fall", "FREE_FALL confirmed mag=%.2f", g_fall.accelMagRaw);
        }
        return;
    }
    decay_time(&g_fall.freeFallMs, elapsed);

    if (g_fall.accelMagRaw > DIRECT_IMPACT_G) {
        g_fall.state = ST_IMPACT;
        g_fall.stateElapsedMs = 0;
        g_fall.eventTiltMs = 0;
        CANE_LOGI("Fall", "IMPACT direct candidate mag=%.2f", g_fall.accelMagRaw);
    }
}

static void process_free_fall(uint32_t elapsed)
{
    g_fall.stateElapsedMs += elapsed;
    if (g_fall.accelMagRaw > FREE_FALL_IMPACT_G) {
        g_fall.state = ST_IMPACT;
        g_fall.stateElapsedMs = 0;
        g_fall.eventTiltMs = 0;
        CANE_LOGI("Fall", "IMPACT after free fall mag=%.2f", g_fall.accelMagRaw);
        return;
    }
    if (g_fall.stateElapsedMs >= FREE_FALL_WAIT_MS) {
        CANE_LOGI("Fall", "FREE_FALL event expired; down-posture fallback remains active");
        clear_event_candidate();
    }
}

static void process_impact(uint32_t elapsed)
{
    g_fall.stateElapsedMs += elapsed;
    if (g_fall.stateElapsedMs >= IMPACT_SETTLE_MS) {
        g_fall.state = ST_PRE_ALARM;
        g_fall.stateElapsedMs = 0;
        g_fall.eventTiltMs = 0;
        CANE_LOGI("Fall", "impact settled; observing posture for 3s");
    }
}

static void process_pre_alarm(uint32_t elapsed)
{
    g_fall.stateElapsedMs += elapsed;
    if (stable_gravity() && g_fall.postureDelta >= EVENT_TILT_DEG) {
        g_fall.eventGapMs = 0;
        g_fall.eventTiltMs += elapsed;
    } else if (g_fall.eventTiltMs > 0U) {
        g_fall.eventGapMs += elapsed;
        if (g_fall.eventGapMs > CONTINUITY_GRACE_MS) {
            g_fall.eventTiltMs = 0;
            g_fall.eventGapMs = 0;
        }
    }

    if (g_fall.eventTiltMs >= EVENT_CONFIRM_MS) {
        confirm_fall("EVENT_1.5S");
        return;
    }
    if (g_fall.stateElapsedMs >= EVENT_WINDOW_MS) {
        CANE_LOGI("Fall", "event posture window expired delta=%.1f accumulated=%ums",
            g_fall.postureDelta, (unsigned)g_fall.eventTiltMs);
        clear_event_candidate();
    }
}

static void process_alarmed(void)
{
    if (alarm_get_level() == ALARM_NONE) {
        reset_all_candidates();
        g_rearm_required = true;
        g_rearm_upright_ms = 0;
        CANE_LOGI("Fall", "alarm cleared; return upright to rearm");
    }
}

static bool process_rearm(uint32_t elapsed)
{
    if (!g_rearm_required) {
        return true;
    }
    if (stable_gravity() && g_fall.postureDelta <= UPRIGHT_DEG) {
        g_rearm_upright_ms += elapsed;
        if (g_rearm_upright_ms >= REARM_UPRIGHT_MS) {
            g_rearm_required = false;
            g_rearm_upright_ms = 0;
            CANE_LOGI("Fall", "detector rearmed after upright confirmation");
            return true;
        }
    } else {
        g_rearm_upright_ms = 0;
    }
    return false;
}

void fall_detect_init(void)
{
    g_mpu_initialized = mpu6050_init();
    g_fall = (FallCtx){.state = ST_IDLE};
    g_mag_filtered = 1.0f;
    g_posture_reference_ready = g_mpu_initialized &&
        mpu6050_get_stationary_reference(g_upright_unit);
    g_sensor_ready = g_posture_reference_ready;
    g_gravity_unit[0] = g_upright_unit[0];
    g_gravity_unit[1] = g_upright_unit[1];
    g_gravity_unit[2] = g_upright_unit[2];
    g_rearm_required = false;
    g_rearm_upright_ms = 0;
    g_invalid_sample_ms = 0;
    g_diag_sample_count = 0;
    g_last_tick = LOS_TickCountGet();
    CANE_LOGI("FallDetect", "init %s reference=(%.2f,%.2f,%.2f)",
        g_posture_reference_ready ? "OK" : "FAILED",
        g_upright_unit[0], g_upright_unit[1], g_upright_unit[2]);
}

void fall_detect_tick(void)
{
    uint32_t elapsed = elapsed_ms();

    if (!g_mpu_initialized) {
        g_sensor_ready = false;
        return;
    }
    if (!read_sample()) {
        g_invalid_sample_ms += elapsed;
        if (g_invalid_sample_ms > INVALID_SAMPLE_GRACE_MS) {
            if (g_sensor_ready) {
                CANE_LOGE("Fall", "sensor invalid for %ums; candidates reset",
                    (unsigned)g_invalid_sample_ms);
            }
            g_sensor_ready = false;
            reset_all_candidates();
        }
        g_fall.rawState = (int)g_fall.state;
        return;
    }
    if (g_invalid_sample_ms > 0U) {
        CANE_LOGI("Fall", "sensor recovered after %ums gap",
            (unsigned)g_invalid_sample_ms);
        g_invalid_sample_ms = 0;
    }
    g_sensor_ready = g_posture_reference_ready;

    if (!g_posture_reference_ready) {
        reset_all_candidates();
        g_fall.rawState = (int)g_fall.state;
        return;
    }

    if (!process_rearm(elapsed)) {
        g_fall.rawState = (int)g_fall.state;
        return;
    }

    if (g_fall.state == ST_ALARMED) {
        process_alarmed();
        g_fall.rawState = (int)g_fall.state;
        return;
    }

    process_fallback(elapsed);
    if (g_fall.state == ST_ALARMED) {
        g_fall.rawState = (int)g_fall.state;
        return;
    }

    switch (g_fall.state) {
        case ST_IDLE:       process_idle(elapsed);       break;
        case ST_FREE_FALL:  process_free_fall(elapsed);  break;
        case ST_IMPACT:     process_impact(elapsed);     break;
        case ST_PRE_ALARM:  process_pre_alarm(elapsed);  break;
        case ST_TILT_CHECK: clear_event_candidate();     break;
        case ST_ALARMED:    break;
    }
    g_fall.rawState = (int)g_fall.state;
}

bool fall_detect_is_fallen(void)
{
    return g_fall.state == ST_ALARMED;
}

bool fall_detect_sensor_ready(void)
{
    return g_sensor_ready;
}

void fall_detect_get_data(short accel[3], float *mag, float *magRaw,
                          float *pitch, float *roll, int *state)
{
    if (accel) {
        accel[0] = g_fall.rawAccel[0];
        accel[1] = g_fall.rawAccel[1];
        accel[2] = g_fall.rawAccel[2];
    }
    if (mag) {
        *mag = g_fall.accelMag;
    }
    if (magRaw) {
        *magRaw = g_fall.accelMagRaw;
    }
    if (pitch) {
        *pitch = g_fall.pitch;
    }
    if (roll) {
        *roll = g_fall.roll;
    }
    if (state) {
        *state = g_fall.rawState;
    }
}
