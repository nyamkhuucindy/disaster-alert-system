#include "AnomalyDetection_Board3.h"
#include <math.h>

bool checkPressureAnomalies(float dp, float threshold) {
  return dp <= threshold;
}

bool isAnomaly(float value, float baseline, float tolerance) {
  return fabs(value - baseline) > tolerance;
}
