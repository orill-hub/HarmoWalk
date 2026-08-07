package com.example.smartcane.data.model

data class Device(
    val deviceId: String,
    val deviceName: String,
    val status: String,
    val lastAlarmType: String?,
    val lastSeenAt: String?,
    val gps: GpsInfo = GpsInfo(),
    val familyCount: Int = 0,
    val maxFamilyCount: Int = 3,
    val holderName: String? = null,
    val holderPhone: String? = null
)

data class GpsInfo(
    val available: Boolean = false,
    val lat: Double? = null,
    val lng: Double? = null,
    val time: String? = null,
    val address: String? = null,
    val isMock: Boolean = false
)

data class AlarmEvent(
    val alarmId: String,
    val deviceId: String,
    val deviceName: String,
    val alarmType: String,
    val alarmName: String,
    val level: String,
    val status: String,
    val createdAt: String,
    val location: GpsInfo? = null
)

data class EmergencyContact(
    val name: String,
    val phone: String
)

fun isOfficialAlarmType(type: String): Boolean = normalizeAlarmType(type) in setOf("SOS", "IMPACT")

fun normalizeAlarmType(type: String): String = when (type.uppercase()) {
    "HIGH" -> "IMPACT" // 兼容旧固件/旧后端字段，正式协议使用 IMPACT
    else -> type.uppercase()
}

fun alarmNameOf(type: String): String = when (normalizeAlarmType(type)) {
    "SOS" -> "SOS 求救"
    "IMPACT" -> "跌倒/撞击报警"
    else -> "未知报警"
}

fun alarmLevelOf(type: String): String = when (normalizeAlarmType(type)) {
    "SOS", "IMPACT" -> "critical"
    else -> "info"
}

fun alarmDescriptionOf(type: String): String = when (normalizeAlarmType(type)) {
    "SOS" -> "使用者主动长按 SOS。请立即拨打持有者电话，并查看当前位置。"
    "IMPACT" -> "盲杖检测到跌倒或撞击风险。请立即确认持有者状态。"
    else -> "设备上报了未知类型事件，请检查设备端协议。"
}
