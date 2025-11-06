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
