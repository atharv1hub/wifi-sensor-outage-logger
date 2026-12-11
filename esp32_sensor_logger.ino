#include <WiFi.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <DHT.h>
#include <time.h>

// Set these values before flashing. The API URL must be reachable from the ESP32.
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* API_URL = "http://192.168.1.10:8000/api/readings/batch";
const char* DEVICE_ID = "esp32-lab-01";

#define DHT_PIN 4
#define DHT_TYPE DHT22
const unsigned long SAMPLE_INTERVAL_MS = 60000;
const unsigned long UPLOAD_INTERVAL_MS = 15000;
const char* QUEUE_PATH = "/queue.jsonl";
DHT dht(DHT_PIN, DHT_TYPE);
unsigned long lastSample = 0;
unsigned long lastUpload = 0;
unsigned long lastReconnect = 0;

String makeReadingId() {
  uint64_t chip = ESP.getEfuseMac();
  return String((uint32_t)(chip >> 32), HEX) + "-" + String((uint32_t)chip, HEX) + "-" +
    String((uint32_t)esp_random(), HEX) + String((uint32_t)esp_random(), HEX);
}

String isoTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 100)) return "uptime-" + String(millis());
  char buffer[25];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &timeinfo);
  return String(buffer);
}

void recordReading() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  if (isnan(temperature)) {
    Serial.println("Sensor read failed; no record saved.");
    return;
  }
  String line = "{\"reading_id\":\"" + makeReadingId() + "\",\"device_id\":\"" + DEVICE_ID +
    "\",\"recorded_at\":\"" + isoTimestamp() + "\",\"temperature_c\":" + String(temperature, 2);
  if (!isnan(humidity)) line += ",\"humidity_pct\":" + String(humidity, 2);
  line += "}";

  File file = LittleFS.open(QUEUE_PATH, FILE_APPEND);
  if (!file) { Serial.println("Could not open local queue."); return; }
  file.println(line);
  file.close();
  Serial.println("Saved locally: " + line);
}

void uploadQueue() {
  if (WiFi.status() != WL_CONNECTED || !LittleFS.exists(QUEUE_PATH)) return;
  File input = LittleFS.open(QUEUE_PATH, FILE_READ);
  if (!input || input.size() == 0) { input.close(); return; }

  String body = "{\"readings\":[";
  int count = 0;
  while (input.available() && count < 25) {
    String line = input.readStringUntil('\n');
    line.trim();
    if (!line.length()) continue;
    if (count > 0) body += ",";
    body += line;
    count++;
  }
  size_t remainingPosition = input.position();
  input.close();
  body += "]}";
  if (count == 0) return;

  HTTPClient http;
  http.begin(API_URL);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000);
  int status = http.POST(body);
  http.end();
  if (status < 200 || status >= 300) {
    Serial.printf("Upload failed (%d). Keeping local readings.\n", status);
    return;
  }

  File original = LittleFS.open(QUEUE_PATH, FILE_READ);
  File remainder = LittleFS.open("/queue.tmp", FILE_WRITE);
  if (!original || !remainder) {
    Serial.println("Upload succeeded but queue could not be compacted; retry is safe.");
    original.close(); remainder.close(); return;
  }
  original.seek(remainingPosition, SeekSet);
  while (original.available()) remainder.write(original.read());
  original.close(); remainder.close();
  LittleFS.remove(QUEUE_PATH);
  LittleFS.rename("/queue.tmp", QUEUE_PATH);
  Serial.printf("Uploaded %d queued readings.\n", count);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  if (!LittleFS.begin(true)) { Serial.println("LittleFS mount failed."); return; }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("Logger ready. Readings are queued locally when offline.");
}

void loop() {
  const unsigned long now = millis();
  if (now - lastSample >= SAMPLE_INTERVAL_MS) { lastSample = now; recordReading(); }
  if (now - lastUpload >= UPLOAD_INTERVAL_MS) { lastUpload = now; uploadQueue(); }
  if (WiFi.status() != WL_CONNECTED && now - lastReconnect >= 10000) {
    lastReconnect = now;
    WiFi.reconnect();
  }
  delay(50);
}
#include <WiFi.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <DHT.h>
#include <time.h>

// Set these values before flashing. The API URL must be reachable from the ESP32.
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* API_URL = "http://192.168.1.10:8000/api/readings/batch";
const char* DEVICE_ID = "esp32-lab-01";

#define DHT_PIN 4
#define DHT_TYPE DHT22
const unsigned long SAMPLE_INTERVAL_MS = 60000;
const unsigned long UPLOAD_INTERVAL_MS = 15000;
const char* QUEUE_PATH = "/queue.jsonl";
DHT dht(DHT_PIN, DHT_TYPE);
unsigned long lastSample = 0;
unsigned long lastUpload = 0;

String makeReadingId() {
  uint64_t chip = ESP.getEfuseMac();
  return String((uint32_t)(chip >> 32), HEX) + "-" + String((uint32_t)chip, HEX) + "-" + String((uint32_t)millis(), HEX);
}

String isoTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 100)) return "uptime-" + String(millis());
  char buffer[25];
  strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &timeinfo);
  return String(buffer);
}

void recordReading() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  if (isnan(temperature)) {
    Serial.println("Sensor read failed; no record saved.");
    return;
  }
  String line = "{\"reading_id\":\"" + makeReadingId() + "\",\"device_id\":\"" + DEVICE_ID +
    "\",\"recorded_at\":\"" + isoTimestamp() + "\",\"temperature_c\":" + String(temperature, 2);
  if (!isnan(humidity)) line += ",\"humidity_pct\":" + String(humidity, 2);
  line += "}";

  File file = LittleFS.open(QUEUE_PATH, FILE_APPEND);
  if (!file) { Serial.println("Could not open local queue."); return; }
  file.println(line);
  file.close();
  Serial.println("Saved locally: " + line);
}

void uploadQueue() {
  if (WiFi.status() != WL_CONNECTED || !LittleFS.exists(QUEUE_PATH)) return;
  File input = LittleFS.open(QUEUE_PATH, FILE_READ);
  if (!input || input.size() == 0) { input.close(); return; }

  String body = "{\"readings\":[";
  int count = 0;
  while (input.available() && count < 25) {
    String line = input.readStringUntil('\n');
    line.trim();
    if (!line.length()) continue;
    if (count > 0) body += ",";
    body += line;
    count++;
  }
  size_t remainingPosition = input.position();
  input.close();
  body += "]}";
  if (count == 0) return;

  HTTPClient http;
  http.begin(API_URL);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000);
  int status = http.POST(body);
  http.end();
  if (status < 200 || status >= 300) {
    Serial.printf("Upload failed (%d). Keeping local readings.\n", status);
    return;
  }

  File original = LittleFS.open(QUEUE_PATH, FILE_READ);
  File remainder = LittleFS.open("/queue.tmp", FILE_WRITE);
  if (!original || !remainder) {
    Serial.println("Upload succeeded but queue could not be compacted; retry is safe.");
    original.close(); remainder.close(); return;
  }
  original.seek(remainingPosition, SeekSet);
  while (original.available()) remainder.write(original.read());
  original.close(); remainder.close();
  LittleFS.remove(QUEUE_PATH);
  LittleFS.rename("/queue.tmp", QUEUE_PATH);
  Serial.printf("Uploaded %d queued readings.\n", count);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  if (!LittleFS.begin(true)) { Serial.println("LittleFS mount failed."); return; }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("Logger ready. Readings are queued locally when offline.");
}

void loop() {
  const unsigned long now = millis();
  if (now - lastSample >= SAMPLE_INTERVAL_MS) { lastSample = now; recordReading(); }
  if (now - lastUpload >= UPLOAD_INTERVAL_MS) { lastUpload = now; uploadQueue(); }
  if (WiFi.status() != WL_CONNECTED) WiFi.reconnect();
  delay(50);
}
