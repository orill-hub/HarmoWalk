package com.example.smartcane.data.repository

import com.example.smartcane.data.model.AlarmEvent
import com.example.smartcane.data.model.Device
import com.example.smartcane.data.model.EmergencyContact

interface SmartCaneRepository {
    suspend fun registerApp(clientId: String, clientName: String, phoneModel: String): Result<Unit>
    suspend fun bindDevice(
        clientId: String,
        deviceId: String,
        bindSecret: String,
        nickname: String?,
        holderName: String?,
        holderPhone: String?
    ): Result<Device>
    suspend fun getDevices(clientId: String): Result<List<Device>>
    suspend fun getDevice(clientId: String, deviceId: String): Result<Device>
    suspend fun getAlarms(clientId: String, deviceId: String): Result<List<AlarmEvent>>
    suspend fun ackAlarm(clientId: String, alarmId: String): Result<Unit>
    suspend fun createMockAlarm(deviceId: String, alarmType: String): AlarmEvent
    fun getEmergencyContacts(): List<EmergencyContact>
}
