# HarmoWalk — Legacy Claude Baseline

> 注意：当前 `master` 分支是早期 Claude 开发留下的旧基线，仅用于历史归档和对照，不再作为当前主开发线。
>
> 当前主要有效分支：
> - `codex/harmony-app-port`：App 侧最新综合线，包含 Android App 与 HarmonyOS port。
> - `codex/android-app-device-test`：Android App 设备测试线。
> - `codex/wifi-mqtt-next`：RK2206 WiFi/MQTT 固件阶段性基线。
>
> 旧 `master` 已另存为 `legacy/claude-master`。后续确认新的主线后，应把 GitHub default branch 切换到新的 `main` 或指定分支，再决定是否保留/删除旧 `master`。

---

# HarmoWalk — 智能拐杖

基于 OpenHarmony 轻量系统的智能拐杖，参赛软通动力嵌入式大赛（软通赛道/自主选题）。

## 平台

| 组件 | 型号 |
|------|------|
| 主控 | 通晓开发板 RK2206（Cortex-M4F @200MHz） |
| 辅助 | 星闪套装 Hi3863 + E53 场景模块 |

## 功能

- **夜间照明** — BH1750 光照传感器 + RGB LED 自动照明
- **按键交互** — ADC 电阻分压四键（K3/K4/K5/K6）
- **蜂鸣器与震动** — 分级报警（开发中）
- **LCD 显示** — 状态信息显示（开发中）
- **跌倒检测** — MPU6050 加速度+角速度（开发中）
- **超声波防障** — 前方障碍物探测（开发中）
- **GPS 定位** — NMEA-0183 协议解析（开发中）
- **语音交互** — ASR + TTS（开发中）
- **指纹识别** — 用户身份验证（开发中）
- **NFC** — 快速身份确认（开发中）
- **WiFi + MQTT** — 数据上报 + SOS 报警（开发中）

## 目录结构

```
vendor/isoftstone/rk2206/samples/smart_cane/
├── include/           # 头文件
│   ├── smart_cane.h   # 主配置（任务栈/优先级/调试宏）
│   ├── bh1750.h       # 光照传感器
│   ├── rgb_led.h      # RGB LED
│   └── button.h       # ADC 按键
├── src/
│   └── smart_cane_entry.c  # 主入口
├── drivers/
│   ├── bh1750/        # BH1750 驱动
│   ├── rgb_led/       # RGB LED PWM 驱动
│   └── button/        # ADC 按键驱动
└── BUILD.gn           # 编译配置
```

## 编译

1. 将 `vendor/isoftstone/rk2206/samples/smart_cane/` 复制到 SDK 对应目录
2. 修改 `vendor/isoftstone/rk2206/samples/BUILD.gn`，启用 `smart_cane`
3. 修改 `device/rockchip/rk2206/sdk_liteos/Makefile` 链接库为 `-lsmart_cane`
4. `hb build -f`

## 烧录

- 烧录工具：RKDevTool
- 按住 MASKROM → 按 RESET → 松 MASKROM → 烧录 `Firmware.img`

## 参赛

软通动力嵌入式大赛 2026 — 软通赛道 / 自主选题
