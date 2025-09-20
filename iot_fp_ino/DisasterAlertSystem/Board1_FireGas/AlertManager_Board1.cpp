#include "AlertManager_Board1.h"
#include <Arduino.h>
#include <time.h>

AlertManager::AlertManager() : _count(0) {}

void AlertManager::addAlert(const String& type, const String& msg, 
                            const String& sev, float val) {
    if (_count >= MAX_ALERTS) _count = 0; // overwrite oldest

    Alert a;
    a.type = type;
    a.msg = msg;
    a.sev = sev;
    a.val = val;

    // Timestamp
    char buf[25];
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
        a.ts = String(buf);
    } else {
        a.ts = "1970-01-01 00:00:00";
    }

    _alerts[_count++] = a;
}

int AlertManager::getCount() const {
    return _count;
}

Alert AlertManager::getAlert(int index) const {
    if (index < 0 || index >= _count) {
        Alert empty = {"", "", "", "", NAN};
        return empty;
    }
    return _alerts[index];
}
