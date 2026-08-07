package com.example.smartcane.data.local

import android.content.Context
import android.os.Build
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.map
import java.util.UUID
import com.example.smartcane.data.model.EmergencyContact

private val Context.dataStore by preferencesDataStore(name = "smart_cane_preferences")

data class MqttConfig(
    val host: String,
    val port: Int,
    val topic: String
)

data class DevConfig(
    val useMockData: Boolean,
    val apiBaseUrl: String,
    val wsBaseUrl: String
)

class AppPreferences(private val context: Context) {
    private val clientIdKey = stringPreferencesKey("client_id")
    private val clientNameKey = stringPreferencesKey("client_name")
    private val holderNameKey = stringPreferencesKey("holder_name")
    private val holderPhoneKey = stringPreferencesKey("holder_phone")
    private val contact1NameKey = stringPreferencesKey("contact_1_name")
    private val contact1PhoneKey = stringPreferencesKey("contact_1_phone")
    private val contact2NameKey = stringPreferencesKey("contact_2_name")
    private val contact2PhoneKey = stringPreferencesKey("contact_2_phone")
    private val contact3NameKey = stringPreferencesKey("contact_3_name")
    private val contact3PhoneKey = stringPreferencesKey("contact_3_phone")
    private val mqttHostKey = stringPreferencesKey("mqtt_host")
    private val mqttPortKey = stringPreferencesKey("mqtt_port")
    private val mqttTopicKey = stringPreferencesKey("mqtt_topic")
    private val devUseMockKey = stringPreferencesKey("dev_use_mock")
    private val devApiBaseUrlKey = stringPreferencesKey("dev_api_base_url")
    private val devWsBaseUrlKey = stringPreferencesKey("dev_ws_base_url")

    val clientIdFlow: Flow<String?> = context.dataStore.data.map { it[clientIdKey] }

    suspend fun getOrCreateClientId(): String {
        val existing = clientIdFlow.first()
        if (!existing.isNullOrBlank()) return existing
        val generated = "android-${UUID.randomUUID()}"
        context.dataStore.edit { it[clientIdKey] = generated }
        return generated
    }

    suspend fun getClientName(): String {
        val stored = context.dataStore.data.map { it[clientNameKey] }.first()
        return stored ?: "${Build.MANUFACTURER} ${Build.MODEL}".trim()
    }

    suspend fun setClientName(name: String) {
        context.dataStore.edit { it[clientNameKey] = name }
    }

    suspend fun getHolderName(): String {
        return context.dataStore.data.map { it[holderNameKey] }.first().orEmpty()
    }

    suspend fun setHolderName(name: String) {
        context.dataStore.edit { it[holderNameKey] = name }
    }

    suspend fun getHolderPhone(): String {
        return context.dataStore.data.map { it[holderPhoneKey] }.first().orEmpty()
    }

    suspend fun setHolderPhone(phone: String) {
        context.dataStore.edit { it[holderPhoneKey] = phone }
    }

    suspend fun getEmergencyContacts(): List<EmergencyContact> {
        val prefs = context.dataStore.data.first()
        return listOf(
            EmergencyContact(prefs[contact1NameKey] ?: "演示监护人 1", prefs[contact1PhoneKey] ?: "00000000000"),
            EmergencyContact(prefs[contact2NameKey] ?: "演示监护人 2", prefs[contact2PhoneKey] ?: "00000000000"),
            EmergencyContact(prefs[contact3NameKey] ?: "演示监护人 3", prefs[contact3PhoneKey] ?: "00000000000")
        )
    }

    suspend fun setEmergencyContact(index: Int, name: String, phone: String) {
        context.dataStore.edit { prefs ->
            when (index) {
                0 -> { prefs[contact1NameKey] = name; prefs[contact1PhoneKey] = phone }
                1 -> { prefs[contact2NameKey] = name; prefs[contact2PhoneKey] = phone }
                2 -> { prefs[contact3NameKey] = name; prefs[contact3PhoneKey] = phone }
            }
        }
    }

    suspend fun getMqttConfig(defaultHost: String, defaultPort: Int, defaultTopic: String): MqttConfig {
        val prefs = context.dataStore.data.first()
        return MqttConfig(
            host = prefs[mqttHostKey]?.takeIf { it.isNotBlank() } ?: defaultHost,
            port = prefs[mqttPortKey]?.toIntOrNull()?.takeIf { it in 1..65535 } ?: defaultPort,
            topic = prefs[mqttTopicKey]?.takeIf { it.isNotBlank() } ?: defaultTopic
        )
    }

    suspend fun setMqttConfig(config: MqttConfig) {
        context.dataStore.edit { prefs ->
            prefs[mqttHostKey] = config.host
            prefs[mqttPortKey] = config.port.toString()
            prefs[mqttTopicKey] = config.topic
        }
    }

    suspend fun getDevConfig(
        defaultUseMock: Boolean,
        defaultApiBaseUrl: String,
        defaultWsBaseUrl: String
    ): DevConfig {
        val prefs = context.dataStore.data.first()
        return DevConfig(
            useMockData = prefs[devUseMockKey]?.toBooleanStrictOrNull() ?: defaultUseMock,
            apiBaseUrl = prefs[devApiBaseUrlKey]?.takeIf { it.isNotBlank() } ?: defaultApiBaseUrl,
            wsBaseUrl = prefs[devWsBaseUrlKey]?.takeIf { it.isNotBlank() } ?: defaultWsBaseUrl
        )
    }

    suspend fun setDevConfig(config: DevConfig) {
        context.dataStore.edit { prefs ->
            prefs[devUseMockKey] = config.useMockData.toString()
            prefs[devApiBaseUrlKey] = config.apiBaseUrl
            prefs[devWsBaseUrlKey] = config.wsBaseUrl
        }
    }
}
