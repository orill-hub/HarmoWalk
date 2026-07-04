package com.example.smartcane.service

import android.app.Service
import android.content.Intent
import android.os.IBinder
import com.example.smartcane.BuildConfig
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.GpsInfo
import com.example.smartcane.data.model.alarmLevelOf
import com.example.smartcane.data.model.alarmNameOf
import com.example.smartcane.mqtt.DirectMqttDeviceClient
import com.example.smartcane.notification.NotificationHelper
import java.time.ZoneId
import java.time.ZonedDateTime
import java.time.format.DateTimeFormatter

/**
 * 设备联调阶段使用的前台服务：让 App 切到后台后仍能尽量保持 MQTT 监听。
 * 正式产品仍建议：RK2206 -> MQTT -> 后端 -> WebSocket/系统推送 -> App。
 */
class MqttForegroundService : Service() {
    private var mqttClient: DirectMqttDeviceClient? = null

    override fun onCreate() {
        super.onCreate()
        NotificationHelper.ensureChannel(this)
        NotificationHelper.ensureMqttServiceChannel(this)
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        when (intent?.action) {
            ACTION_STOP -> {
                stopListening()
                stopForeground(STOP_FOREGROUND_REMOVE)
                stopSelf()
            }
            ACTION_START, null -> startListening(intent)
        }
        return START_STICKY
    }

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onDestroy() {
        stopListening()
        super.onDestroy()
    }

    private fun startListening(intent: Intent?) {
        if (mqttClient != null) return
        val host = intent?.getStringExtra(EXTRA_HOST)?.takeIf { it.isNotBlank() } ?: BuildConfig.MQTT_HOST
        val port = intent?.getIntExtra(EXTRA_PORT, BuildConfig.MQTT_PORT)?.takeIf { it in 1..65535 } ?: BuildConfig.MQTT_PORT
        val topic = intent?.getStringExtra(EXTRA_TOPIC)?.takeIf { it.isNotBlank() } ?: BuildConfig.MQTT_TOPIC
        startForeground(
            NotificationHelper.MQTT_SERVICE_NOTIFICATION_ID,
            NotificationHelper.buildMqttServiceNotification(this, "设备监听启动中")
        )
        broadcastState("前台服务已启动，正在连接 MQTT：$host:$port")
        mqttClient = DirectMqttDeviceClient(
            host = host,
            port = port,
            topic = topic,
            deviceAlias = BuildConfig.MQTT_DEVICE_ALIAS,
            onStateChanged = { state ->
                broadcastState(state)
                NotificationHelper.updateMqttServiceNotification(this, state)
            },
            onPayloadReceived = { payload ->
                broadcastPayload(payload)
            },
            onAlarmReceived = { alarmType, _, tick, gps ->
                val alarm = AlarmEvent(
                    alarmId = "LOCAL-${System.currentTimeMillis()}",
                    deviceId = "CANE-DEMO-000001",
                    deviceName = "智能盲杖演示机",
                    alarmType = alarmType,
                    alarmName = alarmNameOf(alarmType),
                    level = alarmLevelOf(alarmType),
                    status = "new",
                    createdAt = nowText(),
                    location = gps ?: GpsInfo()
                )
                NotificationHelper.showAlarmNotification(this, alarm)
                broadcastAlarm(alarmType, tick, gps)
            }
        ).also { it.connect() }
    }

    private fun stopListening() {
        mqttClient?.release()
        mqttClient = null
        broadcastState("前台服务已停止，MQTT 已断开")
    }

    private fun broadcastState(state: String) {
        sendPackageBroadcast(Intent(ACTION_STATE).putExtra(EXTRA_STATE, state))
    }

    private fun broadcastPayload(payload: String) {
        sendPackageBroadcast(Intent(ACTION_PAYLOAD).putExtra(EXTRA_PAYLOAD, payload))
    }

    private fun broadcastAlarm(alarmType: String, tick: Long?, gps: GpsInfo?) {
        val intent = Intent(ACTION_ALARM)
            .putExtra(EXTRA_ALARM_TYPE, alarmType)
            .putExtra(EXTRA_TICK, tick ?: -1L)
        if (gps?.available == true && gps.lat != null && gps.lng != null) {
            intent.putExtra(EXTRA_GPS_VALID, true)
            intent.putExtra(EXTRA_LAT, gps.lat)
            intent.putExtra(EXTRA_LNG, gps.lng)
            intent.putExtra(EXTRA_GPS_TIME, gps.time.orEmpty())
            intent.putExtra(EXTRA_ADDRESS, gps.address.orEmpty())
        }
        sendPackageBroadcast(intent)
    }

    private fun sendPackageBroadcast(intent: Intent) {
        intent.setPackage(packageName)
        sendBroadcast(intent)
    }

    private fun nowText(): String = ZonedDateTime.now(ZoneId.of("Asia/Shanghai")).format(DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss"))

    companion object {
        const val ACTION_START = "com.example.smartcane.action.START_MQTT_FOREGROUND"
        const val ACTION_STOP = "com.example.smartcane.action.STOP_MQTT_FOREGROUND"
        const val ACTION_STATE = "com.example.smartcane.broadcast.MQTT_STATE"
        const val ACTION_PAYLOAD = "com.example.smartcane.broadcast.MQTT_PAYLOAD"
        const val ACTION_ALARM = "com.example.smartcane.broadcast.MQTT_ALARM"
        const val EXTRA_STATE = "state"
        const val EXTRA_PAYLOAD = "payload"
        const val EXTRA_ALARM_TYPE = "alarmType"
        const val EXTRA_TICK = "tick"
        const val EXTRA_HOST = "host"
        const val EXTRA_PORT = "port"
        const val EXTRA_TOPIC = "topic"
        const val EXTRA_GPS_VALID = "gpsValid"
        const val EXTRA_LAT = "lat"
        const val EXTRA_LNG = "lng"
        const val EXTRA_GPS_TIME = "gpsTime"
        const val EXTRA_ADDRESS = "address"
    }
}
