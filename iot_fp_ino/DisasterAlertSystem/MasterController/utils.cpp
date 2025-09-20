#include "utils.h"
#include "config.h"
#include <time.h>
#include <Base64.h>

String getLocalTimeStamp() {
  struct tm timeinfo;
  char timeStr[25] = "";
  if (getLocalTime(&timeinfo)) {
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return String(timeStr);
  } else {
    return String("1970-01-01 00:00:00");
  }
}

String decryptPayload(String encryptedBase64) {
  int inputLen = encryptedBase64.length();
  char input[inputLen + 1];
  encryptedBase64.toCharArray(input, inputLen + 1);

  int cipher_len = Base64.decodedLength(input, inputLen);
  byte cipher[cipher_len];
  Base64.decode((char*)cipher, input, inputLen);

  byte plain[cipher_len];
  aes.setKey(aes_key, sizeof(aes_key));
  for (int i = 0; i < cipher_len; i += 16) {
    aes.decryptBlock(plain + i, cipher + i);
  }

  int pad = plain[cipher_len - 1];
  int msgLen = cipher_len - pad;
  return String((char*)plain).substring(0, msgLen);
}
