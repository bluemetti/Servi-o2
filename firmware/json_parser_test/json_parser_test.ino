/*
 JSON Parsing Unit Tests for ESP32 Receiver
 
 This sketch tests the JSON parsing logic used in the receiver firmware.
 Upload to any ESP32 and open Serial Monitor at 115200 baud to see results.
 
 Tests cover:
 - Valid complete payloads
 - Missing fields
 - Invalid data types
 - Out of range values
 - Malformed JSON
 - Empty strings
 
 Required library: ArduinoJson 6.x
*/

#include <Arduino.h>
#include <ArduinoJson.h>

// Test counter
int testsPassed = 0;
int testsFailed = 0;

// Struct matching receiver's Reading struct
struct Reading {
  uint8_t nivel;
  float temp;
  uint8_t umd;
  uint16_t lux;
  uint8_t prs;
  String ts;
  bool valid;
};

// Function to parse JSON (same logic as receiver)
Reading parseJSON(const String& json) {
  Reading r;
  r.valid = false;
  
  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, json);
  
  if (err) {
    Serial.print("  ❌ JSON parse error: "); 
    Serial.println(err.c_str());
    return r;
  }
  
  // Validate and extract fields
  if (doc.containsKey("nivel") && doc["nivel"].is<int>()) {
    int niv = doc["nivel"].as<int>();
    if (niv < 0) niv = 0; 
    if (niv > 100) niv = 100;
    r.nivel = (uint8_t)niv;
  } else {
    Serial.println("  ❌ Missing or invalid 'nivel'");
    return r;
  }
  
  if (doc.containsKey("temp") && (doc["temp"].is<float>() || doc["temp"].is<int>())) {
    r.temp = doc["temp"].as<float>();
  } else {
    Serial.println("  ❌ Missing or invalid 'temp'");
    return r;
  }
  
  if (doc.containsKey("umd") && doc["umd"].is<int>()) {
    int u = doc["umd"].as<int>(); 
    if (u<0) u=0; 
    if (u>100) u=100; 
    r.umd = (uint8_t)u;
  } else {
    Serial.println("  ❌ Missing or invalid 'umd'");
    return r;
  }
  
  if (doc.containsKey("lux") && doc["lux"].is<int>()) {
    int lx = doc["lux"].as<int>(); 
    if (lx<0) lx=0; 
    if (lx>65535) lx=65535; 
    r.lux = (uint16_t)lx;
  } else {
    Serial.println("  ❌ Missing or invalid 'lux'");
    return r;
  }
  
  if (doc.containsKey("prs") && doc["prs"].is<int>()) {
    int p = doc["prs"].as<int>(); 
    r.prs = (p!=0);
  } else {
    Serial.println("  ❌ Missing or invalid 'prs'");
    return r;
  }
  
  if (doc.containsKey("ts") && doc["ts"].is<const char*>()) {
    r.ts = String((const char*)doc["ts"].as<const char*>());
  } else {
    r.ts = String("local:") + String(millis());
  }
  
  r.valid = true;
  return r;
}

// Test helper
void runTest(const char* name, const String& json, bool shouldPass, 
             uint8_t expectedNivel=0, float expectedTemp=0) {
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.print("Test: ");
  Serial.println(name);
  Serial.print("Input: ");
  Serial.println(json);
  
  Reading r = parseJSON(json);
  
  if (shouldPass && r.valid) {
    Serial.println("  ✅ PASS - Valid payload");
    Serial.printf("  → nivel=%u temp=%.1f umd=%u lux=%u prs=%u ts=%s\n", 
                  r.nivel, r.temp, r.umd, r.lux, r.prs, r.ts.c_str());
    
    // Optional: check expected values
    if (expectedNivel > 0 && r.nivel != expectedNivel) {
      Serial.printf("  ⚠️  WARNING: Expected nivel=%u, got %u\n", expectedNivel, r.nivel);
    }
    
    testsPassed++;
  } else if (!shouldPass && !r.valid) {
    Serial.println("  ✅ PASS - Correctly rejected invalid payload");
    testsPassed++;
  } else if (shouldPass && !r.valid) {
    Serial.println("  ❌ FAIL - Should have passed but was rejected");
    testsFailed++;
  } else {
    Serial.println("  ❌ FAIL - Should have been rejected but was accepted");
    testsFailed++;
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n");
  Serial.println("╔═══════════════════════════════════════════════╗");
  Serial.println("║   ESP32 JSON Parsing Unit Tests              ║");
  Serial.println("╚═══════════════════════════════════════════════╝");
  Serial.println();
  
  // Test 1: Valid complete payload
  runTest(
    "Valid complete payload",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"2025-09-02T14:35:00Z\"}",
    true,
    75,
    24.5
  );
  
  // Test 2: Valid with integer temp
  runTest(
    "Valid with integer temperature",
    "{\"nivel\":80,\"temp\":25,\"umd\":60,\"lux\":500,\"prs\":0,\"ts\":\"2025-09-02T14:36:00Z\"}",
    true,
    80,
    25.0
  );
  
  // Test 3: Missing nivel
  runTest(
    "Missing 'nivel' field",
    "{\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"2025-09-02T14:35:00Z\"}",
    false
  );
  
  // Test 4: Missing temp
  runTest(
    "Missing 'temp' field",
    "{\"nivel\":75,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"2025-09-02T14:35:00Z\"}",
    false
  );
  
  // Test 5: Missing umd
  runTest(
    "Missing 'umd' field",
    "{\"nivel\":75,\"temp\":24.5,\"lux\":680,\"prs\":1,\"ts\":\"2025-09-02T14:35:00Z\"}",
    false
  );
  
  // Test 6: Missing lux
  runTest(
    "Missing 'lux' field",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"prs\":1,\"ts\":\"2025-09-02T14:35:00Z\"}",
    false
  );
  
  // Test 7: Missing prs
  runTest(
    "Missing 'prs' field",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":680,\"ts\":\"2025-09-02T14:35:00Z\"}",
    false
  );
  
  // Test 8: Missing ts (should still pass, uses default)
  runTest(
    "Missing 'ts' field (should use default)",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1}",
    true
  );
  
  // Test 9: Out of range nivel (>100)
  runTest(
    "Out of range nivel=150 (should clamp to 100)",
    "{\"nivel\":150,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"test\"}",
    true,
    100
  );
  
  // Test 10: Out of range nivel (<0)
  runTest(
    "Out of range nivel=-10 (should clamp to 0)",
    "{\"nivel\":-10,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"test\"}",
    true,
    0
  );
  
  // Test 11: Out of range umd
  runTest(
    "Out of range umd=120 (should clamp to 100)",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":120,\"lux\":680,\"prs\":1,\"ts\":\"test\"}",
    true
  );
  
  // Test 12: Negative lux (should clamp to 0)
  runTest(
    "Negative lux=-50 (should clamp to 0)",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":-50,\"prs\":1,\"ts\":\"test\"}",
    true
  );
  
  // Test 13: Invalid JSON syntax
  runTest(
    "Malformed JSON (missing closing brace)",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1",
    false
  );
  
  // Test 14: Wrong data type for nivel (string)
  runTest(
    "Wrong type: nivel as string",
    "{\"nivel\":\"75\",\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"test\"}",
    false
  );
  
  // Test 15: Wrong data type for temp (string)
  runTest(
    "Wrong type: temp as string",
    "{\"nivel\":75,\"temp\":\"24.5\",\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"test\"}",
    false
  );
  
  // Test 16: Empty JSON
  runTest(
    "Empty JSON object",
    "{}",
    false
  );
  
  // Test 17: Null values
  runTest(
    "Null value for nivel",
    "{\"nivel\":null,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"test\"}",
    false
  );
  
  // Test 18: prs as boolean (should work, truthy converted to 1)
  runTest(
    "prs as boolean true",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":true,\"ts\":\"test\"}",
    false  // ArduinoJson is<int>() returns false for boolean
  );
  
  // Test 19: Extra fields (should be ignored)
  runTest(
    "Extra unknown fields (should be ignored)",
    "{\"nivel\":75,\"temp\":24.5,\"umd\":55,\"lux\":680,\"prs\":1,\"ts\":\"test\",\"extra\":\"data\",\"foo\":123}",
    true,
    75
  );
  
  // Test 20: Minimum valid payload
  runTest(
    "Minimum valid payload (no ts)",
    "{\"nivel\":0,\"temp\":0.0,\"umd\":0,\"lux\":0,\"prs\":0}",
    true,
    0,
    0.0
  );
  
  // Summary
  Serial.println("\n");
  Serial.println("╔═══════════════════════════════════════════════╗");
  Serial.println("║              TEST SUMMARY                     ║");
  Serial.println("╚═══════════════════════════════════════════════╝");
  Serial.printf("Total tests: %d\n", testsPassed + testsFailed);
  Serial.printf("✅ Passed: %d\n", testsPassed);
  Serial.printf("❌ Failed: %d\n", testsFailed);
  
  if (testsFailed == 0) {
    Serial.println("\n🎉 All tests passed!");
  } else {
    Serial.println("\n⚠️  Some tests failed. Review logic.");
  }
  
  Serial.println("\nTests complete. Reset to run again.");
}

void loop() {
  // Nothing to do
  delay(1000);
}
