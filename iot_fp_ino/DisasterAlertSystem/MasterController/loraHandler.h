#pragma once

#include <LoRa.h>

void initLoRa();
void checkLoRa();
void handleLoRaPacket(const String &payload, int rssi, float snr);
