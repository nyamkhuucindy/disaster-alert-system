#include "LoRaHandler_Board2.h"
#include <SPI.h>
#include <LoRa.h>
#include <ArduinoJson.h>
#include "Encryption_Board2.h"
#include "AlertManager_Board2.h"

#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_FREQ 433E6

static int boardId = 2;

void initLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }
  Serial.println("LoRa OK");
}

void sendLoRaEvent(const SensorReadings& s, float battery) {
  StaticJsonDocument<512> doc;
  doc["id"] = boardId;
  doc["on"] = true;
  doc["up"] = millis() / 1000;
  doc["bat"] = battery;

  JsonObject sensors = doc.createNestedObject("sensors");
  sensors["wat"] = s.waterVal;
  sensors["r"] = s.rainVal;
  sensors["li"] = s.lightVal;
  sensors["th"] = s.soundVal;
  sensors["t"] = s.temp;
  sensors["p"] = s.pressure;
  sensors["hum"] = s.humidity;

  String sensorPayload;
  serializeJson(doc, sensorPayload);
  String encryptedSensor = encryptPayload(sensorPayload);

  LoRa.beginPacket();
  LoRa.print(encryptedSensor);
  LoRa.endPacket();
  Serial.println("LoRa SENT (sensors, encrypted): " + encryptedSensor);

  delay(100);

  auto alertsVec = checkAlerts(s);
  if (!alertsVec.empty()) {
    StaticJsonDocument<1024> alertDoc;
    alertDoc["id"] = boardId;
    JsonArray alertsArr = alertDoc.createNestedArray("alerts");
    fillJsonAlerts(alertsArr, alertsVec);

    String alertsPayload;
    serializeJson(alertDoc, alertsPayload);
    String encryptedAlerts = encryptPayload(alertsPayload);

    LoRa.beginPacket();
    LoRa.print(encryptedAlerts);
    LoRa.endPacket();
    Serial.println("LoRa SENT (alerts, encrypted): " + encryptedAlerts);

    triggerAlertSignal(); // trigger local buzzer and LED
  }
}

void receiveLoRaUpdate() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) incoming += (char)LoRa.read();
    Serial.println("LoRa received: " + incoming);

    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, incoming);
    if (err) {
      Serial.println("JSON parse error");
      return;
    }

    int id = doc["boardId"] | -1;
    String sensor = doc["sensor"] | "";
    float val = doc["val"] | NAN;
    String sev = doc["sev"] | "";

    extern float tempHighThreshold, tempLowThreshold;
    extern float humidityHighThreshold, humidityLowThreshold;

    if (id == boardId && sensor != "" && !isnan(val)) {
      if (sensor == "temp" && sev == "High") tempHighThreshold = val;
      else if (sensor == "temp" && sev == "Low") tempLowThreshold = val;
      else if (sensor == "hum" && sev == "Low") humidityLowThreshold = val;
      else if (sensor == "hum" && sev == "High") humidityHighThreshold = val;

      Serial.printf("Updated %s threshold to %.2f (sev=%s)\n",
                    sensor.c_str(), val, sev.c_str());
    }
  }
}
