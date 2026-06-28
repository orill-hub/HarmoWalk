package com.example.smartcane.data.api

import com.example.smartcane.data.model.AckAlarmRequest
import com.example.smartcane.data.model.AckAlarmResponse
import com.example.smartcane.data.model.AlarmListResponse
import com.example.smartcane.data.model.BindDeviceRequest
import com.example.smartcane.data.model.BindDeviceResponse
import com.example.smartcane.data.model.DeviceDetailResponse
import com.example.smartcane.data.model.DeviceListResponse
import com.example.smartcane.data.model.LatestLocationResponse
import com.example.smartcane.data.model.RegisterAppRequest
import com.example.smartcane.data.model.RegisterAppResponse
import retrofit2.http.Body
import retrofit2.http.GET
import retrofit2.http.POST
import retrofit2.http.Path
import retrofit2.http.Query

interface SmartCaneApi {
    @POST("api/app/register")
    suspend fun registerApp(@Body request: RegisterAppRequest): RegisterAppResponse

    @POST("api/devices/bind")
    suspend fun bindDevice(@Body request: BindDeviceRequest): BindDeviceResponse

    @GET("api/devices")
    suspend fun getDevices(@Query("clientId") clientId: String): DeviceListResponse

    @GET("api/devices/{deviceId}")
    suspend fun getDeviceDetail(
        @Path("deviceId") deviceId: String,
        @Query("clientId") clientId: String
    ): DeviceDetailResponse

    @GET("api/devices/{deviceId}/location/latest")
    suspend fun getLatestLocation(
        @Path("deviceId") deviceId: String,
        @Query("clientId") clientId: String
    ): LatestLocationResponse

    @GET("api/devices/{deviceId}/alarms")
    suspend fun getAlarms(
        @Path("deviceId") deviceId: String,
        @Query("clientId") clientId: String
    ): AlarmListResponse

    @POST("api/alarms/{alarmId}/ack")
    suspend fun ackAlarm(
        @Path("alarmId") alarmId: String,
        @Body request: AckAlarmRequest
    ): AckAlarmResponse
}
