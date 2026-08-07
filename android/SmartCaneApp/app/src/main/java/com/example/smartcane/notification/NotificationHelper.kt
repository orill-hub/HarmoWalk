package com.example.smartcane.notification

import android.Manifest
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat
import androidx.core.content.ContextCompat
import com.example.smartcane.MainActivity
import com.example.smartcane.R
import com.example.smartcane.data.model.AlarmEvent

object NotificationHelper {
    private const val CHANNEL_ID = "smart_cane_alarm"
    private const val MQTT_SERVICE_CHANNEL_ID = "smart_cane_mqtt_service"
    const val MQTT_SERVICE_NOTIFICATION_ID = 2206

    fun ensureChannel(context: Context) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                CHANNEL_ID,
                "智能盲杖报警",
                NotificationManager.IMPORTANCE_HIGH
            ).apply {
                description = "SOS 和 IMPACT 紧急报警提醒"
                enableVibration(true)
            }
            val manager = context.getSystemService(Context.NOTIFICATION_SERVICE) as NotificationManager
            manager.createNotificationChannel(channel)
        }
    }

    fun ensureMqttServiceChannel(context: Context) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                MQTT_SERVICE_CHANNEL_ID,
                "设备联调监听",
                NotificationManager.IMPORTANCE_LOW
            ).apply {
                description = "设备联调阶段保持 MQTT 前台监听"
                enableVibration(false)
            }
            val manager = context.getSystemService(Context.NOTIFICATION_SERVICE) as NotificationManager
            manager.createNotificationChannel(channel)
        }
    }

    fun buildMqttServiceNotification(context: Context, state: String): android.app.Notification {
        ensureMqttServiceChannel(context)
        val intent = Intent(context, MainActivity::class.java)
        val pendingIntent = PendingIntent.getActivity(
            context,
            MQTT_SERVICE_NOTIFICATION_ID,
            intent,
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )
        return NotificationCompat.Builder(context, MQTT_SERVICE_CHANNEL_ID)
            .setSmallIcon(R.drawable.ic_smart_cane)
            .setContentTitle("智能盲杖设备监听中")
            .setContentText(state)
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .setCategory(NotificationCompat.CATEGORY_SERVICE)
            .setOngoing(true)
            .setContentIntent(pendingIntent)
            .build()
    }

    fun updateMqttServiceNotification(context: Context, state: String) {
        if (Build.VERSION.SDK_INT >= 33 &&
            ContextCompat.checkSelfPermission(context, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            return
        }
        NotificationManagerCompat.from(context).notify(
            MQTT_SERVICE_NOTIFICATION_ID,
            buildMqttServiceNotification(context, state)
        )
    }

    fun showAlarmNotification(context: Context, alarm: AlarmEvent) {
        ensureChannel(context)
        if (Build.VERSION.SDK_INT >= 33 &&
            ContextCompat.checkSelfPermission(context, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            return
        }
        val intent = Intent(context, MainActivity::class.java)
        val pendingIntent = PendingIntent.getActivity(
            context,
            alarm.alarmId.hashCode(),
            intent,
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )
        val notification = NotificationCompat.Builder(context, CHANNEL_ID)
            .setSmallIcon(R.drawable.ic_smart_cane)
            .setContentTitle(alarm.alarmName)
            .setContentText("${alarm.deviceName} 在 ${alarm.createdAt} 触发报警")
            .setPriority(NotificationCompat.PRIORITY_HIGH)
            .setCategory(NotificationCompat.CATEGORY_ALARM)
            .setAutoCancel(true)
            .setContentIntent(pendingIntent)
            .setVibrate(longArrayOf(0, 500, 300, 500))
            .build()
        NotificationManagerCompat.from(context).notify(alarm.alarmId.hashCode(), notification)
    }
}
