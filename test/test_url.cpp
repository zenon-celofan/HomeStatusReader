#include "url_utils.h"
#include <cstdio>
#include <cstdlib>

#define RUN_TEST(name, expr) do {                                    \
    printf("  TEST: %s ... ", name);                                 \
    if (!(expr)) { printf("FAIL\n"); return 1; }                     \
    printf("PASS\n");                                                \
} while(0)

int main() {
    puts("\n=== URL Utils Tests ===\n");

    // --- buildLokiUrl ---
    RUN_TEST("Loki URL basic",
        buildLokiUrl("192.168.1.100", "3100")
        == "http://192.168.1.100:3100/loki/api/v1/push");

    RUN_TEST("Loki URL different port",
        buildLokiUrl("10.0.0.1", "9090")
        == "http://10.0.0.1:9090/loki/api/v1/push");

    RUN_TEST("Loki URL empty port",
        buildLokiUrl("127.0.0.1", "")
        == "http://127.0.0.1:/loki/api/v1/push");

    // --- normalizeEndpointUrl ---
    RUN_TEST("http URL unchanged",
        normalizeEndpointUrl("http://192.168.1.50/status")
        == "http://192.168.1.50/status");

    RUN_TEST("https URL unchanged",
        normalizeEndpointUrl("https://example.com/api/status")
        == "https://example.com/api/status");

    RUN_TEST("missing scheme gets http://",
        normalizeEndpointUrl("192.168.1.50/status")
        == "http://192.168.1.50/status");

    RUN_TEST("hostname without scheme",
        normalizeEndpointUrl("example.com/status")
        == "http://example.com/status");

    RUN_TEST("host with port without scheme",
        normalizeEndpointUrl("localhost:8080/status")
        == "http://localhost:8080/status");

    RUN_TEST("leading/trailing spaces trimmed",
        normalizeEndpointUrl("  http://example.com/status  ")
        == "http://example.com/status");

    RUN_TEST("spaces trimmed and scheme added",
        normalizeEndpointUrl("  example.com/status\n")
        == "http://example.com/status");

    RUN_TEST("uppercase HTTP scheme kept",
        normalizeEndpointUrl("HTTP://example.com/status")
        == "HTTP://example.com/status");

    RUN_TEST("uppercase HTTPS scheme kept",
        normalizeEndpointUrl("HTTPS://example.com/status")
        == "HTTPS://example.com/status");

    RUN_TEST("empty input stays empty",
        normalizeEndpointUrl("") == "");

    RUN_TEST("whitespace-only input stays empty",
        normalizeEndpointUrl("   \t\n ") == "");

    // --- isHttpsUrl ---
    RUN_TEST("https URL is https", isHttpsUrl("https://example.com/status") == true);
    RUN_TEST("uppercase HTTPS is https", isHttpsUrl("HTTPS://example.com/status") == true);
    RUN_TEST("http URL is not https", isHttpsUrl("http://example.com/status") == false);
    RUN_TEST("no scheme is not https", isHttpsUrl("example.com/status") == false);
    RUN_TEST("empty is not https", isHttpsUrl("") == false);

    puts("\n---\nAll URL tests passed!");
    return 0;
}
