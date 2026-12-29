#include "Arduino.h"
#include "EEPROM.h"
#include "ESP8266WiFi.h"
#include "ESP8266HTTPClient.h"
#include "WString.h"
#include <cstdio>

#define RUN_TEST(name, expr) do {                                    \
    printf("  TEST: %s ... ", name);                                 \
    if (!(expr)) { printf("FAIL\n"); return 1; }                     \
    printf("PASS\n");                                                \
} while(0)

int main() {
    puts("\n=== Native Test Harness Smoke Tests ===\n");

    RUN_TEST("String concatenation",
        String("foo") + String("bar") == "foobar");

    RUN_TEST("String int constructor",
        String(42) == "42");

    EEPROM.begin(TEST_EEPROM_SIZE);
    EEPROM.write(5, 123);
    RUN_TEST("EEPROM write/read", EEPROM.read(5) == 123);

    WiFi.setLocalIP(IPAddress(10, 0, 0, 7));
    RUN_TEST("WiFi mock localIP", WiFi.localIP().toString() == "10.0.0.7");

    HTTPClient::setPayload("{\"ok\":true}");
    HTTPClient::setConnected(true);
    RUN_TEST("HTTPClient mock payload", HTTPClient().getString() == "{\"ok\":true}");

    RUN_TEST("mock_millis", (mock_millis = 1000, millis() == 1000));

    puts("\n=== All harness tests passed ===");
    return 0;
}
