#include "Filters_Board3.h"

float emaFilter(float current, float prev, float alpha) {
  return alpha * current + (1 - alpha) * prev;
}

bool stableRain(int rainVal, int baseline, int tolerance) {
  return abs(rainVal - baseline) > tolerance;
}

bool stableQuake(float emaRichter, float threshold) {
  return emaRichter >= threshold;
}
