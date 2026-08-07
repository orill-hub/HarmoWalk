# NFC DeepLink 与 App 配合说明

## 硬件端已完成

- 板载 NFC 芯片：NT3H1201 动态 NFC 标签。
- 通信方式：RK2206 通过 I2C2 写入 NFC 标签内容。
- NFC 内容：写入设备绑定网页 URL。
- 当前 URL：

```text
https://example.invalid/bind?d=HW-DEMO-ONLY&s=DEMO-NOT-A-SECRET
```

- 参数含义：
  - `d`：设备编号，当前为 `HW-DEMO-ONLY`
  - `s`：绑定密钥，当前为 `DEMO-NOT-A-SECRET`

硬件端只负责提供设备身份入口，不直接保存使用者身份证号、住址等敏感信息。

## 网页兜底页已完成

文件：

```text
D:\iSoftEmbed\dev-files\nfc-demo\b.html
```

页面能力：

- 展示设备编号、绑定密钥、设备状态、持有者、监护人等信息。
- 页面打开后自动尝试唤起 App：

```text
harmowalk://bind?deviceId=HW-DEMO-ONLY&secret=DEMO-NOT-A-SECRET
```

- 用户点击“打开 App 绑定设备”时，也会手动触发同一个 DeepLink。
- 如果手机未安装 App，页面保留设备信息，作为演示和手动绑定兜底。

## App 端需要完成

### 1. 注册 DeepLink

Android App 需要在 `AndroidManifest.xml` 中声明可处理：

```text
harmowalk://bind
```

示例：

```xml
<activity
    android:name=".BindDeviceActivity"
    android:exported="true">

    <intent-filter>
        <action android:name="android.intent.action.VIEW" />
        <category android:name="android.intent.category.DEFAULT" />
        <category android:name="android.intent.category.BROWSABLE" />

        <data
            android:scheme="harmowalk"
            android:host="bind" />
    </intent-filter>
</activity>
```

### 2. 解析绑定参数

App 打开后读取：

```kotlin
val uri = intent?.data
val deviceId = uri?.getQueryParameter("deviceId")
val secret = uri?.getQueryParameter("secret")
```

### 3. 进入绑定确认页

页面建议显示：

- 设备编号
- 绑定密钥
- 设备状态
- 当前登录监护人
- 持有者信息录入入口
- 最多 3 位监护人绑定入口

用户点击确认后，再保存绑定关系。

### 4. 显示使用者信息

使用者信息不建议直接写入 NFC。推荐 App 通过设备编号查询或本地保存：

- 使用者姓名
- 使用者电话
- 紧急联系人
- 三位监护人
- 设备状态
- 最近报警记录

## 演示流程

```text
手机触碰 NFC
-> 打开 b.html 网页
-> 网页自动尝试 harmowalk://bind
-> 已安装 App：进入 App 绑定页
-> 未安装 App：停留在网页设备信息页
```

## 后续正式版优化

- 将本地 IP 页面替换为 HTTPS 域名页面。
- 使用 Android App Links 替代纯自定义 Scheme。
- 后端校验 `deviceId + secret`，防止伪造绑定。
- 支持二维码作为 NFC 不兼容时的兜底入口。
