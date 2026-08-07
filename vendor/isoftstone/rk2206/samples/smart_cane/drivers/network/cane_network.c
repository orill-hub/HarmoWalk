/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#include "cane_network.h"

#include "alarm.h"
#include "cane_profile.h"
#include "los_task.h"
#include "los_tick.h"
#include "smart_cane.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NETWORK_TASK_STACK          12288
#define MQTT_BUFFER_SIZE            512
#define MQTT_RETRY_MS               3000U
#define NETWORK_LOOP_MS             100U
#define MQTT_YIELD_MS               50
#define COMMAND_PAYLOAD_SIZE        256
#define RESPONSE_PAYLOAD_SIZE       480

#if CANE_WIFI_ENABLE
#include "config_network.h"
#include "MQTTLiteOS.h"
#include "MQTTClient.h"
#endif

static bool g_network_started = false;
static CaneNetworkStatus g_network_status = {0};
static volatile bool g_command_pending = false;
static CaneRemoteCommand g_pending_command = {0};
static CaneNetworkSnapshot g_snapshot = {0};
static volatile bool g_response_pending = false;
static char g_response_payload[RESPONSE_PAYLOAD_SIZE];

#if CANE_WIFI_ENABLE
static unsigned char g_mqtt_send_buf[MQTT_BUFFER_SIZE];
static unsigned char g_mqtt_read_buf[MQTT_BUFFER_SIZE];
static Network g_mqtt_network;
static MQTTClient g_mqtt_client;

static const char *network_alarm_name(AlarmLevel level)
{
    static const char *names[] = {"OFF", "LOW", "MED", "HIGH", "IMPACT", "SOS"};
    return level >= ALARM_NONE && level <= ALARM_SOS ? names[level] : "?";
}

static const char *network_direction_name(int direction)
{
    static const char *names[] = {"FRONT", "LEFT", "RIGHT"};
    return direction >= 0 && direction <= 2 ? names[direction] : "?";
}

static void queue_response_payload(const char *payload)
{
    if (payload == NULL) {
        return;
    }
    snprintf(g_response_payload, sizeof(g_response_payload), "%s", payload);
    g_response_pending = true;
}

static bool json_get_string(const char *json, const char *key, char *value, unsigned int value_size)
{
    char pattern[32];
    const char *cursor;
    unsigned int length = 0;

    if (json == NULL || key == NULL || value == NULL || value_size == 0) {
        return false;
    }

    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    cursor = strstr(json, pattern);
    if (cursor == NULL) {
        return false;
    }
    cursor = strchr(cursor + strlen(pattern), ':');
    if (cursor == NULL) {
        return false;
    }
    cursor++;
    while (isspace((unsigned char)*cursor)) {
        cursor++;
    }
    if (*cursor++ != '"') {
        return false;
    }

    while (*cursor != '\0' && *cursor != '"' && length < value_size - 1) {
        value[length++] = *cursor++;
    }
    value[length] = '\0';
    return *cursor == '"';
}

static bool json_get_bool(const char *json, const char *key, bool *value)
{
    char pattern[32];
    const char *cursor;

    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    cursor = strstr(json, pattern);
    if (cursor == NULL) {
        return false;
    }
    cursor = strchr(cursor + strlen(pattern), ':');
    if (cursor == NULL) {
        return false;
    }
    cursor++;
    while (isspace((unsigned char)*cursor)) {
        cursor++;
    }
    if (strncmp(cursor, "true", 4) == 0) {
        *value = true;
        return true;
    }
    if (strncmp(cursor, "false", 5) == 0) {
        *value = false;
        return true;
    }
    return false;
}

static void reject_command(const char *message)
{
    char payload[RESPONSE_PAYLOAD_SIZE];
    snprintf(payload, sizeof(payload),
        "{\"device\":\"%s\",\"cmd\":\"unknown\",\"ok\":false,\"message\":\"%s\"}",
        CANE_DEVICE_ID, message);
    queue_response_payload(payload);
}

static void mqtt_message_arrived(MessageData *data)
{
    char payload[COMMAND_PAYLOAD_SIZE];
    char command_name[24];
    char prompt[24];
    unsigned int length;
    CaneRemoteCommand command = {CANE_REMOTE_NONE, false};

    if (data == NULL || data->message == NULL || data->message->payload == NULL) {
        return;
    }

    length = data->message->payloadlen < sizeof(payload) - 1 ?
        (unsigned int)data->message->payloadlen : sizeof(payload) - 1;
    memcpy(payload, data->message->payload, length);
    payload[length] = '\0';
    CANE_LOGI("NET", "MQTT control %s", payload);

    if (!json_get_string(payload, "cmd", command_name, sizeof(command_name))) {
        reject_command("missing cmd");
        return;
    }

    if (strcmp(command_name, "locate") == 0) {
        command.type = CANE_REMOTE_LOCATE;
    } else if (strcmp(command_name, "status") == 0) {
        command.type = CANE_REMOTE_STATUS;
    } else if (strcmp(command_name, "speak") == 0) {
        if (!json_get_string(payload, "prompt", prompt, sizeof(prompt))) {
            reject_command("missing prompt");
            return;
        }
        if (strcmp(prompt, "family") == 0) {
            command.type = CANE_REMOTE_SPEAK_FAMILY;
        } else if (strcmp(prompt, "phone") == 0) {
            command.type = CANE_REMOTE_SPEAK_PHONE;
        } else if (strcmp(prompt, "address") == 0) {
            command.type = CANE_REMOTE_SPEAK_ADDRESS;
        } else {
            reject_command("unsupported prompt");
            return;
        }
    } else if (strcmp(command_name, "servo") == 0) {
        command.type = CANE_REMOTE_SERVO;
        if (!json_get_bool(payload, "enabled", &command.enabled)) {
            reject_command("missing enabled");
            return;
        }
    } else {
        reject_command("unsupported cmd");
        return;
    }

    if (g_command_pending) {
        reject_command("busy");
        return;
    }
    g_pending_command = command;
    g_command_pending = true;
}

static bool mqtt_publish(const char *topic, const char *payload)
{
    MQTTMessage message = {0};
    int rc;

    if (!g_network_status.mqtt_connected) {
        return false;
    }

    message.qos = QOS1;
    message.retained = 0;
    message.payload = (void *)payload;
    message.payloadlen = strlen(payload);
    rc = MQTTPublish(&g_mqtt_client, topic, &message);
    if (rc == 0) {
        CANE_LOGI("NET", "MQTT publish %s %s", topic, payload);
        return true;
    }

    CANE_LOGE("NET", "MQTTPublish failed ret=%d", rc);
    g_network_status.mqtt_connected = false;
    g_network_status.last_error = rc;
    NetworkDisconnect(&g_mqtt_network);
    return false;
}

static bool mqtt_connect(void)
{
    int rc;
    MQTTString client_id = MQTTString_initializer;
    MQTTString user_name = MQTTString_initializer;
    MQTTString password = MQTTString_initializer;
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;

    NetworkInit(&g_mqtt_network);
    CANE_LOGI("NET", "MQTT connecting with local configuration");
    rc = NetworkConnect(&g_mqtt_network, CANE_MQTT_HOST, CANE_MQTT_PORT);
    if (rc != 0) {
        g_network_status.last_error = rc;
        CANE_LOGE("NET", "NetworkConnect failed ret=%d", rc);
        return false;
    }

    MQTTClientInit(&g_mqtt_client, &g_mqtt_network, 2000,
        g_mqtt_send_buf, sizeof(g_mqtt_send_buf),
        g_mqtt_read_buf, sizeof(g_mqtt_read_buf));
    client_id.cstring = CANE_MQTT_CLIENT_ID;
    user_name.cstring = CANE_MQTT_USERNAME;
    password.cstring = CANE_MQTT_PASSWORD;
    data.clientID = client_id;
    data.username = user_name;
    data.password = password;
    data.MQTTVersion = 4;
    data.keepAliveInterval = 60;
    data.cleansession = 1;

    rc = MQTTConnect(&g_mqtt_client, &data);
    if (rc == 0) {
        rc = MQTTSubscribe(&g_mqtt_client, CANE_MQTT_CONTROL_TOPIC, QOS0,
            mqtt_message_arrived);
    }
    if (rc != 0) {
        CANE_LOGE("NET", "MQTT connect/subscribe failed ret=%d", rc);
        g_network_status.last_error = rc;
        NetworkDisconnect(&g_mqtt_network);
        return false;
    }

    g_network_status.mqtt_connected = true;
    g_network_status.last_error = 0;
    CANE_LOGI("NET", "MQTT subscribed %s", CANE_MQTT_CONTROL_TOPIC);
    return true;
}

static void publish_alarm(AlarmLevel level)
{
    char payload[160];
    snprintf(payload, sizeof(payload),
        "{\"device\":\"%s\",\"alarm\":\"%s\",\"tick\":%lu}",
        CANE_DEVICE_ID, network_alarm_name(level), (unsigned long)LOS_TickCountGet());
    mqtt_publish(CANE_MQTT_ALARM_TOPIC, payload);
}
#endif

static void network_task(void *arg)
{
    (void)arg;
    g_network_status.wifi_started = true;

#if CANE_WIFI_ENABLE
    uint8_t mac_address[6] = {0x00, 0xdc, 0xb6, 0x90, 0x02, 0x00};
    char ssid[32] = CANE_WIFI_SSID;
    char password[64] = CANE_WIFI_PASS;
    AlarmLevel last_alarm = ALARM_NONE;
    uint32_t alarm_publish_cooldown = 0;
#define ALARM_PUBLISH_INTERVAL 5   /* 5 * 100ms = 500ms */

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
            if (!mqtt_connect()) {
                LOS_Msleep(MQTT_RETRY_MS);
                continue;
            }
            last_alarm = ALARM_NONE;
        }

        if (g_network_status.mqtt_connected) {
            int rc = MQTTYield(&g_mqtt_client, MQTT_YIELD_MS);
            if (rc != 0) {
                CANE_LOGE("NET", "MQTTYield failed ret=%d", rc);
                g_network_status.mqtt_connected = false;
                g_network_status.last_error = rc;
                NetworkDisconnect(&g_mqtt_network);
                continue;
            }

            if (g_response_pending) {
                char response[RESPONSE_PAYLOAD_SIZE];
                snprintf(response, sizeof(response), "%s", g_response_payload);
                g_response_pending = false;
                if (!mqtt_publish(CANE_MQTT_STATUS_TOPIC, response)) {
                    g_response_pending = true;
                    snprintf(g_response_payload, sizeof(g_response_payload), "%s", response);
                    continue;
                }
            }

            AlarmLevel current_alarm = alarm_get_level();
            bool is_critical = (current_alarm == ALARM_IMPACT || current_alarm == ALARM_SOS);

            if (alarm_publish_cooldown > 0) {
                alarm_publish_cooldown--;
            }

            if (is_critical) {
                if (current_alarm != last_alarm || alarm_publish_cooldown == 0) {
                    publish_alarm(current_alarm);
                    last_alarm = current_alarm;
                    alarm_publish_cooldown = ALARM_PUBLISH_INTERVAL;
                }
            } else {
                last_alarm = ALARM_NONE;
                alarm_publish_cooldown = 0;
            }
        }

        LOS_Msleep(NETWORK_LOOP_MS);
    }
#else
    g_network_status.last_error = -1;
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
    if (status != NULL) {
        *status = g_network_status;
    }
}

bool cane_network_take_command(CaneRemoteCommand *command)
{
    if (command == NULL || !g_command_pending) {
        return false;
    }
    *command = g_pending_command;
    g_command_pending = false;
    return true;
}

void cane_network_update_snapshot(const CaneNetworkSnapshot *snapshot)
{
    if (snapshot != NULL) {
        g_snapshot = *snapshot;
    }
}

void cane_network_reply(const char *command, bool success, const char *message)
{
    char payload[RESPONSE_PAYLOAD_SIZE];
    snprintf(payload, sizeof(payload),
        "{\"device\":\"%s\",\"cmd\":\"%s\",\"ok\":%s,\"message\":\"%s\"}",
        CANE_DEVICE_ID, command != NULL ? command : "unknown",
        success ? "true" : "false", message != NULL ? message : "");
    queue_response_payload(payload);
}

void cane_network_reply_status(void)
{
    char payload[RESPONSE_PAYLOAD_SIZE];
    float left = g_snapshot.left_valid ? g_snapshot.left_cm : -1.0f;
    float front = g_snapshot.front_valid ? g_snapshot.front_cm : -1.0f;
    float right = g_snapshot.right_valid ? g_snapshot.right_cm : -1.0f;
    float lower = g_snapshot.lower_valid ? g_snapshot.lower_cm : -1.0f;

    snprintf(payload, sizeof(payload),
        "{\"device\":\"%s\",\"cmd\":\"status\",\"ok\":true,"
        "\"servo\":%s,\"direction\":\"%s\",\"alarm\":\"%s\","
        "\"distance\":{\"left\":%.1f,\"front\":%.1f,\"right\":%.1f,\"lower\":%.1f}}",
        CANE_DEVICE_ID, g_snapshot.servo_enabled ? "true" : "false",
        network_direction_name(g_snapshot.direction),
        network_alarm_name((AlarmLevel)g_snapshot.alarm_level),
        left, front, right, lower);
    queue_response_payload(payload);
}
