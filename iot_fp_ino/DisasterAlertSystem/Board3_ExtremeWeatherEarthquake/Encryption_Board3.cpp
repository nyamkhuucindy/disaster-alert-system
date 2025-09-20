#include "Encryption_Board3.h"
#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

AES128 aes;
byte aes_key[16] = {
  0x41,0x72,0x64,0x75,0x69,0x6E,0x6F,0x5F,
  0x53,0x65,0x63,0x72,0x65,0x74,0x31,0x32
};
byte aes_iv[16] = { 0 };

String encryptPayload(String plainText) {
  int len = plainText.length();
  int paddedLen = ((len / 16) + 1) * 16;

  byte plain[paddedLen];
  memset(plain, paddedLen - len, paddedLen);
  memcpy(plain, plainText.c_str(), len);

  byte cipher[paddedLen];
  aes.setKey(aes_key, sizeof(aes_key));
  for (int i = 0; i < paddedLen; i += 16) {
    aes.encryptBlock(cipher + i, plain + i);
  }

  char encoded[((paddedLen + 2) / 3) * 4 + 1];
  int actualLen = Base64.encode(encoded, (char*)cipher, paddedLen);
  encoded[actualLen] = '\0';

  return String(encoded);
}
