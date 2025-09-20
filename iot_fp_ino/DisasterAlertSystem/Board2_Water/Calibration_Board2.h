#pragma once
#include <Arduino.h>

extern int rainThreshold;
extern int lightningThreshold;
extern int thunderThreshold;

void calibrateSensors();
