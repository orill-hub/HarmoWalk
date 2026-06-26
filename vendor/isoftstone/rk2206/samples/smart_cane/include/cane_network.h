/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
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

bool cane_network_start(void);
void cane_network_get_status(CaneNetworkStatus *status);

#endif /* __CANE_NETWORK_H__ */
