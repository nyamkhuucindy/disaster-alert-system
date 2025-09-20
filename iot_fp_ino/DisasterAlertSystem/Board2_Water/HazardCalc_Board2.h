#pragma once
#include <Arduino.h>

float computeHazardScore(int waterVal, bool rainDetected, bool lightningDetected,
                         bool thunderDetected, float temp, float pressure, float humidity);
