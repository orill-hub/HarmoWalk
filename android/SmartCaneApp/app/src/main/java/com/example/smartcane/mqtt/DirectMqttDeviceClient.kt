package com.example.smartcane.mqtt

import android.os.Handler
import android.os.Looper
import org.eclipse.paho.client.mqttv3.IMqttDeliveryToken
import org.eclipse.paho.client.mqttv3.MqttCallback
import org.eclipse.paho.client.mqttv3.MqttClient
import org.eclipse.paho.client.mqttv3.MqttConnectOptions
import org.eclipse.paho.client.mqttv3.MqttMessage
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence
import org.json.JSONObject
import com.example.smartcane.data.model.GpsInfo
import java.util.UUID
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

/**
 * 仅用于当前阶段“无后端直连 MQTT Broker”的设备联调。
 * 正式产品仍建议：RK2206 -> MQTT -> 后端 -> WebSocket/推送 -> App。
 */
class DirectMqttDeviceClient(
    private val host: String,
    private val port: Int,
    private val topic: String,
    private val deviceAlias: String,
    private val onStateChanged: (String) -> Unit,
    private val onPayloadReceived: (String) -> Unit,
    private val onAlarmReceived: (alarmType: String, deviceName: String, tick: Long?, gps: GpsInfo?) -> Unit
) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private val mainHandler = Handler(Looper.getMainLooper())
    private var client: MqttClient? = null

    fun connect() {
        scope.launch {
            runCatching {
                postState("连接中：tcp://$host:$port")
                val mqttClient = MqttClient(
                    "tcp://$host:$port",
                    "smart-cane-android-${UUID.randomUUID().toString().take(8)}",
                    MemoryPersistence()
                )
                val options = MqttConnectOptions().apply {
                    isCleanSession = true
                    isAutomaticReconnect = true
                    connectionTimeout = 8
                    keepAliveInterval = 20
                }
                mqttClient.setCallback(object : MqttCallback {
                    override fun connectionLost(cause: Throwable?) {
                        postState("连接断开：${cause?.message ?: "未知原因"}")
                    }

                    override fun messageArrived(topic: String?, message: MqttMessage?) {
                        val payload = message?.toString().orEmpty()
                        postPayload(payload)
                        parseAlarm(payload)?.let { alarm ->
                            postAlarm(alarm.alarmType, alarm.deviceName, alarm.tick, alarm.gps)
                        }
                    }

                    override fun deliveryComplete(token: IMqttDeliveryToken?) = Unit
                })
                mqttClient.connect(options)
                mqttClient.subscribe(topic, 1)
                client = mqttClient
                postState("已连接，正在监听：$topic")
            }.onFailure { error ->
                postState("连接失败：${error.message ?: error.javaClass.simpleName}")
                client = null
            }
        }
    }

    fun disconnect() {
        scope.launch {
            runCatching {
                client?.disconnect()
                client?.close()
            }
            client = null
            postState("已断开")
        }
    }

    fun release() {
        disconnect()
        scope.cancel()
    }

    private fun parseAlarm(payload: String): ParsedAlarm? {
        return runCatching {
            val json = JSONObject(payload)
            val alarmType = json.optString("alarm", "").uppercase()
            if (alarmType != "SOS" && alarmType != "IMPACT") return null
            val device = json.optString("device", deviceAlias).ifBlank { deviceAlias }
            val tick = if (json.has("tick")) json.optLong("tick") else null
            val gpsValid = if (json.has("gpsValid")) json.optBoolean("gpsValid") else false
            val hasGps = gpsValid && json.has("lat") && json.has("lng")
            val gps = if (hasGps) {
                GpsInfo(
                    available = true,
                    lat = json.optDouble("lat"),
                    lng = json.optDouble("lng"),
                    time = json.optString("gpsTime", json.optString("locationUpdatedAt", "")),
                    address = json.optString("address", ""),
                    isMock = false
                )
            } else null
            ParsedAlarm(alarmType = alarmType, deviceName = device, tick = tick, gps = gps)
        }.getOrNull() ?: parseAlarmFallback(payload)
    }

    private fun parseAlarmFallback(payload: String): ParsedAlarm? {
        val alarmMatch = Regex("""["']?alarm["']?\s*[:=]\s*["']?(\w+)["']?""", RegexOption.IGNORE_CASE).find(payload) ?: return null
        val alarmType = alarmMatch.groupValues[1].uppercase()
        if (alarmType != "SOS" && alarmType != "IMPACT") return null
        val deviceMatch = Regex("""["']?device["']?\s*[:=]\s*["']?([\w-]+)["']?""", RegexOption.IGNORE_CASE).find(payload)
        val device = deviceMatch?.groupValues?.get(1)?.takeIf { it.isNotBlank() } ?: deviceAlias
        val tickMatch = Regex("""["']?tick["']?\s*[:=]\s*(\d+)""", RegexOption.IGNORE_CASE).find(payload)
        val tick = tickMatch?.groupValues?.get(1)?.toLongOrNull()
        return ParsedAlarm(alarmType = alarmType, deviceName = device, tick = tick, gps = null)
    }

    private fun postState(state: String) {
        mainHandler.post { onStateChanged(state) }
    }

    private fun postPayload(payload: String) {
        mainHandler.post { onPayloadReceived(payload) }
    }

    private fun postAlarm(alarmType: String, deviceName: String, tick: Long?, gps: GpsInfo?) {
        mainHandler.post { onAlarmReceived(alarmType, deviceName, tick, gps) }
    }

    private data class ParsedAlarm(
        val alarmType: String,
        val deviceName: String,
        val tick: Long?,
        val gps: GpsInfo?
    )
}
