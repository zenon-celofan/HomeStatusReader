#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <EEPROM.h>
#include <time.h>
#include <MD_Parola.h>
#include <MD_MAX72XX.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include "CustomFont.h"
#include <AsyncTimer.h>
#include <WiFiClientSecureBearSSL.h>

#include "semver_compare.h"
#include "eeprom_utils.h"
#include "eeprom_map.h"
#include "eeprom_config.h"
#include "url_utils.h"
#include "device_utils.h"
#include "metrics_utils.h"
#include "display_utils.h"
#include "update_utils.h"
#include "loki_utils.h"
#include "status_utils.h"
#include "wifi_utils.h"

// Firmware version (must match the GitHub release tag)
#define FIRMWARE_VERSION "0.1.2"
#define MAX_UPDATE_ATTEMPTS 2

#define GITHUB_REPO_URL "https://github.com/zenon-celofan/HomeStatusReader"

// Variables for WiFi and WebServer
String ssid = "";
String password = "";

ESP8266WebServer server(80);
bool apMode = false; // Variable to indicate if AP mode is active

// Time (UTC via NTP) used for Loki timestamps and metrics
const char* ntpServer1 = "pool.ntp.org";
const char* ntpServer2 = "time.nist.gov";
struct tm timeinfo;

// Runtime state
unsigned long uptime_seconds = 0;
int brightness = 0; // Variable to store the display brightness
int refreshInterval = REFRESH_INTERVAL_DEFAULT; // Endpoint poll interval in seconds
String statusValue = ""; // Last successfully fetched status value (up to 4 chars)
unsigned long statusFetchFailures = 0;

// Tickers for periodic tasks
AsyncTimer t;

// WiFi connectivity tracking
unsigned long lastWifiConnectedAt = 0;
unsigned long wifiDisconnectedSince = 0;
bool wifiWasEverConnected = false;

// Define LED Matrix configuration
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define CLK_PIN   D5  // or SCK
#define DATA_PIN  D7  // or MOSI
#define CS_PIN    D8  // or SS

MD_Parola matrixDisplay = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

// Global variables for Loki configuration
String lokiURL;
String deviceName;
String lastDisplayContent;

// OTA update variables
String latestVersion = "";
String updateUrl = "";

// Forward declarations
bool connectToWiFi(const String &ssid, const String &password);
void updateStatus();
void loki(const String &category, const String &logMessage);
bool checkForUpdates(String &latestTag, String &downloadUrl);
bool performOTAUpdate(const String &url);
void handleUpdateBootCheck();

// Check GitHub for latest release
bool checkForUpdates(String &latestTag, String &downloadUrl) {
  BearSSL::WiFiClientSecure client;
  client.setInsecure();
  client.setBufferSizes(512, 512);
  return ::checkForUpdates(latestTag, downloadUrl, FIRMWARE_VERSION, client);
}

// Perform OTA update by downloading firmware and flashing manually
bool performOTAUpdate(const String &url) {
  BearSSL::WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, url);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(120000);
  int httpCode = http.GET();
  int contentLength = http.getSize();
  WiFiClient *stream = http.getStreamPtr();
  return ::flashOTAUpdate(http, *stream, Update, httpCode, contentLength);
}

// Handle boot-time update check and rollback
void handleUpdateBootCheck() {
  uint8_t attempts = 0;
  UpdateBootAction action = handleUpdateBootEEPROM(MAX_UPDATE_ATTEMPTS, attempts);

  if (action == UPDATE_BOOT_RETRY) {
    unsigned long start = millis();
    while (millis() - start < 10000) {
      server.handleClient();
      matrixDisplay.displayAnimate();
      t.handle();
    }
    Serial.println("Sanity timer passed - marking update as verified");
    EEPROM.write(UPDATE_PENDING_ADDR, 0);
    EEPROM.write(UPDATE_ATTEMPTS_ADDR, 0);
    EEPROM.commit();
  }
}

// Function to send log to Loki server
void loki(const String &category, const String &logMessage) {
  sendLokiIfEnabled(lokiURL, deviceName, category, logMessage);
}

void reconnectWifi() {
  unsigned long dur = 0;
  switch (evaluateReconnectWifi(WiFi.status() == WL_CONNECTED, wifiDisconnectedSince, millis(), &dur)) {
    case WIFI_FIRST_LOST:
      wifiDisconnectedSince = millis();
      Serial.println("Wi-Fi disconnected. Attempting to reconnect...");
      loki("wifi", "Attempting WiFi reconnection");
      connectToWiFi(ssid, password);
      break;
    case WIFI_RECONNECTED:
      Serial.printf("Wi-Fi reconnected after %lu seconds\n", dur);
      loki("wifi", "WiFi reconnected after " + String(dur) + "s");
      lastWifiConnectedAt = millis();
      wifiDisconnectedSince = 0;
      break;
    default:
      break;
  }
}

// Serve the configuration page
void serveConfigPage() {
  String storedSsid = WiFi.SSID();
  String storedPassword = readStringFromEEPROM(PASS_ADDR, 32);
  String endpoint = readStringFromEEPROM(ENDPOINT_ADDR, ENDPOINT_MAX_LEN);
  String brightnessStr = String(loadBrightness());
  String refreshIntervalStr = String(loadRefreshInterval());
  String lokiIP1 = readStringFromEEPROM(LOKI_IP1_ADDR, 3);
  String lokiIP2 = readStringFromEEPROM(LOKI_IP2_ADDR, 3);
  String lokiIP3 = readStringFromEEPROM(LOKI_IP3_ADDR, 3);
  String lokiIP4 = readStringFromEEPROM(LOKI_IP4_ADDR, 3);
  String lokiPort = readStringFromEEPROM(LOKI_PORT_ADDR, 5);
  bool autoUpdate = loadAutoUpdate();
  bool lokiEnabled = loadLokiEnabled();
  Serial.printf("Config page loaded - auto_update from EEPROM: %s (addr %d)\n",
    autoUpdate ? "true" : "false", AUTO_UPDATE_ADDR);

  String html = R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
        <title>Status Reader Configuration</title>
        <meta name="viewport" content="width=device-width, initial-scale=1.0">
        <style>
            body {
                font-family: Arial, sans-serif;
                margin: 0;
                padding: 0;
                display: flex;
                flex-direction: column;
                align-items: center;
                justify-content: center;
                min-height: 100vh;
                background-color: #f5f5f5;
                padding-top: 40px;
                padding-bottom: 40px;
            }
            h1 {
                color: #333;
                font-size: 24px;
                margin-bottom: 20px;
            }
            form {
                padding: 20px;
                width: 90%;
                max-width: 400px;
                box-sizing: border-box;
            }
            input, select {
                width: calc(100% - 20px);
                padding: 10px;
                margin: 10px 0;
                border: 1px solid #ccc;
                border-radius: 5px;
                font-size: 16px;
            }
            input[type="number"] {
                -moz-appearance: textfield;
            }
            input[type="number"]::-webkit-outer-spin-button,
            input[type="number"]::-webkit-inner-spin-button {
                -webkit-appearance: none;
                margin: 0;
            }
            button {
                width: 100%;
                padding: 10px;
                background-color: #007BFF;
                color: #fff;
                border: none;
                border-radius: 5px;
                font-size: 16px;
                cursor: pointer;
                transition: background-color 0.3s ease;
            }
            button:hover {
                background-color: #0056b3;
            }
            .field-description {
                font-size: 14px;
                color: #777;
                margin-top: -10px;
                margin-bottom: 10px;
            }
            #advancedOptions {
                display: block;
            }
            .ip-part {
                width: 14%;
                display: inline-block;
                margin-right: 2%;
            }
            .checkbox-row {
                display: flex;
                align-items: center;
                margin: 10px 0;
            }
            .checkbox-row input[type="checkbox"] {
                width: auto;
                margin-right: 8px;
                margin-top: 0;
                margin-bottom: 0;
            }
            .checkbox-row label {
                font-size: 16px;
                color: #333;
            }
            .repo-link {
                font-size: 14px;
                color: #007BFF;
                margin-top: -5px;
                margin-bottom: 10px;
            }
            .update-section {
                margin-top: 15px;
                padding-top: 10px;
                border-top: 1px solid #ddd;
            }
            .loki-fields.disabled input {
                background-color: #e9ecef;
                color: #6c757d;
                pointer-events: none;
            }
        </style>
    </head>
    <body>
        <h1>Status Reader Configuration</h1>
        <form action="/save" method="POST">
            <input type="text" name="ssid" value=")rawliteral" + storedSsid + R"rawliteral(" placeholder="WiFi SSID" required>
            <div class="field-description">Enter the SSID of your WiFi network.</div>
            <input type="password" name="password" value=")rawliteral" + storedPassword + R"rawliteral(" placeholder="WiFi Password" required>
            <div class="field-description">Enter the password for your WiFi network.</div>
            <input type="text" name="endpoint" value=")rawliteral" + endpoint + R"rawliteral(" placeholder="http://192.168.1.50/status" maxlength="80" required>
            <div class="field-description">Enter the address of the HTTP endpoint returning the status value (plain text or JSON).</div>
            <input type="number" name="brightness" value=")rawliteral" + brightnessStr + R"rawliteral(" min="0" max="15" required>
            <div class="field-description">Set the brightness level for the LED display (0 = dimmest, 15 = brightest).</div>
            <input type="number" name="refresh_interval" value=")rawliteral" + refreshIntervalStr + R"rawliteral(" min="10" max="3600" required>
            <div class="field-description">How often to fetch the status in seconds (10 - 3600).</div>
            <div id="advancedOptions">
                <div>Advanced Options:</div>
                <input type="hidden" name="loki_enabled" value="0">
                <div class="checkbox-row">
                    <input type="checkbox" id="loki_enabled" name="loki_enabled" value="1")rawliteral" + (lokiEnabled ? " checked" : "") + R"rawliteral(>
                    <label for="loki_enabled">Enable Loki logging</label>
                </div>
                <div id="lokiFields" class="loki-fields)rawliteral" + (lokiEnabled ? "" : " disabled") + R"rawliteral(">
                    <input type="number" class="ip-part" name="loki_ip1" value=")rawliteral" + lokiIP1 + R"rawliteral(" min="0" max="255" required )rawliteral" + (lokiEnabled ? "" : "disabled") + R"rawliteral(>
                    <input type="number" class="ip-part" name="loki_ip2" value=")rawliteral" + lokiIP2 + R"rawliteral(" min="0" max="255" required )rawliteral" + (lokiEnabled ? "" : "disabled") + R"rawliteral(>
                    <input type="number" class="ip-part" name="loki_ip3" value=")rawliteral" + lokiIP3 + R"rawliteral(" min="0" max="255" required )rawliteral" + (lokiEnabled ? "" : "disabled") + R"rawliteral(>
                    <input type="number" class="ip-part" name="loki_ip4" value=")rawliteral" + lokiIP4 + R"rawliteral(" min="0" max="255" required )rawliteral" + (lokiEnabled ? "" : "disabled") + R"rawliteral(>
                    <div class="field-description">Enter the IP address of the Loki server.</div>
                    <input type="number" name="loki_port" value=")rawliteral" + lokiPort + R"rawliteral(" placeholder="Loki Server Port" required )rawliteral" + (lokiEnabled ? "" : "disabled") + R"rawliteral(>
                    <div class="field-description">Enter the port for the Loki server.</div>
                </div>
                <script>
                    document.getElementById('loki_enabled').addEventListener('change', function() {
                        var fields = document.getElementById('lokiFields');
                        var inputs = fields.querySelectorAll('input');
                        if (this.checked) {
                            fields.classList.remove('disabled');
                            for (var i = 0; i < inputs.length; i++) inputs[i].disabled = false;
                        } else {
                            fields.classList.add('disabled');
                            for (var i = 0; i < inputs.length; i++) inputs[i].disabled = true;
                        }
                    });
                </script>
            </div>
            <div class="update-section">
                <div>Auto Update:</div>
                <input type="hidden" name="auto_update" value="0">
                <div class="checkbox-row">
                    <input type="checkbox" id="auto_update" name="auto_update" value="1")rawliteral" + (autoUpdate ? " checked" : "") + R"rawliteral(>
                    <label for="auto_update">Enable auto-update on boot</label>
                </div>
                <div class="field-description">When enabled, the reader will check for new firmware on reboot and update automatically.</div>
                <div class="repo-link">Source: <a href=")rawliteral" + GITHUB_REPO_URL + R"rawliteral(" target="_blank">)rawliteral" + GITHUB_REPO_URL + R"rawliteral(</a></div>
            </div>
            <button type="submit">Save</button>
        </form>
    </body>
    </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

// Handle saving WiFi credentials, endpoint, brightness, refresh interval, Loki and update settings
void handleSaveConfig() {
  if (server.method() == HTTP_POST) {
    Serial.println("=== FORM POST RECEIVED ===");
    for (int i = 0; i < server.args(); i++) {
      Serial.printf("Param %d: name='%s', value='%s'\n", i, server.argName(i).c_str(), server.arg(i).c_str());
    }
    Serial.println("==========================");

    String newSsid = server.arg("ssid");
    String newPassword = server.arg("password");
    String endpoint = normalizeEndpointUrl(server.arg("endpoint"));
    int newBrightness = server.arg("brightness").toInt();
    int newRefreshInterval = server.arg("refresh_interval").toInt();
    String lokiIP1 = server.arg("loki_ip1");
    String lokiIP2 = server.arg("loki_ip2");
    String lokiIP3 = server.arg("loki_ip3");
    String lokiIP4 = server.arg("loki_ip4");
    String lokiPort = server.arg("loki_port");
    bool autoUpdate = false;
    bool lokiEnabled = false;
    for (int i = 0; i < server.args(); i++) {
      if (server.argName(i) == "auto_update" && server.arg(i) == "1") {
        autoUpdate = true;
      }
      if (server.argName(i) == "loki_enabled" && server.arg(i) == "1") {
        lokiEnabled = true;
      }
    }

    Serial.printf("Form received - auto_update: %s, loki_enabled: %s\n", autoUpdate ? "true" : "false", lokiEnabled ? "true" : "false");

    saveWiFiCredentials(newSsid, newPassword);
    saveEndpointData(endpoint);
    saveBrightness(newBrightness);
    saveRefreshInterval(newRefreshInterval);
    saveAutoUpdate(autoUpdate);
    saveLokiEnabled(lokiEnabled);

    if (lokiEnabled) {
      writeStringToEEPROM(LOKI_IP1_ADDR, lokiIP1, 3);
      writeStringToEEPROM(LOKI_IP2_ADDR, lokiIP2, 3);
      writeStringToEEPROM(LOKI_IP3_ADDR, lokiIP3, 3);
      writeStringToEEPROM(LOKI_IP4_ADDR, lokiIP4, 3);
      writeStringToEEPROM(LOKI_PORT_ADDR, lokiPort, 5);
    }
    EEPROM.commit();

    server.send(200, "text/html", "<h1>Configuration Saved!</h1><p>Rebooting...</p>");
    loki("config", "Configuration saved, rebooting");
    Serial.println("Rebooting now...");
    Serial.flush();
    delay(500);
    ESP.restart();
  } else {
    server.send(405, "text/plain", "Method Not Allowed");
  }
}

// Serve metrics for Prometheus
void serveMetrics() {
  getLocalTime(&timeinfo);
  loki("metrics", "/metrics endpoint scraped");
  String metrics = buildMetricsString(
      uptime_seconds,
      system_get_free_heap_size(),
      timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
      brightness, refreshInterval,
      WiFi.status() == WL_CONNECTED,
      statusFetchFailures
  );
  server.send(200, "text/plain", metrics);
}

// Start the Web Server
void startWebServer() {
  server.on("/", HTTP_GET, serveConfigPage);
  server.on("/save", HTTP_POST, handleSaveConfig);
  server.on("/metrics", HTTP_GET, serveMetrics);
  server.begin();
  Serial.println("Web server started.");
}

// Connect to WiFi using stored credentials
bool connectToWiFi(const String &ssid, const String &password) {
  return ::connectToWiFi(ssid, password, lastWifiConnectedAt, wifiWasEverConnected, wifiDisconnectedSince);
}

// Fetch the status value from the configured endpoint (supports http:// and https://)
bool fetchStatusFromEndpoint(String &value) {
  String endpoint;
  loadEndpointData(endpoint);
  if (endpoint.length() == 0) return false;

  if (isHttpsUrl(endpoint)) {
    BearSSL::WiFiClientSecure client;
    client.setInsecure();
    client.setBufferSizes(512, 512);
    return ::fetchStatusValue(endpoint, client, value);
  }

  WiFiClient client;
  return ::fetchStatusValue(endpoint, client, value);
}

// Poll the status endpoint and update the displayed value
void updateStatus() {
  if (apMode) return;

  String value;
  if (fetchStatusFromEndpoint(value)) {
    if (value != statusValue) {
      Serial.print("Status: ");
      Serial.println(value);
      loki("status", "value: " + value);
    }
    statusValue = value;
  } else {
    statusFetchFailures++;
    Serial.println("Failed to fetch status.");
    reconnectWifi();
  }
}

// Refresh display
void refreshDisplay() {
  uptime_seconds++;

  auto decision = decideDisplayContent(
    apMode,
    wifiWasEverConnected,
    wifiDisconnectedSince,
    millis(),
    statusValue
  );

  if (detectDisplayChange(decision.text, lastDisplayContent)) {
    loki("display", "change: " + String(decision.text));
  }

  matrixDisplay.setTextAlignment(decision.centered ? PA_CENTER : PA_RIGHT);
  matrixDisplay.setFont(BigFontNew);
  matrixDisplay.setIntensity(brightness);
  matrixDisplay.print(decision.text);
}

// Display IP address in parts
void displayIPAddress() {
  IPAddress ip = WiFi.localIP();
  for (int i = 0; i < 4; i++) {
    String part = formatIPOctet(ip[i], i < 3);
    matrixDisplay.setTextAlignment(PA_CENTER);
    matrixDisplay.setFont(BigFontNew); // Use the custom font
    matrixDisplay.print(part); delay(1000);
  }
}

void printFreeHeapSize() {
  String msg = buildHeartbeatMessage(uptime_seconds, system_get_free_heap_size());
  Serial.println(msg);
  loki("heartbeat", msg);
}

void setup() {
  Serial.begin(115200);
  EEPROM.begin(EEPROM_SIZE);
  ensureConfigInitialized();

  // Initialize Loki configuration
  lokiURL = buildLokiUrlFromEEPROM();

  Serial.printf("FIRMWARE VERSION: %s\n", FIRMWARE_VERSION);

  // Get the MAC address
  String macAddress = WiFi.macAddress();
  Serial.print("MAC Address: ");
  Serial.println(macAddress);
  deviceName = generateDeviceName(macAddress);

  // Initialize LED Matrix display
  matrixDisplay.begin();
  matrixDisplay.setCharSpacing(0);
  matrixDisplay.displayClear();

  // Load configuration from EEPROM
  brightness = loadBrightness();
  refreshInterval = loadRefreshInterval();

  matrixDisplay.setIntensity(brightness); // Set initial brightness level

  String storedPassword;
  bool hasCredentials = loadWiFiCredentials(ssid, storedPassword);
  if (hasCredentials) {
    password = storedPassword; // Keep global credentials for runtime reconnects
  }
  if (hasCredentials && connectToWiFi(ssid, storedPassword)) {
    Serial.println("WiFi connected using stored credentials.");
    displayIPAddress(); // Display IP address in parts

    // Sync UTC time for Loki timestamps and metrics
    configTime(0, 0, ntpServer1, ntpServer2);
    if (getLocalTime(&timeinfo)) {
      char timeStr[30];
      strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &timeinfo);
      loki("system", "NTP: " + String(timeStr) + " | Firmware: " + String(FIRMWARE_VERSION) + " | WiFi: " + ssid + ", IP: " + WiFi.localIP().toString() + ", MAC: " + macAddress);
    }

    handleUpdateBootCheck();

    bool autoUpdate = loadAutoUpdate();
    if (autoUpdate) {
      String latestTag, downloadUrl;
      if (checkForUpdates(latestTag, downloadUrl)) {
        Serial.printf("Update available: %s\n", latestTag.c_str());
        EEPROM.write(UPDATE_PENDING_ADDR, 1);
        EEPROM.commit();

        matrixDisplay.setTextAlignment(PA_CENTER);
        matrixDisplay.setFont(BigFontNew);
        matrixDisplay.print("+");

        Serial.println("Starting OTA flashing...");
        if (performOTAUpdate(downloadUrl)) {
          ESP.restart();
        } else {
          Serial.println("Update failed, continuing with current firmware");
          matrixDisplay.print("ERR");
          delay(2000);
        }
      } else {
        Serial.println("No updates available, current version: " + String(FIRMWARE_VERSION));
        matrixDisplay.setTextAlignment(PA_CENTER);
        matrixDisplay.setFont(BigFontNew);
        matrixDisplay.print("-");
        delay(1000);
      }
    }
  } else {
    Serial.println("Starting Access Point for configuration...");

    String apSsid = generateAPName(macAddress);
    String apPassword = "12345678"; // Set your AP password here

    // Custom IP configuration
    IPAddress apIP(1, 2, 3, 4); // Set your desired IP address here
    IPAddress gateway(1, 2, 3, 4); // Gateway is usually the same as the IP
    IPAddress subnet(255, 255, 255, 0); // Subnet mask

    WiFi.softAPConfig(apIP, gateway, subnet); // Apply the custom IP configuration

    WiFi.mode(WIFI_AP);
    WiFi.softAP(apSsid.c_str(), apPassword.c_str());

    Serial.print("Access Point SSID: ");
    Serial.println(apSsid);
    Serial.print("Access Point Password: ");
    Serial.println(apPassword);
    Serial.print("Access Point IP address: ");
    Serial.println(WiFi.softAPIP());

    apMode = true;
  }

  String endpoint;
  loadEndpointData(endpoint);
  Serial.print("Endpoint: ");
  Serial.println(endpoint);

  startWebServer();
  if (!apMode) {
    updateStatus();
    t.setInterval(updateStatus, refreshInterval * 1000UL);
  }
  t.setInterval(refreshDisplay, 1 * 1000);

  t.setInterval(printFreeHeapSize, 60 * 1000);

  Serial.println("setup() completed.");
}

void loop() {
  server.handleClient();
  matrixDisplay.displayAnimate();

  if (WiFi.getMode() != WIFI_AP) {
    WifiState ws = {wifiDisconnectedSince, lastWifiConnectedAt, wifiWasEverConnected};
    unsigned long dur = 0;
    switch (evaluateWifiConnection(WiFi.status() == WL_CONNECTED, ws, millis(), &dur)) {
      case WIFI_FIRST_LOST:
        wifiDisconnectedSince = millis();
        Serial.println("WiFi lost");
        loki("wifi", "WiFi connection lost");
        break;
      case WIFI_RECONNECTED:
        Serial.printf("WiFi reconnected after %lus\n", dur);
        loki("wifi", "WiFi reconnected after " + String(dur) + "s");
        wifiDisconnectedSince = 0;
        lastWifiConnectedAt = millis();
        updateStatus();
        break;
      default:
        break;
    }
  }

  t.handle();
}
