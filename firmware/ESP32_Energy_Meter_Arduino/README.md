# Arduino IDE firmware setup

This folder contains an Arduino IDE sketch version of the ESP32 energy meter firmware.

## Files
- `ESP32_Energy_Meter_Arduino.ino`: ESP32 firmware.
- `secrets.example.h`: safe template only. It contains no real Wi-Fi or MQTT password.

## 1. Install Arduino IDE libraries
In Arduino IDE, open **Sketch → Include Library → Manage Libraries** and install:
- **PubSubClient** by Nick O'Leary
- **PZEM-004T-v30** (the library that provides `PZEM004Tv30.h`, commonly listed as PZEM004Tv30 by Jakub Mandula)

Also install/select the ESP32 board package using Boards Manager.

## 2. Create the local secrets file
1. Download this entire `ESP32_Energy_Meter_Arduino` folder, or download the two files into a folder named `ESP32_Energy_Meter_Arduino`.
2. In that folder, make a copy of `secrets.example.h`.
3. Rename the copy to `secrets.h`.
4. Open `secrets.h` and enter your own Wi-Fi password, MQTT password, and complete EMQX CA certificate.
5. Do not upload `secrets.h` to GitHub. The repository `.gitignore` excludes files named `secrets.h`.

## 3. Open the sketch
Open `ESP32_Energy_Meter_Arduino.ino` in Arduino IDE. The sketch and `secrets.h` must remain in the same folder. Select your ESP32 board and its serial port.

## 4. Configure EMQX
- Host: `u1021d11.ala.eu-central-1.emqxsl.com`
- MQTT over TLS port: `8883`
- MQTT username: `esp32-device`
- Topic: `smartmeter/energy/telemetry`

Use the password belonging to the `esp32-device` account. The CA certificate must be downloaded from this same EMQX deployment. TLS certificate validation remains enabled; do not use `setInsecure()`.

## 5. Check serial output
Open Serial Monitor at **115200 baud**. The sketch waits for NTP time synchronization before opening MQTT/TLS, then prints Wi-Fi connection, EMQX connection, and telemetry publish status. Actual measurements will only appear after a correctly configured PZEM sensor is communicating.

## Hardware notes
The example uses ESP32 UART2 RX GPIO16 and TX GPIO17. Confirm your exact board pinout and PZEM model before wiring. This sketch is for the low-voltage UART interface; mains wiring and meter installation must be performed by a qualified electrician using suitable enclosed, rated equipment. Never connect mains voltage to ESP32 pins.
