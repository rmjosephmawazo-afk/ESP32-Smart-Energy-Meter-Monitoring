#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <PubSubClient.h>
#include <PZEM004Tv30.h>
#include "secrets.h"

// Example UART2 pins. Confirm the pinout for your exact ESP32 board.
static constexpr int PZEM_RX_PIN = 16;
static constexpr int PZEM_TX_PIN = 17;
static constexpr uint32_t SAMPLE_INTERVAL_MS = 5000;

HardwareSerial pzemSerial(2);
PZEM004Tv30 pzem(pzemSerial, PZEM_RX_PIN, PZEM_TX_PIN);
WiFiClientSecure tlsClient;
PubSubClient mqtt(tlsClient);

uint32_t lastSample = 0;
uint32_t lastWifiAttempt = 0;
uint32_t lastMqttAttempt = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (lastWifiAttempt != 0 && millis() - lastWifiAttempt < 10000) return;

  lastWifiAttempt = millis();
  Serial.println("Connecting to Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (lastMqttAttempt != 0 && millis() - lastMqttAttempt < 5000) return;

  lastMqttAttempt = millis();
  String clientId = String("energy-meter-") + DEVICE_ID + "-" +
                    String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("Connecting to EMQX...");
  if (mqtt.connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD)) {
    Serial.println(" connected.");
  } else {
    Serial.printf(" failed, MQTT state=%d\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pzemSerial.begin(9600, SERIAL_8N1, PZEM_RX_PIN, PZEM_TX_PIN);

  // Verify the broker certificate. Do not replace this with setInsecure().
  tlsClient.setCACert(EMQX_CA_CERT);
  mqtt.setServer(EMQX_HOST, EMQX_TLS_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(10);

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  connectWiFi();
}

void loop() {
  connectWiFi();

  if (WiFi.status() != WL_CONNECTED) {
    delay(50);
    return;
  }

  // TLS certificate validation requires the ESP32 clock to be synchronized first.
  const time_t currentTime = time(nullptr);
  if (currentTime < 1700000000) {
    Serial.println("Waiting for NTP time synchronization before secure MQTT.");
    delay(250);
    return;
  }

  if (!mqtt.connected()) connectMqtt();
  mqtt.loop();

  if (millis() - lastSample < SAMPLE_INTERVAL_MS) return;
  lastSample = millis();

  if (!mqtt.connected()) {
    Serial.println("Waiting for MQTT connection.");
    return;
  }

  const float voltage = pzem.voltage();
  const float current = pzem.current();
  const float power = pzem.power();
  const float energy = pzem.energy();
  const float frequency = pzem.frequency();
  const float powerFactor = pzem.pf();

  if (isnan(voltage) || isnan(current) || isnan(power) ||
      isnan(energy) || isnan(frequency) || isnan(powerFactor)) {
    Serial.println("Invalid PZEM reading. Check the sensor communication.");
    return;
  }

  const time_t epoch = time(nullptr);
  if (epoch < 1700000000) {
    Serial.println("Waiting for NTP time synchronization.");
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

  const bool published = mqtt.publish(MQTT_TOPIC, payload.c_str(), false);
  Serial.println(published ? "Telemetry published to EMQX." : "MQTT publish failed.");
  Serial.println(payload);
}
