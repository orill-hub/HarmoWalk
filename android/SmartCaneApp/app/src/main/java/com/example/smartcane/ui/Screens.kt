package com.example.smartcane.ui

import android.Manifest
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import android.net.Uri
import android.os.Build
import android.annotation.SuppressLint
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.Toast
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material.icons.filled.Call
import androidx.compose.material.icons.filled.CheckCircle
import androidx.compose.material.icons.filled.History
import androidx.compose.material.icons.filled.Info
import androidx.compose.material.icons.filled.LocationOn
import androidx.compose.material.icons.filled.Person
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material.icons.filled.Warning
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.Divider
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.ListItem
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import androidx.compose.ui.viewinterop.AndroidView
import androidx.core.content.ContextCompat
import com.example.smartcane.data.local.DevConfig
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.EmergencyContact
import com.example.smartcane.data.model.GpsInfo
import com.example.smartcane.data.model.alarmDescriptionOf
import com.example.smartcane.data.model.normalizeAlarmType
import com.example.smartcane.BuildConfig
import com.example.smartcane.location.AmapReverseGeocoder
import com.example.smartcane.location.CoordinateUtils
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.time.LocalDateTime
import java.time.OffsetDateTime
import java.time.ZoneId
import java.time.ZonedDateTime
import java.time.format.DateTimeFormatter

private val DeepNavy = Color(0xFF0B1220)
private val Navy2 = Color(0xFF111827)
private val AccentBlue = Color(0xFF2563EB)
private val CalmGreen = Color(0xFF059669)
private val AlertRed = Color(0xFFDC2626)
private val ImpactOrange = Color(0xFFEA580C)
private val WarningAmber = Color(0xFFD97706)
private val SoftBorder = Color(0xFFE5E7EB)

enum class AlarmFilter(val label: String) {
    ALL("全部"), NEW("未处理"), ACK("已知晓"), SOS("SOS"), IMPACT("跌倒/撞击")
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun DeviceListScreen(
    devices: List<Device>,
    holderName: String,
    holderPhone: String,
    isMockMode: Boolean,
    onAddDevice: () -> Unit,
    onOpenDevice: (String) -> Unit,
    onOpenContacts: () -> Unit,
    onOpenHolderInfo: () -> Unit,
    onOpenMqttTest: () -> Unit,
    onOpenDevSettings: () -> Unit = {}
) {
    Scaffold(
        topBar = { TopAppBar(title = { Text("智能盲杖监护端") }) }
    ) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            item {
                GuardianDashboardCard(
                    devices = devices,
                    holderName = holderName,
                    holderPhone = holderPhone,
                    isMockMode = isMockMode
                )
            }
            item {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = onAddDevice) { Text("添加设备") }
                    OutlinedButton(onClick = onOpenHolderInfo) { Text("持有者信息") }
                    OutlinedButton(onClick = onOpenContacts) { Text("监护人") }
                }
            }
            if (devices.isEmpty()) {
                item { EmptyState("暂无绑定设备", "请添加智能盲杖设备。") }
            } else {
                items(devices) { device ->
                    DeviceCard(device = device, isMockMode = isMockMode, onClick = { onOpenDevice(device.deviceId) })
                }
            }
            item { DeviceSyncEntryCard(onOpenMqttTest) }
            item { DevSettingsEntryCard(onOpenDevSettings) }
        }
    }
}

@Composable
fun DevSettingsEntryCard(onOpenDevSettings: () -> Unit) {
    Card(
        modifier = Modifier.fillMaxWidth(),
        colors = CardDefaults.cardColors(containerColor = Navy2),
        shape = RoundedCornerShape(16.dp),
        border = BorderStroke(1.dp, SoftBorder)
    ) {
        Column(modifier = Modifier.padding(16.dp)) {
            Text("开发者设置", fontWeight = FontWeight.Bold, color = Color.White)
            Text("配置后端 API 地址、切换 Mock/真实模式。", style = MaterialTheme.typography.bodySmall, color = Color(0xFFD1D5DB))
            Spacer(Modifier.height(8.dp))
            OutlinedButton(onClick = onOpenDevSettings, modifier = Modifier.fillMaxWidth()) { Text("进入开发者设置") }
        }
    }
}

@Composable
fun GuardianDashboardCard(devices: List<Device>, holderName: String, holderPhone: String, isMockMode: Boolean) {
    val primaryDevice = devices.firstOrNull()
    val alarm = primaryDevice?.lastAlarmType?.let { normalizeAlarmType(it) }
    val isEmergency = alarm in setOf("SOS", "IMPACT")
    val statusTitle = when (alarm) {
        "SOS" -> "SOS 求救待确认"
        "IMPACT" -> "跌倒/撞击待确认"
        else -> if (devices.isEmpty()) "等待绑定设备" else "当前状态正常"
    }
    val statusSubtitle = when (alarm) {
        "SOS" -> "持有者主动求救，请立即拨打电话并查看位置。"
        "IMPACT" -> "设备检测到跌倒或撞击风险，请尽快确认。"
        else -> "重点监测报警、坐标、持有者联系方式和三位监护人通知。"
    }
    val gradient = if (isEmergency) {
        Brush.linearGradient(listOf(Color(0xFF7F1D1D), AlertRed))
    } else {
        Brush.linearGradient(listOf(DeepNavy, Color(0xFF1D4ED8)))
    }
    Card(
        modifier = Modifier.fillMaxWidth(),
        colors = CardDefaults.cardColors(containerColor = DeepNavy),
        shape = RoundedCornerShape(28.dp),
        elevation = CardDefaults.cardElevation(defaultElevation = 8.dp)
    ) {
        Column(
            Modifier
                .background(gradient)
                .padding(22.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Icon(if (isEmergency) Icons.Default.Warning else Icons.Default.CheckCircle, contentDescription = null, tint = Color.White)
                Text(statusTitle, color = Color.White, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold)
            }
            Text(statusSubtitle, color = Color(0xFFE0ECFF), style = MaterialTheme.typography.bodyMedium)
            Divider(color = Color.White.copy(alpha = 0.25f))
            Text("监护对象：${holderName.ifBlank { primaryDevice?.holderName ?: "未设置" }}", color = Color.White)
            Text("持有者电话：${holderPhone.ifBlank { primaryDevice?.holderPhone ?: "未设置" }}", color = Color.White)
            primaryDevice?.let { Text("监护人绑定：${guardianBindingText(it, isMockMode)}", color = Color.White) }
            Text("当前位置：${formatLocationSummary(primaryDevice?.gps)}", color = Color.White)
            Text("最后上报：${formatDateTime(primaryDevice?.lastSeenAt)}", color = Color.White)
        }
    }
}

@Composable
fun DeviceCard(device: Device, isMockMode: Boolean, onClick: () -> Unit) {
    Card(
        modifier = Modifier
            .fillMaxWidth()
            .clickable { onClick() },
        elevation = CardDefaults.cardElevation(defaultElevation = 4.dp),
        shape = RoundedCornerShape(22.dp),
        border = BorderStroke(1.dp, SoftBorder)
    ) {
        Column(modifier = Modifier.padding(18.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Icon(Icons.Default.Info, contentDescription = null, tint = AccentBlue)
                Column(Modifier.weight(1f)) {
                    Text(device.deviceName, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold)
                    Text("持有者：${device.holderName ?: "未设置"}", style = MaterialTheme.typography.bodySmall)
                    Text("设备编号：${device.deviceId}", style = MaterialTheme.typography.bodySmall)
                }
                StatusPill(statusText(device.status))
            }
            Divider()
            Text("位置：${formatLocationSummary(device.gps)}")
            Text("最近报警：${device.lastAlarmType?.let { alarmLabel(it) } ?: "暂无"}")
            Text("最后上报：${formatDateTime(device.lastSeenAt)}")
            Text("绑定监护人：${guardianBindingText(device, isMockMode)}")
        }
    }
}


@Composable
fun DeviceSyncEntryCard(onOpenMqttTest: () -> Unit) {
    Card(
        modifier = Modifier.fillMaxWidth(),
        shape = RoundedCornerShape(22.dp),
        border = BorderStroke(1.dp, Color(0xFFD8E2F3)),
        colors = CardDefaults.cardColors(containerColor = Color(0xFFF8FAFC))
    ) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                Surface(shape = RoundedCornerShape(14.dp), color = Color(0xFFEFF6FF)) {
                    Icon(Icons.Default.Settings, contentDescription = null, tint = AccentBlue, modifier = Modifier.padding(8.dp))
                }
                Column(Modifier.weight(1f)) {
                    Text("设备联调工具", fontWeight = FontWeight.Bold)
                    Text("仅测试阶段使用：直连 MQTT，验证 RK2206 的 SOS / IMPACT 上报。", style = MaterialTheme.typography.bodySmall)
                }
            }
            OutlinedButton(onClick = onOpenMqttTest, modifier = Modifier.fillMaxWidth()) { Text("进入设备同步测试") }
        }
    }
}

@Composable
fun HeroCard(title: String, subtitle: String) {
    Card(
        modifier = Modifier.fillMaxWidth(),
        colors = CardDefaults.cardColors(containerColor = DeepNavy),
        shape = RoundedCornerShape(24.dp)
    ) {
        Column(
            Modifier
                .background(Brush.linearGradient(listOf(DeepNavy, Color(0xFF1D4ED8))))
                .padding(20.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Text(title, color = Color.White, style = MaterialTheme.typography.titleLarge, fontWeight = FontWeight.Bold)
            Text(subtitle, color = Color(0xFFE0ECFF), style = MaterialTheme.typography.bodyMedium)
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun BindDeviceScreen(
    holderName: String,
    holderPhone: String,
    initialDeviceId: String? = null,
    initialBindSecret: String? = null,
    onBack: () -> Unit,
    onBind: suspend (deviceId: String, bindSecret: String, nickname: String?, holderName: String, holderPhone: String) -> Result<Unit>
) {
    var deviceId by remember(initialDeviceId) { mutableStateOf(initialDeviceId ?: "HW-DEMO-ONLY") }
    var bindSecret by remember(initialBindSecret) { mutableStateOf(initialBindSecret ?: "DEMO-NOT-A-SECRET") }
    var nickname by remember { mutableStateOf("演示智能盲杖") }
    var localHolderName by remember(holderName) { mutableStateOf(holderName.ifBlank { "演示持有者" }) }
    var localHolderPhone by remember(holderPhone) { mutableStateOf(holderPhone.ifBlank { "00000000000" }) }
    var message by remember { mutableStateOf<String?>(null) }
    var loading by remember { mutableStateOf(false) }
    val scope = rememberCoroutineScope()

    Scaffold(topBar = { TopAppBar(title = { Text("添加智能盲杖") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            item { HeroCard("绑定监护对象", "绑定设备时同时填写盲杖持有者信息，报警时可直接拨打持有者电话。") }
            if (!initialDeviceId.isNullOrBlank() || !initialBindSecret.isNullOrBlank()) {
                item {
                    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), colors = CardDefaults.cardColors(containerColor = Color(0xFFEFF6FF)), border = BorderStroke(1.dp, SoftBorder)) {
                        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                            Text("NFC 绑定入口", fontWeight = FontWeight.Bold, color = AccentBlue)
                            Text("已从 NFC DeepLink 读取设备编号和绑定密钥，请确认持有者与监护人信息后完成绑定。")
                            Text("设备状态：待确认绑定")
                            Text("当前登录监护人：本机监护端")
                        }
                    }
                }
            }
            item {
                OutlinedTextField(value = deviceId, onValueChange = { deviceId = it }, label = { Text("设备编号 deviceId") }, modifier = Modifier.fillMaxWidth())
            }
            item {
                OutlinedTextField(value = bindSecret, onValueChange = { bindSecret = it }, label = { Text("绑定密钥 bindSecret") }, modifier = Modifier.fillMaxWidth())
            }
            item {
                OutlinedTextField(value = nickname, onValueChange = { nickname = it }, label = { Text("设备备注名") }, modifier = Modifier.fillMaxWidth())
            }
            item {
                OutlinedTextField(value = localHolderName, onValueChange = { localHolderName = it }, label = { Text("持有者姓名") }, modifier = Modifier.fillMaxWidth())
            }
            item {
                OutlinedTextField(
                    value = localHolderPhone,
                    onValueChange = { localHolderPhone = filterPhone(it) },
                    label = { Text("持有者手机号") },
                    keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Phone),
                    modifier = Modifier.fillMaxWidth()
                )
            }
            item { message?.let { Text(it, color = MaterialTheme.colorScheme.error) } }
            item {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(
                        enabled = !loading,
                        onClick = {
                            loading = true
                            message = null
                            scope.launch {
                                val result = onBind(deviceId.trim(), bindSecret.trim(), nickname.trim(), localHolderName.trim(), localHolderPhone.trim())
                                loading = false
                                if (result.isSuccess) onBack() else message = result.exceptionOrNull()?.message ?: "绑定失败"
                            }
                        }
                    ) {
                        if (loading) CircularProgressIndicator(modifier = Modifier.size(18.dp)) else Text("绑定设备")
                    }
                    OutlinedButton(onClick = onBack) { Text("返回") }
                }
            }
            item { Text("演示版仅使用无效设备编号和无效绑定令牌") }
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun DeviceDetailScreen(
    device: Device?,
    holderName: String,
    holderPhone: String,
    isMockMode: Boolean,
    onBack: () -> Unit,
    onOpenAlarms: (String) -> Unit,
    onOpenStatus: (String) -> Unit,
    onOpenLocation: (String) -> Unit,
    onOpenHolderInfo: () -> Unit,
    onOpenContacts: () -> Unit,
    onOpenMqttTest: () -> Unit,
    onMockAlarm: (String, String) -> Unit
) {
    Scaffold(topBar = { TopAppBar(title = { Text(device?.deviceName ?: "设备详情") }) }) { padding ->
        if (device == null) {
            Box(Modifier.fillMaxSize().padding(padding), contentAlignment = Alignment.Center) { Text("设备不存在") }
            return@Scaffold
        }
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(24.dp), elevation = CardDefaults.cardElevation(defaultElevation = 6.dp)) {
                    Column(Modifier.padding(18.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                            Icon(Icons.Default.CheckCircle, contentDescription = null, tint = CalmGreen)
                            Text("监护对象安全看板", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold)
                        }
                        Text("持有者：${holderName.ifBlank { device.holderName ?: "未设置" }}")
                        Text("持有者电话：${holderPhone.ifBlank { device.holderPhone ?: "未设置" }}")
                        Text("状态：${statusText(device.status)}")
                        Text("绑定监护人：${guardianBindingText(device, isMockMode)}")
                        Text("当前位置：${formatLocationSummary(device.gps)}")
                        Text("最后上报：${formatDateTime(device.lastSeenAt)}")
                    }
                }
            }
            item {
                SectionTitle("可进入功能")
                ActionGrid(
                    actions = listOf(
                        ActionItem("查看位置", "地图与实时坐标", Icons.Default.LocationOn) { onOpenLocation(device.deviceId) },
                        ActionItem("报警记录", "未处理 / 已知晓", Icons.Default.History) { onOpenAlarms(device.deviceId) },
                        ActionItem("设备状态", "只看关键状态", Icons.Default.Settings) { onOpenStatus(device.deviceId) },
                        ActionItem("持有者信息", "姓名与手机号", Icons.Default.Call) { onOpenHolderInfo() },
                        ActionItem("监护人", "三位同步通知", Icons.Default.Person) { onOpenContacts() }
                    )
                )
            }
            item {
                Divider()
                SectionTitle("联调工具")
                DeviceSyncEntryCard(onOpenMqttTest)
            }
            item {
                Divider()
                SectionTitle("演示报警入口")
                Text("后端 WebSocket 未完成前，可用这里测试 App 全屏报警、通知、历史记录流程。若要接真实 RK2206，请进入“设备同步测试”连接 MQTT。")
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = { onMockAlarm(device.deviceId, "SOS") }, colors = ButtonDefaults.buttonColors(containerColor = AlertRed)) { Text("模拟 SOS") }
                    Button(onClick = { onMockAlarm(device.deviceId, "IMPACT") }, colors = ButtonDefaults.buttonColors(containerColor = ImpactOrange)) { Text("模拟跌倒/撞击") }
                }
            }
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun AlarmListScreen(
    alarms: List<AlarmEvent>,
    onBack: () -> Unit,
    onOpenAlarm: (String) -> Unit
) {
    var filter by remember { mutableStateOf(AlarmFilter.ALL) }
    val filtered = alarms.filter { alarm ->
        when (filter) {
            AlarmFilter.ALL -> true
            AlarmFilter.NEW -> alarm.status == "new"
            AlarmFilter.ACK -> alarm.status == "acknowledged"
            AlarmFilter.SOS -> normalizeAlarmType(alarm.alarmType) == "SOS"
            AlarmFilter.IMPACT -> normalizeAlarmType(alarm.alarmType) == "IMPACT"
        }
    }
    Scaffold(topBar = { TopAppBar(title = { Text("报警记录") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
            item {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), modifier = Modifier.fillMaxWidth()) {
                    AlarmFilter.entries.take(3).forEach { item -> FilterButton(item, filter == item) { filter = item } }
                }
                Spacer(Modifier.height(8.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), modifier = Modifier.fillMaxWidth()) {
                    AlarmFilter.entries.drop(3).forEach { item -> FilterButton(item, filter == item) { filter = item } }
                }
            }
            if (filtered.isEmpty()) {
                item { EmptyState("暂无相关报警", "SOS 和跌倒/撞击报警会显示在这里。") }
            } else {
                items(filtered) { alarm -> AlarmCard(alarm, onClick = { onOpenAlarm(alarm.alarmId) }) }
            }
        }
    }
}

@Composable
fun FilterButton(item: AlarmFilter, selected: Boolean, onClick: () -> Unit) {
    if (selected) {
        Button(onClick = onClick) { Text(item.label) }
    } else {
        OutlinedButton(onClick = onClick) { Text(item.label) }
    }
}

@Composable
fun AlarmCard(alarm: AlarmEvent, onClick: () -> Unit) {
    val color = alarmColor(alarm.alarmType)
    Card(modifier = Modifier.fillMaxWidth().clickable { onClick() }, shape = RoundedCornerShape(18.dp), border = BorderStroke(1.dp, color.copy(alpha = 0.25f))) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Icon(Icons.Default.Warning, contentDescription = null, tint = color)
                Text(alarm.alarmName, fontWeight = FontWeight.Bold, color = color)
                Spacer(Modifier.weight(1f))
                StatusPill(alarmStatusText(alarm.status))
            }
            Text("设备：${alarm.deviceName}")
            Text("时间：${formatDateTime(alarm.createdAt)}")
            Text("位置：${formatLocationSummary(alarm.location)}")
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun AlarmDetailScreen(
    alarm: AlarmEvent?,
    contacts: List<EmergencyContact>,
    holderName: String,
    holderPhone: String,
    onBack: () -> Unit,
    onOpenLocation: (String) -> Unit,
    onAck: suspend (String) -> Result<Unit>
) {
    var statusText by remember(alarm?.status) { mutableStateOf(alarm?.status ?: "") }
    var message by remember { mutableStateOf<String?>(null) }
    val scope = rememberCoroutineScope()
    val context = LocalContext.current

    Scaffold(topBar = { TopAppBar(title = { Text("报警详情") }) }) { padding ->
        if (alarm == null) {
            Box(Modifier.fillMaxSize().padding(padding), contentAlignment = Alignment.Center) { Text("报警不存在") }
            return@Scaffold
        }
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            item {
                AlarmHeroDetailCard(alarm = alarm, holderName = holderName, status = statusText, contacts = contacts)
            }
            item {
                SectionTitle("处理记录")
                TimelineCard(
                    items = listOf(
                        "${formatDateTime(alarm.createdAt)} 后端收到 MQTT 报警并生成 alarmId",
                        "已通过 WebSocket 推送给在线监护人 App",
                        if (statusText == "acknowledged") "监护人已点击“我已知晓”" else "等待监护人确认处理"
                    )
                )
            }
            item { message?.let { Text(it) } }
            item {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = {
                        if (holderPhone.isNotBlank()) {
                            context.startActivity(Intent(Intent.ACTION_DIAL, Uri.parse("tel:$holderPhone")))
                        } else {
                            message = "请先设置持有者手机号"
                        }
                    }) { Text("拨打持有者") }
                    OutlinedButton(onClick = { onOpenLocation(alarm.deviceId) }) { Text("查看位置") }
                }
            }
            item {
                Button(onClick = {
                    scope.launch {
                        val result = onAck(alarm.alarmId)
                        if (result.isSuccess) {
                            statusText = "acknowledged"
                            message = "已确认报警"
                        } else {
                            message = result.exceptionOrNull()?.message ?: "确认失败"
                        }
                    }
                }, enabled = statusText != "acknowledged") { Text(if (statusText == "acknowledged") "已知晓" else "我已知晓") }
            }
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
        }
    }
}

@Composable
fun AlarmHeroDetailCard(alarm: AlarmEvent, holderName: String, status: String, contacts: List<EmergencyContact>) {
    val color = alarmColor(alarm.alarmType)
    Card(
        Modifier.fillMaxWidth(),
        colors = CardDefaults.cardColors(containerColor = color.copy(alpha = 0.10f)),
        shape = RoundedCornerShape(24.dp),
        border = BorderStroke(1.dp, color.copy(alpha = 0.3f))
    ) {
        Column(Modifier.padding(18.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text(alarm.alarmName, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold, color = color)
            Text(alarmDescriptionOf(alarm.alarmType))
            Text("监护对象：${holderName.ifBlank { "演示持有者" }}")
            Text("设备：${alarm.deviceName}")
            Text("报警等级：${levelText(alarm.level)}")
            Text("时间：${formatDateTime(alarm.createdAt)}")
            Text("状态：${alarmStatusText(status)}")
            Text("位置：${formatLocationSummary(alarm.location)}")
            Text("三位监护人：${contacts.count { it.phone.isNotBlank() }} / 3 已配置；正式后端需向三位绑定 App 同步推送。")
        }
    }
}

@Composable
fun TimelineCard(items: List<String>) {
    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), border = BorderStroke(1.dp, SoftBorder)) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            items.forEachIndexed { index, text ->
                Row(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalAlignment = Alignment.Top) {
                    StatusPill("${index + 1}")
                    Text(text, modifier = Modifier.weight(1f))
                }
            }
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun StatusScreen(
    device: Device?,
    isMockMode: Boolean,
    onBack: () -> Unit,
    onOpenLocation: (String) -> Unit,
    onOpenAlarms: (String) -> Unit,
    onOpenHolderInfo: () -> Unit,
    onOpenContacts: () -> Unit
) {
    Scaffold(topBar = { TopAppBar(title = { Text("设备状态") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            if (device == null) {
                item { Text("设备不存在") }
            } else {
                item { SectionTitle("可进入功能") }
                item {
                    ActionGrid(
                        actions = listOf(
                            ActionItem("查看位置", "地图与坐标", Icons.Default.LocationOn) { onOpenLocation(device.deviceId) },
                            ActionItem("报警记录", "历史事件", Icons.Default.History) { onOpenAlarms(device.deviceId) },
                            ActionItem("持有者信息", "姓名与手机号", Icons.Default.Call) { onOpenHolderInfo() },
                            ActionItem("监护人", "三人同步", Icons.Default.Person) { onOpenContacts() }
                        )
                    )
                }
                item { SectionTitle("只读状态") }
                item {
                    Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        StatusInfoCard("设备编号", device.deviceId, Icons.Default.Info)
                        StatusInfoCard("设备状态", statusText(device.status), Icons.Default.CheckCircle)
                        StatusInfoCard("当前位置", formatLocationSummary(device.gps), Icons.Default.LocationOn)
                        StatusInfoCard("绑定监护人", guardianBindingText(device, isMockMode), Icons.Default.Person)
                        StatusInfoCard("最后上报", formatDateTime(device.lastSeenAt), Icons.Default.CheckCircle)
                    }
                }
                item {
                    BindingSourceNotice(isMockMode = isMockMode)
                }
            }
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun LocationScreen(device: Device?, onBack: () -> Unit) {
    val context = LocalContext.current
    var showMap by remember { mutableStateOf(true) }
    var resolvedAddress by remember(device?.gps?.lat, device?.gps?.lng, device?.gps?.address) { mutableStateOf(device?.gps?.address.orEmpty()) }
    var addressState by remember(device?.gps?.lat, device?.gps?.lng, device?.gps?.address) { mutableStateOf(if (device?.gps?.address.isNullOrBlank()) "等待地址解析" else "已获取具体位置") }
    val gps = device?.gps

    LaunchedEffect(gps?.lat, gps?.lng, gps?.address) {
        if (gps?.available == true && gps.lat != null && gps.lng != null && gps.address.isNullOrBlank()) {
            addressState = "正在解析具体位置…"
            val result = withContext(Dispatchers.IO) {
                AmapReverseGeocoder(BuildConfig.AMAP_WEB_SERVICE_KEY).resolveAddress(gps.lat, gps.lng)
            }
            result.onSuccess {
                resolvedAddress = it
                addressState = "已通过高德逆地理编码获取位置"
            }.onFailure {
                addressState = "地址解析未完成：${it.message ?: "请配置高德 Web 服务 Key 或等待后端返回 address"}"
            }
        }
    }

    Scaffold(topBar = { TopAppBar(title = { Text("查看位置") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            if (gps?.available == true && gps.lat != null && gps.lng != null) {
                val coordinates = formatCoordinates(gps)
                val addressText = resolvedAddress.ifBlank { gps.address.orEmpty() }.ifBlank { "具体位置待解析，已显示经纬度" }
                item {
                    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(22.dp), border = BorderStroke(1.dp, SoftBorder)) {
                        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                            Text("当前位置", fontWeight = FontWeight.Bold)
                            Text(addressText, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
                            Text("纬度：${"%.6f".format(gps.lat)}")
                            Text("经度：${"%.6f".format(gps.lng)}")
                            Text("更新时间：${formatDateTime(gps.time?.takeIf { it.isNotBlank() } ?: device.lastSeenAt)}")
                            Text(addressState, color = if (resolvedAddress.isNotBlank() || !gps.address.isNullOrBlank()) CalmGreen else WarningAmber)
                        }
                    }
                }
                item {
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(onClick = { copyLocation(context, addressText, coordinates) }) { Text("复制位置") }
                        OutlinedButton(onClick = { openAmap(context, device) }) { Text("高德地图打开") }
                    }
                }
                item {
                    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(22.dp), border = BorderStroke(1.dp, SoftBorder)) {
                        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                                Icon(Icons.Default.LocationOn, contentDescription = null, tint = AccentBlue)
                                Column(Modifier.weight(1f)) {
                                    Text("高德地图预览", fontWeight = FontWeight.Bold)
                                    Text("国内使用优先显示高德地图；地图加载慢时，文字位置和经纬度会先显示。", style = MaterialTheme.typography.bodySmall)
                                }
                            }
                            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                OutlinedButton(onClick = { showMap = !showMap }) { Text(if (showMap) "隐藏地图" else "显示地图") }
                                OutlinedButton(onClick = { showMap = false; showMap = true }) { Text("重载地图") }
                            }
                            if (showMap) {
                                BuiltInLocationMap(device = device, address = addressText)
                                Text("高德在线预览", fontWeight = FontWeight.Bold)
                                AmapWebMapView(device = device)
                            }
                        }
                    }
                }
            } else {
                item {
                    Box(
                        modifier = Modifier
                            .fillMaxWidth()
                            .height(280.dp)
                            .background(MaterialTheme.colorScheme.surfaceVariant, RoundedCornerShape(20.dp)),
                        contentAlignment = Alignment.Center
                    ) { Text("等待设备上报 GPS 经纬度") }
                }
                item { Text("位置：等待上报") }
            }
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
        }
    }
}

@Composable
fun BuiltInLocationMap(device: Device, address: String) {
    val lat = device.gps.lat ?: return
    val lng = device.gps.lng ?: return
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .height(260.dp)
            .clip(RoundedCornerShape(22.dp))
            .background(Color(0xFFEFF6FF))
    ) {
        Canvas(Modifier.fillMaxSize()) {
            drawRect(Color(0xFFE0F2FE))
            drawRect(Color(0xFFE8F5E9), topLeft = Offset(size.width * 0.05f, size.height * 0.06f), size = androidx.compose.ui.geometry.Size(size.width * 0.32f, size.height * 0.24f))
            drawRect(Color(0xFFFFF7ED), topLeft = Offset(size.width * 0.60f, size.height * 0.12f), size = androidx.compose.ui.geometry.Size(size.width * 0.28f, size.height * 0.20f))
            drawLine(Color.White, Offset(0f, size.height * 0.62f), Offset(size.width, size.height * 0.38f), strokeWidth = 34f)
            drawLine(Color(0xFFCBD5E1), Offset(0f, size.height * 0.62f), Offset(size.width, size.height * 0.38f), strokeWidth = 3f)
            drawLine(Color.White, Offset(size.width * 0.16f, 0f), Offset(size.width * 0.82f, size.height), strokeWidth = 26f)
            drawLine(Color(0xFFCBD5E1), Offset(size.width * 0.16f, 0f), Offset(size.width * 0.82f, size.height), strokeWidth = 3f)
            drawLine(Color.White, Offset(size.width * 0.08f, size.height * 0.22f), Offset(size.width * 0.92f, size.height * 0.76f), strokeWidth = 18f)
            drawLine(Color(0xFFE2E8F0), Offset(size.width * 0.08f, size.height * 0.22f), Offset(size.width * 0.92f, size.height * 0.76f), strokeWidth = 2f)
            val center = Offset(size.width * 0.52f, size.height * 0.50f)
            drawCircle(Color(0x332563EB), radius = 58f, center = center)
            drawCircle(AccentBlue, radius = 20f, center = center)
            drawCircle(Color.White, radius = 8f, center = center)
            drawCircle(AccentBlue, radius = 58f, center = center, style = Stroke(width = 3f))
        }
        Card(
            modifier = Modifier
                .align(Alignment.BottomStart)
                .padding(12.dp),
            colors = CardDefaults.cardColors(containerColor = Color.White)
        ) {
            Column(Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Text("内置示意地图", fontWeight = FontWeight.Bold)
                Text(address, style = MaterialTheme.typography.bodySmall)
                Text("纬度 ${"%.6f".format(lat)}，经度 ${"%.6f".format(lng)}", style = MaterialTheme.typography.bodySmall)
            }
        }
    }
}

@SuppressLint("SetJavaScriptEnabled")
@Composable
fun AmapWebMapView(device: Device) {
    val lat = device.gps.lat ?: return
    val lng = device.gps.lng ?: return
    val gcj = CoordinateUtils.wgs84ToGcj02(lat, lng)
    val label = Uri.encode(device.gps.address?.takeIf { it.isNotBlank() } ?: device.deviceName)
    val url = "https://uri.amap.com/marker?position=${gcj.lng},${gcj.lat}&name=$label&coordinate=gaode&callnative=0"
    AndroidView(
        modifier = Modifier
            .fillMaxWidth()
            .height(360.dp)
            .clip(RoundedCornerShape(22.dp)),
        factory = { ctx ->
            WebView(ctx).apply {
                webViewClient = WebViewClient()
                settings.javaScriptEnabled = true
                settings.domStorageEnabled = true
                settings.loadWithOverviewMode = true
                settings.useWideViewPort = true
                loadUrl(url)
            }
        },
        update = { webView ->
            webView.loadUrl(url)
        }
    )
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun MqttTestScreen(
    mqttHost: String,
    mqttPort: Int,
    mqttTopic: String,
    mqttState: String,
    lastPayload: String,
    recentPayloads: List<String>,
    messageCount: Int,
    lastTick: Long?,
    foregroundServiceEnabled: Boolean,
    onSaveMqttConfig: (String, Int, String) -> Unit,
    onConnect: () -> Unit,
    onDisconnect: () -> Unit,
    onBack: () -> Unit
) {
    val context = LocalContext.current
    val connected = mqttState.contains("已连接") || mqttState.contains("正在监听")
    val networkOnline = remember { mutableStateOf(isNetworkAvailable(context)) }
    var hostInput by remember(mqttHost) { mutableStateOf(mqttHost) }
    var portInput by remember(mqttPort) { mutableStateOf(mqttPort.toString()) }
    var topicInput by remember(mqttTopic) { mutableStateOf(mqttTopic) }
    LaunchedEffect(mqttState, messageCount) { networkOnline.value = isNetworkAvailable(context) }
    Scaffold(topBar = { TopAppBar(title = { Text("设备同步测试") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            item {
                Card(
                    modifier = Modifier.fillMaxWidth(),
                    colors = CardDefaults.cardColors(containerColor = DeepNavy),
                    shape = RoundedCornerShape(28.dp),
                    elevation = CardDefaults.cardElevation(defaultElevation = 8.dp)
                ) {
                    Column(
                        Modifier
                            .background(Brush.linearGradient(listOf(DeepNavy, Color(0xFF1D4ED8))))
                            .padding(22.dp),
                        verticalArrangement = Arrangement.spacedBy(12.dp)
                    ) {
                        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                            Icon(Icons.Default.Settings, contentDescription = null, tint = Color.White, modifier = Modifier.size(32.dp))
                            Text("RK2206 设备联调", color = Color.White, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold)
                        }
                        Text("测试阶段使用：通过前台服务监听 MQTT，切到后台后也会尽量保持 SOS / IMPACT 监听。正式版仍应走后端系统推送。", color = Color(0xFFE0ECFF))
                        Button(
                            onClick = onConnect,
                            modifier = Modifier.fillMaxWidth(),
                            enabled = !foregroundServiceEnabled,
                            colors = ButtonDefaults.buttonColors(containerColor = CalmGreen)
                        ) { Text(if (foregroundServiceEnabled) "前台监听服务运行中" else "启动前台监听服务") }
                        OutlinedButton(onClick = onDisconnect, modifier = Modifier.fillMaxWidth()) { Text("停止前台监听") }
                    }
                }
            }
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), border = BorderStroke(1.dp, SoftBorder)) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        Text("连接配置", fontWeight = FontWeight.Bold)
                        OutlinedTextField(
                            value = hostInput,
                            onValueChange = { hostInput = it },
                            label = { Text("Broker / IP") },
                            enabled = !foregroundServiceEnabled,
                            modifier = Modifier.fillMaxWidth()
                        )
                        OutlinedTextField(
                            value = portInput,
                            onValueChange = { portInput = it.filter(Char::isDigit) },
                            label = { Text("端口") },
                            enabled = !foregroundServiceEnabled,
                            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                            modifier = Modifier.fillMaxWidth()
                        )
                        OutlinedTextField(
                            value = topicInput,
                            onValueChange = { topicInput = it },
                            label = { Text("Topic") },
                            enabled = !foregroundServiceEnabled,
                            modifier = Modifier.fillMaxWidth()
                        )
                        if (foregroundServiceEnabled) {
                            Text("修改 Broker 前请先停止前台监听。", style = MaterialTheme.typography.bodySmall, color = WarningAmber)
                        }
                        Button(
                            onClick = {
                                val port = portInput.trim().toIntOrNull()
                                when {
                                    hostInput.isBlank() -> Toast.makeText(context, "Broker 不能为空", Toast.LENGTH_SHORT).show()
                                    port == null || port !in 1..65535 -> Toast.makeText(context, "端口范围应为 1-65535", Toast.LENGTH_SHORT).show()
                                    topicInput.isBlank() -> Toast.makeText(context, "Topic 不能为空", Toast.LENGTH_SHORT).show()
                                    else -> {
                                        onSaveMqttConfig(hostInput.trim(), port, topicInput.trim())
                                        Toast.makeText(context, "MQTT 配置已保存", Toast.LENGTH_SHORT).show()
                                    }
                                }
                            },
                            enabled = !foregroundServiceEnabled,
                            modifier = Modifier.fillMaxWidth()
                        ) { Text("保存连接配置") }
                    }
                }
            }
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), border = BorderStroke(1.dp, SoftBorder)) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("报警通道状态", fontWeight = FontWeight.Bold)
                        StatusPill(if (foregroundServiceEnabled) "前台服务运行中" else "前台服务未运行")
                        Text("MQTT 状态：$mqttState")
                        Text("网络状态：${if (networkOnline.value) "当前网络可用" else "当前网络不可用，请检查 Wi-Fi/局域网"}")
                        Divider()
                        Text("当前模式：直连 MQTT 设备联调模式")
                        Text("正式模式：后端 WebSocket + 系统推送，当前为预留说明")
                        Text("Broker：$mqttHost:$mqttPort")
                        Text("Topic：$mqttTopic")
                        Text("消息计数：$messageCount")
                        Text("最近 tick：${lastTick?.toString() ?: "暂无"}")
                        Text("正式报警：SOS、IMPACT；忽略：LOW、MED、其他本地障碍提醒。")
                    }
                }
            }
            item {
                SectionTitle("报警通道自检")
                SelfCheckCard(
                    networkOnline = networkOnline.value,
                    foregroundServiceEnabled = foregroundServiceEnabled,
                    mqttState = mqttState,
                    messageCount = messageCount,
                    notificationAllowed = isNotificationAllowed(context)
                )
            }
            item {
                SectionTitle("联调诊断")
                DiagnosticCard(
                    mqttHost = mqttHost,
                    mqttPort = mqttPort,
                    mqttTopic = mqttTopic,
                    mqttState = mqttState,
                    messageCount = messageCount,
                    lastPayload = lastPayload
                )
            }
            item {
                SectionTitle("权限与正式版提醒")
                PermissionGuideCard()
            }

            item {
                SectionTitle("最近收到的 MQTT 消息")
                Text("最多只保留最近 20 条，避免长时间联调时页面列表无限增长。", style = MaterialTheme.typography.bodySmall)
                Spacer(Modifier.height(8.dp))
                OutlinedButton(onClick = { shareTestLogs(context, mqttState, recentPayloads) }, enabled = recentPayloads.isNotEmpty()) {
                    Text("导出测试日志")
                }
            }
            if (recentPayloads.isEmpty()) {
                item {
                    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), border = BorderStroke(1.dp, SoftBorder)) {
                        Text("暂无消息。连接后触发设备 SOS 或 IMPACT。", modifier = Modifier.padding(16.dp))
                    }
                }
            } else {
                items(recentPayloads) { payload ->
                    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), border = BorderStroke(1.dp, SoftBorder)) {
                        Text(text = payload, modifier = Modifier.padding(14.dp), style = MaterialTheme.typography.bodySmall)
                    }
                }
            }
            item {
                SectionTitle("测试步骤")
                TimelineCard(
                    items = listOf(
                        "确认手机、RK2206 和 MQTT Broker $mqttHost:$mqttPort 处于同一可互通网络。",
                        "点击“启动前台监听服务”，通知栏出现“智能盲杖设备监听中”。",
                        "按下 RK2206 的 SOS，或触发 IMPACT。",
                        "App 收到 {\"device\":\"rk2206\",\"alarm\":\"SOS/IMPACT\",\"tick\":123456} 后会弹出全屏报警并进入历史记录。可尝试锁屏或切后台后再次触发。",
                        "同一设备同一报警 10 秒内重复触发会自动去重，避免反复弹窗。"
                    )
                )
            }
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), colors = CardDefaults.cardColors(containerColor = Color(0xFFFFFBEB))) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("联调说明", fontWeight = FontWeight.Bold, color = WarningAmber)
                        Text("tick 是设备运行计数，不是真实时间。报警 createdAt 后续应由后端生成。GPS 尚未接入 MQTT 时，位置页继续显示演示经纬度或等待上报。")
                        Text("前台服务只能提高联调阶段的后台存活率，不能保证 App 被系统彻底杀死后仍可收到报警。正式产品应采用 RK2206 → MQTT → 后端 → WebSocket/系统推送 → App。")
                    }
                }
            }
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
        }
    }
}

@Composable
fun SelfCheckCard(
    networkOnline: Boolean,
    foregroundServiceEnabled: Boolean,
    mqttState: String,
    messageCount: Int,
    notificationAllowed: Boolean
) {
    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), border = BorderStroke(1.dp, SoftBorder)) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("用于快速判断当前手机是否具备报警接收条件。", style = MaterialTheme.typography.bodySmall)
            CheckLine("网络可用", networkOnline)
            CheckLine("通知权限", notificationAllowed)
            CheckLine("前台监听服务", foregroundServiceEnabled)
            CheckLine("MQTT 已连接", mqttState.contains("已连接") || mqttState.contains("正在监听"))
            CheckLine("已收到测试消息", messageCount > 0)
        }
    }
}

@Composable
fun CheckLine(label: String, ok: Boolean) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        Icon(if (ok) Icons.Default.CheckCircle else Icons.Default.Warning, contentDescription = null, tint = if (ok) CalmGreen else WarningAmber)
        Text("$label：${if (ok) "正常" else "待处理"}")
    }
}

@Composable
fun DiagnosticCard(
    mqttHost: String,
    mqttPort: Int,
    mqttTopic: String,
    mqttState: String,
    messageCount: Int,
    lastPayload: String
) {
    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), border = BorderStroke(1.dp, SoftBorder)) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("当前模式：直连 MQTT 联调模式")
            Text("后端模式：已预留，正式版应使用 WebSocket + 系统推送")
            Text("Broker：$mqttHost:$mqttPort")
            Text("Topic：$mqttTopic")
            Text("MQTT 状态：$mqttState")
            Text("收到消息数：$messageCount")
            Text("最后消息：$lastPayload", style = MaterialTheme.typography.bodySmall)
        }
    }
}

@Composable
fun PermissionGuideCard() {
    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), colors = CardDefaults.cardColors(containerColor = Color(0xFFF8FAFC)), border = BorderStroke(1.dp, SoftBorder)) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("正式版前必须重点检查", fontWeight = FontWeight.Bold)
            Text("1. 通知权限：用于 SOS / IMPACT 报警提醒。")
            Text("2. 后台运行/电池优化：用于联调阶段前台服务。")
            Text("3. 系统推送：正式版应由后端触发推送，解决 App 被杀后台后的报警到达问题。")
            Text("4. 手机网络：监护人手机断网时必须明确提示报警通道异常。")
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun HolderInfoScreen(
    holderName: String,
    holderPhone: String,
    onSave: suspend (String, String) -> Unit,
    onBack: () -> Unit
) {
    var name by remember(holderName) { mutableStateOf(holderName) }
    var phone by remember(holderPhone) { mutableStateOf(holderPhone) }
    var message by remember { mutableStateOf<String?>(null) }
    val scope = rememberCoroutineScope()
    Scaffold(topBar = { TopAppBar(title = { Text("持有者信息") }) }) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            HeroCard("报警时直接联系使用者", "这里填写盲杖持有者信息。报警详情页和全屏报警中的“拨打持有者”会拨打这个号码。")
            OutlinedTextField(value = name, onValueChange = { name = it }, label = { Text("持有者姓名") }, modifier = Modifier.fillMaxWidth())
            OutlinedTextField(
                value = phone,
                onValueChange = { phone = filterPhone(it) },
                label = { Text("持有者手机号") },
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Phone),
                modifier = Modifier.fillMaxWidth()
            )
            message?.let { Text(it) }
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Button(onClick = {
                    scope.launch {
                        onSave(name.trim(), phone.trim())
                        message = "已保存"
                    }
                }) { Text("保存") }
                OutlinedButton(onClick = onBack) { Text("返回") }
            }
            Text("正式版本中，持有者信息由后端保存；App 只做本地缓存与展示。")
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ContactsScreen(
    contacts: List<EmergencyContact>,
    onSaveContact: suspend (index: Int, name: String, phone: String) -> Unit,
    onBack: () -> Unit
) {
    val scope = rememberCoroutineScope()
    val names = remember(contacts) { contacts.map { mutableStateOf(it.name) } }
    val phones = remember(contacts) { contacts.map { mutableStateOf(it.phone) } }
    var message by remember { mutableStateOf<String?>(null) }
    Scaffold(topBar = { TopAppBar(title = { Text("三位监护人") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            item { HeroCard("三位监护人同步接收", "当前版本支持修改监护人姓名和手机号；设备状态页会按本地配置数量即时更新。正式版必须由后端保存、统计并强制限制最多 3 位。") }
            items((0 until 3).toList()) { index ->
                val nameState = names.getOrNull(index) ?: remember { mutableStateOf("监护人 ${index + 1}") }
                val phoneState = phones.getOrNull(index) ?: remember { mutableStateOf("") }
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), border = BorderStroke(1.dp, SoftBorder)) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
                        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            Icon(Icons.Default.Person, contentDescription = null, tint = AccentBlue)
                            Text("监护人 ${index + 1}", fontWeight = FontWeight.Bold)
                        }
                        OutlinedTextField(
                            value = nameState.value,
                            onValueChange = { nameState.value = it },
                            label = { Text("姓名") },
                            modifier = Modifier.fillMaxWidth()
                        )
                        OutlinedTextField(
                            value = phoneState.value,
                            onValueChange = { phoneState.value = filterPhone(it) },
                            label = { Text("手机号") },
                            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Phone),
                            modifier = Modifier.fillMaxWidth()
                        )
                        Button(onClick = {
                            scope.launch {
                                onSaveContact(index, nameState.value.trim(), phoneState.value.trim())
                                message = "监护人 ${index + 1} 已保存"
                            }
                        }) { Text("保存监护人 ${index + 1}") }
                    }
                }
            }
            item { message?.let { Text(it, color = CalmGreen) } }
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), colors = CardDefaults.cardColors(containerColor = Color(0xFFFFFBEB))) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("正式版说明", fontWeight = FontWeight.Bold, color = WarningAmber)
                        Text("App 端可以编辑展示，但最多 3 位监护人的绑定限制、手机号保存和报警同步推送必须由后端强制实现。")
                    }
                }
            }
            item { OutlinedButton(onClick = onBack) { Text("返回") } }
        }
    }
}


@Composable
fun AlarmPopup(
    alarm: AlarmEvent,
    contacts: List<EmergencyContact>,
    holderName: String,
    holderPhone: String,
    onDismiss: () -> Unit,
    onOpenDetail: () -> Unit,
    onOpenLocation: () -> Unit
) {
    val context = LocalContext.current
    var elapsed by remember(alarm.alarmId) { mutableIntStateOf(0) }
    val color = alarmColor(alarm.alarmType)
    LaunchedEffect(alarm.alarmId) {
        elapsed = 0
        while (true) {
            delay(1_000)
            elapsed += 1
        }
    }
    Dialog(
        onDismissRequest = onDismiss,
        properties = DialogProperties(usePlatformDefaultWidth = false)
    ) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .background(Brush.linearGradient(listOf(color, Navy2)))
                .padding(18.dp),
            contentAlignment = Alignment.Center
        ) {
            Card(
                modifier = Modifier.fillMaxWidth(),
                shape = RoundedCornerShape(30.dp),
                colors = CardDefaults.cardColors(containerColor = Color.White),
                elevation = CardDefaults.cardElevation(defaultElevation = 10.dp)
            ) {
                Column(Modifier.padding(22.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                        Icon(Icons.Default.Warning, contentDescription = null, tint = color, modifier = Modifier.size(36.dp))
                        Column {
                            Text(alarm.alarmName, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold, color = color)
                            Text("已报警 ${formatElapsed(elapsed)}", fontWeight = FontWeight.Bold)
                        }
                    }
                    Text(alarmDescriptionOf(alarm.alarmType), style = MaterialTheme.typography.bodyLarge)
                    Divider()
                    Text("持有者：${holderName.ifBlank { "演示持有者" }}")
                    Text("设备：${alarm.deviceName}")
                    Text("时间：${formatDateTime(alarm.createdAt)}")
                    Text("位置：${formatLocationSummary(alarm.location)}")
                    Text("三位监护人同步通知：${contacts.count { it.phone.isNotBlank() }} / 3 已配置")
                    Button(
                        onClick = {
                            if (holderPhone.isNotBlank()) {
                                context.startActivity(Intent(Intent.ACTION_DIAL, Uri.parse("tel:$holderPhone")))
                            } else {
                                Toast.makeText(context, "请先设置持有者手机号", Toast.LENGTH_SHORT).show()
                            }
                        },
                        modifier = Modifier.fillMaxWidth(),
                        colors = ButtonDefaults.buttonColors(containerColor = color)
                    ) { Text("拨打持有者") }
                    OutlinedButton(onClick = onOpenLocation, modifier = Modifier.fillMaxWidth()) { Text("查看位置") }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        Button(onClick = onOpenDetail, modifier = Modifier.weight(1f)) { Text("查看详情") }
                        OutlinedButton(onClick = onDismiss, modifier = Modifier.weight(1f)) { Text("关闭") }
                    }
                }
            }
        }
    }
}

@Composable
fun SectionTitle(text: String) {
    Text(text, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold)
}

data class ActionItem(
    val title: String,
    val subtitle: String,
    val icon: ImageVector,
    val onClick: () -> Unit
)

@Composable
fun ActionGrid(actions: List<ActionItem>) {
    Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
        actions.chunked(2).forEach { rowItems ->
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp), modifier = Modifier.fillMaxWidth()) {
                rowItems.forEach { action ->
                    ActionCard(action = action, modifier = Modifier.weight(1f))
                }
                if (rowItems.size == 1) Spacer(modifier = Modifier.weight(1f))
            }
        }
    }
}

@Composable
fun ActionCard(action: ActionItem, modifier: Modifier = Modifier) {
    Card(
        modifier = modifier.clickable { action.onClick() },
        shape = RoundedCornerShape(20.dp),
        elevation = CardDefaults.cardElevation(defaultElevation = 3.dp),
        border = BorderStroke(1.dp, SoftBorder)
    ) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Surface(shape = RoundedCornerShape(14.dp), color = Color(0xFFEFF6FF)) {
                Icon(action.icon, contentDescription = null, tint = AccentBlue, modifier = Modifier.padding(8.dp))
            }
            Text(action.title, fontWeight = FontWeight.Bold)
            Text(action.subtitle, style = MaterialTheme.typography.bodySmall)
        }
    }
}


@Composable
fun BindingSourceNotice(isMockMode: Boolean) {
    val text = if (isMockMode) {
        "当前为演示/直连联调模式，绑定监护人数量按本机已填写手机号统计，仅用于测试展示；正式版会以后端返回的 familyCount / maxFamilyCount 为准。"
    } else {
        "当前为后端接口模式，绑定监护人数量应由后端统计并返回；后端需强制限制最多 3 位监护人。"
    }
    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), colors = CardDefaults.cardColors(containerColor = Color(0xFFFFFBEB)), border = BorderStroke(1.dp, Color(0xFFFDE68A))) {
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Text("绑定数量说明", fontWeight = FontWeight.Bold, color = WarningAmber)
            Text(text, style = MaterialTheme.typography.bodySmall)
        }
    }
}

@Composable
fun StatusInfoCard(label: String, value: String, icon: ImageVector) {
    Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), border = BorderStroke(1.dp, SoftBorder)) {
        Row(
            modifier = Modifier.padding(16.dp),
            horizontalArrangement = Arrangement.spacedBy(12.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Icon(icon, contentDescription = null, tint = CalmGreen)
            Column(Modifier.weight(1f)) {
                Text(label, fontWeight = FontWeight.Bold)
                Text(value)
            }
        }
    }
}

@Composable
fun StatusPill(text: String) {
    Box(
        modifier = Modifier
            .background(Color(0xFFEFF6FF), RoundedCornerShape(50))
            .padding(horizontal = 10.dp, vertical = 5.dp)
    ) { Text(text, color = AccentBlue, style = MaterialTheme.typography.bodySmall, fontWeight = FontWeight.Bold) }
}

@Composable
fun EmptyState(title: String, description: String) {
    Box(Modifier.fillMaxWidth().padding(24.dp), contentAlignment = Alignment.Center) {
        Column(horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Icon(Icons.Default.Info, contentDescription = null, tint = AccentBlue)
            Text(title, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold)
            Text(description)
        }
    }
}

fun statusText(status: String): String = when (status) {
    "active" -> "已激活"
    "online" -> "在线"
    "offline" -> "离线"
    else -> status
}

fun alarmStatusText(status: String): String = when (status) {
    "new" -> "未处理"
    "acknowledged" -> "已知晓"
    else -> status
}

fun levelText(level: String): String = when (level) {
    "critical" -> "紧急"
    "warning" -> "提醒"
    else -> level
}

fun alarmLabel(type: String): String = when (normalizeAlarmType(type)) {
    "SOS" -> "SOS 求救"
    "IMPACT" -> "跌倒/撞击报警"
    else -> type
}

fun alarmColor(type: String): Color = when (normalizeAlarmType(type)) {
    "SOS" -> AlertRed
    "IMPACT" -> ImpactOrange
    else -> WarningAmber
}

fun guardianBindingText(device: Device, isMockMode: Boolean): String {
    val count = device.familyCount.coerceIn(0, device.maxFamilyCount.coerceAtLeast(0))
    val base = "$count / ${device.maxFamilyCount}"
    return if (isMockMode) "$base（本地配置，待后端同步）" else "$base（后端同步）"
}

fun formatLocationSummary(gps: GpsInfo?): String {
    if (gps?.available != true || gps.lat == null || gps.lng == null) return "等待 GPS 经纬度上报"
    return gps.address?.takeIf { it.isNotBlank() } ?: formatCoordinates(gps)
}

fun formatCoordinates(gps: GpsInfo?): String {
    if (gps?.available != true || gps.lat == null || gps.lng == null) return "等待 GPS 经纬度上报"
    return "纬度 ${"%.6f".format(gps.lat)}，经度 ${"%.6f".format(gps.lng)}"
}

fun formatElapsed(seconds: Int): String {
    val minutes = seconds / 60
    val remain = seconds % 60
    return "%02d:%02d".format(minutes, remain)
}

fun filterPhone(value: String): String = value.filter { ch -> ch.isDigit() || ch == '+' || ch == '-' || ch == ' ' }

fun copyLocation(context: Context, address: String, coordinates: String) {
    val clipboard = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
    val text = buildString {
        if (address.isNotBlank()) appendLine(address)
        append(coordinates)
    }
    clipboard.setPrimaryClip(ClipData.newPlainText("smart_cane_location", text))
    Toast.makeText(context, "位置已复制", Toast.LENGTH_SHORT).show()
}

fun openAmap(context: Context, device: Device) {
    val lat = device.gps.lat ?: return
    val lng = device.gps.lng ?: return
    val gcj = CoordinateUtils.wgs84ToGcj02(lat, lng)
    val label = Uri.encode(device.gps.address?.takeIf { it.isNotBlank() } ?: device.deviceName)
    val appUri = Uri.parse("androidamap://viewMap?sourceApplication=SmartCane&poiname=$label&lat=${gcj.lat}&lon=${gcj.lng}&dev=0")
    runCatching {
        context.startActivity(Intent(Intent.ACTION_VIEW, appUri))
    }.onFailure {
        val webUri = Uri.parse("https://uri.amap.com/marker?position=${gcj.lng},${gcj.lat}&name=$label&coordinate=gaode&callnative=1")
        runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, webUri)) }
            .onFailure { Toast.makeText(context, "未找到可打开的高德地图或浏览器", Toast.LENGTH_SHORT).show() }
    }
}

fun formatDateTime(value: String?): String {
    if (value.isNullOrBlank()) return "暂无"
    val zone = ZoneId.of("Asia/Shanghai")
    val output = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss")
    return runCatching { OffsetDateTime.parse(value).atZoneSameInstant(zone).format(output) }
        .recoverCatching { ZonedDateTime.parse(value).withZoneSameInstant(zone).format(output) }
        .recoverCatching { LocalDateTime.parse(value).format(output) }
        .getOrElse {
            if (value.contains('T')) value.replace('T', ' ').substringBefore('+').substringBefore('Z') else value
        }
}

fun gpsSourceText(gps: GpsInfo?): String = when {
    gps?.available != true -> "等待设备 GPS 经纬度上报"
    gps.isMock -> "演示坐标"
    else -> "设备真实 GPS 坐标"
}

fun isNotificationAllowed(context: Context): Boolean {
    return if (Build.VERSION.SDK_INT >= 33) {
        ContextCompat.checkSelfPermission(context, Manifest.permission.POST_NOTIFICATIONS) == PackageManager.PERMISSION_GRANTED
    } else true
}

fun isNetworkAvailable(context: Context): Boolean {
    val manager = context.getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager
    val network = manager.activeNetwork ?: return false
    val capabilities = manager.getNetworkCapabilities(network) ?: return false
    return capabilities.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
}

fun shareTestLogs(context: Context, mqttState: String, payloads: List<String>) {
    val exportedAt = ZonedDateTime.now(ZoneId.of("Asia/Shanghai"))
        .format(DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss"))
    val body = buildString {
        appendLine("智能盲杖设备联调日志")
        appendLine("导出时间：$exportedAt")
        appendLine("MQTT 状态：$mqttState")
        appendLine("最近消息数量：${payloads.size}")
        appendLine("------------------------------")
        payloads.forEachIndexed { index, payload -> appendLine("${index + 1}. $payload") }
    }
    val intent = Intent(Intent.ACTION_SEND).apply {
        type = "text/plain"
        putExtra(Intent.EXTRA_SUBJECT, "智能盲杖设备联调日志")
        putExtra(Intent.EXTRA_TEXT, body)
    }
    context.startActivity(Intent.createChooser(intent, "导出测试日志"))
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun DeveloperSettingsScreen(
    devConfig: DevConfig,
    onApply: (DevConfig) -> Unit,
    onBack: () -> Unit
) {
    var useMockData by remember { mutableStateOf(devConfig.useMockData) }
    var apiBaseUrl by remember { mutableStateOf(devConfig.apiBaseUrl) }
    var wsBaseUrl by remember { mutableStateOf(devConfig.wsBaseUrl) }
    var saved by remember { mutableStateOf(false) }
    val scope = rememberCoroutineScope()

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("开发者设置") },
                navigationIcon = {
                    IconButton(onClick = onBack) {
                        Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = "返回")
                    }
                }
            )
        }
    ) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            item {
                Card(
                    colors = CardDefaults.cardColors(containerColor = Navy2),
                    shape = RoundedCornerShape(16.dp),
                    border = BorderStroke(1.dp, SoftBorder)
                ) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Text("当前模式：${if (useMockData) "Mock 演示" else "真实后端"}",
                            fontWeight = FontWeight.Bold, color = if (useMockData) CalmGreen else ImpactOrange)
                        Spacer(Modifier.height(8.dp))
                        Text("Mock 模式使用本地演示数据，无需网络。真实模式连接后端 API。",
                            style = MaterialTheme.typography.bodySmall, color = Color(0xFFD1D5DB))
                    }
                }
            }

            item {
                Card(
                    colors = CardDefaults.cardColors(containerColor = Navy2),
                    shape = RoundedCornerShape(16.dp),
                    border = BorderStroke(1.dp, SoftBorder)
                ) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween
                        ) {
                            Text("使用 Mock 演示数据", fontWeight = FontWeight.Bold, color = Color.White)
                            Switch(checked = useMockData, onCheckedChange = { useMockData = it; saved = false })
                        }
                        Text("关闭后将连接下方配置的真实后端 API。", style = MaterialTheme.typography.bodySmall, color = Color(0xFFD1D5DB))
                    }
                }
            }

            item {
                Card(
                    colors = CardDefaults.cardColors(containerColor = Navy2),
                    shape = RoundedCornerShape(16.dp),
                    border = BorderStroke(1.dp, SoftBorder)
                ) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Text("后端 API 配置", fontWeight = FontWeight.Bold, color = Color.White)
                        Spacer(Modifier.height(8.dp))
                        OutlinedTextField(
                            value = apiBaseUrl,
                            onValueChange = { apiBaseUrl = it; saved = false },
                            label = { Text("API 地址") },
                            placeholder = { Text("http://192.0.2.1:8080/") },
                            enabled = !useMockData,
                            modifier = Modifier.fillMaxWidth()
                        )
                        Spacer(Modifier.height(8.dp))
                        OutlinedTextField(
                            value = wsBaseUrl,
                            onValueChange = { wsBaseUrl = it; saved = false },
                            label = { Text("WebSocket 地址") },
                            placeholder = { Text("ws://192.0.2.1:8080/ws/alarms") },
                            enabled = !useMockData,
                            modifier = Modifier.fillMaxWidth()
                        )
                    }
                }
            }

            item {
                Button(
                    onClick = {
                        onApply(DevConfig(useMockData, apiBaseUrl, wsBaseUrl))
                        saved = true
                    },
                    modifier = Modifier.fillMaxWidth(),
                    colors = ButtonDefaults.buttonColors(containerColor = AccentBlue)
                ) {
                    Text(if (saved) "已保存" else "保存并应用")
                }
            }

            item {
                Card(
                    colors = CardDefaults.cardColors(containerColor = Color(0xFF1F2937)),
                    shape = RoundedCornerShape(12.dp)
                ) {
                    Column(modifier = Modifier.padding(16.dp)) {
                        Text("说明", fontWeight = FontWeight.Bold, color = WarningAmber)
                        Text("切换模式后会自动刷新设备列表。Mock 模式下无需任何网络即可运行。真实模式需要确保手机与后端服务器在同一网络。",
                            style = MaterialTheme.typography.bodySmall, color = Color(0xFFD1D5DB))
                    }
                }
            }
        }
    }
}
