#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <PZEM004Tv30.h>
#include <Firebase_ESP_Client.h>
#include "secrets.h"
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// Example UART2 pins only; confirm your exact ESP32 board and PZEM interface.
static constexpr int PZEM_RX_PIN=16, PZEM_TX_PIN=17;
static constexpr uint32_t SAMPLE_MS=5000;
HardwareSerial pzemSerial(2);
PZEM004Tv30 pzem(pzemSerial,PZEM_RX_PIN,PZEM_TX_PIN);
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
uint32_t lastSample=0,lastWiFi=0;

void connectWiFi(){
 if(WiFi.status()==WL_CONNECTED || millis()-lastWiFi<10000)return;
 lastWiFi=millis();WiFi.mode(WIFI_STA);WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
}
void setupFirebase(){
 config.api_key=FIREBASE_API_KEY;config.database_url=FIREBASE_DATABASE_URL;
 auth.user.email=DEVICE_EMAIL;auth.user.password=DEVICE_PASSWORD;
 config.token_status_callback=tokenStatusCallback;
 Firebase.reconnectNetwork(true);fbdo.setBSSLBufferSize(4096,1024);
 Firebase.begin(&config,&auth);
}
void upload(float v,float a,float w,float kwh,float hz,float pf){
 if(!Firebase.ready()||WiFi.status()!=WL_CONNECTED)return;
 FirebaseJson j;
 uint64_t stamp=static_cast<uint64_t>(time(nullptr))*1000ULL;
 j.set("voltage",v);j.set("current",a);j.set("power",w);j.set("energy",kwh);
 j.set("frequency",hz);j.set("powerFactor",pf);j.set("timestamp",static_cast<double>(stamp));j.set("deviceStatus","online");
 String path=String("/devices/")+DEVICE_ID;
 if(!Firebase.RTDB.setJSON(&fbdo,path+"/live",&j))Serial.println(fbdo.errorReason());
 if(!Firebase.RTDB.pushJSON(&fbdo,path+"/history",&j))Serial.println(fbdo.errorReason());
}
void setup(){
 Serial.begin(115200);pzemSerial.begin(9600,SERIAL_8N1,PZEM_RX_PIN,PZEM_TX_PIN);
 connectWiFi();configTime(0,0,"pool.ntp.org","time.nist.gov");setupFirebase();
 Serial.println("WattWatch ESP32 meter booted");
}
void loop(){
 connectWiFi();if(millis()-lastSample<SAMPLE_MS){delay(20);return;}lastSample=millis();
 if(WiFi.status()!=WL_CONNECTED){Serial.println("Wi-Fi offline");return;}
 float v=pzem.voltage(),a=pzem.current(),w=pzem.power(),e=pzem.energy(),hz=pzem.frequency(),pf=pzem.pf();
 if(isnan(v)||isnan(a)||isnan(w)||isnan(e)||isnan(hz)||isnan(pf)){Serial.println("Invalid PZEM reading; no upload.");return;}
 Serial.printf("V %.1f | A %.3f | W %.1f | kWh %.3f | Hz %.1f | PF %.2f\n",v,a,w,e,hz,pf);
 upload(v,a,w,e,hz,pf);
}