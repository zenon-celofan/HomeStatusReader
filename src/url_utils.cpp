#include "url_utils.h"
#include <cctype>

static bool startsWithIgnoreCase(const String &s, const char *prefix) {
  int i = 0;
  while (prefix[i] != '\0') {
    if (i >= s.length()) return false;
    char a = s[i];
    char b = prefix[i];
    if (a >= 'A' && a <= 'Z') a = a - 'A' + 'a';
    if (b >= 'A' && b <= 'Z') b = b - 'A' + 'a';
    if (a != b) return false;
    i++;
  }
  return true;
}

String buildLokiUrl(const String &lokiIP, const String &lokiPort) {
  return "http://" + lokiIP + ":" + lokiPort + "/loki/api/v1/push";
}

String normalizeEndpointUrl(const String &input) {
  int start = 0;
  int end = input.length();
  while (start < end && isspace((unsigned char)input[start])) start++;
  while (end > start && isspace((unsigned char)input[end - 1])) end--;
  String trimmed = input.substring(start, end);
  if (trimmed.length() == 0) return "";
  if (startsWithIgnoreCase(trimmed, "http://") || startsWithIgnoreCase(trimmed, "https://")) {
    return trimmed;
  }
  return "http://" + trimmed;
}

bool isHttpsUrl(const String &url) {
  return startsWithIgnoreCase(url, "https://");
}
