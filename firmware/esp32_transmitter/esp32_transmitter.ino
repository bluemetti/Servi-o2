/*
 ESP32 Transmitter (Sensor Collector) - ESPNOW sender
 - WiFi Station mode
 - Read sensors: HC-SR04 (ultrasonic), DHT22 (temp/humidity), LDR (luminosity), PIR (presence)
 - Calculate tank level (%) from ultrasonic distance
 - Format JSON payload with timestamp
 - Send via ESP-NOW to configured receiver MAC
 - Serial logs for debugging

 Required libraries:
 - ArduinoJson (6.x)
 - DHT sensor library (Adafruit DHT)
 - ESP32 Arduino core with esp_now

 Pinout (adjust as needed):
 - HC-SR04: TRIG=5, ECHO=18
 - DHT22: DATA=4
 - LDR: Analog GPIO34 (ADC1_CH6)
 - PIR: GPIO14
 - LED status: GPIO2 (onboard)

 Tank dimensions (example, adjust to your tank):
 - TANK_HEIGHT_CM = 50 cm (empty = sensor at 50cm, full = sensor at 5cm)
 - MIN_DISTANCE_CM = 5 cm (100% full)
 - MAX_DISTANCE_CM = 50 cm (0% empty)
*/

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <ArduinoJson.h>
#include <DHT.h>

// ---------- Pin Configuration ----------
#define TRIG_PIN 5
#define ECHO_PIN 18
#define DHT_PIN 4
#define LDR_PIN 34
#define PIR_PIN 14
#define LED_PIN 2

// ---------- Sensor Configuration ----------
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);

// Tank level config (adjust to your tank)
const float TANK_HEIGHT_CM = 50.0;   // total tank height
const float MIN_DISTANCE_CM = 5.0;   // distance when full (100%)
const float MAX_DISTANCE_CM = 50.0;  // distance when empty (0%)

// ---------- ESPNOW Configuration ----------
// Receiver MAC address (change to your receiver's MAC)
// Format: {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}
uint8_t receiverMAC[] = {0x24, 0x0A, 0xC4, 0x12, 0x34, 0x56}; // CHANGE THIS

// Peer info
esp_now_peer_info_t peerInfo;

// ---------- Timing ----------
const unsigned long SEND_INTERVAL_MS = 5000; // send every 5 seconds
unsigned long lastSendMillis = 0;

// ---------- Sensor readings ----------
struct SensorData {
  uint8_t nivel;   // 0-100%
  float temp;      // °C
  uint8_t umd;     // 0-100%
  uint16_t lux;    // 0-4095 (ADC raw)
  uint8_t prs;     // 0 or 1
  String ts;       // ISO timestamp (simplified)
};

// ---------- Functions ----------

// Read ultrasonic distance in cm
float readUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  if (duration == 0) return -1; // timeout
  
  float distance = (duration * 0.0343) / 2.0; // cm
  return distance;
}

// Convert distance to level percentage
uint8_t distanceToLevel(float distance) {
  if (distance < 0) return 0; // error
  if (distance <= MIN_DISTANCE_CM) return 100; // full
  if (distance >= MAX_DISTANCE_CM) return 0;   // empty
  
  // Linear mapping
  float percent = 100.0 * (MAX_DISTANCE_CM - distance) / (MAX_DISTANCE_CM - MIN_DISTANCE_CM);
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  return (uint8_t)percent;
}

// Read all sensors and populate struct
SensorData readSensors() {
  SensorData data;
  
  // Ultrasonic -> nivel
  float dist = readUltrasonic();
  data.nivel = distanceToLevel(dist);
  
  // DHT22 -> temp & humidity
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  
  if (isnan(h) || isnan(t)) {
    // DHT read error, use default
    data.temp = 0.0;
    data.umd = 0;
  } else {
    data.temp = t;
    int humi = (int)h;
    if (humi < 0) humi = 0; if (humi > 100) humi = 100;
    data.umd = (uint8_t)humi;
  }
  
  // LDR -> luminosity (raw ADC 0-4095)
  int ldr = analogRead(LDR_PIN);
  if (ldr < 0) ldr = 0; if (ldr > 4095) ldr = 4095;
  data.lux = (uint16_t)ldr;
  
  // PIR -> presence
  int pir = digitalRead(PIR_PIN);
  data.prs = (pir == HIGH) ? 1 : 0;
  
  // Timestamp (simplified ISO-like)
  // For real RTC, integrate DS3231 or NTP sync
  unsigned long now = millis();
  data.ts = "local:" + String(now);
  
  return data;
}

// Create JSON payload
String createJSON(const SensorData &data) {
  StaticJsonDocument<256> doc;
  doc["nivel"] = data.nivel;
  doc["temp"] = data.temp;
  doc["umd"] = data.umd;
  doc["lux"] = data.lux;
  doc["prs"] = data.prs;
  doc["ts"] = data.ts;
  
  String output;
  serializeJson(doc, output);
  return output;
}

// ESP-NOW send callback
void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    Serial.println("TX: Success");
    digitalWrite(LED_PIN, HIGH);
    delay(50);
    digitalWrite(LED_PIN, LOW);
  } else {
    Serial.println("TX: Failed");
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("ESP32 Transmitter - Sensor Collector");
  
  // Pin modes
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // DHT sensor
  dht.begin();
  
  // WiFi station
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  Serial.print("Transmitter MAC: ");
  Serial.println(WiFi.macAddress());
  
  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  Serial.println("ESP-NOW initialized");
  
  // Register send callback
  esp_now_register_send_cb(onDataSent);
  
  // Register peer (receiver)
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
  Serial.println("Peer added");
  
  lastSendMillis = millis();
}

void loop() {
  unsigned long now = millis();
  
  if (now - lastSendMillis >= SEND_INTERVAL_MS) {
    lastSendMillis = now;
    
    // Read sensors
    SensorData data = readSensors();
    
    // Create JSON
    String json = createJSON(data);
    
    // Log
    Serial.print("Sending: ");
    Serial.println(json);
    
    // Send via ESP-NOW
    esp_err_t result = esp_now_send(receiverMAC, (uint8_t*)json.c_str(), json.length());
    
    if (result != ESP_OK) {
      Serial.println("Error sending data");
    }
  }
  
  delay(10); // small yield
}
