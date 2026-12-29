# HomeStatusReader

ESP8266 firmware that displays a 4-character alphanumeric value scraped from a configurable HTTP(S) endpoint on a 4-digit MAX7219 LED matrix display.

See [UserGuide.md](UserGuide.md) for the end-user instructions.

## Features

- **Status display** — polls a configurable endpoint and shows a 4-character value (e.g. `HOME`, `AWAY`, `1234`) on a 4× MAX7219 LED matrix.
- **WiFi configuration portal** — if no credentials are stored, the device starts an access point (`Reader_AP_XX:XX:XX`, password `12345678`) with a web form at `http://1.2.3.4`.
- **Endpoint contract** — plain-text responses use the first 4 alphanumeric characters (uppercased); JSON responses use the first scalar value in document order (nested objects/arrays are searched), then sanitized the same way.
- **Configurable polling** — refresh interval 10–3600 seconds (default 60) and brightness 0–15.
- **OTA updates** — checks GitHub releases on boot when enabled, with sanity-timer rollback safety (auto-update is disabled after 2 consecutive failed boots).
- **Loki logging** — optional remote logging to a Loki server (`POST /loki/api/v1/push`).
- **Prometheus metrics** — `/metrics` endpoint on the device.
- **NTP** — UTC time sync for Loki timestamps and metrics.

## Hardware

- NodeMCU v3.0 (ESP8266, 4 MB flash)
- 4× MAX7219 FC16 8×8 LED matrix modules (32 columns total)
  - `D5` → CLK
  - `D7` → DIN
  - `D8` → CS
  - `5V` / `GND` → matrix power and ground

## Endpoint response format

| Endpoint response | Displayed value |
|---|---|
| `HOME` | `HOME` |
| `  away\n` | `AWAY` |
| `12:34` | `1234` |
| `{"status":"HOME"}` | `HOME` |
| `{"data":{"value":"OPEN"}}` | `OPEN` |
| `{"ok":true}` | `TRUE` |
| `{"count":42}` | `42` |
| `---` / `{}` / invalid JSON | fetch treated as failed, last value kept |

The endpoint URL is stored up to 80 characters. If no scheme is given, `http://` is prepended. Both `http://` and `https://` (certificate verification disabled) are supported.

## Build, test and flash

Tooling used: `arduino-cli` with ESP8266 core `3.1.2` and libraries `ArduinoJson@7.4.3`, `AsyncTimer@2.4.1`, `MD_MAX72XX@3.5.1`, `MD_Parola@3.7.5`. A `Dockerfile` with the same toolchain is provided.

```sh
make build                  # compile for esp8266:esp8266:d1_mini -> build/HomeStatusReader.ino.bin
make test                   # build and run native unit tests
make flash PORT=/dev/ttyUSB0  # flash build/HomeStatusReader.ino.bin via esptool
make clean
```

`make test` runs 12 native test suites (`test/test_*.cpp`) against the modules in `src/` using the mocks in `test/mocks/`.

## Configuration

Stored in EEPROM (`EEPROM_SIZE` 256 bytes). A config magic/version marker (`0xA5` / `1`) initialises the region on first boot and discards incompatible layouts (e.g. old ArduinoWeatherClock configuration).

| Field | EEPROM | Notes |
|---|---|---|
| WiFi SSID / password | `SSID_ADDR` 0 / `PASS_ADDR` 32 | 32 bytes each, `FLAG_ADDR` 64 marks credentials present |
| Endpoint URL | `ENDPOINT_ADDR` 65 | up to 80 characters |
| Brightness | `BRIGHTNESS_ADDR` 145 | 0–15, clamped |
| Refresh interval | `REFRESH_INTERVAL_ADDR` 146 | 2 bytes, 10–3600 s, default 60 |
| Loki IP / port | `LOKI_IP1_ADDR`–`LOKI_PORT_ADDR` | 4 octets + port |
| OTA state | `UPDATE_PENDING_ADDR` 165, `UPDATE_ATTEMPTS_ADDR` 166 | rollback tracking |
| Auto-update | `AUTO_UPDATE_ADDR` 167 | bool |
| Loki enabled | `LOKI_ENABLED_ADDR` 168 | bool |
| Config magic / version | `CONFIG_MAGIC_ADDR` 169 / `CONFIG_VERSION_ADDR` 170 | `0xA5` / `1` |

## Metrics

`GET /metrics` returns Prometheus text format:

- `uptime_seconds` (counter)
- `free_heap_mem_bytes` (gauge)
- `localtime_hours`, `localtime_minutes`, `localtime_seconds` (gauge, UTC)
- `brightness` (gauge)
- `refresh_interval_seconds` (gauge)
- `wifi_connected` (gauge, 1/0)
- `status_fetch_failures_total` (counter)

## Project layout

```
HomeStatusReader.ino   firmware sketch (WiFi/AP, web UI, OTA, display, timers)
CustomFont.h           BigFontNew 8x8 font for the LED matrix
include/               module headers
src/                   unit-tested logic modules
test/                  native tests + Arduino mocks
.github/               CI (native tests, release on tag, AI docs sync)
Dockerfile             arduino-cli build environment
esptool.Dockerfile     esptool flashing image
```

## CI and releases

GitHub Actions runs native tests on push/PR. Pushing a tag `vX.Y.Z` verifies that `FIRMWARE_VERSION` in `HomeStatusReader.ino` matches the tag, builds the firmware and creates a GitHub release with `build/HomeStatusReader.ino.bin`, which the device's OTA update uses.
