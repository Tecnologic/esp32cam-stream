# ESP32-CAM WiFi Stream

PlatformIO firmware for AI-Thinker ESP32-CAM. MJPEG live stream with a web UI, persistent WiFi config, and OTA updates.

## Quick Start

1. **Flash** via USB: `pio run -e esp32cam -t upload`
2. **Connect** to WiFi hotspot `ESP32-CAM` (password: `esp32cam`)
3. **Open** `http://192.168.4.1` in a browser
4. **Set WiFi** credentials in the sidebar → device reboots in STA mode

## OTA Update

```bash
pio run -e esp32cam_ota -t upload
```

OTA password: `esp32cam_ota` (set in `include/config.hpp`).

## Serial Monitor

```bash
pio device monitor -e esp32cam
```

Baud: 115200. Logs via `ESP_LOG*` (tag-filtered, colour output).

## Endpoints

| URL | Description |
|-----|-------------|
| `http://<ip>/` | Web UI |
| `http://<ip>/api/status` | JSON status |
| `http://<ip>/api/settings` | POST WiFi credentials |
| `http://<ip>:81/stream` | Raw MJPEG stream |

## Hardware

AI-Thinker ESP32-CAM with OV2640. PSRAM required for UXGA resolution.
