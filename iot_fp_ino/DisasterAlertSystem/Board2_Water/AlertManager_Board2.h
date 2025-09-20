#pragma once
#include <ArduinoJson.h>
#include <vector>
#include "Alert_Board2.h"
#include "SensorManager_Board2.h"

std::vector<Alert> checkAlerts(const SensorReadings& s);
void fillJsonAlerts(JsonArray& arr, const std::vector<Alert>& alerts);
