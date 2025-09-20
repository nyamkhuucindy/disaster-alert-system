#pragma once

bool checkPressureAnomalies(float dp, float threshold = -5.0);
bool isAnomaly(float value, float baseline, float tolerance);
