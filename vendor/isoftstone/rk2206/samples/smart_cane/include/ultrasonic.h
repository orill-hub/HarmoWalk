/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#ifndef __ULTRASONIC_H__
#define __ULTRASONIC_H__

#include <stdbool.h>

typedef struct {
    bool valid;
    bool obstacle;
    float distance_cm;
    unsigned int timeout_count;
} UltrasonicStatus;

bool ultrasonic_start(void);
void ultrasonic_get_status(UltrasonicStatus *status);

#endif /* __ULTRASONIC_H__ */
