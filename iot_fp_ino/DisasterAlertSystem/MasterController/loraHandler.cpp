#include "loraHandler.h"
#include "utils.h"
#include "boardManager.h"
#include "config.h"

void initLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!"); while(1) delay(100);
  }
  Serial.println("LoRa initialized");
}

void checkLoRa() {
  int packetSize = LoRa.parsePacket();
  while (packetSize > 0) {
    String payload;
    while (LoRa.available()) payload += (char)LoRa.read();
    int rssi = LoRa.packetRssi();
    float snr = LoRa.packetSnr();

    Serial.println("Received LoRa packet:");
    String decrypted = decryptPayload(payload);
    Serial.println(decrypted);

    handleLoRaPacket(decrypted, rssi, snr);
    packetSize = LoRa.parsePacket();
  }
}

void handleLoRaPacket(const String &payload, int rssi, float snr) {
  updateBoardFromJson(payload, rssi, snr);
}
