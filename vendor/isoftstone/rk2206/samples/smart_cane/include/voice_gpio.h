/*
 * Copyright (c) 2026 SmartCane Team
 */

#ifndef __VOICE_GPIO_H__
#define __VOICE_GPIO_H__

typedef enum {
    VOICE_GPIO_EVENT_NONE = 0,
    VOICE_GPIO_EVENT_TRIGGER_SOS,
    VOICE_GPIO_EVENT_CANCEL_ALARM,
    VOICE_GPIO_EVENT_FIND_CANE,
} VoiceGpioEvent;

void voice_gpio_init(void);
VoiceGpioEvent voice_gpio_scan(void);

#endif /* __VOICE_GPIO_H__ */
