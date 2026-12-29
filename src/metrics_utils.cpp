#include "metrics_utils.h"

String buildMetricsString(
    unsigned long uptimeSeconds,
    int freeHeapBytes,
    int hour, int minute, int second,
    int brightness,
    int refreshIntervalSeconds,
    bool wifiConnected,
    unsigned long statusFetchFailures
) {
  String out;
  out += "# HELP uptime_seconds The number of seconds the system has been running.\n";
  out += "# TYPE uptime_seconds counter\n";
  out += "uptime_seconds " + String(uptimeSeconds) + "\n";
  out += "\n";
  out += "# HELP free_heap_mem_bytes Free heap memory left.\n";
  out += "# TYPE free_heap_mem_bytes gauge\n";
  out += "free_heap_mem_bytes " + String(freeHeapBytes) + "\n";
  out += "\n";
  out += "# HELP localtime_hours The current hour of the day in 24-hour format (UTC).\n";
  out += "# TYPE localtime_hours gauge\n";
  out += "localtime_hours " + String(hour) + "\n";
  out += "\n";
  out += "# HELP localtime_minutes The current minute of the hour (UTC).\n";
  out += "# TYPE localtime_minutes gauge\n";
  out += "localtime_minutes " + String(minute) + "\n";
  out += "\n";
  out += "# HELP localtime_seconds The current second of the minute (UTC).\n";
  out += "# TYPE localtime_seconds gauge\n";
  out += "localtime_seconds " + String(second) + "\n";
  out += "\n";
  out += "# HELP brightness The current brightness level of the LED display.\n";
  out += "# TYPE brightness gauge\n";
  out += "brightness " + String(brightness) + "\n";
  out += "\n";
  out += "# HELP refresh_interval_seconds How often the status endpoint is polled, in seconds.\n";
  out += "# TYPE refresh_interval_seconds gauge\n";
  out += "refresh_interval_seconds " + String(refreshIntervalSeconds) + "\n";
  out += "\n";
  out += "# HELP wifi_connected Whether the device is connected to WiFi (1 = connected, 0 = disconnected).\n";
  out += "# TYPE wifi_connected gauge\n";
  out += "wifi_connected " + String(wifiConnected ? 1 : 0) + "\n";
  out += "\n";
  out += "# HELP status_fetch_failures_total Total number of failed status endpoint fetches.\n";
  out += "# TYPE status_fetch_failures_total counter\n";
  out += "status_fetch_failures_total " + String(statusFetchFailures) + "\n";
  return out;
}
