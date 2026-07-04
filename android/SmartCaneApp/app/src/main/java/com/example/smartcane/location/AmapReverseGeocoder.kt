package com.example.smartcane.location

import okhttp3.HttpUrl.Companion.toHttpUrl
import okhttp3.OkHttpClient
import okhttp3.Request
import org.json.JSONObject

class AmapReverseGeocoder(
    private val apiKey: String,
    private val client: OkHttpClient = OkHttpClient()
) {
    fun isConfigured(): Boolean = apiKey.isNotBlank() && apiKey != "YOUR_AMAP_WEB_SERVICE_KEY"

    fun resolveAddress(wgsLat: Double, wgsLng: Double): Result<String> {
        if (!isConfigured()) return Result.failure(IllegalStateException("高德 Web 服务 Key 未配置"))
        return runCatching {
            val gcj = CoordinateUtils.wgs84ToGcj02(wgsLat, wgsLng)
            val url = "https://restapi.amap.com/v3/geocode/regeo".toHttpUrl().newBuilder()
                .addQueryParameter("key", apiKey)
                .addQueryParameter("location", "${gcj.lng},${gcj.lat}")
                .addQueryParameter("extensions", "base")
                .addQueryParameter("radius", "1000")
                .build()
            val response = client.newCall(Request.Builder().url(url).build()).execute()
            val body = response.body?.string().orEmpty()
            val json = JSONObject(body)
            if (json.optString("status") != "1") {
                error(json.optString("info", "高德逆地理编码失败"))
            }
            val formatted = json.optJSONObject("regeocode")?.optString("formatted_address").orEmpty()
            formatted.ifBlank { error("未获取到具体地址") }
        }
    }
}
