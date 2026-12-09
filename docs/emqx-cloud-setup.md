# EMQX Cloud to Cloudflare D1

This project uses EMQX as the MQTT broker and Cloudflare as the application/API and database platform. Firebase is not required.

## Current resources
- Cloudflare Worker: `smart-energy-meter-monitoring`
- Worker URL: `https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev`
- D1 database: `smart-energy-meter-db`
- D1 ID: `75f0b208-0dd1-43ca-b36d-24ccef53166f`
- Active EMQX Serverless broker: `u1021d11.ala.eu-central-1.emqxsl.com`
- MQTT over TLS port: `8883`
- WebSocket over TLS port: `8084`
- CA certificate: download it from this same deployment's Connection Information page.

## Configure the Worker ingest secret
1. Open Cloudflare Dashboard → Workers & Pages → `smart-energy-meter-monitoring` → Settings → Variables and Secrets.
2. Add a secret binding named `INGEST_SECRET`.
3. Generate a long random value and save it in a password manager. Do not put it in GitHub or public messages.
4. Use that exact same value as the `x-ingest-secret` header in the EMQX HTTP Server connector/action.

The Worker returns HTTP 401 from `/api/ingest` until this secret is configured.

## EMQX Cloud setup
1. In your deployment, create a dedicated MQTT authentication account. Do not reuse the Cloudflare account password.
2. In the running Serverless deployment, open its Connection Information and copy that deployment’s MQTT host and TLS port. Download the CA certificate for this same deployment. Do not reuse details from the stopped Dedicated Flex deployment.
3. Open Data Integration and create an HTTP Server connector with base URL:
   `https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev`
4. Add a POST action with URL path `/api/ingest`, Content-Type `application/json`, and header `x-ingest-secret` set to the Worker secret.
5. Create a rule matching the telemetry topic:
   `smartmeter/energy/telemetry`

Example SQL:
```sql
SELECT
  payload.device_id AS device_id,
  payload.voltage AS voltage,
  payload.current AS current,
  payload.power AS power,
  payload.energy AS energy,
  payload.frequency AS frequency,
  payload.powerFactor AS powerFactor,
  payload.timestamp AS timestamp
FROM
  "smartmeter/energy/telemetry"
```

HTTP action body:
```json
{
  "device_id": "${device_id}",
  "voltage": ${voltage},
  "current": ${current},
  "power": ${power},
  "energy": ${energy},
  "frequency": ${frequency},
  "powerFactor": ${powerFactor},
  "timestamp": ${timestamp}
}
```

## API checks
- Health: `GET /api/health`
- Ingest: `POST /api/ingest` (requires `x-ingest-secret`)
- Login: `POST /api/auth/login`
- Register: `POST /api/auth/register`
- Latest reading: `GET /api/readings/latest` (Bearer token required)
- History: `GET /api/readings/history` (Bearer token required)

## Hardware and security
In `secrets.h`, set `EMQX_HOST` to the running Serverless deployment host shown in Connection Information. Use MQTT over TLS on the port specified by that deployment (commonly 8883). Install the exact CA certificate and keep certificate verification enabled. Keep Wi-Fi and MQTT credentials in a local `secrets.h`, never in Git. Mains-side meter installation and testing must be performed by a qualified electrician using appropriately rated enclosed equipment. Never connect mains voltage to ESP32 pins.
