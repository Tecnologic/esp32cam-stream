# AGENTS.md

## Project Overview

**ESP32-CAM WiFi Camera** — PlatformIO / Arduino framework firmware for the AI-Thinker ESP32-CAM board.
Provides MJPEG live streaming, a web UI, persistent WiFi configuration via NVS, and OTA firmware updates.

## Architecture

```
src/
├── main.cpp          Entry point. Owns all singletons, calls setup/loop.
├── camera.cpp        OV2640 initialisation (AI-Thinker pin map) + frame capture.
├── network.cpp       WiFi STA with AP fallback logic.
├── settings.cpp      NVS persistence (Preferences API).
└── webserver.cpp     AsyncWebServer — UI (port 80), MJPEG stream (port 81), REST API, OTA.

include/
├── config.hpp        Compile-time constants (pins, timeouts, credentials).
├── camera.hpp
├── network.hpp
├── settings.hpp
└── webserver.hpp
```

## Key Design Decisions

- **Dual-server MJPEG**: Stream runs on port 81 to prevent the chunked MJPEG response from blocking UI/API requests on port 80.
- **Chunked MJPEG callback**: `beginChunkedResponse` captures one frame per callback invocation. Returns `RESPONSE_TRY_AGAIN` if the buffer is too small.
- **NVS via Preferences**: `Settings` wraps `Preferences` under namespace `cam_cfg`. Keys: `ssid`, `password`.
- **AP fallback**: `Network::begin()` attempts STA for `Config::kWifiTimeout` ms, then calls `startAP()`.
- **Embedded HTML**: UI is stored as a `PROGMEM` string in `webserver.cpp` — no filesystem required.
- **OTA password**: `Config::kOtaPassword` (`esp32cam_ota`). Change before production use.

## API Endpoints

| Method | Path            | Description                             |
|--------|-----------------|-----------------------------------------|
| GET    | `/`             | Web UI (HTML)                           |
| GET    | `/api/status`   | JSON: mode, ip, uptime_s, free_heap     |
| POST   | `/api/settings` | JSON body `{ssid, password}` → saves + reboots |
| GET    | `:81/stream`    | MJPEG multipart stream                  |

## Build Environments

| Env             | Upload method | Notes                          |
|-----------------|---------------|--------------------------------|
| `esp32cam`      | USB serial    | Primary development            |
| `esp32cam_ota`  | OTA over WiFi | Target IP: `192.168.4.1` (AP)  |

## Coding Conventions

- C++17, modern idioms, no raw owning pointers except `WebServer*` in `main.cpp`.
- `ESP_LOG*` macros for all logging — `TAG` is a file-local `const char*`.
- No comment bloat; Doxygen `@brief` / `@param` / `@return` on public APIs only.
- Header guards via `#pragma once`.
- `Config::` namespace for all magic constants.

## Common Tasks for Agents

### Change camera resolution
Edit `camera.cpp` → `cfg.frame_size`. Valid values: `FRAMESIZE_QVGA` … `FRAMESIZE_UXGA`.

### Add a new API endpoint
1. Declare handler `void handleFoo(AsyncWebServerRequest*)` in `webserver.hpp`.
2. Implement in `webserver.cpp`.
3. Register in `WebServer::begin()` via `ui_.on("/api/foo", HTTP_GET, ...)`.

### Change AP credentials
Update `Config::kDefaultApSSID` / `Config::kDefaultApPassword` in `include/config.hpp`.

### Change OTA password
Update `Config::kOtaPassword` in `include/config.hpp` **and** `platformio.ini` (`upload_flags --auth=`).

## Hardware Notes

- **Flash LED**: GPIO 4, active HIGH — kept LOW at runtime to avoid overheating.
- **PSRAM**: Required for UXGA resolution + `fb_count = 2`. Board must have 4 MB PSRAM soldered.
- **Serial**: TX on GPIO 1, RX on GPIO 3 — shared with camera UART; do not use `Serial.print` after `esp_camera_init`.
  Use `ESP_LOG*` macros which route through the IDF logging system instead.
- **Power**: 5 V @ 500 mA minimum. USB power from weak adapters causes brownout resets during WiFi TX.
