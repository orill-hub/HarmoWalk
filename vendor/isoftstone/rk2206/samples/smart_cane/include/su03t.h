/*
 * Copyright (c) 2026 SmartCane Team
 * Licensed under the Apache License, Version 2.0
 */

#ifndef __SU03T_H__
#define __SU03T_H__

#include <stdbool.h>

typedef enum {
    SU03T_EVENT_NONE = 0,
    SU03T_EVENT_SOS,
    SU03T_EVENT_CANCEL_ALARM,
    SU03T_EVENT_FIND_CANE,
    SU03T_EVENT_SPEAK_FAMILY,
    SU03T_EVENT_SPEAK_PHONE,
    SU03T_EVENT_SPEAK_ADDRESS,
    SU03T_EVENT_DEVICE_STATUS,
} Su03tEvent;

typedef enum {
    SU03T_PROMPT_LEFT_OBSTACLE = 1,
    SU03T_PROMPT_FRONT_OBSTACLE,
    SU03T_PROMPT_RIGHT_OBSTACLE,
    SU03T_PROMPT_LOW_OBSTACLE,
    SU03T_PROMPT_SOS_SENT,
    SU03T_PROMPT_REMOTE_LOCATE,
    SU03T_PROMPT_NETWORK_FAILED,
    SU03T_PROMPT_DEVICE_CONNECTED,
    SU03T_PROMPT_FAMILY,
    SU03T_PROMPT_PHONE,
    SU03T_PROMPT_ADDRESS,
    SU03T_PROMPT_DEVICE_STATUS,
    SU03T_PROMPT_PERSON = 13,
    SU03T_PROMPT_SOS_START = 14,
} Su03tPrompt;

bool su03t_init(void);
void su03t_tick(void);
bool su03t_take_event(Su03tEvent *event);
bool su03t_play_prompt(Su03tPrompt prompt);
bool su03t_is_ready(void);
const char *su03t_prompt_name(Su03tPrompt prompt);

#endif /* __SU03T_H__ */
