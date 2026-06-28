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

private val Context.dataStore by preferencesDataStore(name = "smart_cane_preferences")

class AppPreferences(private val context: Context) {
    private val clientIdKey = stringPreferencesKey("client_id")
    private val clientNameKey = stringPreferencesKey("client_name")
    private val holderNameKey = stringPreferencesKey("holder_name")
    private val holderPhoneKey = stringPreferencesKey("holder_phone")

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
}
