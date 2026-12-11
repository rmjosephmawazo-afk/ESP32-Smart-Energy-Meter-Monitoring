#pragma once
// Copy this file to secrets.h in this folder and fill in local values.
// Do not commit secrets.h or share its contents.

#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

#define WORKER_INGEST_URL "https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev/api/ingest"
#define INGEST_SECRET "PASTE_THE_CLOUDFLARE_INGEST_SECRET_HERE"
#define DEVICE_ID "energy-meter-01"

// Paste the trusted root CA certificate that validates the workers.dev
// HTTPS certificate. Keep certificate verification enabled; do not use
// setInsecure(). Obtain the CA chain from a trusted certificate source.
static const char WORKER_ROOT_CA[] PROGMEM = R"PEM(
PASTE_TRUSTED_ROOT_CA_CERTIFICATE_HERE
)PEM";
