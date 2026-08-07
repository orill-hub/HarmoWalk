# 后端最小接口与正式链路建议

当前 App v0.11 是 GPS 优先联调版，支持前台服务直连 NOT_CONFIGURED。正式版不建议 App 长期直连 NOT_CONFIGURED，而应采用：

```text
RK2206 -> NOT_CONFIGURED Broker -> 后端 -> WebSocket / 系统推送 -> App
```

## 设备端 NOT_CONFIGURED 协议

正式报警类型只保留：SOS、IMPACT。

```json
{"device":"HARMOWALK-DEMO-ONLY","alarm":"SOS","tick":123456}
{"device":"HARMOWALK-DEMO-ONLY","alarm":"IMPACT","tick":123456}
```

说明：

- `device` 是设备端短 ID，后端应映射为业务设备 ID，例如 `CANE-DEMO-000001`。
- `tick` 是设备运行计数，不是真实时间。
- `createdAt` 由后端收到 NOT_CONFIGURED 时生成。
- LOW / MED 属于本地障碍提醒，不进入正式报警流。

## GPS 字段要求

GPS 接入后，建议最小字段：

```json
{
  "gpsValid": true,
  "lat": 23.128831,
  "lng": 113.264349,
  "gpsTime": "2026-06-27 19:40:00"
}
```

`gpsTime` 可选，也可由后端使用 `locationUpdatedAt`。

## 后端必须实现的核心能力

1. 订阅 NOT_CONFIGURED：`harmowalk/demo/alarm`。
2. 将 `device=HARMOWALK-DEMO-ONLY` 映射为 `deviceId=CANE-DEMO-000001`。
3. 收到 SOS / IMPACT 后生成 `alarmId`。
4. 收到报警时生成 `createdAt`，格式建议 `yyyy-MM-dd HH:mm:ss` 或 ISO8601。
5. 10 秒内同一 `deviceId + alarmType` 去重。
6. 保存报警历史。
7. 保存持有者姓名、持有者手机号。
8. 保存最多 3 位监护人绑定关系。
9. 第 4 位监护人绑定时后端拒绝。
10. WebSocket 只推送 SOS / IMPACT。
11. 报警历史接口支持分页。
12. 后期接入系统推送，确保 App 被杀后台后仍能收到报警通知。

## 最小 REST API

```http
POST /api/app/register
POST /api/devices/bind
GET  /api/devices
GET  /api/devices/{deviceId}
GET  /api/devices/{deviceId}/location/latest
GET  /api/devices/{deviceId}/alarms?page=1&pageSize=20
POST /api/alarms/{alarmId}/ack
GET  /ws/alarms
```

## WebSocket 推送示例

```json
{
  "type": "alarm",
  "alarm": {
    "alarmId": "ALARM-20260627-000001",
    "deviceId": "CANE-DEMO-000001",
    "deviceName": "演示智能盲杖",
    "alarmType": "SOS",
    "alarmName": "SOS 求救",
    "level": "critical",
    "status": "new",
    "createdAt": "2026-06-27 19:40:00",
    "location": {
      "available": true,
      "lat": 23.128831,
      "lng": 113.264349,
      "time": "2026-06-27 19:40:00",
      "isMock": false
    }
  }
}
```

## v0.9 绑定监护人数量要求

设备详情接口和设备列表接口建议返回：

```json
{
  "deviceId": "CANE-DEMO-000001",
  "deviceName": "演示智能盲杖",
  "familyCount": 2,
  "maxFamilyCount": 3
}
```

说明：

1. `familyCount` 必须由后端根据真实绑定关系统计。
2. `maxFamilyCount` 当前固定建议为 3。
3. 第 4 位监护人绑定时，必须由后端拒绝。
4. App 端显示数量，但不能作为最终绑定限制。
5. 演示 / 直连 NOT_CONFIGURED 模式下，App 会按本机已填写手机号的监护人数量显示，并明确标注“待后端同步”。
