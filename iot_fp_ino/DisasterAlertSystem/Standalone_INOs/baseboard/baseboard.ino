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

#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include "time.h"
#include <Crypto.h>
#include <AES.h>
#include <Base64.h>


// ~~~~~~~~~~~~~~~~~~~~ ENCRYPTION CONFIG ~~~~~~~~~~~~~~~~~~~~
AES128 aes;
byte aes_key[16] = {
  0x41,0x72,0x64,0x75,0x69,0x6E,0x6F,0x5F,
  0x53,0x65,0x63,0x72,0x65,0x74,0x31,0x32
}; // "Arduino_Secret12" in ASCII
byte aes_iv[16] = {0}; // static IV (can randomize)

// ~~~~~~~~~~~~~~~~~~~~ LORA CONFIG ~~~~~~~~~~~~~~~~~~~~
#define LORA_FREQ 433E6
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11

// ~~~~~~~~~~~~~~~~~~~~ WiFi Config ~~~~~~~~~~~~~~~~~~~~
const char *ssid = "username";
const char *password = "password";

// ~~~~~~~~~~~~~~~~~~~~ Time Config ~~~~~~~~~~~~~~~~~~~~
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 8 * 3600;  // UTC+8 for Mongolia
const int daylightOffset_sec = 0;

// ~~~~~~~~~~~~~~~~~~~~ Web Server ~~~~~~~~~~~~~~~~~~~~
WebServer server(80);

// ~~~~~~~~~~~~~~~~~~~~ Board Data Structures ~~~~~~~~~~~~~~~~~~~~
const int MAX_BOARDS = 5;

struct Alert {
  String ts;
  String type;
  String msg;
  String sev;
  float val;
};

struct BoardData {
  int id = -1;
  String name;
  bool online = false;
  int rssi = 0;   // lora signal strength
  float snr = 0;  // signal-to-noise ratio
  unsigned long uptime = 0;
  int battery = 0;
  int solar = 0;
  StaticJsonDocument<1024> sensorDoc;  // sensor readings
  Alert alerts[10];
  int alertCount = 0;
};

BoardData boards[MAX_BOARDS];
int boardCount = 0;

// Forward Declarations
void handleLoRaPacket(const String &payload);
void updateBoardFromJson(const String &payload);
void handleGetBoards();
void handleGetBoard();

// ~~~~~~~~~~~~~~~~~~~~ AES + Base64 Decrypt ~~~~~~~~~~~~~~~~~~~~
String decryptPayload(String encryptedBase64) {
  // convert String to char array
  int inputLen = encryptedBase64.length();
  char input[inputLen + 1];
  encryptedBase64.toCharArray(input, inputLen + 1);

  // get decoded length
  int cipher_len = Base64.decodedLength(input, inputLen);
  byte cipher[cipher_len];

  // decode Base64
  Base64.decode((char*)cipher, input, inputLen);

  // AES decryption
  byte plain[cipher_len];
  aes.setKey(aes_key, sizeof(aes_key));
  for (int i = 0; i < cipher_len; i += 16) {
    aes.decryptBlock(plain + i, cipher + i);
  }

  // remove PKCS7 padding
  int pad = plain[cipher_len - 1];
  int msgLen = cipher_len - pad;

  return String((char*)plain).substring(0, msgLen);
}

// ~~~~~~~~~~~~~~~~~~~~ LoRa Handling ~~~~~~~~~~~~~~~~~~~~
void initLoRa() {
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }
  Serial.println("LoRa initialized");
}

void checkLoRa() {
  int packetSize = LoRa.parsePacket();
  while (packetSize > 0) {  // keeps reading until buffer empty
    String payload;
    while (LoRa.available()) {
      payload += (char)LoRa.read();
    }

    int packetRssi = LoRa.packetRssi();
    float packetSnr = LoRa.packetSnr();

    Serial.println("Received LoRa packet:");

    String decrypted = decryptPayload(payload);
    Serial.println("Decrypted payload:");
    Serial.println(decrypted);

    handleLoRaPacket(decrypted, packetRssi, packetSnr);

    packetSize = LoRa.parsePacket();  // check for next packet
  }
}

void handleLoRaPacket(const String &payload, int rssi, float snr) {
  Serial.printf("LoRa payload (%d bytes): %s\n", payload.length(), payload.c_str());
  StaticJsonDocument<1024> doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.println("Invalid JSON from LoRa");
    return;
  }
  updateBoardFromJson(payload, rssi, snr);
}

int getBoardIndex(int id) {
  for (int i = 0; i < boardCount; i++) {
    if (boards[i].id == id) return i;
  }
  if (boardCount < MAX_BOARDS) {
    boards[boardCount].id = id;
    return boardCount++;
  }
  return -1;  // Too many boards
}

String getLocalTimeStamp() {
  struct tm timeinfo;
  char timeStr[25] = "";
  if (getLocalTime(&timeinfo)) {
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return String(timeStr);
  } else {
    return String("1970-01-01 00:00:00");
  }
}

void updateBoardFromJson(const String &payload, int rssi, float snr) {
  StaticJsonDocument<1024> doc;
  deserializeJson(doc, payload);

  int boardId = doc["id"] | -1;
  if (boardId == -1) return;

  int idx = getBoardIndex(boardId);

  boards[idx].rssi = rssi;
  boards[idx].snr = snr;

  // --- Update sensors if present ---
  if (doc.containsKey("sensors")) {
    boards[idx].online = doc["on"] | boards[idx].online;
    boards[idx].uptime = doc["up"] | boards[idx].uptime;
    boards[idx].battery = doc["bat"] | boards[idx].battery;

    boards[idx].sensorDoc.clear();
    JsonObject sensors = doc["sensors"];
    for (JsonPair kv : sensors) {
      boards[idx].sensorDoc[kv.key()] = kv.value();
    }
  }

  // --- Update alerts if present ---
  if (doc.containsKey("alerts")) {
    boards[idx].alertCount = 0;
    JsonArray alerts = doc["alerts"].as<JsonArray>();
    for (JsonObject a : alerts) {
      if (boards[idx].alertCount >= 10) break;

      String ts = getLocalTimeStamp();

      boards[idx].alerts[boards[idx].alertCount].ts = ts;
      boards[idx].alerts[boards[idx].alertCount].type = a["type"].as<String>();
      boards[idx].alerts[boards[idx].alertCount].msg = a["msg"].as<String>();
      boards[idx].alerts[boards[idx].alertCount].sev = a["sev"].as<String>();
      boards[idx].alerts[boards[idx].alertCount].val = a["val"].as<float>();
      boards[idx].alertCount++;
    }
  }

  // --- Name mapping ---
  switch (boardId) {
    case 1: boards[idx].name = "Fire and Gas Board"; break;
    case 2: boards[idx].name = "Water Board"; break;
    case 3: boards[idx].name = "Extreme Weather, Earthquake Board"; break;
    default:
      {
        char buf[16];
        snprintf(buf, sizeof(buf), "Board-%d", boardId);
        boards[idx].name = String(buf);
      }
  }

  Serial.printf("Updated board %d data\n", boardId);
}

// CORS config
void setCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "*");
}

// HTTP handlers
void handleGetBoards() {
  setCORS();

  StaticJsonDocument<1024> doc;
  JsonArray arr = doc.to<JsonArray>();

  for (int i = 0; i < boardCount; i++) {
    JsonObject b = arr.createNestedObject();
    b["id"] = boards[i].id;
    b["name"] = boards[i].name;
    b["online"] = boards[i].online;
    b["uptime"] = boards[i].uptime;
    b["battery"] = boards[i].battery;
    b["rssi"] = boards[i].rssi;
    b["snr"] = boards[i].snr;
    b["sensors"] = boards[i].sensorDoc.as<JsonObject>();

    JsonArray alerts = b.createNestedArray("alerts");
    for (int j = 0; j < boards[i].alertCount; j++) {
      JsonObject a = alerts.createNestedObject();
      a["ts"] = boards[i].alerts[j].ts;
      a["type"] = boards[i].alerts[j].type;
      a["msg"] = boards[i].alerts[j].msg;
      a["sev"] = boards[i].alerts[j].sev;
      a["val"] = boards[i].alerts[j].val;
    }
  }

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// return single board by ID
void handleGetBoard() {
  setCORS();

  if (!server.hasArg("id")) {
    server.send(400, "application/json", "{\"error\":\"id required\"}");
    return;
  }
  int id = server.arg("id").toInt();
  int idx = getBoardIndex(id);
  if (idx == -1) {
    server.send(404, "application/json", "{\"error\":\"board not found\"}");
    return;
  }

  StaticJsonDocument<1024> doc;
  doc["id"] = boards[idx].id;
  doc["name"] = boards[idx].name;
  doc["online"] = boards[idx].online;
  doc["uptime"] = boards[idx].uptime;
  doc["battery"] = boards[idx].battery;
  doc["rssi"] = boards[idx].rssi;
  doc["snr"] = boards[idx].snr;
  doc["sensors"] = boards[idx].sensorDoc.as<JsonObject>();

  JsonArray alerts = doc.createNestedArray("alerts");
  for (int j = 0; j < boards[idx].alertCount; j++) {
    JsonObject a = alerts.createNestedObject();
    a["ts"] = boards[idx].alerts[j].ts;
    a["type"] = boards[idx].alerts[j].type;
    a["msg"] = boards[idx].alerts[j].msg;
    a["sev"] = boards[idx].alerts[j].sev;
    a["val"] = boards[idx].alerts[j].val;
  }

  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

// handle CORS preflight
void handleOptions() {
  setCORS();
  server.send(204);  // No Content
}

// handle threshold update via POST
void handleUpdateThreshold() {
  setCORS();

  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }

  String body = server.arg("plain"); // raw POST body
  if (body.length() == 0) {
    server.send(400, "application/json", "{\"error\":\"Empty body\"}");
    return;
  }

  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  int boardId = doc["id"] | -1;
  String sensor = doc["sensor"] | "";
  String sev = doc["sev"] | "";
  float val = doc["val"] | NAN;

  if (boardId == -1 || sensor == nullptr || isnan(val)) {
    server.send(400, "application/json", "{\"error\":\"Missing fields\"}");
    return;
  }

  // forward to LoRa
  StaticJsonDocument<128> sendDoc;
  sendDoc["cmd"] = "setThreshold";
  sendDoc["boardId"] = boardId;
  sendDoc["sensor"] = sensor;
  sendDoc["val"] = val;
  sendDoc["sev"] = sev;
  sendDoc["ts"] = getLocalTimeStamp();

  String out;
  serializeJson(sendDoc, out);

  Serial.println("Sending threshold update via LoRa...");
  Serial.println(out);
  LoRa.beginPacket();
  LoRa.print(out);
  LoRa.endPacket();
  Serial.println("LoRa packet sent!");

  Serial.printf("Threshold update sent to board %d: %s -> %.2f at level %s\n", boardId, sensor, val, sev);

  server.send(200, "application/json", "{\"status\":\"ok\"}");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // WiFi init
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());

  // NTP config
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // init boards
  for (int i = 0; i < MAX_BOARDS; i++) boards[i].id = -1;

  // init LoRa
  initLoRa();

  // HTTP endpoints
  server.on("/boards", HTTP_GET, handleGetBoards);
  server.on("/board", HTTP_GET, handleGetBoard);
  server.on("/config", HTTP_POST, handleUpdateThreshold);
  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) {
      handleOptions();
    } else {
      server.send(404, "application/json", "{\"error\":\"not found\"}");
    }
  });
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
  checkLoRa();
}
