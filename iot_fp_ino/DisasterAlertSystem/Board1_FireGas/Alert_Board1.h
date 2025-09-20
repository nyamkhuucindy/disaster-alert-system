#pragma once
#include <Arduino.h>

struct Alert {
  String type;
  String msg;
  String sev;
  float val;

  Alert(String _type, String _msg, String _sev, float _val = 0.0)
    : type(_type), msg(_msg), sev(_sev), val(_val) {}
};
