# SmartCaneApp v0.9 准正式优化版

这是智能盲杖 Android App 的 v0.9 源码，基于 v0.8 后端联调准备版继续优化。

## 本版主要变化

- 设备状态页“绑定监护人”不再固定显示演示数量。
- 在演示 / 直连 MQTT 模式下，绑定监护人数量会根据本机“三位监护人”页面中已填写手机号的数量即时更新。
- 在正式后端模式下，绑定监护人数量应显示后端返回的 `familyCount / maxFamilyCount`。
- 设备状态页新增“绑定数量说明”，避免把本地演示数据误认为真实后端绑定数据。
- 首页设备卡片和设备详情页同步显示更严谨的绑定数量说明。
- 监护人信息修改后，返回设备状态页会立即刷新绑定数量。
- 继续保留 ForegroundService 直连 MQTT 联调能力。
- 继续支持 SOS / IMPACT 报警、GPS 扩展字段解析、北京时间显示、日志导出。

## 绑定监护人数量规则

### 演示 / 直连联调模式

App 暂时没有真实后端绑定关系，所以显示：

```text
本地配置 0~3 / 3（待后端同步）
```

数量来自“三位监护人”页面中已经填写手机号的监护人数量。

### 正式后端模式

后端应返回：

```json
{
  "familyCount": 2,
  "maxFamilyCount": 3
}
```

App 显示：

```text
2 / 3（后端同步）
```

后端必须强制限制最多 3 位监护人，App 只负责展示和前端提示。

## 当前 MQTT 测试配置

- Broker: 10.199.232.249
- Port: 1883
- Topic: rk2206/alarm
- Username/Password: 空

## 正式报警类型

只处理：

- SOS
- IMPACT

LOW / MED 不进入 App 报警历史，不弹窗，不通知。

## 使用方式

1. 解压源码包到纯英文路径，例如 `C:\AndroidProjects\SmartCaneApp_v09\SmartCaneApp`。
2. 使用 Android Studio 打开包含 `settings.gradle.kts` 的 `SmartCaneApp` 文件夹。
3. 等待 Gradle Sync。
4. 连接真机或模拟器运行。
5. 进入“设备同步测试”，启动前台监听服务。

## 注意

此版本仍是联调测试版。正式产品仍建议使用：

```text
RK2206 -> MQTT -> 后端 -> WebSocket / 系统推送 -> App
```
