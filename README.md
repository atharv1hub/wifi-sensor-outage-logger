# Wi-Fi Outage Sensor Logger

An ESP32 and DHT22 logger that records readings to flash while Wi-Fi is unavailable, then uploads them to a small FastAPI dashboard when the connection returns. The API stores readings in SQLite and ignores duplicate reading IDs, so retrying an upload is safe.

## What it does

- Samples temperature and humidity once per minute
- Stores readings in the ESP32 LittleFS queue before attempting upload
- Sends up to 25 queued records per request
- Keeps queued records after failed uploads and removes them after a successful response
- Stores records in SQLite with a unique reading ID
- Shows recent readings and latest values in a browser dashboard

## Windows one-click demo

Double-click `run_demo.bat`. It prepares a Python environment, starts the API, opens the dashboard, and sends ten simulated readings. Python 3.10 or newer must be installed.

## Start with Docker

With Docker Compose installed, run:

```bash
docker compose up --build
```

Open `http://localhost:8000`. SQLite data persists in the `sensor-data` volume. Stop the service with `Ctrl+C`.

## Run the dashboard

Use Python 3.10 or newer.

```bash
python -m venv .venv
source .venv/bin/activate  # Windows: .venv\\Scripts\\activate
pip install -r requirements-project.txt
uvicorn server_api:app --host 0.0.0.0 --port 8000
```

Open `http://localhost:8000`. To connect an ESP32 over your local Wi-Fi, set `API_URL` in the firmware to the computer's LAN address, for example `http://192.168.1.10:8000/api/readings/batch`. The ESP32 and server need to be on a network that allows devices to reach one another.

## Demo without the hardware

Start the API using the steps above, then open a second terminal in the project folder and run:

```bash
python simulate_sensor.py --count 10 --interval 1
```

The simulator posts ten sample readings to the same API route used by the ESP32. Open the dashboard and refresh to see them. Use `--url` to point the simulator at a different server, or `--seed 42` to generate repeatable values.

## Wire the sensor

For a DHT22 module, connect VCC to 3V3, GND to GND, and DATA to GPIO 4. Bare DHT22 sensors also need a 10 kΩ pull-up resistor from DATA to 3V3. Check the pin labels on your sensor module before powering it.

## Flash the ESP32

1. Install Arduino IDE and the ESP32 board support package.
2. Install the `DHT sensor library` by Adafruit and its `Adafruit Unified Sensor` dependency.
3. Open `esp32_sensor_logger.ino`.
4. Set `WIFI_SSID`, `WIFI_PASSWORD`, and `API_URL` near the top of the sketch.
5. Select your ESP32 board and port, then upload.
6. Open Serial Monitor at 115200 baud and check that readings are being saved and uploaded.

The firmware uses HTTP for a local demonstration. Do not expose this server directly to the public internet. For a deployed service, add HTTPS and device authentication.

## Test an outage

1. Start the API and power the ESP32. Confirm new readings appear in the dashboard.
2. Disable Wi-Fi on the ESP32's access point or temporarily stop the server. The Serial Monitor should show local saves and failed uploads.
3. Restore connectivity. The device should upload its queued records.
4. Reload the dashboard and compare the timestamps with the outage period. The server's unique reading ID constraint prevents duplicate rows if the device retries after an interrupted response.

The default sample interval is one minute. Change `SAMPLE_INTERVAL_MS` in the firmware for faster bench tests, then restore it to 60000 for normal logging.

## Run the API checks

```bash
pip install -r requirements-test.txt
python -m unittest discover -s tests -v
```

GitHub Actions runs the same checks on pushes and pull requests.

## API

- `GET /api/health` checks that the service responds.
- `GET /api/readings?limit=100` returns recent records.
- `POST /api/readings/batch` accepts `{"readings": [...]}` with up to 100 records.

The SQLite file is created beside `server_api.py` as `readings.sqlite3`. Set `LOGGER_DB` to choose another path.

## Known prototype limits

- The device clock uses NTP. If it has no valid network time, `recorded_at` falls back to an uptime string, which identifies order within that boot but is not wall-clock time.
- LittleFS has finite write endurance and capacity. This demo is intended for a small sensor log, not high-frequency production telemetry.
- Hardware behavior and sensor accuracy need to be verified on the actual ESP32 and DHT22.
