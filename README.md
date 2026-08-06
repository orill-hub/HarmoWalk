# 鸿蒙智护 -- 智能安全拐杖

HarmoWalk 是基于 OpenHarmony / SC-3568HA / RK2206 相关硬件平台实现的智能安全拐杖原型，面向视障、弱视、老年人和行动能力下降人群，围绕安全助行、主动提醒、紧急求助和远程联动进行设计。

当前默认分支为 `codex/wifi-mqtt-next`，代表已完成上板测试的板端 WiFi/MQTT 阶段性基线。旧 `master` 已归档为 `legacy/claude-master`，不再作为主开发线。

## 当前完成状态

### 已上板验证

- 启动自检：LCD、蜂鸣器、震动马达和报警输出可用。
- 光照检测：BH1750 周期读取环境光照，低光场景自动夜间照明。
- LCD 与串口状态：LCD 显示核心状态，串口周期输出 `[STAT]` 调试信息。
- 按键交互：ADC 按键支持 SOS 长按触发、严重报警长按取消。
- 本地报警：蜂鸣器、震动马达、RGB 红灯支持分级反馈。
- 超声波避障：按距离分级提醒，距离越近反馈越强。
- 人体感应门控：无人时抑制超声波本地蜂鸣/震动，减少环境误触发。
- 冲击/跌倒严重事件：MPU6050 接入检测逻辑，当前以 `IMPACT` 作为严重事件语义。
- WiFi + MQTT：联网后仅上传 `SOS` 和 `IMPACT`，普通避障提醒不进入远程报警流。
- GPS 状态：关闭原始 NMEA 刷屏，在状态行保留 `gps=V/00` 类状态字段。

### 已接入或预留

- GPS：已具备基础状态解析，后续扩展经纬度显示和严重事件随报。
- NFC：已做基础接入方向，用于后续身份确认或快速绑定。
- 语音 GPIO：预留 SOS、取消报警、寻找拐杖等 GPIO 触发方式。
- Android App：`codex/android-app-device-test` 分支包含 Android 设备测试应用。
- HarmonyOS App：`codex/harmony-app-port` 分支包含 Android App 与 HarmonyOS port。

## 设计原则

项目不是单一传感器演示，而是围绕真实助行场景做系统集成：

- 高频本地事件本地处理：夜间照明、普通避障提醒优先在板端闭环完成。
- 低频严重事件远程上报：只有 `SOS` 和 `IMPACT` 进入 MQTT，避免后端被普通状态噪声污染。
- 多反馈通道协同：LCD、串口、RGB、蜂鸣器、震动马达共同表达当前状态。
- 报警优先级清晰：夜间灯、避障、找拐杖、SOS、IMPACT 共享输出设备时，严重事件优先。

## 硬件与平台

| 模块 | 当前用途 |
| --- | --- |
| SC-3568HA / RK2206 相关平台 | OpenHarmony 轻量系统与板端控制 |
| BH1750 | 环境光检测与夜间灯控制 |
| MPU6050 | 冲击/跌倒风险检测 |
| 超声波模块 | 前方障碍测距与本地提醒 |
| 人体感应模块 | 避障报警门控，降低无人误触发 |
| GPS | 定位状态解析，后续扩展坐标上传 |
| NFC | 后续身份确认/绑定能力 |
| WiFi + MQTT | 严重事件远程上报 |
| LCD / RGB / 蜂鸣器 / 震动马达 | 状态显示与本地反馈 |
| ADC 按键 / 语音 GPIO | SOS、取消报警、寻找拐杖等交互 |

## 目录结构

```text
vendor/isoftstone/rk2206/samples/smart_cane/
├── BUILD.gn
├── include/
│   ├── alarm.h
│   ├── body_sensor.h
│   ├── cane_network.h
│   ├── gps.h
│   └── smart_cane.h
├── drivers/
│   ├── alarm/
│   ├── bh1750/
│   ├── body_sensor/
│   ├── button/
│   ├── fall_detect/
│   ├── gps/
│   ├── network/
│   ├── rgb_led/
│   └── ultrasonic/
└── src/
    └── smart_cane_entry.c
```

相关 App 原型位于其他分支：

- `codex/android-app-device-test`：Android 设备测试应用。
- `codex/harmony-app-port`：Android App + HarmonyOS App port。

## MQTT 事件约定

当前固件只上传严重事件：

- `SOS`：用户主动求助。
- `IMPACT`：冲击/跌倒风险严重事件。

不上传：

- 普通超声波 LOW/MED/HIGH 本地避障提醒。
- 周期性 `OFF` 状态。
- 高频普通状态日志。

## 构建与烧录

1. 将 `vendor/isoftstone/rk2206/samples/smart_cane/` 放入对应 OpenHarmony SDK 工程目录。
2. 在 `vendor/isoftstone/rk2206/samples/BUILD.gn` 中启用 `smart_cane`。
3. 在 `device/rockchip/rk2206/sdk_liteos/Makefile` 中链接 `-lsmart_cane`。
4. 执行 `hb build -f` 生成固件。
5. 使用 RKDevTool 烧录 `Firmware.img`。

## 后续计划

- 完善 GPS 经纬度解析、LCD 坐标显示和严重事件坐标随报。
- 建设最小后端：接收 MQTT、保存 SOS/IMPACT、提供设备状态和报警历史 API。
- 完善移动端：设备绑定、报警列表、报警详情和实时提醒。
- 优化 IMPACT / 跌倒检测逻辑，从测试触发版本升级到更稳定的确认窗口/状态机。
- 扩展语音 GPIO 交互，同时确保不影响超声波、GPS、RGB、LCD、MQTT 等已验证链路。

## 开发记录

详细阶段记录见 [`DEVLOG.md`](DEVLOG.md)。
