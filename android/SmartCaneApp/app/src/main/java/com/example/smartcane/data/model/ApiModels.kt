package com.example.smartcane.data.model

data class RegisterAppRequest(
    val clientId: String,
    val clientName: String,
    val phoneModel: String
)

data class RegisterAppResponse(
    val success: Boolean,
    val clientId: String? = null,
    val message: String? = null
)

data class BindDeviceRequest(
    val clientId: String,
    val deviceId: String,
    val bindSecret: String,
    val nickname: String?,
    val holderName: String? = null,
    val holderPhone: String? = null
)

data class BindDeviceResponse(
    val success: Boolean,
    val device: Device? = null,
    val code: String? = null,
    val message: String? = null
)

data class DeviceListResponse(
    val success: Boolean,
    val devices: List<Device> = emptyList(),
    val message: String? = null
)

data class DeviceDetailResponse(
    val success: Boolean,
    val device: Device? = null,
    val message: String? = null
)

data class LatestLocationResponse(
    val success: Boolean,
    val available: Boolean,
    val message: String? = null,
    val location: GpsInfo? = null
)

data class AlarmListResponse(
    val success: Boolean,
    val alarms: List<AlarmEvent> = emptyList(),
    val message: String? = null
)

data class AckAlarmRequest(
    val clientId: String
)

data class AckAlarmResponse(
    val success: Boolean,
    val status: String? = null,
    val message: String? = null
)

data class AlarmWebSocketMessage(
    val type: String,
    val alarm: AlarmEvent? = null
)
