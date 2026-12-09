# System architecture

PZEM-004T V3.0 measures electrical parameters; ESP32 reads values over the supported low-voltage serial interface; ESP32 authenticates to Firebase and writes the latest sample and a history record; authenticated browser clients subscribe to Realtime Database and update the dashboard.

Database contract: voltage (V), current (A), power (W), energy (kWh), frequency (Hz), powerFactor, timestamp (Unix milliseconds), deviceStatus.

The web dashboard displays OFFLINE when no live record exists or when the timestamp is older than 90 seconds. Accurate device online detection depends on valid NTP time synchronization.
