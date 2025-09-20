#pragma once

float computeMagnitude(float gx, float gy, float gz);
float computeRichter(float mag);
float applyEMA(float current);
float computeHeatIndex(float tempC, float hum);
bool detectStorm(float pressure, float dp);
bool detectHurricane(float windSpeed, float pressure);
