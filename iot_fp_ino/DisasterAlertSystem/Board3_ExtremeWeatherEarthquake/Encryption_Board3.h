#pragma once
#include <Arduino.h>

String encryptPayload(const String &plain);
String decryptPayload(const String &cipher);
