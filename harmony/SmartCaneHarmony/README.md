# SmartCane Harmony v0.1 DevEco

This is a lightweight HarmonyOS / ArkTS port scaffold for DevEco Studio.

Current scope:
- Device dashboard demo.
- Location page with built-in lightweight map fallback.
- MQTT joint-test settings screen for Broker / Port / Topic.
- SOS / IMPACT mock alarm flow.

Notes:
- This first Harmony version intentionally avoids third-party MQTT dependencies so the project can open and run in DevEco Studio first.
- Direct MQTT subscribe should be added after confirming the local HarmonyOS SDK version and available MQTT library or TCP implementation strategy.

Open in DevEco Studio:
1. Open this folder: `D:\iSoftEmbed\SmartCaneHarmony_v0.1_deveco`.
2. Let DevEco Studio sync the project.
3. Select the `entry` module and run on a phone/emulator.
