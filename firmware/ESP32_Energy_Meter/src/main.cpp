#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <PubSubClient.h>
#include <PZEM004Tv30.h>
#include "secrets.h"

// UART2 pins are example defaults; verify compatibility with your ESP32 board.
static constexpr int PZEM_RX_PIN=16, PZEM_TX_PIN=17;
static constexpr uint32_t SAMPLE_INTERVAL_MS=5000;
HardwareSerial pzemSerial(2);
PZEM004Tv30 pzem(pzemSerial,PZEM_RX_PIN,PZEM_TX_PIN);
WiFiClientSecure tlsClient;
PubSubClient mqtt(tlsClient);
uint32_t lastSample=0,lastWifiAttempt=0,lastMqttAttempt=0;

void connectWiFi(){if(WiFi.status()==WL_CONNECTED||millis()-lastWifiAttempt<10000)return;lastWifiAttempt=millis();WiFi.mode(WIFI_STA);WiFi.begin(WIFI_SSID,WIFI_PASSWORD);}
void connectMqtt(){if(WiFi.status()!=WL_CONNECTED||mqtt.connected()||millis()-lastMqttAttempt<5000)return;lastMqttAttempt=millis();String clientId=String("energy-meter-")+DEVICE_ID+"-"+String((uint32_t)ESP.getEfuseMac(),HEX);if(mqtt.connect(clientId.c_str(),MQTT_USERNAME,MQTT_PASSWORD))Serial.println("Connected securely to EMQX Cloud.");else Serial.printf("MQTT connection failed, state=%d\n",mqtt.state());}
void setup(){Serial.begin(115200);pzemSerial.begin(9600,SERIAL_8N1,PZEM_RX_PIN,PZEM_TX_PIN);tlsClient.setCACert(EMQX_CA_CERT);mqtt.setServer(EMQX_HOST,EMQX_TLS_PORT);mqtt.setBufferSize(512);configTime(0,0,"pool.ntp.org","time.nist.gov");connectWiFi();}
void loop(){connectWiFi();if(WiFi.status()!=WL_CONNECTED){delay(50);return;}if(!mqtt.connected())connectMqtt();mqtt.loop();if(millis()-lastSample<SAMPLE_INTERVAL_MS)return;lastSample=millis();if(!mqtt.connected()){Serial.println("Waiting for MQTT connection.");return;}float v=pzem.voltage(),a=pzem.current(),w=pzem.power(),e=pzem.energy(),hz=pzem.frequency(),pf=pzem.pf();if(isnan(v)||isnan(a)||isnan(w)||isnan(e)||isnan(hz)||isnan(pf)){Serial.println("Invalid PZEM reading; skipped.");return;}time_t epoch=time(nullptr);if(epoch<1700000000){Serial.println("Waiting for NTP time synchronization.");return;}String payload="{\"device_id\":\""+String(DEVICE_ID)+"\",\"voltage\":"+String(v,1)+",\"current\":"+String(a,3)+",\"power\":"+String(w,1)+",\"energy\":"+String(e,3)+",\"frequency\":"+String(hz,1)+",\"powerFactor\":"+String(pf,2)+",\"timestamp\":"+String((uint64_t)time(nullptr)*1000ULL)+"}";bool ok=mqtt.publish(MQTT_TOPIC,payload.c_str(),false);Serial.println(ok?"Telemetry published to EMQX.":"MQTT publish failed.");Serial.println(payload);}
