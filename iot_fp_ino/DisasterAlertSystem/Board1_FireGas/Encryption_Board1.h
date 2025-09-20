#pragma once
#include <Arduino.h>
#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

class Encryption {
public:
    Encryption();

    void setKey(const byte* key, size_t keySize);
    String encrypt(const String& plain);
    String decrypt(const String& encryptedBase64);

private:
    AES128 _aes;
    byte _key[16];
    byte _iv[16] = {0};
};
