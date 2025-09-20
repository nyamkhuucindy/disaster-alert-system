#pragma once

#include "Alert_Board1.h"

class AlertManager {
public:
    AlertManager();

    void addAlert(const String& type, const String& msg, 
                  const String& sev, float val);

    int getCount() const;
    Alert getAlert(int index) const;

private:
    static const int MAX_ALERTS = 10;
    Alert _alerts[MAX_ALERTS];
    int _count;
};
