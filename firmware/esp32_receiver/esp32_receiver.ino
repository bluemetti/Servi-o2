/*
 ESP32 Receiver (Ground Station) - ESPNOW + SSD1306 display + HTTP to Backend
 - WiFi Station mode (for both ESPNOW and HTTP)
 - esp_now receive callback
 - Validate source MAC (authorized collector)
 - Parse JSON payload from sender
 - Update circular buffer and lastRxMillis
 - LEDs: GREEN (ok) / RED (timeout)
 - SSD1306 128x64 I2C display to show rotating screens every 2s
 - HTTP POST to backend API periodically
 - Serial logs for RX, screen changes, and HTTP posts

 Required libraries:
 - ArduinoJson (6.x)
 - Adafruit SSD1306 and Adafruit GFX (or compatible)
 - ESP32 Arduino core with esp_now
 - HTTPClient (included in ESP32 core)

 Configuration:
 - Copy config.h.example to config.h and fill WiFi credentials and backend URL
 - Adjust AUTHORIZED_MAC to the collector's MAC

 Payload format (JSON):
   {"nivel":75,"temp":24.5,"umd":55,"lux":680,"prs":1,"ts":"2025-09-02T14:35:00Z"}
*/

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include "config.h"

// ---------- Config ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// LED pins (change to your wiring)
const int LED_GREEN = 2; // onboard often GPIO2
const int LED_RED   = 15;

// Authorized collector MAC (change to your collector's MAC)
const char AUTHORIZED_MAC_STR[] = "24:0A:C4:12:34:56"; // example
uint8_t AUTHORIZED_MAC[6];

// Reception timeout (ms)
const unsigned long TIMEOUT_MS = 5000;

// Circular buffer of last N readings
const int BUF_SIZE = 10;
struct Reading {
  uint8_t nivel;      // 0-100
  float temp;         // C
  uint8_t umd;        // 0-100
  uint16_t lux;       // 0-4095
  uint8_t prs;        // 0/1
  String ts;          // ISO string
  unsigned long rxMillis;
};
Reading buffer[BUF_SIZE];
int bufHead = 0; // next write index
int bufCount = 0;

// Globals
volatile unsigned long lastRxMillis = 0;
unsigned long lastScreenMillis = 0;
unsigned long lastHttpPostMillis = 0;
int screenIndex = 0; // 0 NVL,1 TMP,2 UMD,3 LUX,4 PRS

// For serial logs of screen changes
int lastScreenLogged = -1;

// WiFi and HTTP status
bool wifiConnected = false;

// Helper: parse colon-separated MAC string to bytes
bool parseMacStr(const char* str, uint8_t* mac) {
  int vals[6];
  if (sscanf(str, "%x:%x:%x:%x:%x:%x", &vals[0], &vals[1], &vals[2], &vals[3], &vals[4], &vals[5]) == 6) {
    for (int i=0;i<6;i++) mac[i] = (uint8_t)vals[i];
    return true;
  }
  return false;
}

// Check MAC equality
bool macEquals(const uint8_t* a, const uint8_t* b) {
  for (int i=0;i<6;i++) if (a[i]!=b[i]) return false;
  return true;
}

// Rotate screen index
void nextScreen() {
  screenIndex = (screenIndex + 1) % 5;
}

// Display helpers
void showAlertScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println("SEM DADOS");
  display.display();
}

void showValueScreen(const char* label, const String& value, const char* unit) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.setTextSize(2);
  display.print(label);
  display.print("\n");
  display.setTextSize(2);
  display.setCursor(0,28);
  display.print(value);
  if (unit) display.print(unit);
  display.display();
}

// Log reception as specified
void logReception(const Reading &r) {
  Serial.printf("RX: nivel=%u%% temp=%.1fC umd=%u%% lux=%u prs=%u ts=%s\n", r.nivel, r.temp, r.umd, r.lux, r.prs, r.ts.c_str());
}

// ESPNOW recv callback
void onDataRecv(const uint8_t * mac_addr, const uint8_t *incomingData, int len) {
  // Validate source MAC
  if (!macEquals(mac_addr, AUTHORIZED_MAC)) {
    // ignore
    return;
  }

  // Expect a JSON string
  String payload;
  payload.reserve(len+1);
  for (int i=0;i<len;i++) payload += (char)incomingData[i];

  // Parse JSON
  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.print("JSON parse error: "); Serial.println(err.c_str());
    return;
  }

  Reading r;
  // Validate and extract fields
  if (doc.containsKey("nivel") && doc["nivel"].is<int>()) {
    int niv = doc["nivel"].as<int>();
    if (niv < 0) niv = 0; if (niv > 100) niv = 100;
    r.nivel = (uint8_t)niv;
  } else return; // invalid

  if (doc.containsKey("temp") && (doc["temp"].is<float>() || doc["temp"].is<int>())) {
    r.temp = doc["temp"].as<float>();
  } else return;

  if (doc.containsKey("umd") && doc["umd"].is<int>()) {
    int u = doc["umd"].as<int>(); if (u<0) u=0; if (u>100) u=100; r.umd = (uint8_t)u;
  } else return;

  if (doc.containsKey("lux") && doc["lux"].is<int>()) {
    int lx = doc["lux"].as<int>(); if (lx<0) lx=0; if (lx>65535) lx=65535; r.lux = (uint16_t)lx;
  } else return;

  if (doc.containsKey("prs") && doc["prs"].is<int>()) {
    int p = doc["prs"].as<int>(); r.prs = (p!=0); // accept any int as boolean
  } else return;

  if (doc.containsKey("ts") && doc["ts"].is<const char*>()) {
    r.ts = String((const char*)doc["ts"].as<const char*>());
  } else {
    // no ts provided, create local ISO-like timestamp (not full precision)
    r.ts = String("local:") + String(millis());
  }

  r.rxMillis = millis();

  // Store in circular buffer
  buffer[bufHead] = r;
  bufHead = (bufHead + 1) % BUF_SIZE;
  if (bufCount < BUF_SIZE) bufCount++;

  // Update lastRxMillis (volatile)
  lastRxMillis = r.rxMillis;

  // Serial log
  logReception(r);
}

// HTTP POST to backend
bool postToBackend(const Reading &r) {
  if (!wifiConnected) {
    Serial.println("HTTP: WiFi not connected, skipping POST");
    return false;
  }

  HTTPClient http;
  String url = String(BACKEND_URL) + String(BACKEND_ENDPOINT);
  
  http.begin(url);
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.addHeader("Content-Type", "application/json");

  // Build JSON payload
  StaticJsonDocument<256> doc;
  doc["nivel"] = r.nivel;
  doc["temp"] = r.temp;
  doc["umd"] = r.umd;
  doc["lux"] = r.lux;
  doc["prs"] = r.prs;
  doc["ts"] = r.ts;

  String payload;
  serializeJson(doc, payload);

  // Retry logic
  int httpCode = -1;
  for (int attempt = 0; attempt < HTTP_RETRY_ATTEMPTS; attempt++) {
    httpCode = http.POST(payload);
    if (httpCode > 0) {
      break; // success or server error
    }
    delay(500); // wait before retry
  }

  bool success = false;
  if (httpCode > 0) {
    if (httpCode == 200 || httpCode == 201) {
      Serial.printf("HTTP POST OK: %d\n", httpCode);
      success = true;
    } else {
      Serial.printf("HTTP POST failed: %d - %s\n", httpCode, http.getString().c_str());
    }
  } else {
    Serial.printf("HTTP POST error: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
  return success;
}

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    wifiConnected = false;
    Serial.println("\nWiFi connection failed!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("ESP32 Receiver - ESPNOW (Ground Station)");

  // Parse authorized mac
  if (!parseMacStr(AUTHORIZED_MAC_STR, AUTHORIZED_MAC)) {
    Serial.println("Invalid AUTHORIZED_MAC_STR - check format XX:XX:XX:XX:XX:XX");
  } else {
    Serial.print("Authorized MAC: ");
    for (int i=0;i<6;i++) {
      if (i) Serial.print(":");
      Serial.printf("%02X", AUTHORIZED_MAC[i]);
    }
    Serial.println();
  }

  // LEDs
  pinMode(LED_GREEN, OUTPUT); digitalWrite(LED_GREEN, LOW);
  pinMode(LED_RED, OUTPUT); digitalWrite(LED_RED, LOW);

  // Display init
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed - continuing without display");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);
    display.println("ESPNOW Receiver");
    display.display();
  }

  // WiFi station
  WiFi.mode(WIFI_STA);
  
  // Connect to WiFi for HTTP communication
  connectWiFi();

  // Init ESP-NOW (can coexist with WiFi STA on same channel)
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    // halt
  } else {
    Serial.println("ESP-NOW initialized");
  }

  // Register callback
  esp_now_register_recv_cb(onDataRecv);

  // initial state: red on until first packet
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, HIGH);
  lastRxMillis = 0;
  lastScreenMillis = millis();
  lastHttpPostMillis = millis();
}

void loop() {
  unsigned long now = millis();

  // Check WiFi connection periodically (reconnect if needed)
  if (WiFi.status() != WL_CONNECTED && !wifiConnected) {
    // Try to reconnect every 30s
    static unsigned long lastWifiCheck = 0;
    if (now - lastWifiCheck > 30000) {
      lastWifiCheck = now;
      Serial.println("WiFi disconnected, attempting reconnect...");
      connectWiFi();
    }
  } else if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
  }

  // Timeout handling
  if (lastRxMillis == 0 || (now - lastRxMillis > TIMEOUT_MS)) {
    // NO DATA
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, HIGH);
    // show alert
    if (display.getBuffer()) {
      showAlertScreen();
    }
    // do not cycle screens
  } else {
    // Have recent data
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, LOW);

    // Cycle screens every 2s
    if (now - lastScreenMillis >= 2000) {
      lastScreenMillis = now;
      nextScreen();

      // Compose screen based on screenIndex and latest reading
      // latest reading is at buffer index (bufHead-1)
      if (bufCount > 0) {
        int lastIndex = (bufHead - 1 + BUF_SIZE) % BUF_SIZE;
        Reading r = buffer[lastIndex];
        switch (screenIndex) {
          case 0: { // NVL
            String v = String(r.nivel);
            showValueScreen("NVL", v, "%");
            if (lastScreenLogged != 0) { Serial.println("Tela -> NVL"); lastScreenLogged = 0; }
            break;
          }
          case 1: { // TMP
            String v = String(r.temp,1);
            showValueScreen("TMP", v, "C");
            if (lastScreenLogged != 1) { Serial.println("Tela -> TMP"); lastScreenLogged = 1; }
            break;
          }
          case 2: { // UMD
            String v = String(r.umd);
            showValueScreen("UMD", v, "%");
            if (lastScreenLogged != 2) { Serial.println("Tela -> UMD"); lastScreenLogged = 2; }
            break;
          }
          case 3: { // LUX
            String v = String(r.lux);
            showValueScreen("LUX", v, " ");
            if (lastScreenLogged != 3) { Serial.println("Tela -> LUX"); lastScreenLogged = 3; }
            break;
          }
          case 4: { // PRS
            String v = (r.prs ? "PRESENTE" : "AUSENTE");
            showValueScreen("PRS", v, " ");
            if (lastScreenLogged != 4) { Serial.println("Tela -> PRS"); lastScreenLogged = 4; }
            break;
          }
        }
      }
    }

    // HTTP POST to backend periodically
    if (now - lastHttpPostMillis >= HTTP_POST_INTERVAL_MS) {
      lastHttpPostMillis = now;
      if (bufCount > 0) {
        int lastIndex = (bufHead - 1 + BUF_SIZE) % BUF_SIZE;
        Reading r = buffer[lastIndex];
        postToBackend(r);
      }
    }
  }

  // small delay to yield
  delay(10);
}
