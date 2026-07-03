package com.example.smartcane

import android.Manifest
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.core.app.ActivityCompat
import com.example.smartcane.notification.NotificationHelper
import com.example.smartcane.ui.SmartCaneApp
import com.example.smartcane.ui.SmartCaneTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        NotificationHelper.ensureChannel(this)
        NotificationHelper.ensureMqttServiceChannel(this)
        if (Build.VERSION.SDK_INT >= 33) {
            ActivityCompat.requestPermissions(
                this,
                arrayOf(Manifest.permission.POST_NOTIFICATIONS),
                1001
            )
        }
        setContent {
            SmartCaneTheme {
                SmartCaneApp()
            }
        }
    }
}
