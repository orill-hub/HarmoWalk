# 设备 NOT_CONFIGURED 联调测试指南

## 当前版本

SmartCaneApp v0.7 Foreground Device Test

## 测试目标

验证真实 RK2206 设备触发 SOS / IMPACT 后，Android 真机可以通过前台服务监听 NOT_CONFIGURED 并收到报警。

## NOT_CONFIGURED 配置

- Broker：192.0.2.1
- Port：1883
- Topic：harmowalk/demo/alarm
- Username / Password：空

## 正式报警类型

```json
{"device":"HARMOWALK-DEMO-ONLY","alarm":"SOS","tick":123456}
{"device":"HARMOWALK-DEMO-ONLY","alarm":"IMPACT","tick":123456}
```

LOW / MED 不进入 App，不弹窗、不通知、不入历史。

## 真机测试步骤

1. 手机连接与 RK2206 / NOT_CONFIGURED Broker 同一局域网。
2. 安装并打开 App。
3. 允许通知权限。
4. 进入“设备同步测试”。
5. 点击“启动前台监听服务”。
6. 检查通知栏是否出现“智能盲杖设备监听中”。
7. 触发 RK2206 SOS 或 IMPACT。
8. App 应收到 NOT_CONFIGURED 原始消息，并弹出报警通知/全屏报警。
9. 可切后台、锁屏后再次触发，测试前台服务后台监听能力。
10. 使用“导出测试日志”发送最近 20 条 NOT_CONFIGURED 消息给队友排查。

## 注意事项

- 前台服务能提升后台存活率，但不能替代正式系统推送。
- 如果用户强行停止 App、手机断网、系统杀掉服务，仍可能收不到。
- 正式版需要后端 + 系统推送作为报警兜底。
