#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

#include "index_html.h"

// ───────────────── CONFIG ─────────────────
const char* ssid        = "Te data";
const char* password    = "ahmedalisalaim";

const char* ap_ssid     = "SmartTile_AP";
const char* ap_password = "capstone123";

IPAddress local_IP(192,168,1,4);
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);
IPAddress dns(8,8,8,8);

// ───────────────── HARDWARE ─────────────────
#define BTN_PIN 18
#define LED_PIN 2

// ───────────────── SYSTEM ─────────────────
WebServer server(80);
Preferences prefs;

// ───────────────── SETTINGS ─────────────────
const uint32_t DEBOUNCE_MS = 40;
const uint32_t WIFI_TIMEOUT = 15000;
const uint32_t RECONNECT_INTERVAL = 10000;

const uint32_t LED_PULSE_MS = 120;

const uint32_t INACTIVITY_SLEEP_MS = 300000;

float energyPerStep = 0.0005f;

// ───────────────── METRICS ─────────────────
volatile uint32_t stepCount = 0;

float totalEnergyJ = 0;

bool buttonPressed = false;

bool isAPMode = false;

uint32_t systemStart = 0;
uint32_t lastReconnect = 0;
uint32_t lastStepTime = 0;

uint32_t ledOffTime = 0;

// ───────────────── BUTTON STATE ─────────────────
int stableState = HIGH;
int lastReading = HIGH;

uint32_t lastDebounceTime = 0;

// ───────────────── UTILITIES ─────────────────
String getIP() {
  return isAPMode
    ? WiFi.softAPIP().toString()
    : WiFi.localIP().toString();
}

String getUptime() {
  uint32_t s = millis() / 1000;

  uint32_t h = s / 3600;
  uint32_t m = (s % 3600) / 60;
  uint32_t sec = s % 60;

  char buf[32];

  snprintf(
    buf,
    sizeof(buf),
    "%luh %lum %lus",
    h,m,sec
  );

  return String(buf);
}

// ───────────────── STORAGE ─────────────────
void loadPreferences() {
  prefs.begin("smartile", true);

  stepCount = prefs.getULong("steps", 0);

  totalEnergyJ = prefs.getFloat("energy", 0);

  energyPerStep = prefs.getFloat("energyStep", 0.0005f);

  prefs.end();
}

void savePreferences() {
  static uint32_t lastSave = 0;

  if (millis() - lastSave < 5000) return;

  lastSave = millis();

  prefs.begin("smarttile", false);

  prefs.putULong("steps", stepCount);

  prefs.putFloat("energy", totalEnergyJ);

  prefs.putFloat("energyStep", energyPerStep);

  prefs.end();
}

// ───────────────── LED EFFECTS ─────────────────
void pulseLED() {
  digitalWrite(LED_PIN, HIGH);

  ledOffTime = millis() + LED_PULSE_MS;
}

void updateLED() {
  if (ledOffTime &&
      millis() >= ledOffTime) {

    digitalWrite(LED_PIN, LOW);

    ledOffTime = 0;
  }
}

// ───────────────── STEP DETECTION ─────────────────
void updateButton() {
  int reading = digitalRead(BTN_PIN);

  if (reading != lastReading) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_MS) {

    if (reading != stableState) {

      stableState = reading;

      buttonPressed = (stableState == LOW);

      if (buttonPressed) {

        stepCount++;

        totalEnergyJ += energyPerStep;

        lastStepTime = millis();

        pulseLED();

        Serial.printf("👟 Step #%lu | %.6f J\n",stepCount,totalEnergyJ);
      }
    }
  }

  lastReading = reading;
}

// ───────────────── WIFI ─────────────────
void startAPMode() {
  Serial.println("\n⚠️ Starting AP mode");

  WiFi.mode(WIFI_AP);

  WiFi.softAPConfig(local_IP,gateway,subnet);

  WiFi.softAP(ap_ssid,ap_password);

  isAPMode = true;

  Serial.print("📶 AP IP: ");

  Serial.println(WiFi.softAPIP());
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);

  WiFi.setSleep(false);

  WiFi.config(
    local_IP,
    gateway,
    subnet,
    dns
  );

  Serial.print("📡 Connecting");

  WiFi.begin(ssid, password);

  uint32_t start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < WIFI_TIMEOUT) {

    delay(250);

    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("\n✅ Connected");

    Serial.print("🌐 IP: ");

    Serial.println(WiFi.localIP());

    isAPMode = false;

    return;
  }

  startAPMode();
}

void reconnectWiFi() {

  if (isAPMode) return;

  if (WiFi.status() == WL_CONNECTED)
    return;

  if (millis() - lastReconnect
      < RECONNECT_INTERVAL)
    return;

  lastReconnect = millis();

  Serial.println("🔄 Reconnecting WiFi");

  WiFi.disconnect();

  WiFi.begin(ssid, password);
}

// ───────────────── WEB ─────────────────

void sendJSON() {
  char json[256];

  snprintf(
    json,
    sizeof(json),

    "{\"pressed\":%s,"
    "\"steps\":%lu,"
    "\"energyJ\":%.6f,"
    "\"ip\":\"%s\","
    "\"uptime\":\"%s\","
    "\"heap\":%u}",

    buttonPressed ? "true" : "false",
    stepCount,
    totalEnergyJ,
    getIP().c_str(),
    getUptime().c_str(),
    ESP.getFreeHeap()
  );

  server.sendHeader(
    "Cache-Control",
    "no-cache"
  );

  server.send(
    200,
    "application/json",
    json
  );
}

void handleRoot() {

  server.send_P(
    200,
    "text/html",
    INDEX_HTML
  );
}

void handleReset() {

  stepCount = 0;

  totalEnergyJ = 0;

  savePreferences();

  server.send(
    200,
    "text/plain",
    "OK"
  );

  Serial.println("🔄 Reset");
}

void handleReboot() {

  server.send(
    200,
    "text/plain",
    "Rebooting"
  );

  delay(200);

  ESP.restart();
}

void handleCalibrate() {

  if (!server.hasArg("value")) {

    server.send(
      400,
      "text/plain",
      "Missing value"
    );

    return;
  }

  energyPerStep =
    server.arg("value").toFloat();

  savePreferences();

  server.send(
    200,
    "text/plain",
    "Calibration updated"
  );

  Serial.printf(
    "⚙️ New calibration: %.6f\n",
    energyPerStep
  );
}

// ───────────────── SETUP ─────────────────

void setup() {

  Serial.begin(115200);

  systemStart = millis();

  pinMode(BTN_PIN, INPUT_PULLUP);

  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);

  loadPreferences();

  connectWiFi();

  if (MDNS.begin("smartile")) {

    Serial.println(
      "🔍 http://smartile.local"
    );
  }

  server.on("/", handleRoot);

  server.on("/data", HTTP_GET, sendJSON);

  server.on("/reset", HTTP_GET, handleReset);

  server.on("/reboot", HTTP_GET, handleReboot);

  server.on(
    "/calibrate",
    HTTP_GET,
    handleCalibrate
  );

  server.begin();

  Serial.println("🚀 Server started");
}

// ───────────────── LOOP ─────────────────

void loop() {

  server.handleClient();

  updateButton();

  updateLED();

  reconnectWiFi();

  savePreferences();

  // Deep sleep protection
  if (lastStepTime > 0 &&
      millis() - lastStepTime >
      INACTIVITY_SLEEP_MS) {

    Serial.println("😴 Deep sleep");

    delay(100);

    esp_deep_sleep_start();
  }
}