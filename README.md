# ESP32 Smart Energy Meter Monitoring

Dark black IoT electricity dashboard using **ESP32 + PZEM-004T V3.0 + EMQX Cloud + Cloudflare Workers + Cloudflare D1**. Firebase is not part of this architecture.

## Architecture
ESP32 publishes JSON telemetry to EMQX over MQTT/TLS. An EMQX Cloud HTTP Service Data Integration rule forwards matching messages to the Cloudflare Worker HTTPS endpoint. The Worker validates a private ingest header and stores readings in D1. The same Worker provides registration/login and authenticated reading APIs. Static frontend assets are served by the Worker.

## Cloudflare resources
- D1 database: smart-energy-meter-db
- Database ID: 75f0b208-0dd1-43ca-b36d-24ccef53166f
- Worker: smart-energy-meter-monitoring
- Worker URL (after successful deployment): https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev
- SQL schema: cloudflare/schema.sql
- Worker source: cloudflare/worker.js

## Setup
1. Deploy the Worker with a D1 binding named DB pointing to smart-energy-meter-db.
2. Add a Worker secret named INGEST_SECRET. Use the same value as the custom HTTP header x-ingest-secret in EMQX's HTTP Server connector/action. Never put this value in Git.
3. The deployed Worker currently serves the web interface from bundled inline assets. Keep `cloudflare/worker.js` and files under `web/` synchronized when changing the UI.
4. In EMQX Cloud Data Integration, create an HTTP Server connector pointing to https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev/api/ingest and configure the x-ingest-secret header. Create a rule for topic smartmeter/energy/telemetry and POST the selected JSON fields.
5. Configure ESP32 MQTT/TLS credentials locally and publish JSON to smartmeter/energy/telemetry.

## Telemetry JSON
{
  "device_id": "energy-meter-01",
  "voltage": 230.0,
  "current": 1.25,
  "power": 280.0,
  "energy": 1.2,
  "frequency": 50.0,
  "powerFactor": 0.97,
  "timestamp": 1796800000000
}

The dashboard uses real data only. It displays zero values and OFFLINE until readings arrive. History is stored in D1.

## Login security
Passwords are hashed using PBKDF2-SHA256; the API issues random bearer sessions stored as SHA-256 hashes in D1. Session tokens are held in sessionStorage. Registration currently allows account creation; protect registration or add administrator approval before exposing a public production service.

## Safety
Mains-side metering must be installed and tested by a qualified electrician using correctly rated enclosed equipment and isolation. Never connect mains voltage to ESP32 GPIO pins. Do not commit MQTT passwords, Wi-Fi credentials, Worker secrets or API tokens.
