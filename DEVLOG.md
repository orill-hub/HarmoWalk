# HarmoWalk — 开发日志

## 2026-07-06 — Android App 设备测试线归档

### 分支
- `codex/android-app-device-test`

### 变更内容
- 新增 `android/SmartCaneApp` Android 设备测试应用。
- 增加设备状态、报警记录、MQTT 测试、WebSocket 报警、后台 API 对接相关页面和数据层。
- 接入 AMap 坐标转换/逆地理编码辅助逻辑。
- 补充 Android 构建脚本、Gradle wrapper 和后端最小 API 文档。
- 更新到 v0.12.1，加入地图降级显示，并移除 mock GPS 提示。

### 测试状态
- 该线已完成测试确认，可以作为 Android App 设备测试版本保留。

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
