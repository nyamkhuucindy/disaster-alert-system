#include "Normalize_Board1.h"

float normalize(float val, float minVal, float maxVal, float outMin, float outMax) {
    if (val < minVal) val = minVal;
    if (val > maxVal) val = maxVal;
    return (val - minVal) * (outMax - outMin) / (maxVal - minVal) + outMin;
}
