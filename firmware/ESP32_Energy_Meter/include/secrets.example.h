#pragma once
// Copy to secrets.h locally. Never commit secrets.h.
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// EMQX Cloud deployment host (your previously supplied endpoint).
#define EMQX_HOST "f42fe1e0.ala.dedicated.aws.emqxcloud.com"
#define EMQX_TLS_PORT 8883
#define MQTT_USERNAME "YOUR_EMQX_MQTT_USERNAME"
#define MQTT_PASSWORD "YOUR_EMQX_MQTT_PASSWORD"
#define DEVICE_ID "energy-meter-01"
#define MQTT_TOPIC "smartmeter/energy/telemetry"

// Paste the CA certificate downloaded from your EMQX Cloud deployment.
// Keep the PEM delimiters and line breaks exactly as provided by EMQX.
static const char EMQX_CA_CERT[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
PASTE_THE_EMQX_CA_CERTIFICATE_HERE
-----END CERTIFICATE-----
)PEM";
