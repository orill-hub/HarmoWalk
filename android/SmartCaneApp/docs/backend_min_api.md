# 智能盲杖 App v0.4 后端最小接口建议

## 当前设备 MQTT 报警协议

正式报警只包含：

```json
{"device":"rk2206","alarm":"SOS","tick":123456}
{"device":"rk2206","alarm":"IMPACT","tick":123456}
```

LOW 是盲杖本地低级障碍提醒，不上传 App，不进入报警历史。

## 后端职责

1. 订阅 `rk2206/alarm`。
2. 收到 SOS / IMPACT 后生成 `alarmId`。
3. 后端生成真实时间 `createdAt`，不要把设备 `tick` 当真实时间。
4. 将 `device = rk2206` 临时映射为 `deviceId = CANE-DEMO-000001`。
5. 保存报警记录。
6. 查询该设备绑定的最多 3 位监护人 App。
7. 第一版通过 WebSocket 同步推送给在线 App。
8. 后期接入手机系统推送。

## REST API

### App 注册

`POST /api/app/register`

```json
{
  "clientId": "android-uuid",
  "clientName": "Xiaomi 14",
  "phoneModel": "Xiaomi 14"
}
```

### 设备绑定

`POST /api/devices/bind`

```json
{
  "clientId": "android-uuid",
  "deviceId": "CANE-DEMO-000001",
  "bindSecret": "8F3K-29QP",
  "nickname": "爷爷的盲杖",
  "holderName": "爷爷",
  "holderPhone": "13600000000"
}
```

后端必须强制：一个设备最多绑定 3 位监护人。

### 获取设备列表

`GET /api/devices?clientId=android-uuid`

返回字段建议包含：

```json
{
  "success": true,
  "devices": [
    {
      "deviceId": "CANE-DEMO-000001",
      "deviceName": "爷爷的盲杖",
      "status": "online",
      "lastAlarmType": "SOS",
      "lastSeenAt": "2026-06-27T19:40:00+08:00",
      "holderName": "爷爷",
      "holderPhone": "13600000000",
      "gps": {
        "available": true,
        "lat": 23.1291,
        "lng": 113.2644,
        "time": "2026-06-27T19:40:00+08:00",
        "isMock": false
      },
      "familyCount": 2,
      "maxFamilyCount": 3
    }
  ]
}
```

### 获取报警历史

`GET /api/devices/{deviceId}/alarms?clientId=android-uuid`

报警历史只返回 SOS / IMPACT。

### 确认报警

`POST /api/alarms/{alarmId}/ack`

```json
{
  "clientId": "android-uuid"
}
```

当前没有设备 CLEAR 上报，App 先用用户确认作为报警关闭状态。

## WebSocket

`GET /ws/alarms?clientId=android-uuid`

推送示例：

```json
{
  "type": "alarm",
  "alarm": {
    "alarmId": "ALARM-20260627-000001",
    "deviceId": "CANE-DEMO-000001",
    "deviceName": "爷爷的盲杖",
    "alarmType": "IMPACT",
    "alarmName": "跌倒/撞击报警",
    "level": "critical",
    "status": "new",
    "createdAt": "2026-06-27T19:40:00+08:00",
    "location": {
      "available": true,
      "lat": 23.1291,
      "lng": 113.2644,
      "time": "2026-06-27T19:40:00+08:00",
      "isMock": false
    }
  }
}
```
