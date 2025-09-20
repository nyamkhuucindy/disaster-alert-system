#include "webServer.h"
#include "boardManager.h"
#include "utils.h"
#include <ArduinoJson.h>
#include <LoRa.h>

WebServer server(80);

void setCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "*");
}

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
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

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

  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void handleOptions() {
  setCORS();
  server.send(204);
}

void handleUpdateThreshold() {
  setCORS();
  if (server.method() != HTTP_POST) {
    server.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
    return;
  }
  String body = server.arg("plain");
  if (body.length() == 0) {
    server.send(400, "application/json", "{\"error\":\"Empty body\"}");
    return;
  }

  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, body)) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  int boardId = doc["id"] | -1;
  String sensor = doc["sensor"] | "";
  String sev = doc["sev"] | "";
  float val = doc["val"] | NAN;

  if (boardId == -1 || sensor == "" || isnan(val)) {
    server.send(400, "application/json", "{\"error\":\"Missing fields\"}");
    return;
  }

  // Forward via LoRa
  StaticJsonDocument<128> sendDoc;
  sendDoc["cmd"] = "setThreshold";
  sendDoc["boardId"] = boardId;
  sendDoc["sensor"] = sensor;
  sendDoc["val"] = val;
  sendDoc["sev"] = sev;
  sendDoc["ts"] = getLocalTimeStamp();

  String out; serializeJson(sendDoc, out);
  LoRa.beginPacket(); LoRa.print(out); LoRa.endPacket();
  Serial.println("LoRa packet sent: " + out);

  server.send(200, "application/json", "{\"status\":\"ok\"}");
}
