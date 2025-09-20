#include "AlertManager_Board3.h"
#include "Filters_Board3.h"
#include "HazardCalc_Board3.h"
#include "AnomalyDetection_Board3.h"

std::vector<Alert> checkAlerts(const SensorData &d) {
  std::vector<Alert> alerts;

  if (stableQuake(d.emaRichter, 3.0)) {
    alerts.push_back({"Earthquake", "Quake detected", "High", d.emaRichter});
  }
  if (stableRain(d.rainVal, 1500, 100)) {
    alerts.push_back({"Rain", "Heavy rain detected", "Medium", d.rainVal});
  }
  if (checkPressureAnomalies(d.dp)) {
    alerts.push_back({"Storm", "Pressure drop anomaly", "Medium", d.dp});
  }

  return alerts;
}

void fillJsonAlerts(JsonArray &arr, const std::vector<Alert> &alerts) {
  for (auto &a : alerts) {
    JsonObject obj = arr.createNestedObject();
    obj["type"] = a.type;
    obj["msg"] = a.msg;
    obj["sev"] = a.severity;
    obj["val"] = a.val;
  }
}
