#include "display_utils.h"
#include <cstdio>
#include <cstring>

bool detectDisplayChange(const char *newText, String &lastContent) {
    String newStr(newText);
    if (lastContent != newStr) {
        lastContent = newStr;
        return true;
    }
    return false;
}

static bool computeWifiStale(
    bool wifiWasEverConnected,
    unsigned long wifiDisconnectedSince,
    unsigned long currentMillis
) {
    return wifiWasEverConnected && wifiDisconnectedSince > 0
        && (currentMillis - wifiDisconnectedSince) > 60000UL;
}

DisplayDecision decideDisplayContent(
    bool apMode,
    bool wifiWasEverConnected,
    unsigned long wifiDisconnectedSince,
    unsigned long currentMillis,
    const String &statusValue
) {
    DisplayDecision d = {"", true};

    if (apMode) {
        snprintf(d.text, sizeof(d.text), "AP");
        d.centered = true;
        return d;
    }

    bool stale = computeWifiStale(wifiWasEverConnected, wifiDisconnectedSince, currentMillis);

    if (stale) {
        unsigned long cycle = (currentMillis - wifiDisconnectedSince) % 10000UL;
        if (cycle < 1000) {
            snprintf(d.text, sizeof(d.text), "wifi");
            d.centered = true;
            return d;
        }
    }

    if (statusValue.length() > 0) {
        snprintf(d.text, sizeof(d.text), "%s", statusValue.c_str());
    } else {
        snprintf(d.text, sizeof(d.text), "----");
    }
    d.centered = true;
    return d;
}
