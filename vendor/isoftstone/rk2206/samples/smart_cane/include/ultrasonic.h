/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#ifndef __ULTRASONIC_H__
#define __ULTRASONIC_H__

#include <stdbool.h>

typedef enum {
    ULTRASONIC_DIR_FRONT = 0,
    ULTRASONIC_DIR_LEFT,
    ULTRASONIC_DIR_RIGHT,
} UltrasonicDirection;

typedef struct {
    bool valid;
    float distance_cm;
    unsigned int timeout_count;
} UltrasonicReading;

typedef struct {
    bool started;
    bool servo_enabled;
    UltrasonicDirection current_direction;
    UltrasonicReading upper_left;
    UltrasonicReading upper_front;
    UltrasonicReading upper_right;
    UltrasonicReading lower_front;
    unsigned int scan_count;
} UltrasonicStatus;

bool ultrasonic_start(void);
void ultrasonic_set_servo_enabled(bool enabled);
void ultrasonic_get_status(UltrasonicStatus *status);
const char *ultrasonic_direction_name(UltrasonicDirection direction);

#endif /* __ULTRASONIC_H__ */
