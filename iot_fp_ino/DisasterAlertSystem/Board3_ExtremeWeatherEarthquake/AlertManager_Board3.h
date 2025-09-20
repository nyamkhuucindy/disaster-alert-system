#pragma once
#include <vector>
#include <ArduinoJson.h>
#include "SensorManager_Board3.h"

struct Alert {
  String type;
  String msg;
  String severity;
  float val;
};

std::vector<Alert> checkAlerts(const SensorData &d);
void fillJsonAlerts(JsonArray &arr, const std::vector<Alert> &alerts);
