# GPS 后端接口建议

## 设备详情接口

```http
GET /api/devices/{deviceId}
```

建议返回：

```json
{
  "success": true,
  "device": {
    "deviceId": "CANE-DEMO-000001",
    "deviceName": "演示智能盲杖",
    "status": "active",
    "lastSeenAt": "2026-06-27 19:40:00",
    "familyCount": 2,
    "maxFamilyCount": 3,
    "gps": {
      "available": true,
      "lat": 23.128831,
      "lng": 113.264349,
      "time": "2026-06-27 19:40:00",
      "isMock": false
    }
  }
}
```

## 最新位置接口

```http
GET /api/devices/{deviceId}/location/latest
```

建议返回：

```json
{
  "success": true,
  "location": {
    "available": true,
    "lat": 23.128831,
    "lng": 113.264349,
    "time": "2026-06-27 19:40:00",
    "isMock": false
  }
}
```

## 报警 WebSocket 推送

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

## 关键规则

1. `createdAt` 由后端生成，不能使用设备 `tick`。
2. `lat`、`lng` 必须是十进制度。
3. GPS 无效时 `available=false`，不要返回 `0,0`。
4. 报警历史保存的是报警发生瞬间的位置快照。
5. 设备最新位置和报警历史位置不能混淆。
