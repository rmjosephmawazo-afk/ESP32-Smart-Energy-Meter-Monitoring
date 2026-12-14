#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <math.h>
#include <PZEM004Tv30.h>
#include "secrets.h"
#include "worker_ca_bundle.h"

// ESP32 DevKit V1: PZEM UART2
static constexpr int PZEM_RX_PIN = 16; // ESP32 RX2 <- PZEM TX
static constexpr int PZEM_TX_PIN = 17; // ESP32 TX2 -> PZEM RX

// Four independent single-channel relay modules.
static constexpr uint8_t RELAY_COUNT = 4;
static constexpr uint8_t RELAY_PINS[RELAY_COUNT] = {25, 26, 27, 32};
// Many relay boards are active LOW. Verify your exact module with the load
// disconnected, then change this to false if your board is active HIGH.
static constexpr bool RELAY_ACTIVE_LOW = true;

static constexpr uint32_t SAMPLE_INTERVAL_MS = 5000;
static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000;
static constexpr uint32_t POLL_INTERVAL_MS = 1500;
static constexpr uint32_t REPORT_INTERVAL_MS = 3000;
static constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;

HardwareSerial pzemSerial(2);
PZEM004Tv30 pzem(pzemSerial, PZEM_RX_PIN, PZEM_TX_PIN);
WiFiClientSecure tlsClient;

uint32_t lastSample = 0;
uint32_t lastHeartbeat = 0;
uint32_t lastPoll = 0;
uint32_t lastReport = 0;
uint32_t lastWifiAttempt = 0;

bool relayOn[RELAY_COUNT] = {false, false, false, false};
String applianceIds[RELAY_COUNT];

String apiUrl(const char *route) {
  String url = String(WORKER_INGEST_URL);
  url.replace("/api/ingest", route);
  return url;
}

void writeRelay(uint8_t channel, bool on) {
  if (channel >= RELAY_COUNT) return;
  relayOn[channel] = on;
  const uint8_t level = RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
  digitalWrite(RELAY_PINS[channel], level);
}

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

bool postJson(const String &url, const String &body, int &statusCode, String *responseBody = nullptr) {
  HTTPClient http;
  http.setTimeout(7000);
  http.setConnectTimeout(5000);
  http.setReuse(false);
  if (!http.begin(tlsClient, url)) {
    Serial.println("HTTPS initialization failed.");
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-ingest-secret", INGEST_SECRET);
  statusCode = http.POST(body);
  if (responseBody && statusCode > 0) *responseBody = http.getString();
  if (statusCode <= 0) {
    Serial.printf("HTTPS transport error: %s\n", http.errorToString(statusCode).c_str());
  }
  http.end();
  return statusCode > 0;
}

void sendHeartbeat() {
  if (lastHeartbeat != 0 && millis() - lastHeartbeat < HEARTBEAT_INTERVAL_MS) return;
  lastHeartbeat = millis();
  int code = 0;
  const String body = String("{\"device_id\":\"") + DEVICE_ID + "\"}";
  if (postJson(apiUrl("/api/heartbeat"), body, code) && code == 200) {
    Serial.println("Device heartbeat accepted.");
  } else {
    Serial.printf("Heartbeat failed: HTTP %d\n", code);
  }
}

void pollApplianceCommands() {
  if (lastPoll != 0 && millis() - lastPoll < POLL_INTERVAL_MS) return;
  lastPoll = millis();

  int code = 0;
  String response;
  const String body = String("{\"device_id\":\"") + DEVICE_ID + "\"}";
  if (!postJson(apiUrl("/api/appliances/poll"), body, code, &response)) return;
  if (code != 200) {
    Serial.printf("Appliance command poll failed: HTTP %d\n", code);
    return;
  }

  DynamicJsonDocument doc(4096);
  const DeserializationError error = deserializeJson(doc, response);
  if (error) {
    Serial.printf("Command JSON error: %s\n", error.c_str());
    return;
  }

  JsonArray commands = doc["commands"].as<JsonArray>();
  for (JsonObject command : commands) {
    const int channel = command["relay_channel"] | 0;
    const char *id = command["id"] | "";
    const char *desired = command["desired_state"] | "OFF";
    if (channel < 1 || channel > RELAY_COUNT || id[0] == '\0') {
      Serial.printf("Ignoring unsupported relay channel: %d\n", channel);
      continue;
    }

    const uint8_t index = static_cast<uint8_t>(channel - 1);
    applianceIds[index] = String(id);
    const bool turnOn = (strcasecmp(desired, "ON") == 0);
    writeRelay(index, turnOn);
    Serial.printf("Relay %u (%s): %s\n", channel, id, turnOn ? "ON" : "OFF");
  }
}

void reportApplianceStates() {
  if (lastReport != 0 && millis() - lastReport < REPORT_INTERVAL_MS) return;
  lastReport = millis();

  DynamicJsonDocument doc(1024);
  doc["device_id"] = DEVICE_ID;
  JsonObject states = doc.createNestedObject("states");
  bool hasAny = false;
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    if (applianceIds[i].length() == 0) continue;
    states[applianceIds[i]] = relayOn[i] ? "ON" : "OFF";
    hasAny = true;
  }
  if (!hasAny) return;

  String body;
  serializeJson(doc, body);
  int code = 0;
  if (postJson(apiUrl("/api/appliances/report"), body, code) && code == 200) {
    Serial.println("Appliance relay states reported.");
  } else {
    Serial.printf("Appliance state report failed: HTTP %d\n", code);
  }
}

void uploadTelemetry() {
  const float voltage = pzem.voltage();
  const float current = pzem.current();
  const float power = pzem.power();
  const float energy = pzem.energy();
  const float frequency = pzem.frequency();
  const float powerFactor = pzem.pf();

  if (!isfinite(voltage) || !isfinite(current) || !isfinite(power) ||
      !isfinite(energy) || !isfinite(frequency) || !isfinite(powerFactor)) {
    Serial.println("Invalid PZEM reading. Check meter communication.");
    return;
  }

  const time_t epoch = time(nullptr);
  if (epoch < 1700000000) {
    Serial.println("Clock is not synchronized; skipping telemetry upload.");
    return;
  }

  DynamicJsonDocument doc(512);
  doc["device_id"] = DEVICE_ID;
  doc["voltage"] = voltage;
  doc["current"] = current;
  doc["power"] = power;
  doc["energy"] = energy;
  doc["frequency"] = frequency;
  doc["powerFactor"] = powerFactor;
  doc["timestamp"] = static_cast<uint64_t>(epoch) * 1000ULL;

  String payload;
  serializeJson(doc, payload);
  int code = 0;
  String response;
  if (postJson(String(WORKER_INGEST_URL), payload, code, &response) && code == 201) {
    Serial.println("Telemetry accepted by Cloudflare Worker.");
  } else {
    Serial.printf("Telemetry upload failed: HTTP %d\n", code);
    if (response.length()) Serial.println(response);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  // Configure relay outputs and force all channels OFF before networking.
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    digitalWrite(RELAY_PINS[i], RELAY_ACTIVE_LOW ? HIGH : LOW);
    pinMode(RELAY_PINS[i], OUTPUT);
    writeRelay(i, false);
  }

  pzemSerial.begin(9600, SERIAL_8N1, PZEM_RX_PIN, PZEM_TX_PIN);

  // Keep TLS certificate verification enabled.
  tlsClient.setCACert(WORKER_CA_BUNDLE);
  tlsClient.setHandshakeTimeout(15);
  tlsClient.setTimeout(15000);

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  connectWiFi();
  Serial.println("WattWatch: four-relay firmware started. All relays are OFF.");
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
  pollApplianceCommands();
  reportApplianceStates();

  if (millis() - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = millis();
    uploadTelemetry();
  }
}
