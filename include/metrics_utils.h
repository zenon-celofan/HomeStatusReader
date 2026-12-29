#pragma once

#include <WString.h>

String buildMetricsString(
    unsigned long uptimeSeconds,
    int freeHeapBytes,
    int hour, int minute, int second,
    int brightness,
    int refreshIntervalSeconds,
    bool wifiConnected,
    unsigned long statusFetchFailures
);
