# Installation and deployment

## Firebase
1. Create a Firebase project and Web App.
2. Enable Email/Password Authentication and create a Realtime Database.
3. Add Firebase web settings to web/js/firebase-config.js.
4. Create a dedicated device email/password account.
5. Replace the device email placeholder in firebase/database-rules.json and publish the rules.
6. Add the deployed website domain to Firebase Authentication authorized domains.

## Web
Deploy the web directory to Cloudflare Pages. Use no build command and set the output directory to web. Open login.html, register a user and sign in.

## Firmware
Open firmware/ESP32_Energy_Meter in PlatformIO. Copy include/secrets.example.h to include/secrets.h, enter local Wi-Fi and device Firebase credentials, confirm UART pins and PZEM variant, then build and upload. Inspect Serial Monitor at 115200 baud.

Do not commit secrets.h. Mains-side installation and testing must be completed by a qualified electrician using rated, enclosed, isolated equipment.
