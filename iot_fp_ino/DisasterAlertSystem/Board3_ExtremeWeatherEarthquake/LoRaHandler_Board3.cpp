#include "LoRaHandler_Board3.h"
#include "Encryption_Board3.h"
#include <LoRa.h>
#include <ArduinoJson.h>

#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_FREQ 433E6

static int boardId = 3;

void initLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }
  Serial.println("LoRa OK");
}

void sendLoRaEvent(const SensorData &data, const std::vector<Alert> &alerts) {
  StaticJsonDocument<512> doc;

  // node info
  doc["id"] = boardId;
  doc["on"] = true;
  doc["up"] = millis() / 1000;  // uptime
  doc["bat"] = data.battery;

  // sensor readings
  JsonObject sensors = doc.createNestedObject("sensors");
  sensors["mag"] = data.mag;
  sensors["ema"] = data.emaMag;
  sensors["richter"] = data.richter;
  sensors["t"] = data.temp;
  sensors["hum"] = data.humidity;
  sensors["hi"] = data.heatIndex;
  sensors["p"] = data.pressure;
  sensors["dp"] = data.dp3h;
  sensors["r"] = data.rainVal;


  JsonArray arr = doc.createNestedArray("alerts");
  fillJsonAlerts(arr, alerts);

  String out;
  serializeJson(doc, out);

  String encrypted = encryptPayload(out);

  LoRa.beginPacket();
  LoRa.print(encrypted);
  LoRa.endPacket();
}

void receiveLoRaUpdate() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }
    String decrypted = decryptPayload(incoming);
    Serial.println("Received update: " + decrypted);
  }
}
