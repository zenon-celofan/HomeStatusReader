#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>
#include <EEPROM.h>
#include <ArduinoJson.h>

// Firmware version (must match the GitHub release tag)
#define FIRMWARE_VERSION "0.1.0"

#define GITHUB_REPO_URL "https://github.com/zenon-celofan/HomeStatusReader"

void setup() {
  Serial.begin(115200);
  Serial.printf("FIRMWARE VERSION: %s\n", FIRMWARE_VERSION);
}

void loop() {
}
