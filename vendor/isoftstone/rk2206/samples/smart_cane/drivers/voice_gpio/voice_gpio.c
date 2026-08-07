/*
 * Copyright (c) 2026 SmartCane Team
 *
 * Voice module GPIO pulse input.
 *
 * SmartPi voice module:
 *   GPIO_A25 -> TriggerSOS pulse
 *   GPIO_A26 -> CancelAlarm pulse
 *   GPIO_A27 -> FindCane pulse
 *
 * RK2206 default wiring:
 *   GPIO_A25 -> GPIO0_PB0
 *   GPIO_A26 -> GPIO0_PB1
 *   GPIO_A27 -> GPIO0_PD1
 */

#include "voice_gpio.h"
#include "smart_cane.h"

#include "iot_gpio.h"

#define VOICE_SOS_GPIO          GPIO0_PB0
#define VOICE_CANCEL_GPIO       GPIO0_PB1
#define VOICE_FIND_GPIO         GPIO0_PD1
#define VOICE_DEBOUNCE_TICKS    25      /* 25 * 20ms = 500ms */

typedef struct {
    unsigned int gpio;
    const char *name;
    VoiceGpioEvent event;
    IotGpioValue last;
    uint32_t debounce;
} VoiceGpioInput;

static VoiceGpioInput g_voice_inputs[] = {
    {VOICE_SOS_GPIO,    "TriggerSOS",   VOICE_GPIO_EVENT_TRIGGER_SOS,  IOT_GPIO_VALUE0, 0},
    {VOICE_CANCEL_GPIO, "CancelAlarm",  VOICE_GPIO_EVENT_CANCEL_ALARM, IOT_GPIO_VALUE0, 0},
    {VOICE_FIND_GPIO,   "FindCane",     VOICE_GPIO_EVENT_FIND_CANE,    IOT_GPIO_VALUE0, 0},
};

void voice_gpio_init(void)
{
    for (uint32_t i = 0; i < sizeof(g_voice_inputs) / sizeof(g_voice_inputs[0]); i++) {
        IoTGpioInit(g_voice_inputs[i].gpio);
        IoTGpioSetDir(g_voice_inputs[i].gpio, IOT_GPIO_DIR_IN);
        IoTGpioGetInputVal(g_voice_inputs[i].gpio, &g_voice_inputs[i].last);
    }

    CANE_LOGI("VoiceGPIO", "init OK: A25->PB0 SOS, A26->PB1 cancel, A27->PD1 find");
}

VoiceGpioEvent voice_gpio_scan(void)
{
    for (uint32_t i = 0; i < sizeof(g_voice_inputs) / sizeof(g_voice_inputs[0]); i++) {
        VoiceGpioInput *input = &g_voice_inputs[i];
        IotGpioValue val = IOT_GPIO_VALUE0;

        if (input->debounce > 0) {
            input->debounce--;
        }

        IoTGpioGetInputVal(input->gpio, &val);
        if (input->last == IOT_GPIO_VALUE0 && val == IOT_GPIO_VALUE1 && input->debounce == 0) {
            input->debounce = VOICE_DEBOUNCE_TICKS;
            input->last = val;
            CANE_LOGI("VoiceGPIO", "%s pulse", input->name);
            return input->event;
        }
        input->last = val;
    }

    return VOICE_GPIO_EVENT_NONE;
}
