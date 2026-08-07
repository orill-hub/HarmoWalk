# SmartCaneApp v0.11 GPS 优先联调版

这是智能盲杖 Android App 的 v0.11 源码，基于 v0.9 准正式优化版继续收敛。

## 本版定位

- 语音交互功能已暂缓，App 内不包含语音交互设置入口和语音配置页面。
- 当前阶段重点转向 GPS 经纬度接入、SOS / IMPACT 报警联调、监护人安全看板和设备状态展示。
- 继续保留前台服务直连 NOT_CONFIGURED 联调能力，方便设备端未完成后端链路时进行真机测试。

## 本版主要能力

- SOS / IMPACT 报警弹窗、通知、历史记录。
- LOW / MED 继续只作为盲杖本地障碍提醒，不进入 App。
- 直连 NOT_CONFIGURED 联调：Broker `192.0.2.1:1883`，Topic `harmowalk/demo/alarm`。
- 支持解析报警消息中的 GPS 扩展字段：`gpsValid`、`lat`、`lng`、`gpsTime` / `locationUpdatedAt`。
- 位置信息统一显示为经纬度：`纬度 xx.xxxxxx，经度 xx.xxxxxx`。
- 设备状态、设备详情、位置页均保持 GPS 待接入 / 已接入的清晰展示。
- 绑定监护人数量在演示模式下根据本机已填写手机号数量显示；正式后端模式下应由后端返回 `familyCount / maxFamilyCount`。
- 所有本地生成时间按北京时间显示到秒。
- 保留最近 20 条 NOT_CONFIGURED 原始消息，避免长时间联调占用过多内存。

## GPS 推荐设备上报格式

最小格式：

```json
{
  "device": "HARMOWALK-DEMO-ONLY",
  "alarm": "SOS",
  "tick": 123456,
  "gpsValid": true,
  "lat": 23.128831,
  "lng": 113.264349
}
```

推荐扩展：

```json
{
  "device": "HARMOWALK-DEMO-ONLY",
  "alarm": "IMPACT",
  "tick": 123456,
  "gpsValid": true,
  "lat": 23.128831,
  "lng": 113.264349,
  "gpsTime": "2026-06-27 19:40:00"
}
```

说明：

- `tick` 仍然只是设备运行计数，不是真实时间。
- 报警正式时间 `createdAt` 应由后端收到 NOT_CONFIGURED 时生成。
- `gpsValid=false` 时，App 应显示“等待 GPS 经纬度上报”，不要显示错误坐标。
- 坐标建议按 GPS 模块原始 WGS84 输出，后续如果接入国内地图导航，再由后端或 App 统一处理坐标转换问题。

## 使用方式

1. 解压源码包到纯英文路径，例如：`C:\AndroidProjects\SmartCaneApp_v011\SmartCaneApp`。
2. 使用 Android Studio 打开包含 `settings.gradle.kts` 的文件夹。
3. 等待 Gradle Sync。
4. 连接 Android 真机或模拟器运行。
5. 进入“设备同步测试”，启动前台监听服务。
6. 触发 RK2206 的 SOS / IMPACT，观察报警和 GPS 字段解析结果。

## 注意

此版本仍是联调测试版。正式产品仍建议使用：

```text
RK2206 -> NOT_CONFIGURED -> 后端 -> WebSocket / 系统推送 -> App
```

语音交互功能已从本版移除，后续需要时可重新作为独立模块规划。


## v0.12 GPS + 高德地图优化

本版重点：

- 语音交互功能已移除，项目阶段重新聚焦 SOS / IMPACT + GPS。
- 位置页升级为“具体位置 + 经纬度 + 高德地图预览”。
- 支持 NOT_CONFIGURED / 后端消息中的 `address` 字段。
- 支持 App 端高德逆地理编码兜底，需要在 `app/build.gradle.kts` 中配置 `AMAP_WEB_SERVICE_KEY`。
- 地图预览使用高德 URI / WebView 方式，便于当前联调阶段快速在国内显示地图。
- 外部地图按钮优先打开高德地图 App，失败时回退到高德网页。

注意：ATGM336H 原始 GPS 坐标按 WGS84 处理；展示到高德地图前 App 会转换到 GCJ-02。
正式产品建议由后端统一做逆地理编码并返回 `address`，App 直接显示。
