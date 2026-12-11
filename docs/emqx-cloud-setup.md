# Direct HTTPS ESP32 to Cloudflare Setup

This project sends meter readings directly from the ESP32 to Cloudflare. No MQTT broker or EMQX deployment is needed.

## Cloudflare resources

- Worker: `smart-energy-meter-monitoring`
- Worker URL: `https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev`
- Ingest endpoint: `https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev/api/ingest`
- D1 database: `smart-energy-meter-db`

## Worker configuration

In Cloudflare Dashboard → Workers & Pages → `smart-energy-meter-monitoring` → Settings → Variables and Secrets, confirm:

1. D1 binding named `DB` points to `smart-energy-meter-db`.
2. Secret binding named `INGEST_SECRET` exists.

Generate a strong private secret if needed. Store it securely and use the same value in the local ESP32 `secrets.h` file. Never commit it to GitHub or paste it into chat.

## ESP32 firmware

1. Open `firmware/ESP32_Energy_Meter_Arduino/`.
2. Copy `secrets.example.h` to `secrets.h`.
3. Configure Wi-Fi, the Worker ingest secret, and the trusted HTTPS root CA.
4. Keep TLS certificate verification enabled.
5. Upload the sketch and open Serial Monitor at 115200 baud.

The firmware sends a JSON POST every five seconds to `/api/ingest`. HTTP 201 means the Worker accepted the reading.

## Payload fields

The payload contains `device_id`, `voltage`, `current`, `power`, `energy`, `frequency`, `powerFactor`, and a millisecond Unix `timestamp`. These match the current Worker ingest handler.

## Troubleshooting

- HTTP 401: the local `INGEST_SECRET` does not match the Worker secret.
- TLS/certificate error: verify the correct trusted root CA is installed and the ESP32 clock synchronized; do not disable certificate verification.
- HTTP 400: inspect the PZEM readings and JSON fields.
- No dashboard readings: confirm the Worker returned HTTP 201 and check the D1 `readings` table.

## Safety

Mains-side metering must be installed and tested by a qualified electrician. Never connect mains voltage to ESP32 GPIO pins.
