#include "boardManager.h"
#include "utils.h"
#include <ArduinoJson.h>

BoardData boards[MAX_BOARDS];
int boardCount = 0;

int getBoardIndex(int id) {
  for (int i = 0; i < boardCount; i++) if (boards[i].id == id) return i;
  if (boardCount < MAX_BOARDS) return boardCount++;  // new slot
  return -1;
}

void updateBoardFromJson(const String &payload, int rssi, float snr) {
  StaticJsonDocument<1024> doc;
  deserializeJson(doc, payload);
  int boardId = doc["id"] | -1;
  if (boardId == -1) return;
  int idx = getBoardIndex(boardId);

  boards[idx].rssi = rssi;
  boards[idx].snr = snr;

  if (doc.containsKey("sensors")) {
    boards[idx].online = doc["on"] | boards[idx].online;
    boards[idx].uptime = doc["up"] | boards[idx].uptime;
    boards[idx].battery = doc["bat"] | boards[idx].battery;

    boards[idx].sensorDoc.clear();
    JsonObject sensors = doc["sensors"];
    for (JsonPair kv : sensors) boards[idx].sensorDoc[kv.key()] = kv.value();
  }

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

  switch (boardId) {
    case 1: boards[idx].name = "Fire and Gas Board"; break;
    case 2: boards[idx].name = "Water Board"; break;
    case 3: boards[idx].name = "Extreme Weather, Earthquake Board"; break;
    default:
      boards[idx].name = "Board-" + String(boardId);
  }
}
