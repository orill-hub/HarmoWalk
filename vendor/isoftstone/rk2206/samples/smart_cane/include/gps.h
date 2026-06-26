/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#ifndef __GPS_H__
#define __GPS_H__

#include <stdbool.h>

typedef struct {
    bool ready;
    char status;          /* A=valid, V=invalid, ?=unknown */
    unsigned int sats;
    unsigned int no_data_ticks;
} GpsStatus;

bool gps_init(void);
void gps_tick(void);
void gps_get_status(GpsStatus *status);

#endif /* __GPS_H__ */
