# HarmoWalk Update

Date: 2026-06-27
Branch: codex/wifi-mqtt-next

## Current Behavior

### Priority

1. SOS / IMPACT critical event system
2. Ultrasonic obstacle alarm system
3. Night LED system

Higher priority output overrides lower priority output.

### Night LED

- Trigger: body sensor detects motion and BH1750 is in night mode.
- Threshold: BH1750 night mode uses the existing low-lux threshold (`BH1750_NIGHT_THRESHOLD`, currently 15 lux with hysteresis).
- Output: RGB night light only.
- No buzzer and no vibration.
- Auto off: 10 seconds after the last body detection, or immediately when a higher-priority alarm takes over.

### Ultrasonic Obstacle Alarm

This is a passive local alarm system. It starts and stops according to distance.

- `80cm < distance <= 120cm`: `ALARM_LOW`, slow red blink + slow buzzer.
- `40cm < distance <= 80cm`: `ALARM_MED`, medium red blink + medium buzzer.
- `distance <= 40cm`: `ALARM_HIGH`, fast red blink + fast buzzer.
- If ultrasonic data is invalid or distance is above 120cm for 1 second, the obstacle alarm clears.
- LOW/MED/HIGH are local obstacle reminders and are not uploaded to NOT_CONFIGURED.

### IMPACT

- `ALARM_IMPACT` replaces the old fall/impact use of `ALARM_HIGH`.
- Current test trigger: one `acc < 0.35g` sample triggers IMPACT.
- Output: keeps the old HIGH rhythm, buzzer, vibration, and red LED behavior.
- Cancel: long press any ADC key for about 3 seconds.
- NOT_CONFIGURED: uploaded as `"alarm":"IMPACT"`.

### SOS

- Trigger: long press any ADC key for about 3 seconds while not already in IMPACT/SOS.
- Cancel: long press any ADC key for about 3 seconds while SOS is active.
- Output: original SOS rhythm remains unchanged.
- NOT_CONFIGURED: uploaded as `"alarm":"SOS"`.

### NOT_CONFIGURED

- Broker: `192.0.2.1`
- Port: `1883`
- Username/password: empty
- Topic: `harmowalk/demo/alarm`
- Uploaded events: IMPACT and SOS only.
- Local ultrasonic LOW/MED/HIGH is not uploaded.

Payload:

```json
{
  "device": "HARMOWALK-DEMO-ONLY",
  "alarm": "IMPACT",
  "tick": 123456
}
```

### Serial Status

The old `alarm=...` field is replaced by `STATE=...`.

- `STATE=SAFE`: no IMPACT/SOS active. Ultrasonic alarm may still be shown by `obs=LOW/MED/HIGH`.
- `STATE=IMPACT`: impact/fall event active.
- `STATE=SOS`: SOS event active.

Example:

```text
[STAT] lux=20.0 light=OFF acc=0.89g pitch=-3.5 roll=-1.1 fall=IDLE us=58cm obs=MED gps=V/00 STATE=SAFE key=-
```

## Need Test

- Night LED: body detected + low lux -> LED on, no buzzer, auto off after 10 seconds.
- Ultrasonic LOW/MED/HIGH thresholds and passive 1-second clear.
- IMPACT long-press cancel.
- SOS long-press trigger and long-press cancel.
- NOT_CONFIGURED receives only IMPACT/SOS.

## Later Optimization

- Replace the current IMPACT test trigger with a stable confirmation window/state machine to reduce false positives.
- Decide whether App/backend needs periodic non-critical device status in a separate topic.

## 2026-06-28 Push Checkpoint

- Branch prepared for GitHub push: `codex/wifi-mqtt-next`.
- Current NOT_CONFIGURED upload policy remains event-only: upload `IMPACT` and `SOS`; do not upload periodic `OFF` status or local ultrasonic LOW/MED/HIGH.
- Current Android/backend planning note: server APIs, device binding, alarm history, and real-time App delivery are not implemented yet in this repo.
