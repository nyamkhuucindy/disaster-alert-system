/*
  Base Station – IoT Disaster Alert System

  This sketch runs on ESP32-S3 and acts as the central hub for all sensor nodes. 
  It receives encrypted LoRa packets, decrypts and parses them, logs sensor data, 
  and triggers alerts. It can also send updated thresholds or commands back to nodes.

  Key Features:
  - Receives and decrypts sensor and alert data from multiple boards
  - Tracks node status, uptime, and battery levels
  - Logs events and sensor history for monitoring
  - Displays alerts on OLED/serial dashboard
  - Triggers buzzer/speaker for high-severity warnings
  - Can send updated thresholds to sensor nodes via LoRa
*/

#include "config.h"
#include "utils.h"
#include "boardManager.h"
#include "loraHandler.h"
#include "webServer.h"

WebServer server(80);

// ~~~~~~~~~~~~~~~~~~~~ WiFi Config ~~~~~~~~~~~~~~~~~~~~
const char *ssid = "username";
const char *password = "password";

void setup() {
  Serial.begin(115200);
  delay(1000);

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());

  // NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // init boards
  for (int i = 0; i < MAX_BOARDS; i++) boards[i].id = -1;

  // LoRa
  initLoRa();

  // HTTP endpoints
  server.on("/boards", HTTP_GET, handleGetBoards);
  server.on("/board", HTTP_GET, handleGetBoard);
  server.on("/config", HTTP_POST, handleUpdateThreshold);
  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) handleOptions();
    else server.send(404, "application/json", "{\"error\":\"not found\"}");
  });
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
  checkLoRa();
}
