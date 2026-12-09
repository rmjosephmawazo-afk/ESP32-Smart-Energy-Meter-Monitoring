#pragma once
// Make a LOCAL copy named secrets.h in this same sketch folder.
// Never upload secrets.h or real credentials to GitHub.

#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

#define EMQX_HOST "u1021d11.ala.eu-central-1.emqxsl.com"
#define EMQX_TLS_PORT 8883

#define MQTT_USERNAME "esp32-device"
#define MQTT_PASSWORD "YOUR_MQTT_PASSWORD"

#define DEVICE_ID "energy-meter-01"
#define MQTT_TOPIC "smartmeter/energy/telemetry"

// Paste the COMPLETE CA certificate downloaded from this EMQX deployment.
// Keep BEGIN/END CERTIFICATE lines and all original line breaks.
static const char EMQX_CA_CERT[] PROGMEM = R"PEM(
PASTE_COMPLETE_EMQX_CA_CERTIFICATE_HERE
)PEM";
