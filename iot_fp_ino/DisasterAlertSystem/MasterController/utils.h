#pragma once

#include <Arduino.h>
#include <time.h>
#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

// AES + Base64 decrypt
String decryptPayload(String encryptedBase64);

// get local timestamp
String getLocalTimeStamp();
