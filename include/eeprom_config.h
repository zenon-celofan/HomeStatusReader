#pragma once

#include <WString.h>
#include "eeprom_map.h"

void ensureConfigInitialized();

int loadBrightness();
void saveBrightness(int brightness);

int loadRefreshInterval();
void saveRefreshInterval(int seconds);

bool loadAutoUpdate();
void saveAutoUpdate(bool enabled);

bool loadLokiEnabled();
void saveLokiEnabled(bool enabled);

bool loadWiFiCredentials(String &ssid, String &password);
void saveWiFiCredentials(const String &ssid, const String &password);

void loadEndpointData(String &endpoint);
void saveEndpointData(const String &endpoint);
