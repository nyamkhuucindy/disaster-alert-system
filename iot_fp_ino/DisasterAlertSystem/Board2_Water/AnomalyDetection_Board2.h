#pragma once
#include <Arduino.h>
#include <vector>
#include <deque>
#include "Alert_Board2.h"

std::vector<Alert> checkPressureAnomalies(float pressure);
bool isAnomaly(float current, float baseline, float stdDev, float zThreshold = 3.0);
