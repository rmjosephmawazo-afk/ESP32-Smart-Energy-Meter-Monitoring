# WattWatch ESP32 firmware (four relay channels)

This firmware connects an ESP32 DevKit V1 and PZEM-004T V3.0 to the existing Cloudflare Worker API. It uploads meter readings, sends a device heartbeat, polls for appliance commands, and reports the relay states.

## Hardware
- ESP32 DevKit V1
- PZEM-004T V3.0
- Four independent single-channel relay modules

## Relay channel assignment
| Dashboard appliance | Relay channel | ESP32 GPIO |
|---|---:|---:|
| Light | 1 | GPIO 25 |
| Fan | 2 | GPIO 26 |
| AC | 3 | GPIO 27 |
| Water pump | 4 | GPIO 32 |

Create four appliances in WattWatch Device Control and assign relay channels 1, 2, 3, and 4 respectively. Use the matching appliance types: light, fan, ac, and pump. The Worker API stores each appliance ID; the ESP32 reads those IDs from the poll response and uses them when reporting actual relay states.

## PZEM UART2 signal connections
- PZEM TX -> ESP32 GPIO 16 (RX2)
- PZEM RX -> ESP32 GPIO 17 (TX2)
- PZEM low-voltage interface power and ground: follow the exact PZEM board documentation.

Do not connect PZEM UART pins to mains voltage. The PZEM measurement side and any household mains installation must be installed in suitable enclosed, correctly rated equipment by a qualified electrician. Never connect mains voltage to ESP32 pins, a breadboard, or exposed relay contacts.

## Arduino IDE libraries
Install using **Sketch -> Include Library -> Manage Libraries**:
- **PZEM-004T-v30** (library providing `PZEM004Tv30.h`)
- **ArduinoJson** by Benoit Blanchon

Install the ESP32 board package using Boards Manager and select your ESP32 DevKit board.

## Configure credentials
1. Copy `secrets.example.h` to `secrets.h` in this same folder.
2. Enter your Wi-Fi name, Wi-Fi password, and the existing Cloudflare `INGEST_SECRET`.
3. Keep `DEVICE_ID` set to `energy-meter-01` unless you have also changed it in WattWatch.
4. Never commit or share `secrets.h`.

## Relay polarity
The sketch defaults to `RELAY_ACTIVE_LOW = true`, which is common but not universal. Relay modules vary. Before connecting any appliance, keep all loads disconnected and verify the relay board's logic and safe OFF state. If your module is active HIGH, change the constant to `false`. Do not guess the polarity.

## Firmware behaviour
- All four outputs are set OFF at startup.
- Telemetry uploads every 5 seconds to `/api/ingest`.
- Device heartbeat is sent every 5 seconds to `/api/heartbeat`.
- Appliance commands are polled every 1.5 seconds from `/api/appliances/poll`.
- Relay states are reported every 3 seconds to `/api/appliances/report`.
- TLS certificate verification remains enabled through `worker_ca_bundle.h`; do not use `setInsecure()`.

The ESP32 reports the state it has applied to each relay output. This is not proof that an appliance itself is operating correctly.

## Test procedure
1. Compile and upload with all appliance loads disconnected.
2. Open Serial Monitor at 115200 baud.
3. Verify Wi-Fi and heartbeat messages.
4. Add the four appliances in the dashboard and assign channels 1-4.
5. Test each relay output individually with no appliance connected; verify the correct channel changes and the other three remain OFF.
6. Only after low-voltage functional testing, have a qualified electrician install and verify any mains-connected light, fan, AC, or pump using appropriately rated, enclosed switching equipment and required protection.

A single relay module must be rated for the actual load type and inrush current. AC compressors and pumps can have substantial starting currents; do not assume a relay's printed resistive-current rating is suitable for those loads.