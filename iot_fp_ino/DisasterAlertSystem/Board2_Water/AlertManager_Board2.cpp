#include "AlertManager_Board2.h"
#include "Filters_Board2.h"
#include "Calibration_Board2.h"
#include "HazardCalc_Board2.h"
#include "AnomalyDetection_Board2.h"

#define DRY 200
#define SHALLOW 800
#define RISING_WATER 1600

float tempHighThreshold = 50.0f;
float tempLowThreshold = 5.0f;
float humidityHighThreshold = 85.0f;
float humidityLowThreshold = 10.0f;

std::vector<Alert> checkAlerts(const SensorReadings& s) {
  std::vector<Alert> alerts;

  String waterStatus = (s.waterVal < DRY) ? "Dry" : (s.waterVal < SHALLOW) ? "Shallow"
                          : (s.waterVal < RISING_WATER) ? "Rising" : "Deep";

  bool rainDetected = stableRainDetected(s.rainVal);
  bool lightningDetected = (s.lightVal < lightningThreshold);
  bool thunderDetected = stableThunderDetected(s.soundVal);

  if (waterStatus == "Shallow") alerts.push_back(Alert{ "WATER", "Shallow water", "Low", s.waterVal });
  else if (waterStatus == "Rising") alerts.push_back(Alert{ "WATER", "Water rising", "Med", s.waterVal });
  else if (waterStatus == "Deep") alerts.push_back(Alert{ "WATER", "Deep water", "High", s.waterVal });

  if (rainDetected) alerts.push_back(Alert{ "RAIN", "Rain detected", "Low", s.rainVal });
  if ((lightningDetected || thunderDetected) && s.humidity > 75.0)
    alerts.push_back(Alert{ "STORM", "Storm risk", "High" });

  if (s.temp > tempHighThreshold) alerts.push_back(Alert{ "TEMP", "High temperature", "High", s.temp });
  else if (s.temp < tempLowThreshold) alerts.push_back(Alert{ "TEMP", "Low temperature", "Low", s.temp });

  if (s.humidity > humidityHighThreshold) alerts.push_back(Alert{ "HUMIDITY", "High humidity", "High", s.humidity });
  else if (s.humidity < humidityLowThreshold) alerts.push_back(Alert{ "HUMIDITY", "Low humidity", "Low", s.humidity });

  if (isAnomaly(s.temp, 25.0, 2.0)) alerts.push_back(Alert{ "ANOMALY", "Temp anomaly", "Med", s.temp });

  auto pressureAlerts = checkPressureAnomalies(s.pressure);
  alerts.insert(alerts.end(), pressureAlerts.begin(), pressureAlerts.end());

  float hazardScore = computeHazardScore(s.waterVal, rainDetected, lightningDetected, thunderDetected,
                                         s.temp, s.pressure, s.humidity);
  if (hazardScore >= 60.0) {
    String sev = (hazardScore > 85.0) ? "Critical" : "High";
    alerts.push_back(Alert{ "HAZARD_SCORE", "Composite hazard risk", sev, hazardScore });
  }

  return alerts;
}

void fillJsonAlerts(JsonArray& arr, const std::vector<Alert>& alerts) {
  for (const auto& a : alerts) {
    JsonObject obj = arr.createNestedObject();
    obj["type"] = a.type;
    obj["msg"] = a.msg;
    obj["sev"] = a.sev;
    obj["val"] = a.val;
  }
}
