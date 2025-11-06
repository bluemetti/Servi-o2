ESP32 Receiver (Ground Station)

Overview
---------
This folder contains an Arduino sketch for an ESP32 that receives sensor data from a transmitter ESP32 (collector) via ESP-NOW, validates the sender MAC, parses incoming JSON payloads, stores readings in a small circular buffer, updates a last-reception marker, toggles LEDs on timeout, displays rotating screens on an SSD1306 128x64 OLED, and **sends data to a backend API via HTTP POST**.

**Architecture:**
```
ESP32 Transmitter (sensors) --[ESP-NOW]--> ESP32 Receiver --[HTTP/WiFi]--> Backend API --> InfluxDB --> Grafana
```

Features implemented (Passo 3 + Passo 5)
- Wi-Fi Station mode (for both ESP-NOW and HTTP communication)
- ESP-NOW receive callback
- MAC validation (only accepts packets from AUTHORIZED_MAC_STR)
- JSON payload parsing with validation (fields: nivel, temp, umd, lux, prs, ts)
- Circular buffer of last readings
- lastRxMillis updated on each valid packet
- Timeout detection (default 5s): lights RED LED and shows "SEM DADOS" on display
- On valid reception: GREEN LED on and resume screen cycle (2s per screen)
- **HTTP POST to backend API every 10 seconds with latest reading**
- **WiFi reconnection logic if connection drops**
- Serial logs for RX, screen changes, and HTTP POST results

Payload format expected (example JSON):
{"nivel":75,"temp":24.5,"umd":55,"lux":680,"prs":1,"ts":"2025-09-02T14:35:00Z"}

Wiring
------
- SSD1306 I2C OLED:
  - SDA -> ESP32 SDA (GPIO 21 default on many boards)
  - SCL -> ESP32 SCL (GPIO 22 default)
  - VCC -> 3.3V
  - GND -> GND
- LED_GREEN -> GPIO 2 (use resistor)
- LED_RED -> GPIO 15 (use resistor)

Adjust pins in the sketch if your wiring differs.

Libraries (install via Library Manager)
--------------------------------------
- ArduinoJson (6.x)
- Adafruit SSD1306
- Adafruit GFX

Configuration
-------------
1. **Copy config.h file and fill credentials:**
   ```bash
   cp config.h.example config.h  # if you don't have config.h yet
   ```
   
2. **Edit `config.h` with your settings:**
   - `WIFI_SSID` - Your WiFi network name
   - `WIFI_PASSWORD` - Your WiFi password
   - `BACKEND_URL` - URL of your backend API (e.g., "http://192.168.1.100:3000")
   - `BACKEND_ENDPOINT` - API endpoint path (default: "/api/readings")
   - `HTTP_POST_INTERVAL_MS` - How often to send data (default: 10000 = 10s)

3. **Edit `AUTHORIZED_MAC_STR` in `esp32_receiver.ino`:**
   - Set to the MAC address of your authorized collector (format: "AA:BB:CC:DD:EE:FF")

4. **Adjust pins if needed:**
   - LED_GREEN (default GPIO 2)
   - LED_RED (default GPIO 15)
   - TIMEOUT_MS (default 5000ms)

**IMPORTANT:** Add `config.h` to `.gitignore` to avoid committing WiFi credentials!

How to compile and upload
-------------------------
1. Open the Arduino IDE or PlatformIO.
2. Select the correct ESP32 board and COM/port.
3. Install required libraries.
4. Open `esp32_receiver.ino` and change `AUTHORIZED_MAC_STR`.
5. Compile and upload.

Testing on the circuit (Passo 4)
-------------------------------
- Power the ESP32 and connect the display and LEDs as described.
- Start serial monitor at 115200 baud.
- **Verify WiFi connection:** You should see "WiFi connected!" and the IP address.
- Send a test packet from your transmitter ESP32 (see transmitter firmware) with the authorized MAC.
- Observe logs like:
  ```
  RX: nivel=75% temp=24.5C umd=55% lux=680 prs=1 ts=2025-09-02T14:35:00Z
  Tela -> NVL
  HTTP POST OK: 200
  ```
- If no packets arrive for >5s you'll see "SEM DADOS" on the display and RED LED lit.
- **Backend integration:** Every 10 seconds, the ESP32 will POST the latest reading to your backend API. Check backend logs to confirm reception.

Next steps (Passos 5-7)
-----------------------
- Backend/API: create a small HTTP endpoint to accept POST JSON payloads and write to InfluxDB. The ESP32 transmitter (or this receiver, if you prefer) can POST readings.
- InfluxDB: create bucket and token; set retention policy.
- Grafana: connect to InfluxDB and build dashboards for NVL, TMP, UMD, LUX, PRS. Configure auto-refresh.
- Git: create branch `feat/robo-lab` and add firmware and backend code. Update top-level `README.md` with build and run instructions.

Notes & Assumptions
-------------------
- Chosen display: SSD1306 128x64 I2C for portability. If you need a different matrix type, replace display code with your library and mapping.
- Payload is assumed to be JSON to make parsing robust and extensible. If your transmitter uses a binary struct, modify the callback accordingly.

If you want, I can now:
- Add a transmitter example sketch that sends JSON via ESP-NOW.
- Create a minimal Node.js/Express backend that accepts POSTs and writes to InfluxDB with an example Docker compose.
- Create branch `feat/robo-lab` and add these files to the repo.
