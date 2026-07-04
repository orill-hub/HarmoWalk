package com.example.smartcane.data.repository

import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.EmergencyContact
import com.example.smartcane.data.model.GpsInfo
import com.example.smartcane.data.model.alarmLevelOf
import com.example.smartcane.data.model.alarmNameOf
import com.example.smartcane.data.model.isOfficialAlarmType
import com.example.smartcane.data.model.normalizeAlarmType
import java.time.ZoneId
import java.time.ZonedDateTime
import java.time.format.DateTimeFormatter
import java.util.UUID
import kotlin.random.Random

class MockSmartCaneRepository : SmartCaneRepository {
    private val demoDeviceId = "CANE-DEMO-000001"
    private val demoSecret = "8F3K-29QP"
    private var locationLat = 23.12910
    private var locationLng = 113.26440

    private val devices = mutableListOf(
        Device(
            deviceId = demoDeviceId,
            deviceName = "智能盲杖演示机",
            status = "online",
            lastAlarmType = null,
            lastSeenAt = now(),
            gps = currentGps(isMock = true),
            familyCount = 3,
            maxFamilyCount = 3,
            holderName = "爷爷",
            holderPhone = "13600000000"
        )
    )

    private val alarms = mutableListOf(
        AlarmEvent(
            alarmId = "ALARM-DEMO-000001",
            deviceId = demoDeviceId,
            deviceName = "智能盲杖演示机",
            alarmType = "SOS",
            alarmName = "SOS 求救",
            level = "critical",
            status = "new",
            createdAt = now(),
            location = currentGps(isMock = true)
        ),
        AlarmEvent(
            alarmId = "ALARM-DEMO-000002",
            deviceId = demoDeviceId,
            deviceName = "智能盲杖演示机",
            alarmType = "IMPACT",
            alarmName = "跌倒/撞击报警",
            level = "critical",
            status = "acknowledged",
            createdAt = now(),
            location = currentGps(isMock = true)
        )
    )

    private val contacts = listOf(
        EmergencyContact("监护人 1", "13800000000"),
        EmergencyContact("监护人 2", "13900000000"),
        EmergencyContact("监护人 3", "13700000000")
    )

    override suspend fun registerApp(clientId: String, clientName: String, phoneModel: String): Result<Unit> {
        return Result.success(Unit)
    }

    override suspend fun bindDevice(
        clientId: String,
        deviceId: String,
        bindSecret: String,
        nickname: String?,
        holderName: String?,
        holderPhone: String?
    ): Result<Device> {
        if (deviceId != demoDeviceId) {
            return Result.failure(IllegalArgumentException("设备不存在，请检查 deviceId"))
        }
        if (bindSecret != demoSecret) {
            return Result.failure(IllegalArgumentException("绑定密钥错误"))
        }
        val current = devices.first { it.deviceId == demoDeviceId }
        val updated = current.copy(
            deviceName = nickname?.takeIf { it.isNotBlank() } ?: current.deviceName,
            familyCount = current.familyCount.coerceAtMost(current.maxFamilyCount), // UI 会根据本地监护人配置即时覆盖显示数量
            lastSeenAt = now(),
            gps = currentGps(isMock = true),
            holderName = holderName?.takeIf { it.isNotBlank() } ?: current.holderName,
            holderPhone = holderPhone?.takeIf { it.isNotBlank() } ?: current.holderPhone
        )
        devices[devices.indexOfFirst { it.deviceId == demoDeviceId }] = updated
        return Result.success(updated)
    }

    override suspend fun getDevices(clientId: String): Result<List<Device>> {
        refreshLiveStatus()
        return Result.success(devices.toList())
    }

    override suspend fun getDevice(clientId: String, deviceId: String): Result<Device> {
        refreshLiveStatus()
        return devices.firstOrNull { it.deviceId == deviceId }?.let { Result.success(it) }
            ?: Result.failure(IllegalArgumentException("设备不存在"))
    }

    override suspend fun getAlarms(clientId: String, deviceId: String): Result<List<AlarmEvent>> {
        return Result.success(
            alarms
                .filter { it.deviceId == deviceId && isOfficialAlarmType(it.alarmType) }
                .sortedByDescending { it.createdAt }
        )
    }

    override suspend fun ackAlarm(clientId: String, alarmId: String): Result<Unit> {
        val index = alarms.indexOfFirst { it.alarmId == alarmId }
        if (index < 0) return Result.failure(IllegalArgumentException("报警不存在"))
        alarms[index] = alarms[index].copy(status = "acknowledged")
        return Result.success(Unit)
    }

    override suspend fun createMockAlarm(deviceId: String, alarmType: String): AlarmEvent {
        refreshLiveStatus()
        val normalizedType = normalizeAlarmType(alarmType)
        if (!isOfficialAlarmType(normalizedType)) {
            error("当前正式报警类型只支持 SOS 和 IMPACT")
        }
        val device = devices.firstOrNull { it.deviceId == deviceId } ?: devices.first()
        val alarm = AlarmEvent(
            alarmId = "ALARM-${UUID.randomUUID().toString().take(8).uppercase()}",
            deviceId = device.deviceId,
            deviceName = device.deviceName,
            alarmType = normalizedType,
            alarmName = alarmNameOf(normalizedType),
            level = alarmLevelOf(normalizedType),
            status = "new",
            createdAt = now(),
            location = device.gps
        )
        alarms.add(alarm)
        val index = devices.indexOfFirst { it.deviceId == deviceId }
        if (index >= 0) {
            devices[index] = devices[index].copy(lastAlarmType = alarmType, lastSeenAt = alarm.createdAt, gps = device.gps)
        }
        return alarm
    }

    override fun getEmergencyContacts(): List<EmergencyContact> = contacts

    private fun refreshLiveStatus() {
        locationLat += Random.nextDouble(-0.00004, 0.00004)
        locationLng += Random.nextDouble(-0.00004, 0.00004)
        val index = devices.indexOfFirst { it.deviceId == demoDeviceId }
        if (index >= 0) {
            devices[index] = devices[index].copy(
                status = "online",
                lastSeenAt = now(),
                gps = currentGps(isMock = true)
            )
        }
    }

    private fun currentGps(isMock: Boolean): GpsInfo = GpsInfo(
        available = true,
        lat = locationLat,
        lng = locationLng,
        time = now(),
        address = "广东省广州市越秀区中山五路附近（演示地址）",
        isMock = isMock
    )

    private fun now(): String = ZonedDateTime.now(ZoneId.of("Asia/Shanghai")).format(DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss"))
}
