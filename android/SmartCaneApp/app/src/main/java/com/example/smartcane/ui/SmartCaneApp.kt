package com.example.smartcane.ui

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.net.Uri
import android.os.Build
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.platform.LocalContext
import androidx.core.content.ContextCompat
import androidx.navigation.NavType
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.rememberNavController
import androidx.navigation.navArgument
import com.example.smartcane.BuildConfig
import com.example.smartcane.data.api.ApiFactory
import com.example.smartcane.data.local.AppPreferences
import com.example.smartcane.data.local.DevConfig
import com.example.smartcane.data.local.MqttConfig
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.EmergencyContact
import com.example.smartcane.data.model.GpsInfo
import com.example.smartcane.data.model.alarmLevelOf
import com.example.smartcane.data.model.alarmNameOf
import com.example.smartcane.data.model.isOfficialAlarmType
import com.example.smartcane.data.model.normalizeAlarmType
import com.example.smartcane.data.repository.MockSmartCaneRepository
import com.example.smartcane.data.repository.RemoteSmartCaneRepository
import com.example.smartcane.data.repository.SmartCaneRepository
import com.example.smartcane.notification.NotificationHelper
import com.example.smartcane.service.MqttForegroundService
import com.example.smartcane.websocket.AlarmWebSocketClient
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

@Composable
fun SmartCaneApp(
    repositoryOverride: SmartCaneRepository? = null,
    deepLinkUri: Uri? = null,
    onDeepLinkConsumed: () -> Unit = {}
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val navController = rememberNavController()
    val preferences = remember { AppPreferences(context.applicationContext) }
    var repository by remember { mutableStateOf(repositoryOverride ?: MockSmartCaneRepository()) }
    var devConfig by remember { mutableStateOf(DevConfig(useMockData = BuildConfig.USE_MOCK_DATA, apiBaseUrl = BuildConfig.API_BASE_URL, wsBaseUrl = BuildConfig.WS_BASE_URL)) }

    var clientId by remember { mutableStateOf("android-demo") }
    var holderName by remember { mutableStateOf("") }
    var holderPhone by remember { mutableStateOf("") }
    var contacts by remember { mutableStateOf<List<EmergencyContact>>(emptyList()) }
    var devices by remember { mutableStateOf<List<Device>>(emptyList()) }
    var currentAlarms by remember { mutableStateOf<List<AlarmEvent>>(emptyList()) }
    var activeAlarm by remember { mutableStateOf<AlarmEvent?>(null) }
    var mqttState by remember { mutableStateOf("未连接") }
    var lastMqttPayload by remember { mutableStateOf("暂无") }
    var mqttPayloads by remember { mutableStateOf<List<String>>(emptyList()) }
    var mqttMessageCount by remember { mutableStateOf(0) }
    var lastMqttTick by remember { mutableStateOf<Long?>(null) }
    var mqttServiceEnabled by remember { mutableStateOf(false) }
    var mqttConfig by remember { mutableStateOf(MqttConfig(BuildConfig.MQTT_HOST, BuildConfig.MQTT_PORT, BuildConfig.MQTT_TOPIC)) }
    var pendingBindDeviceId by remember { mutableStateOf<String?>(null) }
    var pendingBindSecret by remember { mutableStateOf<String?>(null) }
    var showNfcConnectedDialog by remember { mutableStateOf(false) }
    val lastAlarmTimes = remember { mutableMapOf<String, Long>() }

    fun configuredGuardianCount(): Int = contacts.count { it.phone.isNotBlank() }.coerceIn(0, 3)

    fun applyGuardianCountForCurrentMode(rawDevices: List<Device>): List<Device> {
        return if (devConfig.useMockData) {
            val count = configuredGuardianCount()
            rawDevices.map { it.copy(familyCount = count, maxFamilyCount = 3) }
        } else {
            rawDevices
        }
    }

    fun refreshDevices() {
        scope.launch {
            contacts = preferences.getEmergencyContacts()
            devices = applyGuardianCountForCurrentMode(repository.getDevices(clientId).getOrDefault(emptyList()))
        }
    }

    fun refreshAlarms(deviceId: String) {
        scope.launch {
            currentAlarms = repository.getAlarms(clientId, deviceId).getOrDefault(emptyList())
        }
    }

    fun handleMqttAlarm(alarmType: String, tick: Long?, gps: GpsInfo?) {
        lastMqttTick = tick
        scope.launch {
            val targetDeviceId = devices.firstOrNull()?.deviceId ?: "CANE-DEMO-000001"
            val normalized = normalizeAlarmType(alarmType)
            val key = "$targetDeviceId:$normalized"
            val now = System.currentTimeMillis()
            val last = lastAlarmTimes[key] ?: 0L
            if (now - last < 10_000L) {
                mqttState = "已收到重复 $normalized，10 秒内已去重"
                return@launch
            }
            lastAlarmTimes[key] = now
            val created = repository.createMockAlarm(targetDeviceId, normalized)
            val alarm = if (gps?.available == true) created.copy(location = gps) else created
            activeAlarm = alarm
            val refreshedDevices = repository.getDevices(clientId).getOrDefault(emptyList())
            devices = if (gps?.available == true) {
                applyGuardianCountForCurrentMode(refreshedDevices).map { device ->
                    if (device.deviceId == targetDeviceId) device.copy(gps = gps, lastSeenAt = alarm.createdAt) else device
                }
            } else applyGuardianCountForCurrentMode(refreshedDevices)
            val latest = repository.getAlarms(clientId, targetDeviceId).getOrDefault(emptyList())
            currentAlarms = (listOf(alarm) + latest).distinctBy { it.alarmId }
        }
    }

    fun startDirectMqttTest() {
        mqttState = "正在启动前台服务监听 MQTT"
        mqttServiceEnabled = true
        val intent = Intent(context, MqttForegroundService::class.java)
            .setAction(MqttForegroundService.ACTION_START)
            .putExtra(MqttForegroundService.EXTRA_HOST, mqttConfig.host)
            .putExtra(MqttForegroundService.EXTRA_PORT, mqttConfig.port)
            .putExtra(MqttForegroundService.EXTRA_TOPIC, mqttConfig.topic)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            context.startForegroundService(intent)
        } else {
            context.startService(intent)
        }
    }

    fun stopDirectMqttTest() {
        mqttServiceEnabled = false
        val intent = Intent(context, MqttForegroundService::class.java).setAction(MqttForegroundService.ACTION_STOP)
        context.startService(intent)
        mqttState = "已请求停止前台服务"
    }

    fun saveMqttConfig(host: String, port: Int, topic: String) {
        val config = MqttConfig(host.trim(), port, topic.trim())
        mqttConfig = config
        scope.launch { preferences.setMqttConfig(config) }
    }

    fun applyDevConfig(newConfig: DevConfig) {
        scope.launch {
            preferences.setDevConfig(newConfig)
            devConfig = newConfig
            repository = if (newConfig.useMockData) {
                MockSmartCaneRepository()
            } else {
                RemoteSmartCaneRepository(ApiFactory.create(newConfig.apiBaseUrl))
            }
            devices = applyGuardianCountForCurrentMode(repository.getDevices(clientId).getOrDefault(emptyList()))
        }
    }

    LaunchedEffect(Unit) {
        clientId = preferences.getOrCreateClientId()
        mqttConfig = preferences.getMqttConfig(BuildConfig.MQTT_HOST, BuildConfig.MQTT_PORT, BuildConfig.MQTT_TOPIC)
        holderName = preferences.getHolderName().ifBlank { "演示持有者" }
        holderPhone = preferences.getHolderPhone().ifBlank { "00000000000" }
        if (preferences.getHolderName().isBlank()) preferences.setHolderName(holderName)
        if (preferences.getHolderPhone().isBlank()) preferences.setHolderPhone(holderPhone)
        contacts = preferences.getEmergencyContacts()
        // 读取开发者配置，决定使用 Mock 还是真实后端
        val savedDevConfig = preferences.getDevConfig(
            defaultUseMock = BuildConfig.USE_MOCK_DATA,
            defaultApiBaseUrl = BuildConfig.API_BASE_URL,
            defaultWsBaseUrl = BuildConfig.WS_BASE_URL
        )
        devConfig = savedDevConfig
        if (!savedDevConfig.useMockData) {
            repository = RemoteSmartCaneRepository(ApiFactory.create(savedDevConfig.apiBaseUrl))
        }
        repository.registerApp(
            clientId = clientId,
            clientName = preferences.getClientName(),
            phoneModel = "${Build.MANUFACTURER} ${Build.MODEL}".trim()
        )
        devices = applyGuardianCountForCurrentMode(repository.getDevices(clientId).getOrDefault(emptyList()))
        if (!devConfig.useMockData) {
            AlarmWebSocketClient(
                clientId = clientId,
                onAlarm = { alarm ->
                    scope.launch {
                        if (!isOfficialAlarmType(alarm.alarmType)) return@launch
                        val normalizedType = normalizeAlarmType(alarm.alarmType)
                        val normalizedAlarm = alarm.copy(
                            alarmType = normalizedType,
                            alarmName = alarmNameOf(normalizedType),
                            level = alarmLevelOf(normalizedType)
                        )
                        activeAlarm = normalizedAlarm
                        NotificationHelper.showAlarmNotification(context, normalizedAlarm)
                        devices = applyGuardianCountForCurrentMode(repository.getDevices(clientId).getOrDefault(emptyList()))
                        currentAlarms = repository.getAlarms(clientId, normalizedAlarm.deviceId).getOrDefault(emptyList())
                    }
                }
            ).connect()
        }
    }

    LaunchedEffect(clientId) {
        while (true) {
            devices = applyGuardianCountForCurrentMode(repository.getDevices(clientId).getOrDefault(emptyList()))
            delay(3_000)
        }
    }

    LaunchedEffect(deepLinkUri) {
        val uri = deepLinkUri ?: return@LaunchedEffect
        if (uri.scheme == "harmowalk" && uri.host == "bind") {
            pendingBindDeviceId = uri.getQueryParameter("deviceId")?.takeIf { it.isNotBlank() }
            pendingBindSecret = uri.getQueryParameter("secret")?.takeIf { it.isNotBlank() }
            showNfcConnectedDialog = true
            navController.navigate("bind") { launchSingleTop = true }
        }
        onDeepLinkConsumed()
    }

    DisposableEffect(Unit) {
        val receiver = object : BroadcastReceiver() {
            override fun onReceive(context: Context?, intent: Intent?) {
                when (intent?.action) {
                    MqttForegroundService.ACTION_STATE -> {
                        mqttState = intent.getStringExtra(MqttForegroundService.EXTRA_STATE) ?: mqttState
                    }
                    MqttForegroundService.ACTION_PAYLOAD -> {
                        val payload = intent.getStringExtra(MqttForegroundService.EXTRA_PAYLOAD).orEmpty()
                        if (payload.isNotBlank()) {
                            lastMqttPayload = payload
                            mqttMessageCount += 1
                            mqttPayloads = (listOf(payload) + mqttPayloads).take(20)
                        }
                    }
                    MqttForegroundService.ACTION_ALARM -> {
                        val alarmType = intent.getStringExtra(MqttForegroundService.EXTRA_ALARM_TYPE).orEmpty()
                        val tick = intent.getLongExtra(MqttForegroundService.EXTRA_TICK, -1L).takeIf { it >= 0 }
                        val gps = if (intent.getBooleanExtra(MqttForegroundService.EXTRA_GPS_VALID, false)) {
                            GpsInfo(
                                available = true,
                                lat = intent.getDoubleExtra(MqttForegroundService.EXTRA_LAT, 0.0),
                                lng = intent.getDoubleExtra(MqttForegroundService.EXTRA_LNG, 0.0),
                                time = intent.getStringExtra(MqttForegroundService.EXTRA_GPS_TIME).orEmpty(),
                                address = intent.getStringExtra(MqttForegroundService.EXTRA_ADDRESS).orEmpty(),
                                isMock = false
                            )
                        } else null
                        if (alarmType.isNotBlank()) handleMqttAlarm(alarmType, tick, gps)
                    }
                }
            }
        }
        val filter = IntentFilter().apply {
            addAction(MqttForegroundService.ACTION_STATE)
            addAction(MqttForegroundService.ACTION_PAYLOAD)
            addAction(MqttForegroundService.ACTION_ALARM)
        }
        ContextCompat.registerReceiver(context, receiver, filter, ContextCompat.RECEIVER_NOT_EXPORTED)
        onDispose { context.unregisterReceiver(receiver) }
    }

    NavHost(navController = navController, startDestination = "devices") {
        composable("devices") {
            DeviceListScreen(
                devices = devices,
                holderName = holderName,
                holderPhone = holderPhone,
                isMockMode = devConfig.useMockData,
                onAddDevice = { navController.navigate("bind") },
                onOpenDevice = { navController.navigate("device/$it") },
                onOpenContacts = { navController.navigate("contacts") },
                onOpenHolderInfo = { navController.navigate("holderInfo") },
                onOpenMqttTest = { navController.navigate("mqttTest") },
                onOpenDevSettings = { navController.navigate("devSettings") }
            )
        }
        composable("bind") {
            BindDeviceScreen(
                holderName = holderName,
                holderPhone = holderPhone,
                initialDeviceId = pendingBindDeviceId,
                initialBindSecret = pendingBindSecret,
                onBack = {
                    pendingBindDeviceId = null
                    pendingBindSecret = null
                    refreshDevices()
                    navController.popBackStack()
                },
                onBind = { deviceId, secret, nickname, inputHolderName, inputHolderPhone ->
                    holderName = inputHolderName
                    holderPhone = inputHolderPhone
                    preferences.setHolderName(inputHolderName)
                    preferences.setHolderPhone(inputHolderPhone)
                    repository.bindDevice(clientId, deviceId, secret, nickname, inputHolderName, inputHolderPhone).map { refreshDevices() }
                }
            )
        }
        composable(
            route = "device/{deviceId}",
            arguments = listOf(navArgument("deviceId") { type = NavType.StringType })
        ) { entry ->
            val deviceId = entry.arguments?.getString("deviceId").orEmpty()
            val device = devices.firstOrNull { it.deviceId == deviceId }
            DeviceDetailScreen(
                device = device,
                holderName = holderName,
                holderPhone = holderPhone,
                isMockMode = devConfig.useMockData,
                onBack = { navController.popBackStack() },
                onOpenAlarms = {
                    refreshAlarms(it)
                    navController.navigate("alarms/$it")
                },
                onOpenStatus = { navController.navigate("status/$it") },
                onOpenLocation = { navController.navigate("location/$it") },
                onOpenHolderInfo = { navController.navigate("holderInfo") },
                onOpenContacts = { navController.navigate("contacts") },
                onOpenMqttTest = { navController.navigate("mqttTest") },
                onMockAlarm = { id, type ->
                    scope.launch {
                        val alarm = repository.createMockAlarm(id, type)
                        activeAlarm = alarm
                        NotificationHelper.showAlarmNotification(context, alarm)
                        devices = applyGuardianCountForCurrentMode(repository.getDevices(clientId).getOrDefault(emptyList()))
                        currentAlarms = repository.getAlarms(clientId, id).getOrDefault(emptyList())
                    }
                }
            )
        }
        composable(
            route = "alarms/{deviceId}",
            arguments = listOf(navArgument("deviceId") { type = NavType.StringType })
        ) { entry ->
            val deviceId = entry.arguments?.getString("deviceId").orEmpty()
            LaunchedEffect(deviceId) { refreshAlarms(deviceId) }
            AlarmListScreen(
                alarms = currentAlarms,
                onBack = { navController.popBackStack() },
                onOpenAlarm = { navController.navigate("alarmDetail/$it") }
            )
        }
        composable(
            route = "alarmDetail/{alarmId}",
            arguments = listOf(navArgument("alarmId") { type = NavType.StringType })
        ) { entry ->
            val alarmId = entry.arguments?.getString("alarmId").orEmpty()
            val alarm = currentAlarms.firstOrNull { it.alarmId == alarmId } ?: activeAlarm?.takeIf { it.alarmId == alarmId }
            AlarmDetailScreen(
                alarm = alarm,
                contacts = contacts,
                holderName = holderName,
                holderPhone = holderPhone,
                onBack = { navController.popBackStack() },
                onOpenLocation = { deviceId -> navController.navigate("location/$deviceId") },
                onAck = { id ->
                    repository.ackAlarm(clientId, id).also {
                        alarm?.let { refreshAlarms(it.deviceId) }
                    }
                }
            )
        }
        composable(
            route = "status/{deviceId}",
            arguments = listOf(navArgument("deviceId") { type = NavType.StringType })
        ) { entry ->
            val deviceId = entry.arguments?.getString("deviceId").orEmpty()
            StatusScreen(
                device = devices.firstOrNull { it.deviceId == deviceId },
                isMockMode = devConfig.useMockData,
                onBack = { navController.popBackStack() },
                onOpenLocation = { navController.navigate("location/$it") },
                onOpenAlarms = {
                    refreshAlarms(it)
                    navController.navigate("alarms/$it")
                },
                onOpenHolderInfo = { navController.navigate("holderInfo") },
                onOpenContacts = { navController.navigate("contacts") }
            )
        }
        composable(
            route = "location/{deviceId}",
            arguments = listOf(navArgument("deviceId") { type = NavType.StringType })
        ) { entry ->
            val deviceId = entry.arguments?.getString("deviceId").orEmpty()
            LocationScreen(
                device = devices.firstOrNull { it.deviceId == deviceId },
                onBack = { navController.popBackStack() }
            )
        }
        composable("mqttTest") {
            MqttTestScreen(
                mqttHost = mqttConfig.host,
                mqttPort = mqttConfig.port,
                mqttTopic = mqttConfig.topic,
                mqttState = mqttState,
                lastPayload = lastMqttPayload,
                recentPayloads = mqttPayloads,
                messageCount = mqttMessageCount,
                lastTick = lastMqttTick,
                foregroundServiceEnabled = mqttServiceEnabled,
                onSaveMqttConfig = { host, port, topic -> saveMqttConfig(host, port, topic) },
                onConnect = { startDirectMqttTest() },
                onDisconnect = { stopDirectMqttTest() },
                onBack = { navController.popBackStack() }
            )
        }
        composable("holderInfo") {
            HolderInfoScreen(
                holderName = holderName,
                holderPhone = holderPhone,
                onSave = { name, phone ->
                    holderName = name
                    holderPhone = phone
                    preferences.setHolderName(name)
                    preferences.setHolderPhone(phone)
                },
                onBack = { navController.popBackStack() }
            )
        }
        composable("contacts") {
            ContactsScreen(
                contacts = contacts,
                onSaveContact = { index, name, phone ->
                    preferences.setEmergencyContact(index, name, phone)
                    contacts = preferences.getEmergencyContacts()
                    devices = applyGuardianCountForCurrentMode(devices)
                },
                onBack = { navController.popBackStack() }
            )
        }
        composable("devSettings") {
            DeveloperSettingsScreen(
                devConfig = devConfig,
                onApply = { newConfig -> applyDevConfig(newConfig) },
                onBack = { navController.popBackStack() }
            )
        }
    }

    activeAlarm?.let { alarm ->
        AlarmPopup(
            alarm = alarm,
            contacts = contacts,
            holderName = holderName,
            holderPhone = holderPhone,
            onDismiss = { activeAlarm = null },
            onOpenDetail = {
                activeAlarm = null
                currentAlarms = listOf(alarm) + currentAlarms.filterNot { it.alarmId == alarm.alarmId }
                navController.navigate("alarmDetail/${alarm.alarmId}")
            },
            onOpenLocation = {
                activeAlarm = null
                navController.navigate("location/${alarm.deviceId}")
            }
        )
    }

    if (showNfcConnectedDialog) {
        AlertDialog(
            onDismissRequest = { showNfcConnectedDialog = false },
            title = { Text("已连接成功") },
            text = {
                Text(
                    "已通过 NFC 读取设备信息。\n" +
                        "设备编号：${pendingBindDeviceId ?: "待确认"}\n" +
                        "请确认绑定信息后完成设备绑定。"
                )
            },
            confirmButton = {
                TextButton(onClick = { showNfcConnectedDialog = false }) {
                    Text("去绑定")
                }
            }
        )
    }
}
