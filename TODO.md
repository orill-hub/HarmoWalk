# HarmoWalk TODO

## 已完成并已上板测试

### 基础外设
- [x] 启动自检：蜂鸣器 + 震动马达 + LCD。
- [x] LCD 320x240 初始化和状态显示。
- [x] BH1750 光照检测，串口输出 `lux=...`。
- [x] RGB 夜间自动开关灯。
- [x] ADC 按键短按/长按识别。
- [x] 蜂鸣器、震动马达、红灯分级报警输出。

### 夜间照明
- [x] 人体感应触发 + 低光照 -> 夜间灯亮。
- [x] 夜间灯不触发蜂鸣/震动。
- [x] 夜间灯在无更高优先级报警时工作。

### 超声波本地障碍提醒
- [x] 超声波测距串口显示：`us=xxcm obs=LOW/MED/HIGH/--`。
- [x] 本地障碍提醒阈值：
  - `80cm < us <= 120cm` -> `ALARM_LOW`
  - `40cm < us <= 80cm` -> `ALARM_MED`
  - `us <= 40cm` -> `ALARM_HIGH`
- [x] 超声波本地 LOW/MED/HIGH 不上传 MQTT。
- [x] 超声波本地提醒受人体传感器当前电平门控：只有 `GPIO0_PA3` 当前检测到人体时才允许报警动作。
- [x] 没有人体当前电平时，即使串口显示 `obs=HIGH`，也不应蜂鸣/震动/红灯报警。

### SOS / IMPACT
- [x] SOS 长按约 3 秒触发。
- [x] SOS 激活后长按约 3 秒取消。
- [x] IMPACT 测试版：一次检测到 `acc < 0.35g` 即触发 `ALARM_IMPACT`。
- [x] `ALARM_IMPACT` 替代旧的跌倒/撞击 `ALARM_HIGH` 远程事件含义。
- [x] `STATE=SAFE/IMPACT/SOS` 串口状态显示。

### WiFi + MQTT
- [x] WiFi 测试配置：SSID `MQTT`，密码已写入固件。
- [x] MQTT broker：`10.199.232.249:1883`。
- [x] MQTT topic：`rk2206/alarm`。
- [x] MQTT 用户名/密码为空。
- [x] MQTT 只上传严重事件：`IMPACT` 和 `SOS`。
- [x] MQTT 不周期上传 `OFF`。
- [x] MQTT 不上传本地超声波 LOW/MED/HIGH。

### GPS 串口
- [x] GPS 原始 NMEA 刷屏已关闭。
- [x] `[STAT]` 保留 `gps=V/00` 状态字段。
- [ ] GPS 定位本身最后测试。

## 当前测试版说明

### 2026-06-28 当前固件
- [x] 分支：`codex/wifi-mqtt-next`。
- [x] 烧录文件已生成到 `C:\Users\xxxduck\Desktop\images\Firmware.img`。
- [x] 当前已测试成功的固件代码提交：`9ecd04d Gate ultrasonic alarm by active body sensor`。
- [x] 2026-06-28 上板确认：超声波本地报警已正确受人体传感器当前电平门控。
- [ ] 当前分支存在未推送提交，尚未推送。

### 当前串口字段约定
- `STATE=SAFE`：没有 IMPACT/SOS 严重事件。
- `STATE=IMPACT`：撞击/跌倒严重事件激活。
- `STATE=SOS`：SOS 激活。
- `obs=LOW/MED/HIGH`：超声波距离等级显示，不等于一定正在报警；是否动作还要看人体传感器当前电平。

## 待复测

- [x] 人体当前电平为无人体时，近距离超声波只显示 `obs=HIGH`，不蜂鸣、不震动、不红灯报警。
- [x] 人体当前电平为有人时，超声波 LOW/MED/HIGH 正常报警。
- [ ] 超声波距离恢复安全或数据无效后，本地报警 1 秒内清除。
- [ ] IMPACT 长按取消。
- [ ] SOS 长按触发和长按取消。
- [ ] MQTT 只收到 `IMPACT` / `SOS`，不收到 `OFF` 或超声波 LOW/MED/HIGH。

## 后续优化

- [ ] IMPACT 稳定版：把当前一次 `acc < 0.35g` 测试触发改回确认窗口/状态机，降低误触发。
- [ ] 决定 App/后端是否需要单独的周期设备状态 topic。
- [ ] Android App 后端接口、设备绑定、报警历史、实时推送机制尚未实现。

## 最后测试

- [ ] GPS 定位解析。
- [ ] GPS 坐标显示。
- [ ] GPS 坐标上传策略。
