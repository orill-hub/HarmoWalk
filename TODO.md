# HarmoWalk — 开发进度

## ✅ 已完成

### Phase 1：基础外设
- [x] BH1750 光照传感器 + RGB LED 自动照明
- [x] ADC 四键（K3/K4/K5/K6）短按/长按（SOS）
- [x] 蜂鸣器 + 震动马达 + 分级报警（NONE/LOW/MED/HIGH/SOS）
- [x] LCD 320×240 状态显示

### Phase 2.1：MPU6050 跌倒检测（v0.6）
- [x] MPU6050 驱动 I2C ±4g 模式（IMPACT 3.0g 可达）
- [x] 6 状态机：IDLE → FREE_FALL → IMPACT → TILT_CHECK → PRE_ALARM → ALARMED
- [x] 自由落体超时恢复（0.4s 无撞击 → 回到 IDLE）
- [x] PRE_ALARM 2 秒确认窗口，用户站起自动取消
- [x] 串口实时输出加速度/姿态/状态（200ms）
- [x] LCD 同步显示加速度/姿态/状态

### Phase 2.2：人体感应传感器（v0.6）
- [x] GPIO0_PA3 上升沿中断驱动
- [x] 3 秒防抖（150 ticks）防连续误触发
- [x] 夜间有人联动开灯
- [x] Night LED: body detected + low lux -> auto light, no buzzer, auto off
- [x] Ultrasonic obstacle alarm: LOW 80-120cm, MED 40-80cm, HIGH <=40cm

## 🔄 待解决

### SOS 误取消（ADC 噪声）
- [x] SOS 长按触发后立即被 `button_was_new_press()` 误取消
- [ ] 根因：ADC 噪声导致按键状态机在按住期间发生 IDLE→PRESSED 转换
- [x] 方向：重新设计取消机制，不依赖 `button_was_new_press()`

## 📋 待测试（下次上机）

### 跌倒检测
- [ ] 跌倒是能否走完 FREE_FALL/IMPACT → TILT → PRE_ALARM → ALARMED
- [ ] 自由落体超时能回到 IDLE
- [ ] PRE_ALARM 期间站起能取消报警
- [ ] 人体感应 3 秒消抖正常
- [ ] Ultrasonic passive alarm auto clear/downgrade after distance is safe for 1s

### 按键
- [ ] 短按取消 LOW/MED/HIGH 报警
- [ ] 长按 SOS 稳定触发不误取消（待上机验证）

## 📅 计划中

### Phase 3.1：WiFi + MQTT
- [ ] WiFi 联网（模块已接入，待填写 SSID/密码后上机测试）
- [ ] MQTT 数据上报 + SOS 远程报警（待 broker 参数）

### Phase 3.2：语音交互
- [ ] ASR 语音识别
- [ ] TTS 语音播报

### Phase 4：星闪模块（Hi3863 + E53）
- [ ] 超声波测距（交通模块）
- [ ] 指纹识别（门锁模块）
- [ ] NFC 身份确认（门锁模块）
- [ ] 震动马达（穿戴模块）
- [ ] SOS 触摸按键（家居模块）

### Phase 5：自研 PCB
- [ ] 原理图 + 布局 + 大赛标识

### 2026-06-27 Test Notes
- [x] IMPACT test version: one `acc < 0.35g` sample triggers `IMPACT`.
- [ ] Later optimize IMPACT stable logic: restore confirmation window/state machine to reduce false triggers.
- [x] WiFi/MQTT test config: SSID `MQTT`, broker `10.199.232.249:1883`, topic `rk2206/alarm`, no MQTT username/password.
- [x] MQTT alarm event mode: no periodic `OFF` status.
- [x] MQTT serious event mode: publish only `IMPACT` and `SOS`; local ultrasonic LOW/MED/HIGH is not uploaded.
- [x] GPS serial log reduced: keep status parsing for `[STAT] gps=V/00`, suppress raw NMEA spam by default.

### Final Hardware Test：GPS 定位
- [ ] ATGM336H / NEO-6M UART 驱动（最后测试）
- [ ] NMEA-0183 解析（$GPGGA/$GPRMC）（最后测试）
- [ ] 坐标 LCD 显示（GPS 硬件确认后再做）
