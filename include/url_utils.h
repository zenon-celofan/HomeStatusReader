#pragma once

#include <WString.h>

String buildLokiUrl(const String &lokiIP, const String &lokiPort);
String normalizeEndpointUrl(const String &input);
bool isHttpsUrl(const String &url);
