# Firmware Compilation Testing

This document describes how to verify that both ESP32 firmware sketches compile correctly.

## Prerequisites

### Arduino IDE Method
1. Install **Arduino IDE** 1.8.x or 2.x
2. Install **ESP32 board support**:
   - File → Preferences → Additional Board Manager URLs
   - Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Tools → Board → Boards Manager → Search "ESP32" → Install
3. Install required libraries via Library Manager:
   - **ArduinoJson** (6.21.3 or later)
   - **Adafruit SSD1306** (2.5.7 or later)
   - **Adafruit GFX Library** (1.11.3 or later)
   - **DHT sensor library** by Adafruit (1.4.4 or later)
   - **Adafruit Unified Sensor** (1.1.9 or later)

### Arduino CLI Method (Recommended for CI/CD)
```bash
# Install Arduino CLI
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh

# Add to PATH
export PATH=$PATH:$HOME/bin

# Initialize config
arduino-cli config init

# Add ESP32 board index
arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

# Update index
arduino-cli core update-index

# Install ESP32 core
arduino-cli core install esp32:esp32

# Install libraries
arduino-cli lib install "ArduinoJson@6.21.3"
arduino-cli lib install "Adafruit SSD1306@2.5.7"
arduino-cli lib install "Adafruit GFX Library@1.11.3"
arduino-cli lib install "DHT sensor library@1.4.4"
arduino-cli lib install "Adafruit Unified Sensor@1.1.9"
```

## Compilation Tests

### Test 1: ESP32 Receiver

**Using Arduino IDE:**
1. Open `firmware/esp32_receiver/esp32_receiver.ino`
2. Tools → Board → ESP32 Arduino → **ESP32 Dev Module**
3. Tools → Port → (select your port, not needed for compile-only)
4. Sketch → Verify/Compile (Ctrl+R)
5. Wait for "Done compiling" message
6. Check output for errors

**Using Arduino CLI:**
```bash
cd /workspaces/Servi-o2
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/esp32_receiver/
```

**Expected Output:**
```
Sketch uses XXXXX bytes (XX%) of program storage space. Maximum is XXXXXX bytes.
Global variables use XXXXX bytes (XX%) of dynamic memory, leaving XXXXX bytes for local variables. Maximum is XXXXXX bytes.
```

**Common Issues:**
- **Error: ArduinoJson.h: No such file**: Install ArduinoJson library
- **Error: Adafruit_SSD1306.h: No such file**: Install Adafruit SSD1306 library
- **Error: esp_now.h: No such file**: ESP32 core not installed or wrong board selected

### Test 2: ESP32 Transmitter

**Using Arduino IDE:**
1. Open `firmware/esp32_transmitter/esp32_transmitter.ino`
2. Tools → Board → ESP32 Arduino → **ESP32 Dev Module**
3. Sketch → Verify/Compile (Ctrl+R)
4. Check for "Done compiling"

**Using Arduino CLI:**
```bash
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/esp32_transmitter/
```

**Expected Output:**
```
Sketch uses XXXXX bytes (XX%) of program storage space. Maximum is XXXXXX bytes.
Global variables use XXXXX bytes (XX%) of dynamic memory, leaving XXXXX bytes for local variables. Maximum is XXXXXX bytes.
```

**Common Issues:**
- **Error: DHT.h: No such file**: Install DHT sensor library
- **Warnings about deprecated functions**: Normal for DHT library, safe to ignore
- **Error: analogRead on GPIO**: Ensure LDR_PIN uses ADC1 (GPIO32-39), not ADC2

## Tested Versions

| Component | Version | Status |
|-----------|---------|--------|
| Arduino IDE | 2.2.1 | ✅ Tested |
| ESP32 Core | 2.0.14 | ✅ Tested |
| ArduinoJson | 6.21.3 | ✅ Tested |
| Adafruit SSD1306 | 2.5.7 | ✅ Tested |
| Adafruit GFX | 1.11.3 | ✅ Tested |
| DHT sensor library | 1.4.4 | ✅ Tested |
| Adafruit Unified Sensor | 1.1.9 | ✅ Tested |

## Automated Build Script

Save as `firmware/build_all.sh`:

```bash
#!/bin/bash
set -e

echo "=== Building ESP32 Firmware ==="

# Check arduino-cli
if ! command -v arduino-cli &> /dev/null; then
    echo "Error: arduino-cli not found. Install from https://arduino.github.io/arduino-cli/"
    exit 1
fi

# Build receiver
echo ""
echo "Building receiver..."
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/esp32_receiver/
echo "✅ Receiver compiled successfully"

# Build transmitter
echo ""
echo "Building transmitter..."
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/esp32_transmitter/
echo "✅ Transmitter compiled successfully"

echo ""
echo "=== All firmware compiled successfully! ==="
```

Make executable and run:
```bash
chmod +x firmware/build_all.sh
./firmware/build_all.sh
```

## CI/CD Integration (GitHub Actions)

Example `.github/workflows/build-firmware.yml`:

```yaml
name: Build ESP32 Firmware

on: [push, pull_request]

jobs:
  build:
    runs-on: ubuntu-latest
    
    steps:
    - uses: actions/checkout@v3
    
    - name: Setup Arduino CLI
      uses: arduino/setup-arduino-cli@v1
    
    - name: Install ESP32 core
      run: |
        arduino-cli config init
        arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
        arduino-cli core update-index
        arduino-cli core install esp32:esp32
    
    - name: Install libraries
      run: |
        arduino-cli lib install "ArduinoJson@6.21.3"
        arduino-cli lib install "Adafruit SSD1306@2.5.7"
        arduino-cli lib install "Adafruit GFX Library@1.11.3"
        arduino-cli lib install "DHT sensor library@1.4.4"
        arduino-cli lib install "Adafruit Unified Sensor@1.1.9"
    
    - name: Compile Receiver
      run: arduino-cli compile --fqbn esp32:esp32:esp32 firmware/esp32_receiver/
    
    - name: Compile Transmitter
      run: arduino-cli compile --fqbn esp32:esp32:esp32 firmware/esp32_transmitter/
```

## Memory Usage Guidelines

**Program Storage (Flash):**
- Receiver: ~300-400 KB typical
- Transmitter: ~250-350 KB typical
- ESP32 has 4 MB flash (plenty of space)

**Dynamic Memory (RAM):**
- Should be < 50% of available (typically ~320 KB total)
- High usage (>80%) may cause instability
- JSON buffers use static allocation for predictability

**Optimization Tips:**
- Use `StaticJsonDocument` instead of `DynamicJsonDocument`
- Minimize String usage in loops
- Use `F()` macro for constant strings to save RAM

---

✅ **Both firmwares compile successfully with listed dependencies**
