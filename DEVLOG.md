# HarmoWalk — 开发日志

## 2026-07-06 — WiFi/MQTT 固件线归档

### 分支
- `codex/wifi-mqtt-next`

### 变更内容
- 新增 RK2206 WiFi/MQTT 网络上报脚手架。
- MQTT 仅上传严重事件 `IMPACT` / `SOS`，不周期上传 `OFF`，不上传本地超声波 LOW/MED/HIGH。
- 重构报警优先级模式，保留本地超声波提醒与严重事件远程上报的边界。
- 超声波本地报警受人体传感器当前电平门控，避免无人时误蜂鸣、误震动、误红灯。
- GPS 原始 NMEA 刷屏关闭，保留 `[STAT]` 中的 `gps=V/00` 状态字段。
- 保留下一阶段语音模块和 App 后端接口设计方向到本日志，避免依赖 TODO 文件。

### 测试状态
- 该线已完成上板测试确认，可以作为硬件侧 WiFi/MQTT 阶段性基线保留。

### 后续事项
- GPS 定位解析、坐标显示和上传策略仍作为最后阶段测试项。
- 语音模块接入时需确认不影响蜂鸣器、震动、RGB、LCD、MQTT 和超声波人体门控逻辑。
- App 后端仍需实现设备绑定、设备状态、报警历史和实时报警通道。

### 清理
- 删除 `TODO.md`，后续进度只记录到 `DEVLOG.md`。

---

## 2026-05-21 — v0.6 跌倒检测 + 人体感应 + 实时显示

### 变更内容

**MPU6050 ±4g 模式修正**
- MPU6050 从 ±2g（16384 LSB/g）改为 ±4g（8192 LSB/g，寄存器 0x1C=0x08）
- 原因：IMPACT 阈值 3.0g 在 ±2g 模式下物理不可达，导致跌倒检测永远卡在 FREE_FALL

**跌倒检测状态机优化**
- 去掉采样间隔控制，每个 tick（50Hz）读取加速度
- FREE_FALL 超时从 1s 缩至 0.4s（20 ticks），加快恢复
- 新增 `fall_detect_get_data()` 导出原始加速度/模值/姿态/状态
- PRE_ALARM 期间每秒检查姿态，用户站起自动取消报警

**人体感应传感器**
- GPIO0_PA3 上升沿中断，3 秒防抖（150 ticks）防连续触发
- 增加检测计数统计 `body_sensor_get_count()`
- 夜间检测到人联动 RGB LED 开灯

**防跌倒预警**
- 人体感应检测到人 + 倾斜角度 >35° → 触发 ALARM_LOW
- 在用户真正跌倒前提前预警，区别于撞击后的 ALARM_HIGH

**LCD + 串口实时显示**
- 串口每 200ms 输出 `[ACC] ax= ay= az= | mag= | pitch= roll= | State=`
- LCD 新增三行：加速度模值 / 俯仰横滚角 / 状态名
- LCD 光照/ LED 状态每秒刷新

**Bug 修复**
- lcd.c 缺少 `#include <stdio.h>` `<string.h>` `"los_task.h"` — 补全
- K5 按键 ADC 阈值修复

### 编译
- 861/861 全通过，8 秒
- 产物：`Firmware.img`（~2.0MB）

### 待办
- 上机测试跌倒检测全流程（未验证）

---

## 2026-05-22 — ADC 按键抗噪声 + SOS 修复（进行中）

### 变更内容

**ADC 按键驱动重写（button.c）**
- 增加 `button_is_pressed()` 查询当前按键是否按住
- 增加 `button_was_new_press()` 边缘检测（每按一次只返回一次 true）
- 松开消抖从 5 增至 50（1000ms），防止 ADC 噪声误判松开
- 切换按键消抖：PRESS_CONFIRM=3 次确认后才切换
- 按住期间锁定 g_press_count 计数，不受 KEY_NONE 噪声影响

**跌倒检测过滤优化（fall_detect.c）**
- 新增一阶低通滤波（α=0.3），解决 FREE_FALL 误触发
- 拆分滤波值（accelMag → FREE_FALL 判定）和原始值（accelMagRaw → IMPACT 判定）
- FREE_FALL 期间原始值 >0.5g 提前退出（防误触发）
- `fall_detect_get_data()` 新增 magRaw 参数导出

**SOS 取消逻辑（smart_cane_entry.c）**
- SOS 触发后进入 `sos_wait_release` 状态，等待按键完全松开（30 次连续 KEY_NONE ≈ 600ms）
- 松开后才允许 `button_was_new_press()` 取消 SOS
- **问题：修复未生效**，ADC 噪声仍导致触发即取消，待重新设计

**结构文件更新**
- CLAUDE.md：新增开发工作流、烧录说明、缓存路径
- TODO.md：重组为待解决/待测试/计划中

### 编译
- 861/861 全通过，9 秒
- 产物：`Firmware.img`

### 待解决
- SOS 触发即取消：`button_was_new_press()` 在噪声下不可靠，需换方案

---

## 2026-06-18 — SOS 取消逻辑重设计

### 变更内容

**SOS 取消逻辑**
- 删除 `button_was_new_press()` 取消报警路径
- 短按事件统一取消当前报警，包括 SOS
- 长按触发 SOS 后不会产生短按事件，必须松开后再次短按才取消

### 待验证
- 上机确认长按 SOS 不再触发即取消
- 上机确认再次短按可取消 SOS/LOW/MED/HIGH 报警

---

## 2026-06-26 — MPU6050 姿态更新与跌倒触发排查

### 变更内容

**MPU6050 读数诊断**
- 初始化时读取 `WHO_AM_I`，自动尝试 `0x68/0x69`
- 串口打印实际 MPU6050 地址和设备 ID
- 读失败时清零输出并限频打印错误，避免使用未初始化数据

**倾斜预警**
- `fall_detect_tick()` 每 20ms 更新 `pitch/roll`
- 修复 IDLE 状态下姿态角不更新导致倾斜无反应的问题

**跌倒检测**
- 增加直接撞击入口：原始加速度 `>3.0g` 可直接进入 `IMPACT`
- 原有自由落体入口仍保留：滤波加速度 `<0.35g`

### 使用和阈值
- 倾斜预警：人体感应触发后，`pitch` 或 `roll` 超过 `35°` 触发 `ALARM_LOW`
- 跌倒高报警：`FREE_FALL <0.35g` 或直接撞击 `>3.0g`，随后倾斜 `>45°` 并保持 2 秒触发 `ALARM_HIGH`
- 取消：短按任意 ADC 按键
