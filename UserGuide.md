# Home Status Reader - User Guide

## What Is It?

A compact ESP8266-based status display that shows a 4-character alphanumeric value fetched from a web API endpoint on a 4-digit LED matrix display. It periodically polls the configured endpoint and displays the normalized value (e.g. `HOME`, `AWAY`, `1234`). Firmware version: `0.1.0`.

---

## Initial Setup

### 1. Power On

Connect the device to a USB power supply. If no WiFi credentials are stored, the device enters **Access Point mode**.

### 2. Connect to the Device

- The display will show `AP`
- Connect your phone or computer to the WiFi network: **`Reader_AP_XX:XX:XX`**
- Password: **`12345678`**

### 3. Open the Configuration Page

- Open your browser and go to **`http://1.2.3.4`**
- The device's IP is also shown briefly on the display after connecting to your WiFi

### 4. Configure Your Settings

Fill in the form (see [Configuration Fields](#configuration-fields) below) and click **Save**. The device will reboot and connect to your WiFi.

---

## Configuration Fields

**WiFi SSID** - Your WiFi network name (e.g. `MyHomeNetwork`)

**WiFi Password** - Your WiFi password (e.g. `secret123`)

**Endpoint URL** - Address of the HTTP endpoint returning the status value (e.g. `http://192.168.1.50/status`). Up to 80 characters. If no scheme is given, `http://` is added automatically. Both `http://` and `https://` endpoints are supported.

**Brightness** - LED display brightness, 0 = dimmest, 15 = brightest (e.g. `5`, default: `0`)

**Refresh Interval** - How often the endpoint is polled, in seconds, from `10` to `3600` (default: `60`)

---

## Endpoint Response Format

The endpoint should return either plain text or JSON:

| Endpoint response | Displayed value |
|---|---|
| `HOME` | `HOME` |
| `  away\n` | `AWAY` |
| `12:34` | `1234` |
| `{"status":"HOME"}` | `HOME` |
| `{"data":{"value":"OPEN"}}` | `OPEN` |
| `{"ok":true}` | `TRUE` |
| `{"count":42}` | `42` |

How it works:

1. Leading and trailing whitespace is trimmed.
2. If the body starts with `{` or `[`, it is parsed as JSON and the first scalar value in document order is used (nested objects and arrays are searched). Invalid JSON counts as a failed fetch.
3. Plain text is used as-is.
4. The chosen text is normalized: letters are uppercased, non-alphanumeric characters are removed, and only the first 4 characters are kept.

A response with no alphanumeric characters (e.g. `---` or `{}`) counts as a failed fetch. On failure the device keeps showing the last successfully fetched value and increments the `status_fetch_failures_total` metric.

---

## Advanced Options

These options are visible by default but are not required for basic operation.

**Loki IP** - IP address of a Loki log aggregation server (e.g. `192.168.1.100`)

**Loki Port** - Port number for the Loki server (default: `3100`)

**Enable Loki Logging** - Checkbox to enable or disable sending logs to Loki. When unchecked, the IP and Port fields are grayed out and cannot be edited.

---

## Auto Update

**Enable auto-update on boot** - When checked, the device will check for new firmware on GitHub every time it boots. If a newer version is available, it downloads and installs it automatically.

When auto-update is enabled:
- **`+`** on display = update detected, installing
- **`-`** on display = no update available (shown for 1 second)
- **`ERR`** on display = update failed, continuing with current firmware

---

## What You'll See on the Display

- **`AP`** - Device is in Access Point mode (not connected to WiFi)
- **`HOME`**, **`1234`**, **`OK`** - The status value fetched from the endpoint (1–4 characters, centered)
- **`----`** - No status value has been fetched yet (e.g. right after boot or while the endpoint is failing)
- **`wifi`** - WiFi disconnected for more than 60 seconds (blinks for 1s every 10s, alternating with the last status value)
- **`+`** - OTA update in progress
- **`-`** - No OTA update available (1 second)
- **`ERR`** - OTA update failed

---

## WiFi Disconnection Behavior

If WiFi becomes unavailable for **more than 60 seconds**:

1. The last successfully fetched status value stays on the display
2. Every 10 seconds, `wifi` appears for 1 second to indicate no connection
3. The device continues trying to reconnect in the background
4. Failed polls are counted in `status_fetch_failures_total`

When WiFi is restored, the display returns to normal operation and the status is fetched immediately.

---

## Metrics Endpoint

`GET http://<device-ip>/metrics` returns Prometheus text format:

- `uptime_seconds`
- `free_heap_mem_bytes`
- `localtime_hours`, `localtime_minutes`, `localtime_seconds` (UTC)
- `brightness`
- `refresh_interval_seconds`
- `wifi_connected` (1 = connected, 0 = disconnected)
- `status_fetch_failures_total`

---

## Remote Logging (Loki)

When Loki logging is enabled, the device sends logs to `http://<loki-ip>:<loki-port>/loki/api/v1/push` with categories: `system`, `wifi`, `config`, `status`, `display`, `metrics`, `heartbeat`. Timestamps require NTP sync (UTC is used).

---

## OTA Updates

The device supports **Over-The-Air firmware updates** from GitHub:

1. **Bump** the version number in the firmware
2. **Compile** and create a GitHub release with `HomeStatusReader.ino.bin`
3. **Reboot** the device
4. The device checks for a new version, downloads it, and flashes automatically
5. After flashing, a 10-second sanity timer runs. If the device crashes during this window, the update is rolled back and auto-update is disabled

### Rollback Safety

- If an update causes a crash, the device reboots and retries
- After **2 consecutive failures**, auto-update is automatically disabled to prevent a boot loop

---

## Switching from ArduinoWeatherClock Firmware

The EEPROM layout is different from ArduinoWeatherClock. On first boot after flashing HomeStatusReader, the old configuration is discarded automatically (a config magic/version marker is missing), so the device starts in Access Point mode and must be configured again via `http://1.2.3.4`.

---

## Troubleshooting

- **Display shows `AP`** - Connect to `Reader_AP_XX:XX:XX` (password `12345678`) and configure WiFi and the endpoint via `http://1.2.3.4`
- **Display shows `----`** - No value fetched yet. Check the endpoint URL, that the device is on the same network, and that the endpoint returns a usable value
- **Display shows `wifi`** - WiFi is disconnected. Check your router.
- **Value not updating** - Check the refresh interval, endpoint availability and credentials
- **Auto-update not working** - Re-enable via the web interface checkbox
- **Cannot access config page** - Make sure your device is on the same WiFi network as the reader; the IP is shown on the display at boot
