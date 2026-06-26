/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#include "cane_network.h"

#include "los_task.h"
#include "smart_cane.h"

#include <stdint.h>

#define SMART_CANE_WIFI_ENABLE 0
#define SMART_CANE_WIFI_SSID   ""
#define SMART_CANE_WIFI_PASS   ""
#define NETWORK_TASK_STACK     10240

#if SMART_CANE_WIFI_ENABLE
#include "config_network.h"
#endif

static bool g_network_started = false;
static CaneNetworkStatus g_network_status = {0};

static void network_task(void *arg)
{
    (void)arg;
    g_network_status.wifi_started = true;

#if SMART_CANE_WIFI_ENABLE
    uint8_t mac_address[6] = {0x00, 0xdc, 0xb6, 0x90, 0x02, 0x00};
    char ssid[32] = SMART_CANE_WIFI_SSID;
    char password[64] = SMART_CANE_WIFI_PASS;

    FlashInit();
    VendorSet(VENDOR_ID_WIFI_MODE, (unsigned char *)"STA", 3);
    VendorSet(VENDOR_ID_MAC, mac_address, sizeof(mac_address));
    VendorSet(VENDOR_ID_WIFI_ROUTE_SSID, (unsigned char *)ssid, sizeof(ssid));
    VendorSet(VENDOR_ID_WIFI_ROUTE_PASSWD, (unsigned char *)password, sizeof(password));

    CANE_LOGI("NET", "WiFi connecting ssid=%s", ssid);
    SetWifiModeOff();
    g_network_status.last_error = SetWifiModeOn();
    g_network_status.wifi_connected = g_network_status.last_error == 0;
    CANE_LOGI("NET", "WiFi %s ret=%d",
        g_network_status.wifi_connected ? "connected" : "failed",
        g_network_status.last_error);
    CANE_LOGI("NET", "MQTT disabled: broker config not set");
#else
    g_network_status.last_error = -1;
    CANE_LOGI("NET", "WiFi disabled: set SMART_CANE_WIFI_ENABLE/SSID/PASS");
    CANE_LOGI("NET", "MQTT disabled: WiFi not configured");
#endif

    while (1) {
        LOS_Msleep(5000);
    }
}

bool cane_network_start(void)
{
    unsigned int tid;
    TSK_INIT_PARAM_S task = {0};

    if (g_network_started) {
        return true;
    }

    task.pfnTaskEntry = (TSK_ENTRY_FUNC)network_task;
    task.uwStackSize = NETWORK_TASK_STACK;
    task.pcName = "cane net";
    task.usTaskPrio = TASK_PRIO_LOW;

    if (LOS_TaskCreate(&tid, &task) != LOS_OK) {
        CANE_LOGE("NET", "Task create failed");
        return false;
    }

    g_network_started = true;
    return true;
}

void cane_network_get_status(CaneNetworkStatus *status)
{
    if (status == NULL) {
        return;
    }
    *status = g_network_status;
}
