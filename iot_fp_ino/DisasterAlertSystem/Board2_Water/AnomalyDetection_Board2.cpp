#include "AnomalyDetection_Board2.h"

std::vector<Alert> checkPressureAnomalies(float pressure) {
  static bool calibrated = false;
  static float pressureBaseline = 0;
  static std::deque<float> pressureHistory;
  std::vector<Alert> alerts;

  if (!calibrated) {
    pressureHistory.push_back(pressure);
    if (pressureHistory.size() >= 100) {
      float sum = 0;
      for (float p : pressureHistory) sum += p;
      pressureBaseline = sum / pressureHistory.size();
      calibrated = true;
      pressureHistory.clear();
      Serial.printf("Pressure baseline set: %.2f hPa\n", pressureBaseline);
    }
    return alerts;
  }

  if (pressureHistory.size() > 1800) pressureHistory.pop_front();
  pressureHistory.push_back(pressure);

  if (pressure < pressureBaseline - 15.0) {
    alerts.push_back(Alert{ "PRESSURE", "Falling pressure (possible storm)", "Med", pressure });
  }

  float avgRecent = 0;
  int window = min((int)pressureHistory.size(), 30);
  for (int i = pressureHistory.size() - window; i < pressureHistory.size(); i++) {
    avgRecent += pressureHistory[i];
  }
  avgRecent /= window;

  if (fabs(avgRecent - pressure) > 10.0) {
    alerts.push_back(Alert{ "ANOMALY", "Unusual pressure change detected", "Med", pressure });
  }

  return alerts;
}

bool isAnomaly(float current, float baseline, float stdDev, float zThreshold) {
  if (stdDev <= 0.01) return false;
  float z = (current - baseline) / stdDev;
  return fabs(z) > zThreshold;
}
