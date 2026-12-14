CREATE TABLE IF NOT EXISTS users (id TEXT PRIMARY KEY, email TEXT NOT NULL UNIQUE, display_name TEXT NOT NULL, password_hash TEXT NOT NULL, password_salt TEXT NOT NULL, created_at INTEGER NOT NULL);
CREATE TABLE IF NOT EXISTS sessions (token_hash TEXT PRIMARY KEY, user_id TEXT NOT NULL, expires_at INTEGER NOT NULL, FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE);
CREATE INDEX IF NOT EXISTS idx_sessions_expiry ON sessions(expires_at);
CREATE TABLE IF NOT EXISTS readings (id INTEGER PRIMARY KEY AUTOINCREMENT, device_id TEXT NOT NULL, voltage REAL NOT NULL, current REAL NOT NULL, power REAL NOT NULL, energy REAL NOT NULL, frequency REAL NOT NULL, power_factor REAL NOT NULL, timestamp INTEGER NOT NULL);
CREATE INDEX IF NOT EXISTS idx_readings_device_timestamp ON readings(device_id,timestamp DESC);
CREATE TABLE IF NOT EXISTS devices (device_id TEXT PRIMARY KEY, status TEXT NOT NULL DEFAULT 'offline', last_seen INTEGER NOT NULL DEFAULT 0);

-- User-managed appliances controlled by relay channels on the ESP32.
CREATE TABLE IF NOT EXISTS appliance_devices (
  id TEXT PRIMARY KEY,
  user_id TEXT NOT NULL,
  device_id TEXT NOT NULL DEFAULT 'energy-meter-01',
  name TEXT NOT NULL,
  kind TEXT NOT NULL,
  relay_channel INTEGER NOT NULL,
  desired_state TEXT NOT NULL DEFAULT 'OFF',
  reported_state TEXT NOT NULL DEFAULT 'UNKNOWN',
  last_seen INTEGER NOT NULL DEFAULT 0,
  updated_at INTEGER NOT NULL,
  UNIQUE(user_id, device_id, relay_channel)
);
CREATE INDEX IF NOT EXISTS idx_appliance_devices_owner ON appliance_devices(user_id, device_id);
