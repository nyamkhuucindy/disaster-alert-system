#include "Encryption_Board1.h"

Encryption::Encryption() {}

void Encryption::setKey(const byte* key, size_t keySize) {
    memcpy(_key, key, keySize);
    _aes.setKey(_key, keySize);
}

String Encryption::encrypt(const String& plain) {
    int len = plain.length();
    int paddedLen = ((len / 16) + 1) * 16;
    byte input[paddedLen];
    byte cipher[paddedLen];

    memcpy(input, plain.c_str(), len);
    int pad = paddedLen - len;
    for (int i = 0; i < pad; i++) input[len + i] = pad;

    for (int i = 0; i < paddedLen; i += 16) {
        _aes.encryptBlock(cipher + i, input + i);
    }

    char encoded[Base64.encodedLength(paddedLen) + 1];
    Base64.encode(encoded, (char*)cipher, paddedLen);
    return String(encoded);
}

String Encryption::decrypt(const String& encryptedBase64) {
    int inputLen = encryptedBase64.length();
    char input[inputLen + 1];
    encryptedBase64.toCharArray(input, inputLen + 1);

    int cipherLen = Base64.decodedLength(input, inputLen);
    byte cipher[cipherLen];
    Base64.decode((char*)cipher, input, inputLen);

    byte plain[cipherLen];
    for (int i = 0; i < cipherLen; i += 16) {
        _aes.decryptBlock(plain + i, cipher + i);
    }

    int pad = plain[cipherLen - 1];
    int msgLen = cipherLen - pad;
    return String((char*)plain).substring(0, msgLen);
}
