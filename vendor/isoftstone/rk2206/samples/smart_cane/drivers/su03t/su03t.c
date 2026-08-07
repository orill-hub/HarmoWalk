/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#include "su03t.h"

#include "iot_errno.h"
#include "iot_uart.h"
#include "smart_cane.h"

#include <stdint.h>
#include <stdio.h>

#define SU03T_UART_ID             EUART2_M1 /* RK2206 B2=RX, B3=TX */
#define SU03T_BAUD_RATE           115200U
#define SU03T_FRAME_SIZE          5U
#define SU03T_EVENT_PREFIX        0x10U

static bool g_ready = false;
static bool g_waiting_event_id = false;
static volatile Su03tEvent g_pending_event = SU03T_EVENT_NONE;

const char *su03t_prompt_name(Su03tPrompt prompt)
{
    static const char *names[] = {
        "NONE", "LEFT_OBSTACLE", "FRONT_OBSTACLE", "RIGHT_OBSTACLE",
        "LOW_OBSTACLE", "SOS_SENT", "REMOTE_LOCATE", "NETWORK_FAILED",
        "DEVICE_CONNECTED", "FAMILY", "PHONE", "ADDRESS", "DEVICE_STATUS",
        "PERSON", "SOS_START"
    };
    return prompt >= SU03T_PROMPT_LEFT_OBSTACLE && prompt <= SU03T_PROMPT_SOS_START ?
        names[prompt] : "UNKNOWN";
}

bool su03t_init(void)
{
    IotUartAttribute attr;
    unsigned int ret;

    IoTUartDeinit(SU03T_UART_ID);
    attr.baudRate = SU03T_BAUD_RATE;
    attr.dataBits = IOT_UART_DATA_BIT_8;
    attr.pad = IOT_FLOW_CTRL_NONE;
    attr.parity = IOT_UART_PARITY_NONE;
    attr.rxBlock = IOT_UART_BLOCK_STATE_NONE_BLOCK;
    attr.stopBits = IOT_UART_STOP_BIT_1;
    attr.txBlock = IOT_UART_BLOCK_STATE_NONE_BLOCK;

    ret = IoTUartInit(SU03T_UART_ID, &attr);
    if (ret != IOT_SUCCESS) {
        CANE_LOGE("SU03T", "UART2 init failed ret=%u", ret);
        return false;
    }

    g_ready = true;
    CANE_LOGI("SU03T", "ready: B2=RX B3=TX 115200 8N1");
    return true;
}

static Su03tEvent event_from_id(uint8_t id)
{
    return id >= SU03T_EVENT_SOS && id <= SU03T_EVENT_DEVICE_STATUS ?
        (Su03tEvent)id : SU03T_EVENT_NONE;
}

void su03t_tick(void)
{
    unsigned char data[32];
    int len;

    if (!g_ready) {
        return;
    }

    len = IoTUartRead(SU03T_UART_ID, data, sizeof(data));
    if (len > 0) {
        printf("[SU03T] RX");
        for (int i = 0; i < len; i++) {
            printf(" %02X", data[i]);
        }
        printf("\n");
    }

    for (int i = 0; i < len; i++) {
        if (!g_waiting_event_id) {
            g_waiting_event_id = data[i] == SU03T_EVENT_PREFIX;
            continue;
        }

        Su03tEvent event = event_from_id(data[i]);
        g_waiting_event_id = false;
        if (event != SU03T_EVENT_NONE) {
            g_pending_event = event;
            CANE_LOGI("SU03T", "voice event=0x%02X%02X", SU03T_EVENT_PREFIX, data[i]);
        }
    }
}

bool su03t_take_event(Su03tEvent *event)
{
    if (event == NULL || g_pending_event == SU03T_EVENT_NONE) {
        return false;
    }

    *event = g_pending_event;
    g_pending_event = SU03T_EVENT_NONE;
    return true;
}

bool su03t_play_prompt(Su03tPrompt prompt)
{
    unsigned char frame[SU03T_FRAME_SIZE] = {0};
    int written;

    if (!g_ready || prompt < SU03T_PROMPT_LEFT_OBSTACLE ||
        prompt > SU03T_PROMPT_SOS_START) {
        return false;
    }

    /* SmartPi UART trigger format: AA 55 <message number> 55 AA. */
    frame[0] = 0xAA;
    frame[1] = 0x55;
    frame[2] = (uint8_t)prompt;
    frame[3] = 0x55;
    frame[4] = 0xAA;

    written = IoTUartWrite(SU03T_UART_ID, frame, sizeof(frame));
    CANE_LOGI("SU03T", "prompt=%u/%s ret=%d", prompt, su03t_prompt_name(prompt), written);
    return written == IOT_SUCCESS;
}

bool su03t_is_ready(void)
{
    return g_ready;
}
