#include "status_utils.h"
#include "eeprom_config.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <cctype>
#include <cstdio>
#include <cstring>

String sanitizeDisplayValue(const String &input) {
  char buf[5];
  int n = 0;
  for (int i = 0; i < input.length() && n < 4; i++) {
    char c = input[i];
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
      buf[n++] = c;
    }
  }
  buf[n] = '\0';
  return String(buf);
}

static bool findFirstScalar(JsonVariant v, String &out) {
  if (v.is<const char*>()) {
    out = String(v.as<const char*>());
    return true;
  }
  if (v.is<bool>()) {
    out = v.as<bool>() ? "true" : "false";
    return true;
  }
  if (v.is<long long>()) {
    char buf[24];
    snprintf(buf, sizeof(buf), "%lld", (long long)v.as<long long>());
    out = String(buf);
    return true;
  }
  if (v.is<double>()) {
    char buf[24];
    snprintf(buf, sizeof(buf), "%g", v.as<double>());
    out = String(buf);
    return true;
  }
  if (v.is<JsonObject>()) {
    JsonObject obj = v.as<JsonObject>();
    for (JsonPair kv : obj) {
      if (findFirstScalar(kv.value(), out)) return true;
    }
  } else if (v.is<JsonArray>()) {
    JsonArray arr = v.as<JsonArray>();
    for (JsonVariant item : arr) {
      if (findFirstScalar(item, out)) return true;
    }
  }
  return false;
}

String extractDisplayValue(const String &body) {
  int start = 0;
  int end = body.length();
  while (start < end && isspace((unsigned char)body[start])) start++;
  while (end > start && isspace((unsigned char)body[end - 1])) end--;
  String trimmed = body.substring(start, end);
  if (trimmed.length() == 0) return "";

  if (trimmed[0] == '{' || trimmed[0] == '[') {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, trimmed.c_str());
    if (err) return "";
    JsonVariant root = doc.as<JsonVariant>();
    String value;
    if (!findFirstScalar(root, value)) return "";
    return sanitizeDisplayValue(value);
  }

  return sanitizeDisplayValue(trimmed);
}

bool fetchStatusValue(const String &url, WiFiClient &client, String &outValue) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (url.length() == 0) return false;

  HTTPClient http;
  http.begin(client, url);
  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  String value = extractDisplayValue(payload);
  if (value.length() == 0) return false;
  outValue = value;
  return true;
}

bool updateStatusValue(String &statusValue) {
  String endpoint;
  loadEndpointData(endpoint);
  if (endpoint.length() == 0) return false;

  WiFiClient client;
  return fetchStatusValue(endpoint, client, statusValue);
}
