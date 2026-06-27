/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#include "gps.h"

#include "iot_errno.h"
#include "iot_uart.h"
#include "smart_cane.h"

#include <stdlib.h>
#include <string.h>

#define GPS_UART_ID         EUART0_M0   /* B6=RX(GPIO0_PB6), B7=TX(GPIO0_PB7) */
#define GPS_BAUD_RATE       9600
#define GPS_READ_BUF_SIZE   64
#define GPS_LINE_BUF_SIZE   128
#define GPS_NO_DATA_TICKS   250        /* 250 * 20ms = 5s */
#define GPS_VERBOSE_NMEA    0

static bool g_gps_ready = false;
static char g_line[GPS_LINE_BUF_SIZE];
static unsigned int g_line_len = 0;
static unsigned int g_no_data_ticks = 0;
static char g_gps_status = '?';
static unsigned int g_gps_sats = 0;

static bool gps_get_field(const char *line, unsigned int index, char *out, unsigned int out_size)
{
    unsigned int field = 0;
    unsigned int out_len = 0;
    const char *p = line;

    if (out_size == 0) {
        return false;
    }
    out[0] = '\0';

    while (*p != '\0') {
        if (*p == ',' || *p == '*') {
            if (field == index) {
                out[out_len] = '\0';
                return true;
            }
            field++;
            out_len = 0;
            p++;
            continue;
        }

        if (field == index && out_len < out_size - 1) {
            out[out_len++] = *p;
        }
        p++;
    }

    if (field == index) {
        out[out_len] = '\0';
        return true;
    }
    return false;
}

static bool gps_is_type(const char *line, const char *type)
{
    return line[0] == '$' && strncmp(&line[3], type, 3) == 0;
}

static void gps_handle_line(const char *line)
{
    char time[16];
    char fix[4];
    char sats[4];
    char hdop[8];
    char status[4];
    char date[8];

    if (gps_is_type(line, "GGA")) {
        gps_get_field(line, 1, time, sizeof(time));
        gps_get_field(line, 6, fix, sizeof(fix));
        gps_get_field(line, 7, sats, sizeof(sats));
        gps_get_field(line, 8, hdop, sizeof(hdop));
        g_gps_sats = (unsigned int)atoi(sats);
        if (fix[0] != '\0') {
            g_gps_status = fix[0] == '0' ? 'V' : 'A';
        }
#if GPS_VERBOSE_NMEA
        CANE_LOGI("GPS", "GGA time=%s fix=%s sats=%s hdop=%s", time, fix, sats, hdop);
#endif
    } else if (gps_is_type(line, "RMC")) {
        gps_get_field(line, 1, time, sizeof(time));
        gps_get_field(line, 2, status, sizeof(status));
        gps_get_field(line, 9, date, sizeof(date));
        if (status[0] == 'A' || status[0] == 'V') {
            g_gps_status = status[0];
        }
#if GPS_VERBOSE_NMEA
        CANE_LOGI("GPS", "RMC time=%s status=%s date=%s", time, status, date);
#endif
    } else {
        /* 打印所有其他 NMEA 语句（TXT, GSA, GSV, VTG 等） */
#if GPS_VERBOSE_NMEA
        CANE_LOGI("GPS", "%s", line);
#endif
    }
}

bool gps_init(void)
{
    IotUartAttribute attr;
    unsigned int ret;

    IoTUartDeinit(GPS_UART_ID);

    attr.baudRate = GPS_BAUD_RATE;
    attr.dataBits = IOT_UART_DATA_BIT_8;
    attr.pad = IOT_FLOW_CTRL_NONE;
    attr.parity = IOT_UART_PARITY_NONE;
    attr.rxBlock = IOT_UART_BLOCK_STATE_NONE_BLOCK;
    attr.stopBits = IOT_UART_STOP_BIT_1;
    attr.txBlock = IOT_UART_BLOCK_STATE_NONE_BLOCK;

    ret = IoTUartInit(GPS_UART_ID, &attr);
    if (ret != IOT_SUCCESS) {
        CANE_LOGE("GPS", "IoTUartInit failed, ret=%u", ret);
        g_gps_ready = false;
        return false;
    }

    g_gps_ready = true;
    g_line_len = 0;
    g_no_data_ticks = 0;
    g_gps_status = '?';
    g_gps_sats = 0;
    CANE_LOGI("GPS", "UART ready: B6=RX B7=TX 9600 8N1");
    return true;
}

static void gps_push_char(char ch)
{
    if (ch == '$') {
        g_line[0] = ch;
        g_line_len = 1;
        return;
    }

    if (ch == '\r') {
        return;
    }

    if (ch == '\n') {
        if (g_line_len > 0) {
            g_line[g_line_len] = '\0';
            gps_handle_line(g_line);
            g_line_len = 0;
        }
        return;
    }

    if (g_line_len == 0 && ch != '$') {
        return;
    }

    if (g_line_len < GPS_LINE_BUF_SIZE - 1) {
        g_line[g_line_len++] = ch;
    } else {
        g_line_len = 0;
    }
}

void gps_tick(void)
{
    unsigned char buf[GPS_READ_BUF_SIZE];
    int len;

    if (!g_gps_ready) {
        return;
    }

    len = IoTUartRead(GPS_UART_ID, buf, sizeof(buf));
    if (len <= 0) {
        g_no_data_ticks++;
        if (g_no_data_ticks >= GPS_NO_DATA_TICKS) {
            CANE_LOGI("GPS", "no data on B6 yet");
            g_no_data_ticks = 0;
        }
        return;
    }

    g_no_data_ticks = 0;
    for (int i = 0; i < len; i++) {
        gps_push_char((char)buf[i]);
    }
}

void gps_get_status(GpsStatus *status)
{
    if (status == NULL) {
        return;
    }

    status->ready = g_gps_ready;
    status->status = g_gps_status;
    status->sats = g_gps_sats;
    status->no_data_ticks = g_no_data_ticks;
}
