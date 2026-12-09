# ESP32 Smart Energy Meter Monitoring

A real-time IoT electricity monitoring platform using **ESP32 + PZEM-004T V3.0**, Firebase Authentication, Firebase Realtime Database and a responsive dark dashboard.

## Features
- Email/password login and registration.
- Dark black dashboard inspired by the supplied mobile reference.
- Voltage, current, energy, active power, frequency and power factor.
- Live device online/offline status and last update.
- Historical energy chart and CSV export.
- ESP32 firmware starter and Firebase database rules.
- Cloudflare Pages-ready static web frontend.

## Architecture
PZEM-004T V3.0 → ESP32 → Wi-Fi/TLS → Firebase Realtime Database → Web dashboard. Firebase Authentication protects user access.

## Firebase setup
1. Create a Firebase project and register a Web App.
2. Enable Authentication → Email/Password.
3. Create a Realtime Database.
4. Copy your web app settings into web/js/firebase-config.js.
5. Publish firebase/database-rules.json after replacing YOUR_DEDICATED_DEVICE_ACCOUNT_EMAIL with the dedicated ESP32 account email.
6. Create a dedicated Firebase email/password account for the ESP32. Keep its credentials out of GitHub.

## Web deployment
Deploy the web folder to Cloudflare Pages. No build command is required; set web as the output directory. Add the deployed domain to Firebase Authentication authorized domains. Register a user through register.html and sign in.

## ESP32 setup
Open firmware/ESP32_Energy_Meter in PlatformIO. Copy include/secrets.example.h to include/secrets.h and fill Wi-Fi and dedicated Firebase device credentials locally. Confirm the UART pins and PZEM interface for your exact board. Build, upload and monitor at 115200 baud.

The firmware uses UART2 RX=16 and TX=17 as example defaults. Change them if needed for your ESP32 board.

## Database data
Latest readings: /devices/energy-meter-01/live
History: /devices/energy-meter-01/history/{pushId}
Fields: voltage (V), current (A), power (W), energy (kWh), frequency (Hz), powerFactor, timestamp (Unix ms), deviceStatus.

The dashboard shows zero/placeholder values and OFFLINE until real ESP32 data arrives. No fabricated live readings are used.

## Safety
Mains electricity can cause fatal injury and fire. Mains-side installation must be performed and inspected by a qualified electrician using correctly rated, enclosed and isolated metering equipment. Never connect mains voltage to ESP32 pins. Follow the PZEM manufacturer's exact wiring and isolation requirements.

## Security
Never commit secrets.h, service-account keys, private keys or passwords. Firebase web config is not an Admin credential, but database access must be protected by Authentication and least-privilege rules. Review and harden rules for your deployment before production.
