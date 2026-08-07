import java.util.Properties

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}


val requestedConfigFile = providers.gradleProperty("harmowalk.configFile")
    .orElse("secrets.properties")
    .get()
val localConfigFile = rootProject.file(requestedConfigFile)
val exampleConfigFile = rootProject.file("secrets.properties.example")
val selectedConfigFile = localConfigFile.takeIf { it.isFile } ?: exampleConfigFile

check(selectedConfigFile.isFile) {
    "Missing HarmoWalk configuration example: ${exampleConfigFile.path}"
}

val harmoWalkConfig = Properties().apply {
    selectedConfigFile.inputStream().use(::load)
}

fun configValue(name: String): String =
    harmoWalkConfig.getProperty(name) ?: error("Missing HarmoWalk configuration key: $name")

fun buildConfigString(value: String): String =
    "\"${value.replace("\\", "\\\\").replace("\"", "\\\"")}\""

android {
    namespace = "com.example.smartcane"
    compileSdk = 35

    defaultConfig {
        applicationId = "com.example.smartcane"
        minSdk = 26
        targetSdk = 35
        versionCode = 2
        versionName = "0.12.4-amap-gps"
        buildConfigField("String", "API_BASE_URL", buildConfigString(configValue("API_BASE_URL")))
        buildConfigField("String", "WS_BASE_URL", buildConfigString(configValue("WS_BASE_URL")))
        buildConfigField("boolean", "USE_MOCK_DATA", configValue("USE_MOCK_DATA").toBooleanStrict().toString())
        buildConfigField("String", "MQTT_HOST", buildConfigString(configValue("MQTT_HOST")))
        buildConfigField("int", "MQTT_PORT", configValue("MQTT_PORT").toInt().toString())
        buildConfigField("String", "MQTT_TOPIC", buildConfigString(configValue("MQTT_TOPIC")))
        buildConfigField("String", "MQTT_DEVICE_ALIAS", buildConfigString(configValue("MQTT_DEVICE_ALIAS")))
        buildConfigField("String", "AMAP_WEB_SERVICE_KEY", buildConfigString(configValue("AMAP_WEB_SERVICE_KEY")))
    }

    buildFeatures {
        compose = true
        buildConfig = true
    }

    composeOptions {
        kotlinCompilerExtensionVersion = "1.5.14"
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.activity:activity-compose:1.9.1")
    implementation("androidx.lifecycle:lifecycle-runtime-ktx:2.8.4")
    implementation("androidx.lifecycle:lifecycle-viewmodel-compose:2.8.4")
    implementation("androidx.navigation:navigation-compose:2.7.7")
    implementation("androidx.datastore:datastore-preferences:1.1.1")

    implementation(platform("androidx.compose:compose-bom:2024.06.00"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.ui:ui-graphics")
    implementation("androidx.compose.ui:ui-tooling-preview")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.compose.material:material-icons-extended")
    debugImplementation("androidx.compose.ui:ui-tooling")

    implementation("com.squareup.retrofit2:retrofit:2.11.0")
    implementation("com.squareup.retrofit2:converter-moshi:2.11.0")
    implementation("com.squareup.okhttp3:okhttp:4.12.0")
    implementation("com.squareup.okhttp3:logging-interceptor:4.12.0")
    implementation("com.squareup.moshi:moshi-kotlin:1.15.1")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.8.1")
    implementation("org.eclipse.paho:org.eclipse.paho.client.mqttv3:1.2.5")
}
