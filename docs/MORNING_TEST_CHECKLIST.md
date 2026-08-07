# 明早硬件测试步骤

## 1. 上电前检查

- 确认两个 ECHO 都经过分压，万用表检查没有把 5V 直接接入 GPIO。
- 确认 MG90S 使用独立 5V，且所有模块与 RK2206 共地。
- 确认上方 TRIG/ECHO 为 B0/B1，下方为 B4/B7，舵机信号为 B6。
- 只使用开发板板载 MPU6050；外接蓝色 MPU6050 的 VCC、GND、SDA、SCL 四根线必须全部拔掉，A0/A1 不再连接外部 IMU。
- 将拐杖保持正常直立且静止后再上电，等待约 1 秒完成板载 MPU6050 姿态基准采样。
- 确认人体传感器白色透镜无遮挡并朝向前方。
- 确认 B2/B3 没有再连接超声波，只用于板载 SU-03T。

## 2. 只接舵机测试

上电后观察串口：

```text
[US] upper TRIG=B0 ECHO=B1, lower TRIG=B4 ECHO=B7
[US] MG90S B6/PWM2 scan FRONT-LEFT-FRONT-RIGHT
```

舵机应按前、左、前、右循环。未接超声波时，状态中的距离显示 `-1` 属于正常现象。

如果舵机方向相反，交换左右占空比；如果持续顶住机械限位，立即断电并缩小占空比范围。

## 3. 双超声波测试

先接上方超声波，再接下方超声波。串口每秒应输出类似：

```text
us=L85/F120/R64/LOW35 dir=RIGHT servo=ON risk=LOW/FAST
```

- 分别遮挡左、前、右，确认对应距离变化。
- 只遮挡下方探头，确认 `LOW` 距离变化并优先提示“前方低处有障碍物”。
- 100cm 外无反馈；70-100cm 慢、40-70cm 中、20-40cm 快、20cm 内强反馈。

## 4. SU-03T 测试

- 串口应出现 `[SU03T] ready: B2=RX B3=TX 115200 8N1`。
- 确认 K8 已切回正常运行位置，即 1-2 和 4-5。
- 说“你好盲杖”，再说“紧急求助”，串口应先显示 `[SU03T] RX 10 01`，再显示事件 `0x1001` 并进入SOS。
- 测试取消报警、寻找盲杖、联系人、电话、地址和设备状态。
- 如果RK2206能打印提示编号但没有声音，检查是否已单独烧录SU-03T配置固件。

## 5. NOT_CONFIGURED 测试

当前固件 NOT_CONFIGURED 地址为 `192.0.2.1:1883`。热点地址变化后需要更新宏并重新编译。

先监听回执：

```powershell
D:\iSoftEmbed\Mosquitto\mosquitto_sub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/status -v
```

另开终端依次发送：

```powershell
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"status"}'
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"locate"}'
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"speak","prompt":"family"}'
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"speak","prompt":"phone"}'
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"speak","prompt":"address"}'
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"servo","enabled":false}'
D:\iSoftEmbed\Mosquitto\mosquitto_pub.exe -h 192.0.2.1 -p 1883 -t harmowalk/demo/control -m '{"cmd":"servo","enabled":true}'
```

`status` 回执中的无效距离使用 `-1.0`。每条合法命令都应收到 `ok:true` 回执。

## 6. 回归测试

- 夜间灯仍按 200ms 闪烁。
- SOS和IMPACT仍会上报 `harmowalk/demo/alarm`。
- SOS/IMPACT期间障碍反馈不能覆盖报警。
- 人体检测、NFC、LCD、跌倒检测和按键仍有串口状态或反馈。
