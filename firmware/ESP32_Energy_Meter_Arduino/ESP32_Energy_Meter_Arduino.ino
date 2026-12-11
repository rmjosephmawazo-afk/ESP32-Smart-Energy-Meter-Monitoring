#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include <math.h>
#include <PZEM004Tv30.h>
#include "secrets.h"
#include "worker_ca_bundle.h"

// Example UART2 pins. Confirm the pinout for your exact ESP32 board.
static constexpr int PZEM_RX_PIN = 16;
static constexpr int PZEM_TX_PIN = 17;
static constexpr uint32_t SAMPLE_INTERVAL_MS = 5000;
static constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;

HardwareSerial pzemSerial(2);
PZEM004Tv30 pzem(pzemSerial, PZEM_RX_PIN, PZEM_TX_PIN);
WiFiClientSecure tlsClient;

uint32_t lastSample = 0;
uint32_t lastHeartbeat = 0;
uint32_t lastWifiAttempt = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (lastWifiAttempt != 0 && millis() - lastWifiAttempt < WIFI_RETRY_INTERVAL_MS) return;

  lastWifiAttempt = millis();
  Serial.println("Connecting to Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

bool timeIsReady() {
  return time(nullptr) >= 1700000000;
}

void sendHeartbeat() {
  // Send the first heartbeat immediately, then every five seconds.
  if (lastHeartbeat != 0 && millis() - lastHeartbeat < 5000) return;
  lastHeartbeat = millis();
  HTTPClient heartbeat;
  heartbeat.setTimeout(4000);
  heartbeat.setConnectTimeout(3000);
  heartbeat.setReuse(false);
  String heartbeatUrl = String(WORKER_INGEST_URL);
  heartbeatUrl.replace("/api/ingest", "/api/heartbeat");
  if (!heartbeat.begin(tlsClient, heartbeatUrl)) {
    Serial.println("Heartbeat HTTPS initialization failed.");
    return;
  }
  heartbeat.addHeader("Content-Type", "application/json");
  heartbeat.addHeader("x-ingest-secret", INGEST_SECRET);
  String body = String("{\"device_id\":\"") + DEVICE_ID + "\"}";
  const int code = heartbeat.POST(body);
  if (code == 200) Serial.println("Device heartbeat accepted.");
  else Serial.printf("Device heartbeat failed: %d (%s)\n", code, heartbeat.errorToString(code).c_str());
  heartbeat.end();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  pzemSerial.begin(9600, SERIAL_8N1, PZEM_RX_PIN, PZEM_TX_PIN);

  // Keep certificate verification enabled. Add the trusted root CA for
  // workers.dev to WORKER_ROOT_CA in your local secrets.h.
  tlsClient.setCACert(WORKER_CA_BUNDLE);
  tlsClient.setHandshakeTimeout(15);
  tlsClient.setTimeout(15000);

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  connectWiFi();
}

void loop() {
  connectWiFi();
  if (WiFi.status() != WL_CONNECTED) {
    delay(50);
    return;
  }

  if (!timeIsReady()) {
    Serial.println("Waiting for NTP time synchronization before HTTPS.");
    delay(250);
    return;
  }

  sendHeartbeat();

  if (millis() - lastSample < SAMPLE_INTERVAL_MS) return;
  lastSample = millis();

  const float voltage = pzem.voltage();
  const float current = pzem.current();
  const float power = pzem.power();
  const float energy = pzem.energy();
  const float frequency = pzem.frequency();
  const float powerFactor = pzem.pf();

  if (!isfinite(voltage) || !isfinite(current) || !isfinite(power) ||
      !isfinite(energy) || !isfinite(frequency) || !isfinite(powerFactor)) {
    Serial.println("Invalid PZEM reading. Check meter communication and wiring.");
    return;
  }

  const time_t epoch = time(nullptr);
  if (epoch < 1700000000) {
    Serial.println("Clock is not synchronized; skipping upload.");
    return;
  }

  String payload = "{";
  payload += "\"device_id\":\"" + String(DEVICE_ID) + "\",";
  payload += "\"voltage\":" + String(voltage, 1) + ",";
  payload += "\"current\":" + String(current, 3) + ",";
  payload += "\"power\":" + String(power, 1) + ",";
  payload += "\"energy\":" + String(energy, 3) + ",";
  payload += "\"frequency\":" + String(frequency, 1) + ",";
  payload += "\"powerFactor\":" + String(powerFactor, 2) + ",";
  payload += "\"timestamp\":" + String((uint64_t)epoch * 1000ULL);
  payload += "}";

  IPAddress workerIP;
  const char *workerHost = "smart-energy-meter-monitoring.rmjosephmawazo.workers.dev";
  if (WiFi.hostByName(workerHost, workerIP) != 1) {
    Serial.println("Worker DNS lookup failed. HTTPS request not attempted.");
    return;
  }
  Serial.printf("Worker DNS resolved: %s\n", workerIP.toString().c_str());

  HTTPClient https;
  https.setTimeout(15000);
  https.setConnectTimeout(15000);
  https.setReuse(false);
  if (!https.begin(tlsClient, WORKER_INGEST_URL)) {
    Serial.println("Could not start HTTPS connection.");
    return;
  }

  https.addHeader("Content-Type", "application/json");
  https.addHeader("x-ingest-secret", INGEST_SECRET);
  const int httpCode = https.POST(payload);
  String response;
  if (httpCode > 0) {
    response = https.getString();
  } else {
    response = https.errorToString(httpCode);
    char tlsError[160] = {0};
    const int tlsErrorCode = tlsClient.lastError(tlsError, sizeof(tlsError));
    Serial.printf("Transport detail: %s\n", response.c_str());
    Serial.printf("TLS diagnostic code: %d\n", tlsErrorCode);
    if (tlsError[0] != '\0') {
      Serial.printf("TLS diagnostic: %s\n", tlsError);
    } else {
      Serial.println("TLS diagnostic: no certificate/handshake detail reported by the client.");
    }
  }
  https.end();

  if (httpCode == 201) {
    Serial.println("Telemetry accepted by Cloudflare Worker.");
  } else {
    Serial.printf("HTTPS upload failed. HTTP code: %d\n", httpCode);
  }
  Serial.println(response);
}
