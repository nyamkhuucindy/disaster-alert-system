#pragma once
#include <Arduino.h>
#include <DHT.h>

// ========== BATTERY SENSOR ==========
class Battery {
public:
    Battery(int pin);
    float readLevel();
private:
    int _pin;
};

// ========== FLAME SENSOR ==========
class FlameSensor {
public:
    FlameSensor(int pin);
    bool read();
private:
    int _pin;
};

// ========== MQ2 GAS SENSOR ==========
class MQ2Sensor {
public:
    MQ2Sensor(int pin, float loadRes, float roCleanAirFactor);
    void calibrate();
    float readLPG();
    float readCO();
    float readSmoke();
private:
    int _pin;
    float _ro;
    float _loadRes;
    float _roFactor;

    float getSensorResistance();
    float calculateResistance(int raw_adc);
    float ppmLPG(float ratio);
    float ppmCO(float ratio);
    float ppmSmoke(float ratio);
};

// ========== DHT SENSOR ==========
class DHTSensor {
public:
    DHTSensor(int pin, int type);
    void begin();
    float readTemperature();
    float readHumidity();
private:
    DHT _dht;
};
