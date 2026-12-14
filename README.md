# ESP32 Smart Energy Meter Monitoring

Dark black IoT electricity dashboard using **ESP32 + PZEM-004T V3.0 + HTTPS + Cloudflare Workers + Cloudflare D1**. EMQX, MQTT and Firebase are not required in this architecture.

## Architecture

ESP32 reads the PZEM-004T V3.0 and sends JSON telemetry directly to the Cloudflare Worker using HTTPS POST. The Worker validates the private `x-ingest-secret` header and stores readings in D1. The same Worker provides registration/login and authenticated reading APIs. Static frontend assets are served by the Worker.

```
ESP32 + PZEM-004T V3.0
        |
        | HTTPS POST /api/ingest
        v
Cloudflare Worker
        |
        v
Cloudflare D1
        |
        v
WattWatch Dashboard
```

## Cloudflare resources

- D1 database: `smart-energy-meter-db`
- Worker: `smart-energy-meter-monitoring`
- Worker URL: https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev
- Ingest endpoint: https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev/api/ingest
- SQL schema: `cloudflare/schema.sql`
- Worker source: `cloudflare/worker.js`

## Firmware setup

1. Open `firmware/ESP32_Energy_Meter_Arduino/` in Arduino IDE or use the PlatformIO project.
2. Copy `secrets.example.h` to a local file named `secrets.h` in the same folder.
3. Enter your Wi-Fi name and password locally.
4. Set `INGEST_SECRET` to the value of the Cloudflare Worker secret named `INGEST_SECRET`. Do not put the secret in GitHub or send it in chat.
5. Keep `WORKER_INGEST_URL` pointed to the HTTPS ingest endpoint shown above.
6. Keep `worker_ca_bundle.h` beside the sketch. It contains the trusted GTS and Let's Encrypt root certificates used to verify the current `workers.dev` certificate chains. The firmware uses this bundle automatically; never use `setInsecure()`.
7. Confirm the PZEM UART pins match your exact ESP32 board. The example uses RX GPIO16 and TX GPIO17.
8. Build and upload the firmware. Open Serial Monitor at 115200 baud.

The firmware waits for Wi-Fi and NTP time synchronization, resolves the Worker hostname, reads the meter every five seconds, and posts valid readings directly to Cloudflare over HTTPS. A successful ingest returns HTTP 201. If transport fails, Serial Monitor prints the DNS result, HTTP transport error, and TLS diagnostic.

The firmware also sends an authenticated device heartbeat to `POST /api/heartbeat` every 5 seconds, independently of the PZEM measurement values, with the first heartbeat sent immediately after startup. The dashboard polls the latest device state every 2 seconds. The Worker reports **ONLINE** while the last heartbeat is less than 20 seconds old; otherwise it reports **OFFLINE**. This allows several missed heartbeat intervals before declaring the device offline. A temporary dashboard API polling error no longer forces the device status to OFFLINE.

## Worker ingest security

The Worker binding must include:
- D1 database binding named `DB`.
- Secret binding named `INGEST_SECRET`.

The ESP32 sends the secret in the `x-ingest-secret` HTTP header. The value must match the Worker secret exactly. Rotate it if it has ever been exposed. Never commit local `secrets.h`.

## Telemetry JSON

```json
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
```

The Worker accepts this JSON at `POST /api/ingest`. The dashboard uses real data only and displays zero values/OFFLINE until readings arrive.

## API checks

- Health: `GET /api/health`
- Ingest: `POST /api/ingest` (requires `x-ingest-secret`)
- Login: `POST /api/auth/login`
- Register: `POST /api/auth/register`
- Latest reading: `GET /api/readings/latest` (Bearer token required)
- History: `GET /api/readings/history` (Bearer token required)

## Safety

Mains-side metering must be installed and tested by a qualified electrician using correctly rated enclosed equipment and isolation. Never connect mains voltage to ESP32 GPIO pins. Keep Wi-Fi credentials and Worker secrets out of source control.


## HTTPS troubleshooting

- **HTTP code -1 / connection refused:** the ESP32 did not receive an HTTP response. Check the printed DNS result and TLS diagnostic; this is before Worker authentication or D1 storage.
- **HTTP 401:** the local `INGEST_SECRET` does not match the Worker secret.
- **HTTP 400:** the telemetry JSON or one of its values was rejected.
- **HTTP 500:** inspect the Worker/D1 runtime error.
- Keep the device clock synchronized before TLS and keep `worker_ca_bundle.h` up to date as public certificate chains can rotate.

## Password recovery (Supabase Auth + Cloudflare D1)

WattWatch keeps its existing email/password login and PBKDF2 password hashes in Cloudflare D1. Supabase Auth is used to verify that the person requesting a reset controls the email address; after verification, the Cloudflare Worker updates the existing D1 password hash and invalidates old WattWatch sessions. Existing accounts are not automatically migrated or deleted.

### One-time Supabase dashboard configuration

In the **WattWatch-Auth** Supabase project:

1. Open **Authentication → URL Configuration**.
2. Set **Site URL** to `https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev`.
3. Add this exact entry under **Redirect URLs**: `https://smart-energy-meter-monitoring.rmjosephmawazo.workers.dev/reset-password.html`.
4. Confirm **Email** authentication is enabled under **Authentication → Sign In / Providers**.

Supabase's built-in email service may be restricted and rate-limited on the free tier. For reliable delivery to ordinary user addresses, configure a custom SMTP provider under **Authentication → SMTP Settings**. Do not put SMTP passwords, Supabase secret/service-role keys, or other private credentials in frontend files or GitHub.

### User recovery steps

1. On the WattWatch login page, enter the account email and choose **Forgot password?**.
2. Open the verification link in the same browser where the request was made.
3. Choose a new password (at least 10 characters).
4. Sign in again using the new password.

The browser uses the Supabase publishable key only. The Worker validates the Supabase access token server-side before changing D1. Never expose a Supabase secret/service-role key in browser code.


## Appliance control foundation

The dashboard includes a Device Control page at `/devices.html`. Signed-in users can add appliance records (light, fan, air conditioner, socket, pump or other), assign relay channels 1–8, queue ON/OFF commands, and view the last state reported by the ESP32. The Worker creates the `appliance_devices` table on first API use; the matching SQL is also included in `cloudflare/schema.sql` for reproducible setup.

Authenticated dashboard endpoints:
- `GET /api/appliances` — list the signed-in user's appliances and reported status.
- `POST /api/appliances` — add an appliance with a unique relay channel.
- `PATCH /api/appliances/:id` — queue an ON/OFF desired state.
- `DELETE /api/appliances/:id` — remove an appliance.

ESP32 endpoints (require the existing `x-ingest-secret`):
- `POST /api/appliances/poll` — fetch pending desired states for the controller.
- `POST /api/appliances/report` — report actual relay states after applying commands.

**Hardware integration is not yet activated.** The current ESP32 firmware only reports energy-meter telemetry and heartbeat; it does not yet poll appliance commands or drive relay outputs. Relay GPIO pins, active-high/active-low behavior, channel count, and switching ratings depend on the actual relay board and installation. Do not connect mains appliances or use dashboard commands until a qualified person has installed and verified appropriately rated switching hardware and the matching firmware configuration. Air conditioners may require a suitably rated contactor rather than a small PCB relay.
