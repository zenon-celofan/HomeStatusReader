#include "display_utils.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define RUN_TEST(name, expr) do {                                    \
    printf("  TEST: %s ... ", name);                                 \
    if (!(expr)) { printf("FAIL\n"); return 1; }                     \
    printf("PASS\n");                                                \
} while(0)

static bool text_eq(const DisplayDecision &d, const char *expected) {
    return strcmp(d.text, expected) == 0;
}

int main() {
    puts("\n=== decideDisplayContent Tests ===\n");

    // --- AP mode ---
    {
        auto d = decideDisplayContent(true, false, 0, 0, String("HOME"));
        RUN_TEST("AP mode text", text_eq(d, "AP"));
        RUN_TEST("AP mode centered", d.centered == true);
    }

    // --- WiFi stale, cycle < 1000 -> "wifi" centered ---
    {
        // wifiDisconnectedSince = 1000, currentMillis = 61999 => stale (60999 > 60000),
        // cycle = 60999 % 10000 = 999 < 1000
        auto d = decideDisplayContent(false, true, 1000, 61999, String("HOME"));
        RUN_TEST("wifi stale cycle<1000 text", text_eq(d, "wifi"));
        RUN_TEST("wifi stale cycle<1000 centered", d.centered == true);
    }

    // --- WiFi stale, cycle >= 1000 -> status value, centered ---
    {
        auto d = decideDisplayContent(false, true, 1000, 62000, String("HOME"));
        RUN_TEST("wifi stale cycle>=1000 text", text_eq(d, "HOME"));
        RUN_TEST("wifi stale cycle>=1000 centered", d.centered == true);
    }

    // --- WiFi stale, cycle >= 1000, no status yet -> "----" ---
    {
        auto d = decideDisplayContent(false, true, 1000, 62000, String(""));
        RUN_TEST("wifi stale no status text", text_eq(d, "----"));
        RUN_TEST("wifi stale no status centered", d.centered == true);
    }

    // --- NOT stale: wifiDisconnectedSince=0 means never disconnected ---
    {
        auto d = decideDisplayContent(false, true, 0, 60001, String("AWAY"));
        RUN_TEST("wifi never disconnected shows status", text_eq(d, "AWAY"));
        RUN_TEST("status centered", d.centered == true);
    }

    // --- NOT stale: wasEverConnected=false ---
    {
        auto d = decideDisplayContent(false, false, 5000, 200000, String("1234"));
        RUN_TEST("never connected shows status", text_eq(d, "1234"));
    }

    // --- NOT stale: exactly 60s elapsed is not stale yet (> 60000 required) ---
    {
        auto d = decideDisplayContent(false, true, 150000, 210000, String("AWAY"));
        RUN_TEST("exactly 60s elapsed shows status", text_eq(d, "AWAY"));
    }

    // --- stale: 60001ms elapsed -> wifi blink phase ---
    {
        auto d = decideDisplayContent(false, true, 150000, 210001, String("AWAY"));
        RUN_TEST("60001ms elapsed blinks wifi", text_eq(d, "wifi"));
    }

    // --- normal operation, no value fetched yet -> "----" ---
    {
        auto d = decideDisplayContent(false, true, 0, 1000, String(""));
        RUN_TEST("no status text", text_eq(d, "----"));
        RUN_TEST("no status centered", d.centered == true);
    }

    // --- short status values ---
    {
        auto d = decideDisplayContent(false, true, 0, 1000, String("OK"));
        RUN_TEST("short value OK", text_eq(d, "OK"));
        RUN_TEST("short value centered", d.centered == true);
    }
    {
        auto d = decideDisplayContent(false, true, 0, 1000, String("7"));
        RUN_TEST("single char value", text_eq(d, "7"));
    }

    puts("\n=== detectDisplayChange Tests ===\n");

    {
        String last = "";
        RUN_TEST("first call detects change", detectDisplayChange("hello", last) == true);
        RUN_TEST("first call updates last", last == "hello");
    }
    {
        String last = "hello";
        RUN_TEST("same text no change", detectDisplayChange("hello", last) == false);
        RUN_TEST("same text last unchanged", last == "hello");
    }
    {
        String last = "hello";
        RUN_TEST("different text detects change", detectDisplayChange("world", last) == true);
        RUN_TEST("different text updates last", last == "world");
    }
    {
        String last = "1234";
        RUN_TEST("change to wifi", detectDisplayChange("wifi", last) == true);
        RUN_TEST("no change after update", detectDisplayChange("wifi", last) == false);
    }

    puts("\n---\nAll display tests passed!");
    return 0;
}
