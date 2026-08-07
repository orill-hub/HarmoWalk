/*
 * Safe example profile committed to Git.
 * Networking is disabled and every endpoint is intentionally unreachable.
 */
#ifndef __CANE_PROFILE_EXAMPLE_H__
#define __CANE_PROFILE_EXAMPLE_H__

#define CANE_WIFI_ENABLE          0
#define CANE_WIFI_SSID            "NOT_CONFIGURED"
#define CANE_WIFI_PASS            "NOT_CONFIGURED"

#define CANE_MQTT_HOST            "192.0.2.1"
#define CANE_MQTT_PORT            1
#define CANE_MQTT_ALARM_TOPIC     "harmowalk/demo/alarm"
#define CANE_MQTT_CONTROL_TOPIC   "harmowalk/demo/control"
#define CANE_MQTT_STATUS_TOPIC    "harmowalk/demo/status"
#define CANE_MQTT_CLIENT_ID       "HARMOWALK-DEMO-ONLY"
#define CANE_MQTT_USERNAME        ""
#define CANE_MQTT_PASSWORD        ""

#define CANE_NFC_BIND_URI         "https://example.invalid/bind?d=HW-DEMO-ONLY&s=DEMO-NOT-A-SECRET"

#define CANE_DEVICE_ID            "HW-DEMO-ONLY"
#define CANE_HOLDER_NAME          "演示持有者"
#define CANE_FAMILY_NAME          "演示监护人"
#define CANE_FAMILY_PHONE         "00000000000"
#define CANE_HOME_ADDRESS         "演示地址（非真实住址）"

#endif /* __CANE_PROFILE_EXAMPLE_H__ */
