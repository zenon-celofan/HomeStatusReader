#pragma once

#include <WString.h>

class WiFiClient;

String sanitizeDisplayValue(const String &input);
String extractDisplayValue(const String &body);

bool fetchStatusValue(const String &url, WiFiClient &client, String &outValue);
bool updateStatusValue(String &statusValue);
