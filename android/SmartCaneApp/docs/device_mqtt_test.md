# 设备 MQTT 直连测试说明

## 测试目标

在后端 REST API / WebSocket 尚未完成时，Android App 直接订阅设备 MQTT Topic，验证真实 RK2206 的 SOS / IMPACT 能否被 App 收到并触发报警 UI。

## MQTT 参数

```text
Broker: 10.199.232.249
Port: 1883
Username: 空
Password: 空
Topic: rk2206/alarm
```

## 当前正式报警类型

```json
{"device":"rk2206","alarm":"SOS","tick":123456}
```

```json
{"device":"rk2206","alarm":"IMPACT","tick":123456}
```

## LOW 的处理

LOW 是盲杖本地低级障碍提醒，当前不上传 App。即使 App 测试时收到 LOW，也不应弹窗、不应通知、不应进入报警历史。

## App 测试路径

```text
打开 App
↓
进入设备详情或首页
↓
点击“设备同步测试”
↓
点击“连接并监听”
↓
触发 RK2206 SOS / IMPACT
↓
App 弹出全屏报警
```

## 成功标准

- App 显示 MQTT 已连接。
- 页面能看到最近收到的原始 MQTT JSON。
- SOS 触发后 App 弹出 SOS 求救。
- IMPACT 触发后 App 弹出跌倒/撞击报警。
- 报警历史中能看到 SOS / IMPACT。

## 网络检查

在另一台电脑测试时，必须确认这台电脑或手机能访问 Broker：

```text
ping 10.199.232.249
```

如果 ping 不通，先解决网络问题。Android App 无法跨网络直接连接内网 Broker。
