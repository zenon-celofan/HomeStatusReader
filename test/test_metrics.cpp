#include "metrics_utils.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define RUN_TEST(name, expr) do {                                    \
    printf("  TEST: %s ... ", name);                                 \
    if (!(expr)) { printf("FAIL\n"); return 1; }                     \
    printf("PASS\n");                                                \
} while(0)

static bool contains(const String &s, const char *sub) {
    return strstr(s.c_str(), sub) != nullptr;
}

int main() {
    puts("\n=== Metrics Utils Tests ===\n");

    String m = buildMetricsString(
        12345,           // uptimeSeconds
        40960,           // freeHeapBytes
        14, 30, 5,       // hour, minute, second
        7,               // brightness
        120,             // refreshIntervalSeconds
        true,            // wifiConnected
        3                // statusFetchFailures
    );

    // --- Prometheus format basics ---
    RUN_TEST("contains # HELP for uptime", contains(m, "# HELP uptime_seconds"));
    RUN_TEST("contains # TYPE uptime", contains(m, "# TYPE uptime_seconds counter"));
    RUN_TEST("contains uptime value", contains(m, "uptime_seconds 12345"));

    RUN_TEST("contains # HELP free_heap", contains(m, "# HELP free_heap_mem_bytes"));
    RUN_TEST("contains # TYPE free_heap", contains(m, "# TYPE free_heap_mem_bytes gauge"));
    RUN_TEST("contains free_heap value", contains(m, "free_heap_mem_bytes 40960"));

    RUN_TEST("contains hour value", contains(m, "localtime_hours 14"));
    RUN_TEST("contains minute value", contains(m, "localtime_minutes 30"));
    RUN_TEST("contains second value", contains(m, "localtime_seconds 5"));

    RUN_TEST("contains brightness value", contains(m, "brightness 7"));
    RUN_TEST("contains # HELP refresh_interval", contains(m, "# HELP refresh_interval_seconds"));
    RUN_TEST("contains # TYPE refresh_interval", contains(m, "# TYPE refresh_interval_seconds gauge"));
    RUN_TEST("contains refresh_interval value", contains(m, "refresh_interval_seconds 120"));
    RUN_TEST("contains # HELP wifi_connected", contains(m, "# HELP wifi_connected"));
    RUN_TEST("contains wifi_connected 1", contains(m, "wifi_connected 1"));
    RUN_TEST("contains # HELP status_fetch_failures", contains(m, "# HELP status_fetch_failures_total"));
    RUN_TEST("contains # TYPE status_fetch_failures", contains(m, "# TYPE status_fetch_failures_total counter"));
    RUN_TEST("contains status_fetch_failures value", contains(m, "status_fetch_failures_total 3"));

    // --- Edge cases ---
    String m2 = buildMetricsString(0, 0, 0, 0, 0, 0, 10, false, 0);
    RUN_TEST("zero uptime", contains(m2, "uptime_seconds 0"));
    RUN_TEST("midnight hour", contains(m2, "localtime_hours 0"));
    RUN_TEST("midnight minute", contains(m2, "localtime_minutes 0"));
    RUN_TEST("midnight second", contains(m2, "localtime_seconds 0"));
    RUN_TEST("brightness 0", contains(m2, "brightness 0"));
    RUN_TEST("refresh interval 10", contains(m2, "refresh_interval_seconds 10"));
    RUN_TEST("wifi disconnected -> 0", contains(m2, "wifi_connected 0"));
    RUN_TEST("no failures", contains(m2, "status_fetch_failures_total 0"));

    // --- Verify all 9 metrics are present ---
    int helpCount = 0;
    const char *p = m.c_str();
    while ((p = strstr(p, "# HELP ")) != nullptr) { helpCount++; p++; }
    RUN_TEST("9 HELP lines", helpCount == 9);

    puts("\n---\nAll metrics tests passed!");
    return 0;
}
