#include "Sensors_Board1.h"

// ========== BATTERY ==========
Battery::Battery(int pin) : _pin(pin) {}
float Battery::readLevel() {
    int raw = analogRead(_pin);
    return (raw / 4095.0) * 100.0; // percent
}

// ========== FLAME ==========
FlameSensor::FlameSensor(int pin) : _pin(pin) {}
bool FlameSensor::read() {
    return digitalRead(_pin) == LOW; // active low
}

// ========== MQ2 ==========
MQ2Sensor::MQ2Sensor(int pin, float loadRes, float roCleanAirFactor)
    : _pin(pin), _loadRes(loadRes), _roFactor(roCleanAirFactor), _ro(10.0) {}

void MQ2Sensor::calibrate() {
    long sum = 0;
    for (int i = 0; i < 50; i++) {
        sum += analogRead(_pin);
        delay(50);
    }
    int avg = sum / 50;
    float rs = calculateResistance(avg);
    _ro = rs / _roFactor;
}

float MQ2Sensor::readLPG() {
    int raw = analogRead(_pin);
    float rs = calculateResistance(raw);
    float ratio = rs / _ro;
    return ppmLPG(ratio);
}

float MQ2Sensor::readCO() {
    int raw = analogRead(_pin);
    float rs = calculateResistance(raw);
    float ratio = rs / _ro;
    return ppmCO(ratio);
}

float MQ2Sensor::readSmoke() {
    int raw = analogRead(_pin);
    float rs = calculateResistance(raw);
    float ratio = rs / _ro;
    return ppmSmoke(ratio);
}

float MQ2Sensor::calculateResistance(int raw_adc) {
    float v = (raw_adc / 4095.0) * 3.3;
    return (3.3 - v) * _loadRes / v;
}

float MQ2Sensor::ppmLPG(float ratio) { return 1000 * pow(ratio, -1.5); }
float MQ2Sensor::ppmCO(float ratio) { return 400 * pow(ratio, -1.2); }
float MQ2Sensor::ppmSmoke(float ratio) { return 300 * pow(ratio, -1.3); }

// ========== DHT ==========
DHTSensor::DHTSensor(int pin, int type) : _dht(pin, type) {}
void DHTSensor::begin() { _dht.begin(); }
float DHTSensor::readTemperature() { return _dht.readTemperature(); }
float DHTSensor::readHumidity() { return _dht.readHumidity(); }
