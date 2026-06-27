/*
 * Copyright (c) 2026 SmartCane Team
 */

#ifndef __BODY_SENSOR_H__
#define __BODY_SENSOR_H__

#include <stdint.h>
#include <stdbool.h>

typedef void (*body_callback_t)(bool detected);

void body_sensor_init(void);
void body_sensor_set_callback(body_callback_t cb);
bool body_sensor_check(void);
bool body_sensor_is_active(void);
uint32_t body_sensor_get_count(void);

#endif /* __BODY_SENSOR_H__ */
