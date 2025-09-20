#pragma once

#include <ArduinoJson.h>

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
  int rssi = 0;
  float snr = 0;
  unsigned long uptime = 0;
  int battery = 0;
  StaticJsonDocument<1024> sensorDoc;
  Alert alerts[10];
  int alertCount = 0;
};

extern BoardData boards[];
extern int boardCount;

int getBoardIndex(int id);
void updateBoardFromJson(const String &payload, int rssi, float snr);
