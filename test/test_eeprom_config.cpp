#include "eeprom_config.h"
#include "eeprom_utils.h"
#include <EEPROM.h>
#include <cstdio>
#include <cstdlib>

#define RUN_TEST(name, expr) do {                                    \
    printf("  TEST: %s ... ", name);                                 \
    if (!(expr)) { printf("FAIL\n"); return 1; }                     \
    printf("PASS\n");                                                \
} while(0)

static void wipe_eeprom() {
    for (int i = 0; i < EEPROM_SIZE; i++) EEPROM.write(i, 0);
    EEPROM.commit();
}

int main() {
    puts("\n=== EEPROM Config Tests ===\n");

    EEPROM.begin(EEPROM_SIZE);

    // --- ensureConfigInitialized: fresh EEPROM ---
    wipe_eeprom();
    RUN_TEST("magic initially empty", EEPROM.read(CONFIG_MAGIC_ADDR) == 0);
    ensureConfigInitialized();
    RUN_TEST("magic set", EEPROM.read(CONFIG_MAGIC_ADDR) == 0xA5);
    RUN_TEST("config version set", EEPROM.read(CONFIG_VERSION_ADDR) == 1);
    RUN_TEST("init sets default refresh interval 60", loadRefreshInterval() == 60);
    {
        String s, p;
        RUN_TEST("init: no WiFi credentials", loadWiFiCredentials(s, p) == false);
    }
    {
        String ep;
        loadEndpointData(ep);
        RUN_TEST("init: endpoint empty", ep == "");
    }
    RUN_TEST("init: brightness 0", loadBrightness() == 0);
    RUN_TEST("init: autoUpdate false", loadAutoUpdate() == false);
    RUN_TEST("init: lokiEnabled false", loadLokiEnabled() == false);

    // --- stale ArduinoWeatherClock EEPROM layout is discarded ---
    wipe_eeprom();
    writeStringToEEPROM(SSID_ADDR, "OldWiFi", 32);
    writeStringToEEPROM(PASS_ADDR, "oldpass", 32);
    EEPROM.write(FLAG_ADDR, 1);
    writeStringToEEPROM(65, "50.140", 15); // old latitude address overlaps ENDPOINT_ADDR
    writeStringToEEPROM(95, "5", 1);       // old brightness address, inside endpoint region
    EEPROM.write(118, 1);                  // old update-pending address, inside endpoint region
    EEPROM.commit();
    ensureConfigInitialized();
    {
        String s, p, ep;
        RUN_TEST("stale config: WiFi credentials cleared", loadWiFiCredentials(s, p) == false);
        loadEndpointData(ep);
        RUN_TEST("stale config: endpoint cleared", ep == "");
    }
    RUN_TEST("stale config: magic set", EEPROM.read(CONFIG_MAGIC_ADDR) == 0xA5);
    RUN_TEST("stale config: default refresh interval", loadRefreshInterval() == 60);
    RUN_TEST("stale config: autoUpdate cleared", loadAutoUpdate() == false);
    RUN_TEST("stale config: lokiEnabled cleared", loadLokiEnabled() == false);

    // --- ensureConfigInitialized preserves existing valid config ---
    wipe_eeprom();
    ensureConfigInitialized();
    saveWiFiCredentials("MyWiFi", "secret123");
    saveEndpointData("http://192.168.1.50/status");
    saveBrightness(9);
    saveRefreshInterval(120);
    saveAutoUpdate(true);
    saveLokiEnabled(true);
    ensureConfigInitialized();
    {
        String s, p, ep;
        RUN_TEST("preserve: WiFi creds kept", loadWiFiCredentials(s, p) == true);
        RUN_TEST("preserve: SSID", s == "MyWiFi");
        RUN_TEST("preserve: password", p == "secret123");
        loadEndpointData(ep);
        RUN_TEST("preserve: endpoint kept", ep == "http://192.168.1.50/status");
    }
    RUN_TEST("preserve: brightness kept", loadBrightness() == 9);
    RUN_TEST("preserve: refresh interval kept", loadRefreshInterval() == 120);
    RUN_TEST("preserve: autoUpdate kept", loadAutoUpdate() == true);
    RUN_TEST("preserve: lokiEnabled kept", loadLokiEnabled() == true);

    // --- Brightness ---
    wipe_eeprom();
    RUN_TEST("default brightness = 0", loadBrightness() == 0);
    saveBrightness(7);
    RUN_TEST("brightness 7 saved/loaded", loadBrightness() == 7);
    saveBrightness(15);
    RUN_TEST("brightness 15 saved/loaded", loadBrightness() == 15);
    saveBrightness(0);
    RUN_TEST("brightness 0 saved/loaded", loadBrightness() == 0);
    saveBrightness(20);
    RUN_TEST("brightness >15 clamped to 15", loadBrightness() == 15);
    saveBrightness(-5);
    RUN_TEST("brightness <0 clamped to 0", loadBrightness() == 0);
    EEPROM.write(BRIGHTNESS_ADDR, 200);
    EEPROM.commit();
    RUN_TEST("garbage brightness clamped on load", loadBrightness() == 15);

    // --- Refresh Interval (2 bytes) ---
    wipe_eeprom();
    RUN_TEST("default refresh interval = 60", loadRefreshInterval() == 60);
    saveRefreshInterval(30);
    RUN_TEST("refresh interval 30", loadRefreshInterval() == 30);
    saveRefreshInterval(10);
    RUN_TEST("refresh interval 10 (min)", loadRefreshInterval() == 10);
    saveRefreshInterval(3600);
    RUN_TEST("refresh interval 3600 (max)", loadRefreshInterval() == 3600);
    saveRefreshInterval(5);
    RUN_TEST("refresh interval <10 clamped to 10", loadRefreshInterval() == 10);
    saveRefreshInterval(99999);
    RUN_TEST("refresh interval >3600 clamped to 3600", loadRefreshInterval() == 3600);
    EEPROM.write(REFRESH_INTERVAL_ADDR, 0);
    EEPROM.write(REFRESH_INTERVAL_ADDR + 1, 0);
    EEPROM.commit();
    RUN_TEST("stored 0 falls back to default 60", loadRefreshInterval() == 60);
    EEPROM.write(REFRESH_INTERVAL_ADDR, 0xFF);
    EEPROM.write(REFRESH_INTERVAL_ADDR + 1, 0xFF);
    EEPROM.commit();
    RUN_TEST("stored 65535 falls back to default 60", loadRefreshInterval() == 60);

    // --- Auto-Update ---
    wipe_eeprom();
    RUN_TEST("default autoUpdate = false", loadAutoUpdate() == false);
    saveAutoUpdate(true);
    RUN_TEST("autoUpdate true", loadAutoUpdate() == true);
    saveAutoUpdate(false);
    RUN_TEST("autoUpdate false", loadAutoUpdate() == false);

    // --- Loki Enabled ---
    wipe_eeprom();
    RUN_TEST("default lokiEnabled = false", loadLokiEnabled() == false);
    saveLokiEnabled(true);
    RUN_TEST("lokiEnabled true", loadLokiEnabled() == true);
    saveLokiEnabled(false);
    RUN_TEST("lokiEnabled false", loadLokiEnabled() == false);

    // --- WiFi Credentials ---
    wipe_eeprom();
    {
        String ssid, pass;
        RUN_TEST("no credentials initially", loadWiFiCredentials(ssid, pass) == false);
    }
    saveWiFiCredentials("MyWiFi", "secret123");
    {
        String ssid, pass;
        RUN_TEST("credentials saved", loadWiFiCredentials(ssid, pass) == true);
        RUN_TEST("SSID matches", ssid == "MyWiFi");
        RUN_TEST("password matches", pass == "secret123");
    }
    saveWiFiCredentials("NewNet", "newpass");
    {
        String ssid, pass;
        loadWiFiCredentials(ssid, pass);
        RUN_TEST("SSID overwritten", ssid == "NewNet");
        RUN_TEST("password overwritten", pass == "newpass");
    }

    // --- Endpoint Data ---
    wipe_eeprom();
    {
        String ep;
        loadEndpointData(ep);
        RUN_TEST("default endpoint empty", ep == "");
    }
    saveEndpointData("http://192.168.1.50/status");
    {
        String ep;
        loadEndpointData(ep);
        RUN_TEST("endpoint saved", ep == "http://192.168.1.50/status");
    }
    saveEndpointData("https://example.com/api/v1/status?x=1");
    {
        String ep;
        loadEndpointData(ep);
        RUN_TEST("endpoint overwritten", ep == "https://example.com/api/v1/status?x=1");
    }
    {
        String longUrl = "http://example.com/";
        for (int i = 0; i < 80; i++) longUrl += "a";
        saveEndpointData(longUrl);
        String ep;
        loadEndpointData(ep);
        RUN_TEST("endpoint truncated to 80 chars", ep.length() == ENDPOINT_MAX_LEN);
        RUN_TEST("endpoint truncated content", ep == longUrl.substring(0, ENDPOINT_MAX_LEN));
    }

    // --- Verify isolation between config keys ---
    wipe_eeprom();
    saveBrightness(10);
    saveRefreshInterval(45);
    saveAutoUpdate(true);
    saveLokiEnabled(true);
    saveEndpointData("http://10.0.0.5/status");
    saveWiFiCredentials("Net", "pass");
    {
        String s, p, ep;
        RUN_TEST("isolation: brightness", loadBrightness() == 10);
        RUN_TEST("isolation: refreshInterval", loadRefreshInterval() == 45);
        RUN_TEST("isolation: autoUpdate", loadAutoUpdate() == true);
        RUN_TEST("isolation: lokiEnabled", loadLokiEnabled() == true);
        loadEndpointData(ep);
        RUN_TEST("isolation: endpoint", ep == "http://10.0.0.5/status");
        loadWiFiCredentials(s, p);
        RUN_TEST("isolation: SSID", s == "Net");
        RUN_TEST("isolation: password", p == "pass");
    }

    puts("\n---\nAll EEPROM config tests passed!");
    return 0;
}
