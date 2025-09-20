#include "Normalize_Board3.h"

float normalizeADC(int raw, int minVal, int maxVal) {
  return (float)(raw - minVal) / (float)(maxVal - minVal);
}
