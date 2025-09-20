#pragma once

float emaFilter(float current, float prev, float alpha = 0.2);
bool stableRain(int rainVal, int baseline, int tolerance = 50);
bool stableQuake(float emaRichter, float threshold = 3.0);
