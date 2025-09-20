#pragma once
#include <Arduino.h>

struct SensorHistory {
    float temp = NAN;
    float lpg = NAN;
    float co = NAN;
    float smoke = NAN;
    bool flame = false;
};
