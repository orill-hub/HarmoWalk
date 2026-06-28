# 智能盲杖 Android App 演示版 v0.5-device-test

这是智能盲杖项目的 Android 监护端演示工程，使用 Kotlin + Jetpack Compose 开发。

## v0.5 本版重点

本版在 v0.4 的基础上新增“设备同步测试”能力，用于后端未完成前的初步硬件联调：

- App 可直接连接 MQTT Broker：`10.199.232.249:1883`
- 订阅 Topic：`rk2206/alarm`
- 识别设备当前正式报警：`SOS`、`IMPACT`
- 忽略 `LOW`，LOW 只作为盲杖本地低级障碍提醒，不进入 App
- 收到真实 MQTT 报警后，App 会弹出全屏报警、显示本地通知、写入演示报警历史

当前设备端正式消息示例：

```json
{"device":"rk2206","alarm":"SOS","tick":123456}
```

```json
{"device":"rk2206","alarm":"IMPACT","tick":123456}
```

> 注意：本版“直连 MQTT”仅用于联调测试。正式产品仍建议使用：RK2206 → MQTT → 后端 → WebSocket/系统推送 → App。

## 默认演示设备

```text
deviceId: CANE-DEMO-000001
bindSecret: 8F3K-29QP
设备名称：智能盲杖演示机
```

## 如何打开项目

1. 安装 Android Studio。
2. 解压本项目压缩包。
3. 用 Android Studio 打开包含 `settings.gradle.kts` 的 `SmartCaneApp` 文件夹。
4. 等待 Gradle Sync 完成。
5. 连接 Android 手机或启动模拟器。
6. 点击顶部绿色 Run 按钮运行。

## 如何测试真实设备 MQTT 报警

1. 确认 RK2206 设备可以连接 Wi-Fi 并发布 MQTT。
2. 确认测试手机/模拟器所在电脑可以访问 `10.199.232.249:1883`。
3. 打开 App。
4. 进入“设备同步测试”。
5. 点击“连接并监听”。
6. 触发 RK2206 的 SOS 或 IMPACT。
7. App 收到 MQTT 消息后会弹出报警。

## 换另一台电脑测试

1. 把 `SmartCaneApp_v0.5_device_test.zip` 拷贝到另一台电脑。
2. 在另一台电脑安装 Android Studio。
3. 解压 zip。
4. Android Studio 选择 `File > Open`，打开解压后的 `SmartCaneApp` 文件夹。
5. 等待 Gradle Sync。
6. 启动模拟器或连接 Android 手机。
7. 点击 Run。
8. 进入 App 的“设备同步测试”页面连接 MQTT。

如果另一台电脑无法连接 MQTT，请检查：

- 另一台电脑是否和 MQTT Broker 在同一网络。
- `10.199.232.249` 是否能 ping 通。
- Broker 的 1883 端口是否允许访问。
- Windows 防火墙是否拦截。
- 如果使用真机，手机必须连接同一 Wi-Fi，不要使用 4G/5G。

## 当前仍是演示/测试阶段

- GPS 经纬度尚未由设备 MQTT 上报。
- `tick` 是设备运行计数，不是标准时间。
- 三位监护人同步通知正式版应由后端控制。
- 持有者手机号正式版应由后端保存，App 只缓存展示。
