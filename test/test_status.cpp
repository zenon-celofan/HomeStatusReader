#include "status_utils.h"
#include "eeprom_utils.h"
#include "eeprom_map.h"
#include "EEPROM.h"
#include "ESP8266WiFi.h"
#include "ESP8266HTTPClient.h"
#include "Arduino.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define RUN_TEST(name, expr) do {                                    \
    printf("  TEST: %s ... ", name);                                 \
    if (!(expr)) { printf("FAIL\n"); return 1; }                     \
    printf("PASS\n");                                                \
} while(0)

int main() {
    puts("\n=== sanitizeDisplayValue Tests ===\n");

    RUN_TEST("uppercases", sanitizeDisplayValue("home") == "HOME");
    RUN_TEST("keeps digits", sanitizeDisplayValue("1234") == "1234");
    RUN_TEST("truncates to 4", sanitizeDisplayValue("AWAYFROMHOME") == "AWAY");
    RUN_TEST("strips symbols", sanitizeDisplayValue("12:34") == "1234");
    RUN_TEST("strips spaces", sanitizeDisplayValue(" on air ") == "ONAI");
    RUN_TEST("short value kept", sanitizeDisplayValue("OK") == "OK");
    RUN_TEST("single char", sanitizeDisplayValue("x") == "X");
    RUN_TEST("no alnum -> empty", sanitizeDisplayValue("---") == "");
    RUN_TEST("empty -> empty", sanitizeDisplayValue("") == "");
    RUN_TEST("mixed symbols and letters", sanitizeDisplayValue("a-b_c!") == "ABC");
    RUN_TEST("only first 4 alnum", sanitizeDisplayValue("ab12cd34") == "AB12");

    puts("\n=== extractDisplayValue Tests ===\n");

    // --- Plain text responses ---
    RUN_TEST("plain text", extractDisplayValue("HOME") == "HOME");
    RUN_TEST("plain text lowercase -> upper", extractDisplayValue("away") == "AWAY");
    RUN_TEST("leading/trailing whitespace trimmed", extractDisplayValue("  \r\n home \t\n") == "HOME");
    RUN_TEST("plain text with colon", extractDisplayValue("12:34") == "1234");
    RUN_TEST("plain text longer than 4", extractDisplayValue("ABCDEF") == "ABCD");
    RUN_TEST("plain text short", extractDisplayValue("OK") == "OK");
    RUN_TEST("plain text no alnum", extractDisplayValue("---") == "");
    RUN_TEST("empty body", extractDisplayValue("") == "");
    RUN_TEST("whitespace-only body", extractDisplayValue("   \n\t ") == "");

    // --- JSON responses ---
    RUN_TEST("JSON string value", extractDisplayValue("{\"value\":\"HOME\"}") == "HOME");
    RUN_TEST("JSON status lowercase", extractDisplayValue("{\"status\":\"away\"}") == "AWAY");
    RUN_TEST("JSON nested object", extractDisplayValue("{\"data\":{\"status\":\"HOME\"}}") == "HOME");
    RUN_TEST("JSON number", extractDisplayValue("{\"count\":42}") == "42");
    RUN_TEST("JSON bool true -> TRUE", extractDisplayValue("{\"ok\":true}") == "TRUE");
    RUN_TEST("JSON bool false -> FALS", extractDisplayValue("{\"ok\":false}") == "FALS");
    RUN_TEST("JSON array first scalar", extractDisplayValue("{\"values\":[\"OPEN\",\"CLOSED\"]}") == "OPEN");
    RUN_TEST("JSON with whitespace around", extractDisplayValue("  {\"value\":\"12:34\"}  ") == "1234");
    RUN_TEST("JSON value longer than 4", extractDisplayValue("{\"value\":\"RUNNING\"}") == "RUNN");
    RUN_TEST("JSON empty object", extractDisplayValue("{}") == "");
    RUN_TEST("JSON no scalar values", extractDisplayValue("{\"data\":{},\"list\":[]}") == "");
    RUN_TEST("JSON invalid", extractDisplayValue("{\"value\":") == "");
    RUN_TEST("JSON value with no alnum", extractDisplayValue("{\"value\":\"---\"}") == "");
    RUN_TEST("JSON top-level array", extractDisplayValue("[\"OPEN\"]") == "OPEN");

    puts("\n=== fetchStatusValue Tests ===\n");

    WiFiClient client;
    String value;

    // --- WiFi not connected ---
    {
        WiFi.resetCounters();
        WiFi.setStatus(WL_DISCONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("HOME");
        value = "OLD";
        RUN_TEST("not connected: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
        RUN_TEST("not connected: value unchanged", value == "OLD");
    }

    // --- Empty URL ---
    {
        WiFi.setStatus(WL_CONNECTED);
        value = "OLD";
        RUN_TEST("empty URL: returns false",
            fetchStatusValue("", client, value) == false);
        RUN_TEST("empty URL: value unchanged", value == "OLD");
    }

    // --- HTTP 200 plain text ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("HOME");
        value = "";
        RUN_TEST("HTTP 200 plain: returns true",
            fetchStatusValue("http://example.com/status", client, value) == true);
        RUN_TEST("HTTP 200 plain: value", value == "HOME");
    }

    // --- HTTP 200 JSON ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("{\"status\":\"away\"}");
        value = "";
        RUN_TEST("HTTP 200 JSON: returns true",
            fetchStatusValue("http://example.com/status", client, value) == true);
        RUN_TEST("HTTP 200 JSON: value", value == "AWAY");
    }

    // --- HTTP 200 short value with whitespace ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("  ok \n");
        value = "";
        RUN_TEST("HTTP 200 short: returns true",
            fetchStatusValue("http://example.com/status", client, value) == true);
        RUN_TEST("HTTP 200 short: value", value == "OK");
    }

    // --- HTTP 404 ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(404);
        HTTPClient::setPayload("Not Found");
        value = "OLD";
        RUN_TEST("HTTP 404: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
        RUN_TEST("HTTP 404: value unchanged", value == "OLD");
    }

    // --- HTTP 500 ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(500);
        HTTPClient::setPayload("Server Error");
        value = "OLD";
        RUN_TEST("HTTP 500: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
        RUN_TEST("HTTP 500: value unchanged", value == "OLD");
    }

    // --- HTTP code 0 (connection error) ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(0);
        HTTPClient::setPayload("");
        value = "OLD";
        RUN_TEST("HTTP 0: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
        RUN_TEST("HTTP 0: value unchanged", value == "OLD");
    }

    // --- HTTP 200 empty body ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("");
        value = "OLD";
        RUN_TEST("HTTP 200 empty body: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
        RUN_TEST("HTTP 200 empty body: value unchanged", value == "OLD");
    }

    // --- HTTP 200 body with no alphanumeric chars ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("---");
        value = "OLD";
        RUN_TEST("HTTP 200 no alnum: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
    }

    // --- HTTP 200 invalid JSON ---
    {
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("{\"value\":");
        value = "OLD";
        RUN_TEST("HTTP 200 invalid JSON: returns false",
            fetchStatusValue("http://example.com/status", client, value) == false);
    }

    puts("\n=== updateStatusValue Tests ===\n");

    // --- Empty endpoint in EEPROM ---
    {
        EEPROM.reset();
        EEPROM.begin(EEPROM_SIZE);
        WiFi.resetCounters();
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("HOME");
        value = "OLD";
        RUN_TEST("empty endpoint: returns false", updateStatusValue(value) == false);
        RUN_TEST("empty endpoint: value unchanged", value == "OLD");
    }

    // --- Valid endpoint in EEPROM, HTTP 200 JSON ---
    {
        EEPROM.reset();
        writeStringToEEPROM(ENDPOINT_ADDR, "http://192.168.1.50/status", ENDPOINT_MAX_LEN);
        WiFi.resetCounters();
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("{\"value\":\"HOME\"}");
        value = "";
        RUN_TEST("valid endpoint: returns true", updateStatusValue(value) == true);
        RUN_TEST("valid endpoint: value", value == "HOME");
    }

    // --- Valid endpoint in EEPROM, HTTP 500 ---
    {
        EEPROM.reset();
        writeStringToEEPROM(ENDPOINT_ADDR, "http://192.168.1.50/status", ENDPOINT_MAX_LEN);
        WiFi.resetCounters();
        WiFi.setStatus(WL_CONNECTED);
        HTTPClient::setHttpCode(500);
        HTTPClient::setPayload("Server Error");
        value = "OLD";
        RUN_TEST("HTTP 500: returns false", updateStatusValue(value) == false);
        RUN_TEST("HTTP 500: value unchanged", value == "OLD");
    }

    // --- Valid endpoint in EEPROM, WiFi disconnected ---
    {
        EEPROM.reset();
        writeStringToEEPROM(ENDPOINT_ADDR, "http://192.168.1.50/status", ENDPOINT_MAX_LEN);
        WiFi.resetCounters();
        WiFi.setStatus(WL_DISCONNECTED);
        HTTPClient::setHttpCode(200);
        HTTPClient::setPayload("HOME");
        value = "OLD";
        RUN_TEST("no WiFi: returns false", updateStatusValue(value) == false);
        RUN_TEST("no WiFi: value unchanged", value == "OLD");
    }

    puts("\n---\nAll status tests passed!");
    return 0;
}
