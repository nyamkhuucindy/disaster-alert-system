#pragma once
#include <vector>
#include "SensorManager_Board3.h"
#include "AlertManager_Board3.h"

void initLoRa();
void sendLoRaEvent(const SensorData &data, const std::vector<Alert> &alerts);
void receiveLoRaUpdate();
