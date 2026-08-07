/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#ifndef __CANE_NETWORK_H__
#define __CANE_NETWORK_H__

#include <stdbool.h>

typedef struct {
    bool wifi_started;
    bool wifi_connected;
    bool mqtt_connected;
    int last_error;
} CaneNetworkStatus;

typedef enum {
    CANE_REMOTE_NONE = 0,
    CANE_REMOTE_LOCATE,
    CANE_REMOTE_STATUS,
    CANE_REMOTE_SPEAK_FAMILY,
    CANE_REMOTE_SPEAK_PHONE,
    CANE_REMOTE_SPEAK_ADDRESS,
    CANE_REMOTE_SERVO,
} CaneRemoteCommandType;

typedef struct {
    CaneRemoteCommandType type;
    bool enabled;
} CaneRemoteCommand;

typedef struct {
    bool servo_enabled;
    int direction;
    int alarm_level;
    bool left_valid;
    bool front_valid;
    bool right_valid;
    bool lower_valid;
    float left_cm;
    float front_cm;
    float right_cm;
    float lower_cm;
} CaneNetworkSnapshot;

bool cane_network_start(void);
void cane_network_get_status(CaneNetworkStatus *status);
bool cane_network_take_command(CaneRemoteCommand *command);
void cane_network_update_snapshot(const CaneNetworkSnapshot *snapshot);
void cane_network_reply(const char *command, bool success, const char *message);
void cane_network_reply_status(void);

#endif /* __CANE_NETWORK_H__ */
