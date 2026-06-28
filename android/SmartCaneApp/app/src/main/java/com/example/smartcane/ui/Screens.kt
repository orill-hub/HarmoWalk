package com.example.smartcane.ui

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.widget.Toast
import androidx.compose.foundation.BorderStroke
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
import androidx.compose.material3.ListItem
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Surface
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
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import androidx.compose.ui.viewinterop.AndroidView
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.EmergencyContact
import com.example.smartcane.data.model.GpsInfo
import com.example.smartcane.data.model.alarmDescriptionOf
import com.example.smartcane.data.model.normalizeAlarmType
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import org.osmdroid.config.Configuration
import org.osmdroid.tileprovider.tilesource.TileSourceFactory
import org.osmdroid.util.GeoPoint
import org.osmdroid.views.MapView
import org.osmdroid.views.overlay.Marker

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
    onAddDevice: () -> Unit,
    onOpenDevice: (String) -> Unit,
    onOpenContacts: () -> Unit,
    onOpenHolderInfo: () -> Unit,
    onOpenMqttTest: () -> Unit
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
                    holderPhone = holderPhone
                )
            }
            item {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = onAddDevice) { Text("添加设备") }
                    OutlinedButton(onClick = onOpenHolderInfo) { Text("持有者信息") }
                    OutlinedButton(onClick = onOpenContacts) { Text("监护人") }
                    OutlinedButton(onClick = onOpenMqttTest) { Text("设备同步测试") }
                }
            }
            if (devices.isEmpty()) {
                item { EmptyState("暂无绑定设备", "请添加智能盲杖设备。") }
            } else {
                items(devices) { device ->
                    DeviceCard(device = device, onClick = { onOpenDevice(device.deviceId) })
                }
            }
        }
    }
}

@Composable
fun GuardianDashboardCard(devices: List<Device>, holderName: String, holderPhone: String) {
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
            Text("当前位置：${formatCoordinates(primaryDevice?.gps)}", color = Color.White)
            Text("最后上报：${primaryDevice?.lastSeenAt ?: "暂无"}", color = Color.White)
        }
    }
}

@Composable
fun DeviceCard(device: Device, onClick: () -> Unit) {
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
            Text("坐标：${formatCoordinates(device.gps)}")
            Text("最近报警：${device.lastAlarmType?.let { alarmLabel(it) } ?: "暂无"}")
            Text("最后上报：${device.lastSeenAt ?: "暂无"}")
            Text("绑定监护人：${device.familyCount} / ${device.maxFamilyCount}")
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
    onBack: () -> Unit,
    onBind: suspend (deviceId: String, bindSecret: String, nickname: String?, holderName: String, holderPhone: String) -> Result<Unit>
) {
    var deviceId by remember { mutableStateOf("CANE-DEMO-000001") }
    var bindSecret by remember { mutableStateOf("8F3K-29QP") }
    var nickname by remember { mutableStateOf("爷爷的盲杖") }
    var localHolderName by remember(holderName) { mutableStateOf(holderName.ifBlank { "爷爷" }) }
    var localHolderPhone by remember(holderPhone) { mutableStateOf(holderPhone.ifBlank { "13600000000" }) }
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
            item { Text("演示版默认设备：CANE-DEMO-000001 / 8F3K-29QP") }
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun DeviceDetailScreen(
    device: Device?,
    holderName: String,
    holderPhone: String,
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
                        Text("当前位置坐标：${formatCoordinates(device.gps)}")
                        Text("最后上报：${device.lastSeenAt ?: "暂无"}")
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
                        ActionItem("监护人", "三位同步通知", Icons.Default.Person) { onOpenContacts() },
                        ActionItem("设备同步测试", "直连 MQTT 联调", Icons.Default.Settings) { onOpenMqttTest() }
                    )
                )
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
            Text("时间：${alarm.createdAt}")
            Text("坐标：${formatCoordinates(alarm.location)}")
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
                        "${alarm.createdAt} 后端收到 MQTT 报警并生成 alarmId",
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
            Text("监护对象：${holderName.ifBlank { "未设置" }}")
            Text("设备：${alarm.deviceName}")
            Text("报警等级：${levelText(alarm.level)}")
            Text("时间：${alarm.createdAt}")
            Text("状态：${alarmStatusText(status)}")
            Text("坐标：${formatCoordinates(alarm.location)}")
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
                        StatusInfoCard("当前位置坐标", formatCoordinates(device.gps), Icons.Default.LocationOn)
                        StatusInfoCard("绑定监护人", "${device.familyCount} / ${device.maxFamilyCount}", Icons.Default.Person)
                        StatusInfoCard("最后上报", device.lastSeenAt ?: "暂无", Icons.Default.CheckCircle)
                    }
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
    Scaffold(topBar = { TopAppBar(title = { Text("查看位置") }) }) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            if (device?.gps?.available == true && device.gps.lat != null && device.gps.lng != null) {
                OpenStreetMapView(device = device)
                val coordinates = formatCoordinates(device.gps)
                Text("坐标：$coordinates")
                Text("更新时间：${device.gps.time ?: device.lastSeenAt ?: "暂无"}")
                if (device.gps.isMock) {
                    Text("当前为演示坐标；设备端接入 GPS MQTT 上报后会替换为真实坐标。", color = WarningAmber)
                }
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = { copyCoordinates(context, coordinates) }) { Text("复制坐标") }
                    OutlinedButton(onClick = { openExternalMap(context, device) }) { Text("外部地图打开") }
                }
            } else {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(320.dp)
                        .background(MaterialTheme.colorScheme.surfaceVariant, RoundedCornerShape(20.dp)),
                    contentAlignment = Alignment.Center
                ) { Text("等待设备上报 GPS 坐标") }
                Text("坐标：等待上报")
            }
            OutlinedButton(onClick = onBack) { Text("返回") }
        }
    }
}

@Composable
fun OpenStreetMapView(device: Device) {
    val lat = device.gps.lat ?: return
    val lng = device.gps.lng ?: return
    AndroidView(
        modifier = Modifier
            .fillMaxWidth()
            .height(340.dp)
            .clip(RoundedCornerShape(22.dp)),
        factory = { ctx ->
            Configuration.getInstance().userAgentValue = ctx.packageName
            MapView(ctx).apply {
                setTileSource(TileSourceFactory.MAPNIK)
                setMultiTouchControls(true)
                controller.setZoom(17.0)
                controller.setCenter(GeoPoint(lat, lng))
            }
        },
        update = { map ->
            val point = GeoPoint(lat, lng)
            map.controller.setCenter(point)
            map.overlays.clear()
            map.overlays.add(Marker(map).apply {
                position = point
                setAnchor(Marker.ANCHOR_CENTER, Marker.ANCHOR_BOTTOM)
                title = device.deviceName
                snippet = formatCoordinates(device.gps)
            })
            map.invalidate()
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
    lastTick: Long?,
    onConnect: () -> Unit,
    onDisconnect: () -> Unit,
    onBack: () -> Unit
) {
    Scaffold(topBar = { TopAppBar(title = { Text("设备同步测试") }) }) { padding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(14.dp)
        ) {
            item {
                HeroCard(
                    title = "直连 RK2206 MQTT 联调",
                    subtitle = "本页仅用于后端未完成前的初步测试：App 直接订阅 MQTT Broker，收到 SOS / IMPACT 后立即弹出报警。正式产品仍建议走后端转发。"
                )
            }
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), border = BorderStroke(1.dp, SoftBorder)) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("连接参数", fontWeight = FontWeight.Bold)
                        Text("Broker：$mqttHost:$mqttPort")
                        Text("Topic：$mqttTopic")
                        Text("正式报警：SOS、IMPACT")
                        Text("忽略事件：LOW、MED、其他本地障碍提醒")
                    }
                }
            }
            item {
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(20.dp), colors = CardDefaults.cardColors(containerColor = Color(0xFFEFF6FF))) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("当前状态", fontWeight = FontWeight.Bold, color = AccentBlue)
                        Text(mqttState)
                        Text("最近 tick：${lastTick?.toString() ?: "暂无"}")
                    }
                }
            }
            item {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = onConnect) { Text("连接并监听") }
                    OutlinedButton(onClick = onDisconnect) { Text("断开") }
                    OutlinedButton(onClick = onBack) { Text("返回") }
                }
            }
            item {
                SectionTitle("最近收到的 MQTT 原始消息")
                Card(Modifier.fillMaxWidth(), shape = RoundedCornerShape(18.dp), border = BorderStroke(1.dp, SoftBorder)) {
                    Text(
                        text = lastPayload,
                        modifier = Modifier.padding(16.dp),
                        style = MaterialTheme.typography.bodyMedium
                    )
                }
            }
            item {
                SectionTitle("测试步骤")
                TimelineCard(
                    items = listOf(
                        "确认测试电脑或手机与 MQTT Broker 10.199.232.249 处于可互通网络。",
                        "点击“连接并监听”，状态显示已连接后保持 App 打开。",
                        "按下 RK2206 的 SOS，或触发 IMPACT。",
                        "App 收到 {\"device\":\"rk2206\",\"alarm\":\"SOS/IMPACT\",\"tick\":123456} 后会弹出全屏报警并进入历史记录。"
                    )
                )
            }
            item {
                Text(
                    "说明：tick 是设备运行计数，不是真实时间。App 报警时间仍由手机/后端生成。GPS 尚未接入 MQTT 时，位置页继续显示演示坐标或等待上报。",
                    color = WarningAmber
                )
            }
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
fun ContactsScreen(contacts: List<EmergencyContact>, onBack: () -> Unit) {
    Scaffold(topBar = { TopAppBar(title = { Text("三位监护人") }) }) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            HeroCard("三位监护人同步接收", "第一版由后端通过 WebSocket 推送给在线 App；正式产品再接入系统级推送。")
            contacts.forEachIndexed { index, contact ->
                ListItem(
                    leadingContent = { Icon(Icons.Default.Person, contentDescription = null, tint = AccentBlue) },
                    headlineContent = { Text(contact.name.ifBlank { "监护人 ${index + 1}" }) },
                    supportingContent = { Text(contact.phone.ifBlank { "暂未设置" }) }
                )
                Divider()
            }
            Text("最多绑定 3 位监护人必须由后端强制限制；App 只做前端提示。")
            OutlinedButton(onClick = onBack) { Text("返回") }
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
                    Text("持有者：${holderName.ifBlank { "未设置" }}")
                    Text("设备：${alarm.deviceName}")
                    Text("时间：${alarm.createdAt}")
                    Text("坐标：${formatCoordinates(alarm.location)}")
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

fun formatCoordinates(gps: GpsInfo?): String {
    if (gps?.available != true || gps.lat == null || gps.lng == null) return "等待 GPS 上报"
    return "${"%.6f".format(gps.lat)}, ${"%.6f".format(gps.lng)}"
}

fun formatElapsed(seconds: Int): String {
    val minutes = seconds / 60
    val remain = seconds % 60
    return "%02d:%02d".format(minutes, remain)
}

fun filterPhone(value: String): String = value.filter { ch -> ch.isDigit() || ch == '+' || ch == '-' || ch == ' ' }

fun copyCoordinates(context: Context, coordinates: String) {
    val clipboard = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
    clipboard.setPrimaryClip(ClipData.newPlainText("smart_cane_coordinates", coordinates))
    Toast.makeText(context, "坐标已复制", Toast.LENGTH_SHORT).show()
}

fun openExternalMap(context: Context, device: Device) {
    val lat = device.gps.lat ?: return
    val lng = device.gps.lng ?: return
    val label = Uri.encode(device.deviceName)
    val uri = Uri.parse("geo:$lat,$lng?q=$lat,$lng($label)")
    runCatching {
        context.startActivity(Intent(Intent.ACTION_VIEW, uri))
    }.onFailure {
        Toast.makeText(context, "未找到可打开地图的应用", Toast.LENGTH_SHORT).show()
    }
}
