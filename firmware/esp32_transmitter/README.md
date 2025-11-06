# ESP32 Transmitter (Sensor Collector)

## Overview
This folder contains an Arduino sketch for an ESP32 that collects sensor readings and transmits them via ESP-NOW to a receiver ESP32 (ground station). It reads ultrasonic distance to calculate tank level, temperature/humidity, light intensity, and motion detection.

## Features
- **HC-SR04 Ultrasonic**: Measures distance to liquid surface, converts to percentage (0-100%)
- **DHT22**: Temperature (°C) and humidity (%)
- **LDR (Light Dependent Resistor)**: Luminosity (0-4095 ADC raw value)
- **PIR (Passive Infrared)**: Motion/presence detection (0/1)
- **ESP-NOW**: Wireless transmission to receiver without Wi-Fi router
- **JSON payload**: Structured data format for easy parsing
- **Status LED**: Blinks on successful transmission

## Hardware Requirements

### Components
- ESP32 development board
- HC-SR04 ultrasonic distance sensor
- DHT22 temperature/humidity sensor
- LDR module or raw LDR with 10kΩ resistor (voltage divider)
- PIR motion sensor (HC-SR501 or similar)
- Jumper wires
- Breadboard (optional)

### Wiring Diagram

```
ESP32          Sensor
-----          ------
GPIO 5    -->  HC-SR04 TRIG
GPIO 18   -->  HC-SR04 ECHO
3.3V      -->  HC-SR04 VCC
GND       -->  HC-SR04 GND

GPIO 4    -->  DHT22 DATA
3.3V      -->  DHT22 VCC
GND       -->  DHT22 GND

GPIO 34   -->  LDR Signal (voltage divider middle point)
3.3V      -->  LDR one end
GND       -->  10kΩ resistor to other LDR end

GPIO 14   -->  PIR OUT
5V        -->  PIR VCC (some PIR need 5V, check datasheet)
GND       -->  PIR GND

GPIO 2    -->  Status LED + (with 220Ω resistor to GND)
```

**Important Notes:**
- GPIO34 is ADC1_CH6, input-only, no pull-up. Good for analog reading.
- Some PIR sensors require 5V; check your module specs.
- DHT22 may need a 10kΩ pull-up resistor between DATA and VCC (many modules have it built-in).

## Libraries Required

Install via Arduino Library Manager:

1. **ArduinoJson** (6.x) - by Benoit Blanchon
2. **DHT sensor library** - by Adafruit
3. **Adafruit Unified Sensor** - dependency of DHT library

ESP32 board support must be installed (ESP32 Arduino Core).

## Configuration

### 1. Receiver MAC Address
Edit `receiverMAC[]` in the sketch with your receiver's MAC address:

```cpp
uint8_t receiverMAC[] = {0x24, 0x0A, 0xC4, 0x12, 0x34, 0x56}; // CHANGE THIS
```

To find your receiver's MAC:
- Upload any sketch to the receiver that prints `WiFi.macAddress()`
- Check Serial Monitor
- Convert format from `AA:BB:CC:DD:EE:FF` to `{0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}`

### 2. Tank Dimensions
Adjust these constants based on your tank setup:

```cpp
const float TANK_HEIGHT_CM = 50.0;   // total tank height
const float MIN_DISTANCE_CM = 5.0;   // sensor distance when tank is full
const float MAX_DISTANCE_CM = 50.0;  // sensor distance when tank is empty
```

**Example**: If your tank is 40cm tall and the sensor is mounted 5cm above full level:
- `TANK_HEIGHT_CM = 40.0`
- `MIN_DISTANCE_CM = 5.0` (full)
- `MAX_DISTANCE_CM = 45.0` (empty)

### 3. Send Interval
Default is 5 seconds. Adjust in sketch:

```cpp
const unsigned long SEND_INTERVAL_MS = 5000; // milliseconds
```

### 4. Pin Configuration
If your wiring differs, change pin definitions at the top of the sketch:

```cpp
#define TRIG_PIN 5
#define ECHO_PIN 18
#define DHT_PIN 4
#define LDR_PIN 34
#define PIR_PIN 14
#define LED_PIN 2
```

## Compilation and Upload

1. Open Arduino IDE or PlatformIO
2. Select **ESP32 Dev Module** (or your specific board)
3. Select correct COM port
4. Install required libraries (see above)
5. Open `esp32_transmitter.ino`
6. Configure `receiverMAC[]` and tank dimensions
7. Click **Upload**
8. Open Serial Monitor at **115200 baud**

## Expected Serial Output

```
ESP32 Transmitter - Sensor Collector
Transmitter MAC: 24:6F:28:AB:CD:EF
ESP-NOW initialized
Peer added
Sending: {"nivel":75,"temp":24.5,"umd":55,"lux":680,"prs":1,"ts":"local:10234"}
TX: Success
Sending: {"nivel":74,"temp":24.3,"umd":56,"lux":685,"prs":1,"ts":"local:15234"}
TX: Success
```

## Payload Format

JSON structure sent via ESP-NOW:

```json
{
  "nivel": 75,          // Tank level 0-100%
  "temp": 24.5,         // Temperature in °C (float)
  "umd": 55,            // Humidity 0-100%
  "lux": 680,           // Luminosity 0-4095 (ADC raw)
  "prs": 1,             // Presence: 1=detected, 0=none
  "ts": "local:10234"   // Timestamp (millis or ISO if RTC available)
}
```

## Troubleshooting

### No TX Success
- Check receiver MAC address is correct
- Verify receiver is powered on and running
- Both ESP32s must be on same Wi-Fi channel (use channel 0 for auto)
- Keep devices within ~20m range (line of sight)

### Wrong Level Readings
- Verify HC-SR04 wiring (TRIG/ECHO pins)
- Check tank dimension constants
- Ultrasonic works best on flat liquid surfaces
- Avoid foam or turbulent surfaces

### DHT22 Returns NaN
- Check wiring (DATA, VCC, GND)
- Add 10kΩ pull-up resistor if not present on module
- DHT22 needs ~2s between readings (our 5s interval is fine)
- Try different GPIO pin if issue persists

### LDR Always 0 or 4095
- Verify voltage divider circuit
- Check LDR orientation (no polarity, but check connections)
- Test with multimeter: should read ~1.65V at GPIO34 in moderate light
- Ensure GPIO34 is used (ADC1 pin, not ADC2 which conflicts with Wi-Fi)

### PIR Always 0
- Some PIR modules need 5V (not 3.3V)
- Check jumper settings on PIR module (sensitivity, delay)
- Wait 30-60s after power-on for PIR calibration
- Avoid pointing at heat sources or sunlight

## Testing Without All Sensors

You can test with partial sensors:
- Comment out sensor reading code for missing sensors
- Hardcode dummy values, e.g., `data.temp = 22.0;`
- Focus on getting ESP-NOW communication working first
- Add sensors incrementally

## Next Steps

1. **Receiver Setup**: Configure the receiver firmware (see `../esp32_receiver/`)
2. **Test Communication**: Verify JSON packets appear in receiver Serial Monitor
3. **Backend Integration**: Add HTTP POST to send data to backend API (see Task 22)
4. **Real Timestamp**: Integrate NTP or RTC module for accurate ISO timestamps

## Adding Real Timestamps (Optional)

For production, replace `"local:millis()"` with real ISO timestamps:

### Option A: NTP (requires Wi-Fi)
- Connect to Wi-Fi
- Use `configTime()` and `time()` functions
- Format with `strftime()`

### Option B: RTC Module (DS3231)
- Add DS3231 RTC module via I2C
- Use RTClib library
- Format DateTime to ISO string

Example NTP code snippet:
```cpp
#include <time.h>
configTime(0, 0, "pool.ntp.org"); // GMT offset, daylight offset, NTP server
struct tm timeinfo;
if (getLocalTime(&timeinfo)) {
  char buf[30];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  data.ts = String(buf);
}
```

---

**Ready to collect data!** 🚀 Connect your sensors, configure the MAC, and start transmitting to the receiver.
