/*
 * Copyright (c) 2026 SmartCane Team
 *
 * 智能拐杖显示模块实现
 */

#include "display.h"
#include "smart_cane.h"

#include "lcd.h"

#define TITLE_COLOR     LCD_RED
#define LABEL_COLOR     LCD_DARKBLUE
#define VALUE_COLOR     LCD_BLACK
#define BG_COLOR        LCD_WHITE
#define WARN_COLOR      LCD_RED

static bool g_lcd_inited = false;
static bool g_first_draw = true;

/* 上次显示的值，用于避免重复刷新 */
static float   g_last_lux    = -1.0f;
static bool    g_last_led    = false;

void display_init(void)
{
    unsigned int ret = lcd_init();
    if (ret != 0) {
        CANE_LOGE("Display", "lcd_init failed (%u)", ret);
        return;
    }
    g_lcd_inited = true;

    /* 清屏画标题 */
    lcd_fill(0, 0, LCD_W, LCD_H, BG_COLOR);
    lcd_show_string(0, 0,  "HarmoWalk v0.6", TITLE_COLOR, BG_COLOR, 16, 0);
    lcd_show_string(0, 18, "----------------", LCD_GRAY, BG_COLOR, 16, 0);

    CANE_LOGI("Display", "init OK (%dx%d)", LCD_W, LCD_H);
}

void display_show_text(uint16_t y, const char *str, uint16_t color)
{
    if (!g_lcd_inited) return;
    lcd_show_string(0, y, (const uint8_t*)str, color, BG_COLOR, 16, 0);
}

void display_clear(void)
{
    if (!g_lcd_inited) return;
    lcd_fill(0, 0, LCD_W, LCD_H, BG_COLOR);
    lcd_show_string(0, 0, "HarmoWalk v0.6", TITLE_COLOR, BG_COLOR, 16, 0);
    lcd_show_string(0, 18, "----------------", LCD_GRAY, BG_COLOR, 16, 0);
    g_first_draw = true;
}

void display_show_status(float lux, bool led_on)
{
    if (!g_lcd_inited) return;

    /* 值没变就不刷新 */
    if (!g_first_draw &&
        lux == g_last_lux &&
        led_on == g_last_led) {
        return;
    }

    g_first_draw = false;
    g_last_lux = lux;
    g_last_led = led_on;

    /* 光照值 */
    char buf[32];
    int len = snprintf(buf, sizeof(buf), "Light: %.1f lux  ", lux);
    if (len > 0) {
        lcd_show_string(0, 40, (const uint8_t*)buf, VALUE_COLOR, BG_COLOR, 16, 0);
    }

    /* LED 状态 */
    if (led_on) {
        lcd_show_string(0, 60, "LED: ON  ", LCD_GREEN, BG_COLOR, 16, 0);
    } else {
        lcd_show_string(0, 60, "LED: OFF ", LCD_GRAY, BG_COLOR, 16, 0);
    }

    /* TODO: 未来显示 WiFi 状态、电量、距离等 */
}

void display_show_accel(float mag, float pitch, float roll, const char *state)
{
    if (!g_lcd_inited) return;

    char buf[32];
    snprintf(buf, sizeof(buf), "Accel: %.2fg      ", mag);
    lcd_show_string(0, 100, (const uint8_t*)buf, VALUE_COLOR, BG_COLOR, 16, 0);

    snprintf(buf, sizeof(buf), "Pitch: %.1f Roll: %.1f  ", pitch, roll);
    lcd_show_string(0, 120, (const uint8_t*)buf, LABEL_COLOR, BG_COLOR, 16, 0);

    snprintf(buf, sizeof(buf), "State: %s       ", state ? state : "?");
    lcd_show_string(0, 140, (const uint8_t*)buf, VALUE_COLOR, BG_COLOR, 16, 0);
}

void display_show_alarm(const char *alarm_name)
{
    if (!g_lcd_inited) return;

    char buf[32];
    snprintf(buf, sizeof(buf), "Alarm: %s  ", alarm_name ? alarm_name : "OFF");
    lcd_show_string(0, 80, (const uint8_t*)buf, WARN_COLOR, BG_COLOR, 16, 0);
}
