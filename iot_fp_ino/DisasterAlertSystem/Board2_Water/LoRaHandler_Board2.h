#pragma once
#include <Arduino.h>
#include "SensorManager_Board2.h"

void initLoRa();
void sendLoRaEvent(const SensorReadings& s, float battery);
void receiveLoRaUpdate();
