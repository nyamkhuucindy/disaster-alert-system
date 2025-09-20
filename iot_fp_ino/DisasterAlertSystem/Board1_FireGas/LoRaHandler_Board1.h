#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include "Encryption_Board1.h"
#include "SensorHistory_Board1.h"

class LoRaHandler {
public:
    LoRaHandler(int cs, int rst, int dio0, long freq, int boardId);

    void begin();
    void setAESKey(const byte* key, size_t keySize);

    void sendSensorData(bool flame, float temp, float humidity,
                        float lpg, float co, float smoke, float battery,
                        float lastTemp, float lastLpg,
                        float lastCo, float lastSmoke, bool lastFlame,
                        float tempHigh, float tempLow,
                        float humHigh, float humLow);

    void receiveUpdates(float &tempHigh, float &tempLow,
                        float &humHigh, float &humLow);

private:
    int _cs, _rst, _dio0;
    long _freq;
    int _boardId;

    Encryption _enc;
};
