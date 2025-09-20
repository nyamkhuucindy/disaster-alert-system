#pragma once

#include <Arduino.h>

// ~~~~~~~~~~~~~~~~~~~~ AES CONFIG ~~~~~~~~~~~~~~~~~~~~
#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

extern AES128 aes;
extern byte aes_key[16];
extern byte aes_iv[16];

// ~~~~~~~~~~~~~~~~~~~~ LORA CONFIG ~~~~~~~~~~~~~~~~~~~~
#define LORA_FREQ 433E6
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11

// ~~~~~~~~~~~~~~~~~~~~ WiFi CONFIG ~~~~~~~~~~~~~~~~~~~~
extern const char *ssid;
extern const char *password;

// ~~~~~~~~~~~~~~~~~~~~ TIME CONFIG ~~~~~~~~~~~~~~~~~~~~
extern const char *ntpServer;
extern const long gmtOffset_sec;
extern const int daylightOffset_sec;

// ~~~~~~~~~~~~~~~~~~~~ GENERAL ~~~~~~~~~~~~~~~~~~~~
#define MAX_BOARDS 5
