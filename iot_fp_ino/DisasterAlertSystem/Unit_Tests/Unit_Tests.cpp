// ===================== UNIT TESTS FOR BOARD 1 =====================
void testMQ2Conversion() {
  Serial.println("=== MQ-2 Conversion Test ===");

  // Test raw ADC -> Rs
  int testRaw = 2000; // simulate ADC
  float Rs = calculateResistance(testRaw);
  Serial.print("Raw ADC: "); Serial.print(testRaw);
  Serial.print(" -> Rs: "); Serial.println(Rs);

  // Test ratio -> ppm
  Ro = 10.0; // test baseline
  float ratio = Rs / Ro;
  Serial.print("Ratio: "); Serial.println(ratio);
  Serial.print("LPG ppm: "); Serial.println(getLPGppm(ratio));
  Serial.print("CO ppm: "); Serial.println(getCOppm(ratio));
  Serial.print("Smoke ppm: "); Serial.println(getSmokeppm(ratio));
}

void testBatteryCalculation() {
  Serial.println("=== Battery Level Test ===");

  int testADC = ADC_MAX / 2; // midpoint
  int raw = testADC;
  float voltage = (raw * ADC_REF_VOLTAGE / ADC_MAX) * BATTERY_DIVIDER_RATIO;
  float percent = getBatteryLevel();
  Serial.print("Raw ADC: "); Serial.print(raw);
  Serial.print(" -> Voltage: "); Serial.print(voltage);
  Serial.print(" V, Percentage: "); Serial.println(percent);
}

void testAlertLogic() {
  Serial.println("=== Alert Logic Test ===");

  SensorHistory history;
  float temp = 45.0;
  float lpg = 0.5;
  float co = 0.6;
  float smoke = 0.2;
  bool flame = true;
  float hum = 15.0;

  auto alerts = checkAlerts(history, temp, lpg, co, smoke, flame, hum);
  Serial.print("Generated "); Serial.print(alerts.size()); Serial.println(" alerts:");
  for (auto &a : alerts) {
    Serial.print(a.type); Serial.print(" | ");
    Serial.print(a.msg); Serial.print(" | ");
    Serial.print(a.sev); Serial.print(" | val=");
    Serial.println(a.val);
  }
}

void testJSONSerialization() {
  Serial.println("=== JSON Serialization Test ===");

  std::vector<Alert> alerts;
  alerts.push_back(Alert("TEST", "Test Alert", "High", 123.4));
  
  StaticJsonDocument<256> doc;
  JsonArray arr = doc.createNestedArray("alerts");
  fillJsonAlerts(arr, alerts);

  String output;
  serializeJson(doc, output);
  Serial.println("JSON Output:");
  Serial.println(output);
}

void testNormalization() {
  Serial.println("=== Normalization Test ===");

  Serial.println(normalize(25.0, 20.0, 40.0)); // expect 0.25
  Serial.println(normalize(5.0, 0.0, 10.0));   // expect 0.5
  Serial.println(normalize(15.0, 0.0, 10.0));  // clamp to 1
}


// ===================== UNIT TESTS FOR BOARD 2 =====================
void testWaterLevel() {
    Serial.println("=== Water Level Test ===");
    int testVals[] = {100, 500, 1200, 1800};
    for (int val : testVals) {
        String status = (val < DRY) ? "Dry" :
                        (val < SHALLOW) ? "Shallow" :
                        (val < RISING_WATER) ? "Rising" : "Deep";
        Serial.printf("WaterVal=%d → Status=%s\n", val, status.c_str());
    }
}

void testRainDetection() {
    Serial.println("=== Rain Detection Test ===");
    int testVals[] = {rainThreshold + 50, rainThreshold - 50, rainThreshold - 200};
    rainCounter = 0;
    for (int val : testVals) {
        bool detected = stableRainDetected(val);
        Serial.printf("RainVal=%d → Detected=%s (Counter=%d)\n", val, detected ? "Yes" : "No", rainCounter);
    }
}

void testThunderDetection() {
    Serial.println("=== Thunder Detection Test ===");
    int testVals[] = {thunderThreshold - 50, thunderThreshold + 50, thunderThreshold + 200};
    thunderCounter = 0;
    for (int val : testVals) {
        bool detected = stableThunderDetected(val);
        Serial.printf("SoundVal=%d → Detected=%s (Counter=%d)\n", val, detected ? "Yes" : "No", thunderCounter);
    }
}

void testLightningDetection() {
    Serial.println("=== Lightning Detection Test ===");
    int testVals[] = {lightningThreshold - 10, lightningThreshold + 10, lightBaseline};
    for (int val : testVals) {
        bool detected = (val < lightningThreshold);
        Serial.printf("LightVal=%d → Detected=%s\n", val, detected ? "Yes" : "No");
    }
}

void testBME280Readings() {
    Serial.println("=== BME280 Sensor Test ===");
    float temp = bme.readTemperature();
    float pressure = bme.readPressure() / 100.0F;
    float humidity = bme.readHumidity();

    Serial.printf("Temperature=%.2f°C | Pressure=%.2f hPa | Humidity=%.2f%%\n", temp, pressure, humidity);
}

void testSensorStability() {
    Serial.println("=== Sensor Stability Test (simulated multiple reads) ===");
    for (int i = 0; i < 5; i++) {
        int waterVal = random(0, 2000);
        int rainVal = random(rainThreshold - 100, rainThreshold + 100);
        int soundVal = random(thunderThreshold - 50, thunderThreshold + 50);
        int lightVal = random(0, 1023);
        Serial.printf("[%d] Water=%d Rain=%d Sound=%d Light=%d\n", i, waterVal, rainVal, soundVal, lightVal);
        Serial.printf("WaterStatus=%s, Rain=%s, Thunder=%s, Lightning=%s\n",
                      (waterVal < DRY) ? "Dry" :
                      (waterVal < SHALLOW) ? "Shallow" :
                      (waterVal < RISING_WATER) ? "Rising" : "Deep",
                      stableRainDetected(rainVal) ? "Yes" : "No",
                      stableThunderDetected(soundVal) ? "Yes" : "No",
                      (lightVal < lightningThreshold) ? "Yes" : "No");
        delay(500);
    }
}

void testPressureAnomalies() {
  Serial.println("=== Pressure Anomaly Test ===");

  float pressures[] = {1010, 1000, 990, 980, 1020};
  for (float p : pressures) {
    auto alerts = checkPressureAnomalies(p);
    Serial.printf("Pressure=%.2f → %d alerts\n", p, (int)alerts.size());
    for (auto &a : alerts)
      Serial.printf("  %s | %s | %s | %.2f\n", a.type.c_str(), a.msg.c_str(),
                    a.sev.c_str(), a.val);
  }
}

void testJSONSerialization() {
  Serial.println("=== JSON Serialization Test ===");

  std::vector<Alert> alerts;
  alerts.push_back(Alert("TEST", "Test Alert", "High", 123.4));

  StaticJsonDocument<256> doc;
  JsonArray arr = doc.createNestedArray("alerts");
  fillJsonAlerts(arr, alerts);

  String output;
  serializeJson(doc, output);
  Serial.println("JSON Output:");
  Serial.println(output);
}


// ===================== UNIT TESTS FOR BOARD 3 =====================
void testRainSensor() {
    Serial.println("=== Rain Sensor Test ===");
    int testVals[] = {RAIN_THRESHOLD + 50, RAIN_THRESHOLD - 50, RAIN_THRESHOLD - 200};
    for (int val : testVals) {
        bool detected = val < RAIN_THRESHOLD;
        Serial.printf("RainVal=%d → Detected=%s\n", val, detected ? "Yes" : "No");
    }
}

void testDHT11() {
    Serial.println("=== DHT11 Test ===");
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    float hi = isnan(temp) || isnan(hum) ? NAN : heatIndexC(temp, hum);
    Serial.printf("Temp=%.2f°C | Humidity=%.2f%% | HeatIndex=%.2f°C\n", temp, hum, hi);
}

void testAccelerometer() {
    Serial.println("=== Accelerometer Test ===");
    int rawX = analogRead(PIN_X);
    int rawY = analogRead(PIN_Y);
    int rawZ = analogRead(PIN_Z);

    float gX = readAccelG(rawX, baselineX);
    float gY = readAccelG(rawY, baselineY);
    float gZ = readAccelG(rawZ, baselineZ);

    float mag = computeMagnitude(gX, gY, gZ);
    float richter = computeRichter(mag);

    Serial.printf("RawX=%d RawY=%d RawZ=%d → Mag=%.2f | Richter=%.2f\n",
                  rawX, rawY, rawZ, mag, richter);
}

void testBME280Pressure() {
    Serial.println("=== BME280 Pressure Test ===");
    float p = bme.readPressure() / 100.0f; // hPa
    Serial.printf("Pressure=%.2f hPa\n", p);
}

void testBattery() {
    Serial.println("=== Battery Test ===");
    float battery = getBatteryLevel();
    Serial.printf("Battery=%.2f%%\n", battery);
}

void testAlertsSimulation() {
    Serial.println("=== Alerts Simulation ===");
    float testEMA = 2.0, testRichter = 3.6;
    float testTemp = 42.0, testHum = 85.0, testHI = 45.0;
    float testPressure = 995.0, testDP = -0.7;
    int testRain = 500; bool rainDetected = true;

    auto alerts = checkAlerts(testEMA, testRichter, testTemp, testHum, testHI,
                              testPressure, testDP, testRain, rainDetected);
    for (auto &a : alerts) {
        Serial.printf("ALERT → Type: %s | Msg: %s | Sev: %s | Val: %.2f\n",
                      a.type.c_str(), a.msg.c_str(), a.sev.c_str(), a.val);
    }
}

// ======= Simple LoRa Sending Unit Test =======
void testLoRaSimple() {
    Serial.println("=== Simple LoRa Test ===");

    // Mock JSON payload from a sensor board
    String mockPayload = "{\"id\":3,\"on\":true,\"up\":3600,\"bat\":85,"
                         "\"sensors\":{\"t\":38.5,\"hum\":60},"
                         "\"alerts\":[{\"type\":\"HEATWAVE\",\"msg\":\"High temp\",\"sev\":\"High\",\"val\":38.5}]}";

    // Call the LoRa packet handler directly
    handleLoRaPacket(mockPayload, -65, 7.5);

    // Check updated board
    int idx = getBoardIndex(3);
    Serial.println("Board 3 data after LoRa packet:");
    Serial.printf("  Online: %d\n", boards[idx].online);
    Serial.printf("  Uptime: %lu\n", boards[idx].uptime);
    Serial.printf("  Battery: %d\n", boards[idx].battery);

    // Print sensors
    Serial.println("  Sensor readings:");
    for (JsonPair kv : boards[idx].sensorDoc.as<JsonObject>()) {
        Serial.printf("    %s: %.2f\n", kv.key().c_str(), (float)kv.value().as<float>());
    }

    // Print alerts
    if (boards[idx].alertCount > 0) {
        Serial.println("  Alerts:");
        for (int i = 0; i < boards[idx].alertCount; i++) {
            Alert a = boards[idx].alerts[i];
            Serial.printf("    Type=%s, Msg=%s, Sev=%s, Val=%.2f\n",
                          a.type.c_str(), a.msg.c_str(), a.sev.c_str(), a.val);
        }
    } else {
        Serial.println("  Alerts: None");
    }

    Serial.println("=== Simple LoRa Test Complete ===");
}


// ===================== UNIT TESTS FOR BASE BOARD =====================
void testAESDecryption() {
    Serial.println("=== AES + Base64 Decryption Test ===");
    String plaintext = "{\"test\":123}";
    // Normally you'd use encryptPayload from sensor board
    String encrypted = plaintext; // replace with actual encrypted string if available
    String decrypted = decryptPayload(encrypted);
    Serial.printf("Original: %s\nDecrypted: %s\n", plaintext.c_str(), decrypted.c_str());
}

void testBoardIndexManagement() {
    Serial.println("=== Board Index Management Test ===");
    int idx1 = getBoardIndex(1);
    int idx2 = getBoardIndex(2);
    int idx3 = getBoardIndex(1); // should return idx1
    Serial.printf("Board 1 index: %d, Board 2 index: %d, Re-fetch Board 1 index: %d\n",
                  idx1, idx2, idx3);
}

void testUpdateBoardFromJson() {
    Serial.println("=== Update Board From JSON Test ===");
    String payload = "{\"id\":3,\"on\":true,\"up\":3600,\"bat\":85,\"sensors\":{\"t\":25.4,\"hum\":60},\"alerts\":[{\"type\":\"HEATWAVE\",\"msg\":\"Extreme heat\",\"sev\":\"High\",\"val\":42}]}";
    updateBoardFromJson(payload, -70, 5.5);

    int idx = getBoardIndex(3);
    Serial.printf("Board 3 online=%d, uptime=%lu, battery=%d\n",
                  boards[idx].online, boards[idx].uptime, boards[idx].battery);
    Serial.printf("Sensor t=%.2f, hum=%.2f\n",
                  (float)boards[idx].sensorDoc["t"], (float)boards[idx].sensorDoc["hum"]);
    if (boards[idx].alertCount > 0) {
        Alert a = boards[idx].alerts[0];
        Serial.printf("Alert: type=%s, msg=%s, sev=%s, val=%.2f\n",
                      a.type.c_str(), a.msg.c_str(), a.sev.c_str(), a.val);
    }
}

void testLocalTimestamp() {
    Serial.println("=== Local Timestamp Test ===");
    String ts = getLocalTimeStamp();
    Serial.printf("Current timestamp: %s\n", ts.c_str());
}

void testHTTPSerialization() {
    Serial.println("=== HTTP JSON Serialization Test ===");
    // simulate GET /boards
    handleGetBoards();
    // simulate GET /board?id=3
    server.arg("id") = "3";
    handleGetBoard();
}

void testLoRaParsing() {
    Serial.println("=== LoRa Packet Parsing Test ===");
    String payload = "{\"id\":2,\"on\":true,\"up\":1200,\"bat\":90,\"sensors\":{\"wLevel\":70}}";
    handleLoRaPacket(payload, -65, 7.0);
    int idx = getBoardIndex(2);
    Serial.printf("Board 2 online=%d, uptime=%lu, battery=%d, sensor wLevel=%.2f\n",
                  boards[idx].online, boards[idx].uptime, boards[idx].battery,
                  (float)boards[idx].sensorDoc["wLevel"]);
}

