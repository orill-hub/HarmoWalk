package com.example.smartcane.ui

import android.os.Build
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.platform.LocalContext
import androidx.navigation.NavType
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.rememberNavController
import androidx.navigation.navArgument
import com.example.smartcane.BuildConfig
import com.example.smartcane.data.api.ApiFactory
import com.example.smartcane.data.local.AppPreferences
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.alarmLevelOf
import com.example.smartcane.data.model.alarmNameOf
import com.example.smartcane.data.model.isOfficialAlarmType
import com.example.smartcane.data.model.normalizeAlarmType
import com.example.smartcane.data.repository.MockSmartCaneRepository
import com.example.smartcane.data.repository.RemoteSmartCaneRepository
import com.example.smartcane.data.repository.SmartCaneRepository
import com.example.smartcane.notification.NotificationHelper
import com.example.smartcane.mqtt.DirectMqttDeviceClient
import com.example.smartcane.websocket.AlarmWebSocketClient
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

@Composable
fun SmartCaneApp(
    repositoryOverride: SmartCaneRepository? = null
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val navController = rememberNavController()
    val preferences = remember { AppPreferences(context.applicationContext) }
    val repository = repositoryOverride ?: remember {
        if (BuildConfig.USE_MOCK_DATA) MockSmartCaneRepository() else RemoteSmartCaneRepository(ApiFactory.create())
    }

    var clientId by remember { mutableStateOf("android-demo") }
    var holderName by remember { mutableStateOf("") }
    var holderPhone by remember { mutableStateOf("") }
    var devices by remember { mutableStateOf<List<Device>>(emptyList()) }
    var currentAlarms by remember { mutableStateOf<List<AlarmEvent>>(emptyList()) }
    var activeAlarm by remember { mutableStateOf<AlarmEvent?>(null) }
    var mqttState by remember { mutableStateOf("未连接") }
    var lastMqttPayload by remember { mutableStateOf("暂无") }
    var lastMqttTick by remember { mutableStateOf<Long?>(null) }
    var directMqttClient by remember { mutableStateOf<DirectMqttDeviceClient?>(null) }

    fun refreshDevices() {
        scope.launch {
            devices = repository.getDevices(clientId).getOrDefault(emptyList())
        }
    }

    fun refreshAlarms(deviceId: String) {
        scope.launch {
            currentAlarms = repository.getAlarms(clientId, deviceId).getOrDefault(emptyList())
        }
    }

    fun startDirectMqttTest() {
        if (directMqttClient != null) return
        val client = DirectMqttDeviceClient(
            host = BuildConfig.MQTT_HOST,
            port = BuildConfig.MQTT_PORT,
            topic = BuildConfig.MQTT_TOPIC,
            deviceAlias = BuildConfig.MQTT_DEVICE_ALIAS,
            onStateChanged = { mqttState = it },
            onPayloadReceived = { payload -> lastMqttPayload = payload },
            onAlarmReceived = { alarmType, _, tick ->
                lastMqttTick = tick
                scope.launch {
                    val targetDeviceId = devices.firstOrNull()?.deviceId ?: "CANE-DEMO-000001"
                    val alarm = repository.createMockAlarm(targetDeviceId, alarmType)
                    activeAlarm = alarm
                    NotificationHelper.showAlarmNotification(context, alarm)
                    devices = repository.getDevices(clientId).getOrDefault(emptyList())
                    currentAlarms = repository.getAlarms(clientId, targetDeviceId).getOrDefault(emptyList())
                }
            }
        )
        directMqttClient = client
        client.connect()
    }

    fun stopDirectMqttTest() {
        directMqttClient?.disconnect()
        directMqttClient = null
        mqttState = "已断开"
    }

    LaunchedEffect(Unit) {
        clientId = preferences.getOrCreateClientId()
        holderName = preferences.getHolderName().ifBlank { "爷爷" }
        holderPhone = preferences.getHolderPhone().ifBlank { "13600000000" }
        if (preferences.getHolderName().isBlank()) preferences.setHolderName(holderName)
        if (preferences.getHolderPhone().isBlank()) preferences.setHolderPhone(holderPhone)
        repository.registerApp(
            clientId = clientId,
            clientName = preferences.getClientName(),
            phoneModel = "${Build.MANUFACTURER} ${Build.MODEL}".trim()
        )
        devices = repository.getDevices(clientId).getOrDefault(emptyList())
        if (!BuildConfig.USE_MOCK_DATA) {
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
                        devices = repository.getDevices(clientId).getOrDefault(emptyList())
                        currentAlarms = repository.getAlarms(clientId, normalizedAlarm.deviceId).getOrDefault(emptyList())
                    }
                }
            ).connect()
        }
    }

    LaunchedEffect(clientId) {
        while (true) {
            devices = repository.getDevices(clientId).getOrDefault(emptyList())
            delay(1_000)
        }
    }

    DisposableEffect(Unit) {
        onDispose { directMqttClient?.release() }
    }

    NavHost(navController = navController, startDestination = "devices") {
        composable("devices") {
            DeviceListScreen(
                devices = devices,
                holderName = holderName,
                holderPhone = holderPhone,
                onAddDevice = { navController.navigate("bind") },
                onOpenDevice = { navController.navigate("device/$it") },
                onOpenContacts = { navController.navigate("contacts") },
                onOpenHolderInfo = { navController.navigate("holderInfo") },
                onOpenMqttTest = { navController.navigate("mqttTest") }
            )
        }
        composable("bind") {
            BindDeviceScreen(
                holderName = holderName,
                holderPhone = holderPhone,
                onBack = {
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
                        devices = repository.getDevices(clientId).getOrDefault(emptyList())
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
                contacts = repository.getEmergencyContacts(),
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
                mqttHost = BuildConfig.MQTT_HOST,
                mqttPort = BuildConfig.MQTT_PORT,
                mqttTopic = BuildConfig.MQTT_TOPIC,
                mqttState = mqttState,
                lastPayload = lastMqttPayload,
                lastTick = lastMqttTick,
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
                contacts = repository.getEmergencyContacts(),
                onBack = { navController.popBackStack() }
            )
        }
    }

    activeAlarm?.let { alarm ->
        AlarmPopup(
            alarm = alarm,
            contacts = repository.getEmergencyContacts(),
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
}
