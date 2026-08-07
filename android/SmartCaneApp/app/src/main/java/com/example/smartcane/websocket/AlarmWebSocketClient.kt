package com.example.smartcane.websocket

import com.example.smartcane.BuildConfig
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.AlarmWebSocketMessage
import com.squareup.moshi.Moshi
import com.squareup.moshi.kotlin.reflect.KotlinJsonAdapterFactory
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.Response
import okhttp3.WebSocket
import okhttp3.WebSocketListener
import java.util.concurrent.TimeUnit

class AlarmWebSocketClient(
    private val clientId: String,
    private val onAlarm: (AlarmEvent) -> Unit,
    private val onStateChanged: (String) -> Unit = {}
) {
    private val okHttpClient = OkHttpClient.Builder()
        .pingInterval(20, TimeUnit.SECONDS)
        .build()

    private val moshi = Moshi.Builder()
        .add(KotlinJsonAdapterFactory())
        .build()
    private val adapter = moshi.adapter(AlarmWebSocketMessage::class.java)

    private var webSocket: WebSocket? = null

    fun connect() {
        if (webSocket != null) return
        val request = Request.Builder()
            .url("${BuildConfig.WS_BASE_URL}?clientId=$clientId")
            .build()
        webSocket = okHttpClient.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(webSocket: WebSocket, response: Response) {
                onStateChanged("connected")
            }

            override fun onMessage(webSocket: WebSocket, text: String) {
                runCatching { adapter.fromJson(text) }
                    .getOrNull()
                    ?.alarm
                    ?.let(onAlarm)
            }

            override fun onFailure(webSocket: WebSocket, t: Throwable, response: Response?) {
                onStateChanged("failed: ${t.message}")
                this@AlarmWebSocketClient.webSocket = null
            }

            override fun onClosed(webSocket: WebSocket, code: Int, reason: String) {
                onStateChanged("closed")
                this@AlarmWebSocketClient.webSocket = null
            }
        })
    }

    fun close() {
        webSocket?.close(1000, "App closed")
        webSocket = null
    }
}
