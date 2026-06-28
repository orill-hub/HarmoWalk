package com.example.smartcane.data.repository

import com.example.smartcane.data.api.SmartCaneApi
import com.example.smartcane.data.model.AckAlarmRequest
import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.BindDeviceRequest
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.EmergencyContact
import com.example.smartcane.data.model.RegisterAppRequest
import com.example.smartcane.data.model.isOfficialAlarmType

class RemoteSmartCaneRepository(
    private val api: SmartCaneApi
) : SmartCaneRepository {
    override suspend fun registerApp(clientId: String, clientName: String, phoneModel: String): Result<Unit> = runCatching {
        val response = api.registerApp(RegisterAppRequest(clientId, clientName, phoneModel))
        if (!response.success) error(response.message ?: "App 注册失败")
    }

    override suspend fun bindDevice(
        clientId: String,
        deviceId: String,
        bindSecret: String,
        nickname: String?,
        holderName: String?,
        holderPhone: String?
    ): Result<Device> = runCatching {
        val response = api.bindDevice(BindDeviceRequest(clientId, deviceId, bindSecret, nickname, holderName, holderPhone))
        if (!response.success || response.device == null) error(response.message ?: "设备绑定失败")
        response.device
    }

    override suspend fun getDevices(clientId: String): Result<List<Device>> = runCatching {
        val response = api.getDevices(clientId)
        if (!response.success) error(response.message ?: "获取设备列表失败")
        response.devices
    }

    override suspend fun getDevice(clientId: String, deviceId: String): Result<Device> = runCatching {
        val response = api.getDeviceDetail(deviceId, clientId)
        if (!response.success || response.device == null) error(response.message ?: "获取设备详情失败")
        response.device
    }

    override suspend fun getAlarms(clientId: String, deviceId: String): Result<List<AlarmEvent>> = runCatching {
        val response = api.getAlarms(deviceId, clientId)
        if (!response.success) error(response.message ?: "获取报警记录失败")
        response.alarms.filter { isOfficialAlarmType(it.alarmType) }
    }

    override suspend fun ackAlarm(clientId: String, alarmId: String): Result<Unit> = runCatching {
        val response = api.ackAlarm(alarmId, AckAlarmRequest(clientId))
        if (!response.success) error(response.message ?: "确认报警失败")
    }

    override suspend fun createMockAlarm(deviceId: String, alarmType: String): AlarmEvent {
        error("真实接口模式不支持本地模拟报警")
    }

    override fun getEmergencyContacts(): List<EmergencyContact> {
        return listOf(
            EmergencyContact("监护人 1", "13800000000"),
            EmergencyContact("监护人 2", "13900000000"),
            EmergencyContact("监护人 3", "13700000000")
        )
    }
}
