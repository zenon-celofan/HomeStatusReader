#include "eeprom_config.h"
#include "eeprom_utils.h"
#include <EEPROM.h>

static const uint8_t CONFIG_MAGIC = 0xA5;
static const uint8_t CONFIG_VERSION = 1;

void ensureConfigInitialized() {
  if (EEPROM.read(CONFIG_MAGIC_ADDR) == CONFIG_MAGIC &&
      EEPROM.read(CONFIG_VERSION_ADDR) == CONFIG_VERSION) {
    return;
  }
  for (int i = 0; i < EEPROM_SIZE; i++) {
    EEPROM.write(i, 0);
  }
  EEPROM.write(CONFIG_MAGIC_ADDR, CONFIG_MAGIC);
  EEPROM.write(CONFIG_VERSION_ADDR, CONFIG_VERSION);
  EEPROM.write(REFRESH_INTERVAL_ADDR, REFRESH_INTERVAL_DEFAULT >> 8);
  EEPROM.write(REFRESH_INTERVAL_ADDR + 1, REFRESH_INTERVAL_DEFAULT & 0xFF);
  EEPROM.commit();
}

// --- Brightness (0..15) ---
int loadBrightness() {
  int brightness = EEPROM.read(BRIGHTNESS_ADDR);
  if (brightness > 15) brightness = 15;
  return brightness;
}

void saveBrightness(int brightness) {
  if (brightness < 0) brightness = 0;
  if (brightness > 15) brightness = 15;
  EEPROM.write(BRIGHTNESS_ADDR, brightness);
  EEPROM.commit();
}

// --- Refresh Interval (seconds, 2 bytes) ---
int loadRefreshInterval() {
  int seconds = EEPROM.read(REFRESH_INTERVAL_ADDR) << 8;
  seconds += EEPROM.read(REFRESH_INTERVAL_ADDR + 1);
  if (seconds < REFRESH_INTERVAL_MIN || seconds > REFRESH_INTERVAL_MAX) {
    return REFRESH_INTERVAL_DEFAULT;
  }
  return seconds;
}

void saveRefreshInterval(int seconds) {
  if (seconds < REFRESH_INTERVAL_MIN) seconds = REFRESH_INTERVAL_MIN;
  if (seconds > REFRESH_INTERVAL_MAX) seconds = REFRESH_INTERVAL_MAX;
  EEPROM.write(REFRESH_INTERVAL_ADDR, seconds >> 8);
  EEPROM.write(REFRESH_INTERVAL_ADDR + 1, seconds & 0xFF);
  EEPROM.commit();
}

// --- Auto-Update ---
bool loadAutoUpdate() {
  return EEPROM.read(AUTO_UPDATE_ADDR) == 1;
}

void saveAutoUpdate(bool enabled) {
  EEPROM.write(AUTO_UPDATE_ADDR, enabled ? 1 : 0);
  EEPROM.commit();
}

// --- Loki Enabled ---
bool loadLokiEnabled() {
  return EEPROM.read(LOKI_ENABLED_ADDR) == 1;
}

void saveLokiEnabled(bool enabled) {
  EEPROM.write(LOKI_ENABLED_ADDR, enabled ? 1 : 0);
  EEPROM.commit();
}

// --- WiFi Credentials ---
bool loadWiFiCredentials(String &ssid, String &password) {
  if (EEPROM.read(FLAG_ADDR) == 1) {
    ssid = readStringFromEEPROM(SSID_ADDR, 32);
    password = readStringFromEEPROM(PASS_ADDR, 32);
    return true;
  }
  return false;
}

void saveWiFiCredentials(const String &ssid, const String &password) {
  writeStringToEEPROM(SSID_ADDR, ssid, 32);
  writeStringToEEPROM(PASS_ADDR, password, 32);
  EEPROM.write(FLAG_ADDR, 1);
  EEPROM.commit();
}

// --- Endpoint URL ---
void saveEndpointData(const String &endpoint) {
  writeStringToEEPROM(ENDPOINT_ADDR, endpoint, ENDPOINT_MAX_LEN);
  EEPROM.commit();
}

void loadEndpointData(String &endpoint) {
  endpoint = readStringFromEEPROM(ENDPOINT_ADDR, ENDPOINT_MAX_LEN);
}
