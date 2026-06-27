/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#include "cane_network.h"

#include "alarm.h"
#include "los_task.h"
#include "los_tick.h"
#include "smart_cane.h"

#include <stdint.h>

#define SMART_CANE_WIFI_ENABLE 1
#define SMART_CANE_WIFI_SSID   "MQTT"
#define SMART_CANE_WIFI_PASS   "11451419"
#define SMART_CANE_MQTT_HOST   "10.199.232.249"
#define SMART_CANE_MQTT_PORT   1883
#define SMART_CANE_MQTT_TOPIC  "rk2206/alarm"
#define NETWORK_TASK_STACK     12288
#define MQTT_BUFFER_SIZE       512
#define MQTT_RETRY_MS          3000U
#define ALARM_POLL_MS          500U
#define MQTT_STATUS_REPEAT_MS  2000U

#if SMART_CANE_WIFI_ENABLE
#include "config_network.h"
#include "MQTTLiteOS.h"
#include "MQTTClient.h"
#endif

static bool g_network_started = false;
static CaneNetworkStatus g_network_status = {0};

#if SMART_CANE_WIFI_ENABLE
static unsigned char g_mqtt_send_buf[MQTT_BUFFER_SIZE];
static unsigned char g_mqtt_read_buf[MQTT_BUFFER_SIZE];
static Network g_mqtt_network;
static MQTTClient g_mqtt_client;

static const char *network_alarm_name(AlarmLevel level)
{
    static const char *names[] = {"OFF", "LOW", "MED", "HIGH", "SOS"};
    return level >= ALARM_NONE && level <= ALARM_SOS ? names[level] : "?";
}

static bool mqtt_connect(void)
{
    int rc;
    MQTTString client_id = MQTTString_initializer;
    MQTTString user_name = MQTTString_initializer;
    MQTTString password = MQTTString_initializer;
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;

    NetworkInit(&g_mqtt_network);
    CANE_LOGI("NET", "MQTT connecting %s:%d topic=%s",
        SMART_CANE_MQTT_HOST, SMART_CANE_MQTT_PORT, SMART_CANE_MQTT_TOPIC);

    rc = NetworkConnect(&g_mqtt_network, SMART_CANE_MQTT_HOST, SMART_CANE_MQTT_PORT);
    if (rc != 0) {
        CANE_LOGE("NET", "NetworkConnect failed ret=%d", rc);
        g_network_status.last_error = rc;
        return false;
    }

    MQTTClientInit(&g_mqtt_client, &g_mqtt_network, 2000,
        g_mqtt_send_buf, sizeof(g_mqtt_send_buf),
        g_mqtt_read_buf, sizeof(g_mqtt_read_buf));

    client_id.cstring = "rk2206-smart-cane";
    user_name.cstring = "";
    password.cstring = "";

    data.clientID = client_id;
    data.username = user_name;
    data.password = password;
    data.MQTTVersion = 4;
    data.keepAliveInterval = 60;
    data.cleansession = 1;

    rc = MQTTConnect(&g_mqtt_client, &data);
    if (rc != 0) {
        CANE_LOGE("NET", "MQTTConnect failed ret=%d", rc);
        g_network_status.last_error = rc;
        NetworkDisconnect(&g_mqtt_network);
        return false;
    }

    g_network_status.mqtt_connected = true;
    g_network_status.last_error = 0;
    CANE_LOGI("NET", "MQTT connected");
    return true;
}

static bool mqtt_publish_alarm(AlarmLevel level)
{
    int rc;
    MQTTMessage message;
    char payload[128];

    if (!g_network_status.mqtt_connected) {
        return false;
    }

    snprintf(payload, sizeof(payload),
        "{\"device\":\"rk2206\",\"alarm\":\"%s\",\"tick\":%lu}",
        network_alarm_name(level), (unsigned long)LOS_TickCountGet());

    message.qos = 0;
    message.retained = 1;
    message.payload = payload;
    message.payloadlen = strlen(payload);

    rc = MQTTPublish(&g_mqtt_client, SMART_CANE_MQTT_TOPIC, &message);
    if (rc != 0) {
        CANE_LOGE("NET", "MQTTPublish failed ret=%d", rc);
        g_network_status.mqtt_connected = false;
        g_network_status.last_error = rc;
        NetworkDisconnect(&g_mqtt_network);
        return false;
    }

    CANE_LOGI("NET", "MQTT publish %s", payload);
    return true;
}
#endif

static void network_task(void *arg)
{
    (void)arg;
    g_network_status.wifi_started = true;

#if SMART_CANE_WIFI_ENABLE
    uint8_t mac_address[6] = {0x00, 0xdc, 0xb6, 0x90, 0x02, 0x00};
    char ssid[32] = SMART_CANE_WIFI_SSID;
    char password[64] = SMART_CANE_WIFI_PASS;
    AlarmLevel last_alarm = ALARM_NONE;
    bool alarm_sent = false;
    UINT64 last_publish_tick = 0;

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

    while (1) {
        if (g_network_status.wifi_connected && !g_network_status.mqtt_connected) {
            mqtt_connect();
            if (!g_network_status.mqtt_connected) {
                LOS_Msleep(MQTT_RETRY_MS);
                continue;
            }
            alarm_sent = false;
        }

        AlarmLevel current_alarm = alarm_get_level();
        UINT64 now_tick = LOS_TickCountGet();
        bool repeat_due = LOS_Tick2MS((UINT32)(now_tick - last_publish_tick)) >= MQTT_STATUS_REPEAT_MS;
        if (current_alarm != last_alarm || !alarm_sent || repeat_due) {
            if (mqtt_publish_alarm(current_alarm)) {
                last_alarm = current_alarm;
                alarm_sent = true;
                last_publish_tick = now_tick;
            }
        }

        LOS_Msleep(ALARM_POLL_MS);
    }
#else
    g_network_status.last_error = -1;
    CANE_LOGI("NET", "WiFi disabled: set SMART_CANE_WIFI_ENABLE/SSID/PASS");
    CANE_LOGI("NET", "MQTT disabled: WiFi not configured");

    while (1) {
        LOS_Msleep(5000);
    }
#endif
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
