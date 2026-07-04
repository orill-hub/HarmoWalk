# v0.12 GPS + 高德地图联调任务

## App 本版能力

- 删除语音交互相关功能，保留 SOS / IMPACT、前台 MQTT 监听、三位监护人、北京时间显示、报警历史等能力。
- 位置显示升级为：具体位置 + 纬度 + 经度 + 更新时间。
- 地图预览改为高德地图网页/URI 方式，适合国内演示。
- App 可解析 MQTT / 后端中的 GPS 字段：gpsValid、lat、lng、gpsTime/locationUpdatedAt、address。
- App 可选使用高德 Web 服务逆地理编码：在 `app/build.gradle.kts` 中配置 `AMAP_WEB_SERVICE_KEY` 后，可将经纬度解析为具体地址。

## 设备端任务

1. ATGM336H 继续优先解决 NMEA 稳定解析。
2. 坐标必须转换为十进制度，例如：`lat=23.128831`，`lng=113.264349`。
3. 统一上报 WGS84 原始 GPS 坐标。
4. `gpsValid=false` 时不要上传 `0,0`。
5. SOS / IMPACT 报警触发时，尽量携带最近一次有效 GPS 坐标。
6. 推荐报警上报：

```json
{
  "device": "rk2206",
  "alarm": "SOS",
  "tick": 123456,
  "gpsValid": true,
  "lat": 23.128831,
  "lng": 113.264349,
  "gpsTime": "2026-06-27 19:40:00"
}
```

7. 如果定位无效，也要上报警报：

```json
{
  "device": "rk2206",
  "alarm": "IMPACT",
  "tick": 123456,
  "gpsValid": false
}
```

8. 后续周期位置上报建议单独 topic：`rk2206/location`，不要和报警 topic 混在一起。
9. 演示阶段 GPS 周期可 2~5 秒一次；正式阶段建议 5~10 秒一次，静止时更低。
10. 串口日志建议打印：gpsValid、lat、lng、卫星数量、原始 NMEA 定位状态。

## 后端任务

1. 后端继续将 `device=rk2206` 映射为业务设备 ID：`CANE-DEMO-000001`。
2. 后端收到 SOS / IMPACT 后必须生成：`alarmId`、`createdAt`。
3. `createdAt` 使用标准北京时间，不使用设备 tick。
4. 后端解析并保存：`gpsValid`、`lat`、`lng`、`gpsTime`、`address`、`rawPayload`。
5. 如果 `gpsValid=true`，后端调用高德逆地理编码，将坐标解析成 `address`。
6. 报警历史应保存报警发生时的位置快照，不能只显示设备当前最新位置。
7. WebSocket 推送报警时带上 location：

```json
{
  "type": "alarm",
  "alarm": {
    "alarmId": "ALARM-001",
    "deviceId": "CANE-DEMO-000001",
    "alarmType": "SOS",
    "createdAt": "2026-06-27 19:40:00",
    "location": {
      "available": true,
      "lat": 23.128831,
      "lng": 113.264349,
      "address": "广东省广州市越秀区中山五路附近",
      "time": "2026-06-27 19:40:00",
      "isMock": false
    }
  }
}
```

8. 最新位置接口建议返回：

```json
{
  "success": true,
  "location": {
    "available": true,
    "lat": 23.128831,
    "lng": 113.264349,
    "address": "广东省广州市越秀区中山五路附近",
    "time": "2026-06-27 19:40:00",
    "isMock": false
  }
}
```

9. 如果 GPS 无效，后端不要伪造地址，不要伪造经纬度。
10. 高德地图国内使用更合适，但后端要注意接口 Key、调用频率、缓存和合规。
