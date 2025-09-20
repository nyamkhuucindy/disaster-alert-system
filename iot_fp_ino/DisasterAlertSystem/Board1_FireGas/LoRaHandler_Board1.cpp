#include "LoRaHandler_Board1.h"
#include <ArduinoJson.h>

const int buzzerPin = 6;       // KY-006 buzzer
const int ledRedPin = 7;       // KY-016 red channel

LoRaHandler::LoRaHandler(int cs, int rst, int dio0, long freq, int boardId)
    : _cs(cs), _rst(rst), _dio0(dio0), _freq(freq), _boardId(boardId) {}

void LoRaHandler::begin() {
    SPI.begin();
    LoRa.setPins(_cs, _rst, _dio0);

    if (!LoRa.begin(_freq)) {
        Serial.println("LoRa init failed!");
        while (1) delay(1000);
    }
    Serial.println("LoRa initialized");
}

void LoRaHandler::setAESKey(const byte* key, size_t keySize) {
    _enc.setKey(key, keySize);
}

void LoRaHandler::sendSensorData(bool flame, float temp, float humidity,
                                 float lpg, float co, float smoke, float battery,
                                 float lastTemp, float lastLpg,
                                 float lastCo, float lastSmoke, bool lastFlame,
                                 float tempHigh, float tempLow,
                                 float humHigh, float humLow) {
    StaticJsonDocument<512> doc;
    doc["id"] = _boardId;
    doc["on"] = true;
    doc["up"] = millis() / 1000;
    doc["bat"] = battery;

    JsonObject sensors = doc.createNestedObject("sensors");
    sensors["temp"] = temp;
    sensors["hum"] = humidity;
    sensors["lpg"] = lpg;
    sensors["co"] = co;
    sensors["smoke"] = smoke;
    sensors["flame"] = flame;

    JsonObject thresholds = doc.createNestedObject("thresholds");
    thresholds["tempHigh"] = tempHigh;
    thresholds["tempLow"] = tempLow;
    thresholds["humHigh"] = humHigh;
    thresholds["humLow"] = humLow;

    String out;
    serializeJson(doc, out);

    String encrypted = _enc.encrypt(out);

    LoRa.beginPacket();
    LoRa.print(encrypted);
    LoRa.endPacket();
}

void LoRaHandler::receiveUpdates(float &tempHigh, float &tempLow,
                                 float &humHigh, float &humLow) {
    int packetSize = LoRa.parsePacket();
    if (packetSize == 0) return;

    String payload;
    while (LoRa.available()) payload += (char)LoRa.read();

    String decrypted = _enc.decrypt(payload);
    Serial.println("LoRa Update: " + decrypted);

    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, decrypted)) return;

    if (doc["cmd"] == "setThreshold") {
        String sensor = doc["sensor"];
        float val = doc["val"];
        String sev = doc["sev"];

        if (sensor == "tempHigh") tempHigh = val;
        else if (sensor == "tempLow") tempLow = val;
        else if (sensor == "humHigh") humHigh = val;
        else if (sensor == "humLow") humLow = val;
    }
}
