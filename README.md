# ESP32-CAM WiFi Stream

PlatformIO firmware for AI-Thinker ESP32-CAM. MJPEG live stream with a self-contained web UI, persistent WiFi config, and OTA updates.

## Quick Start

1. **Flash** via USB: `pio run -e esp32cam -t upload`
2. **Connect** to WiFi hotspot `ESP32-CAM` (password: `esp32cam`)
3. **Open** `http://192.168.4.1` in a browser while connected to the device hotspot
4. **Set WiFi** credentials in the sidebar → device reboots in STA mode

The web UI is fully embedded in firmware and does not fetch any external assets, so it works the same in AP mode without internet access.
After the device joins your normal WiFi, open `http://<assigned-ip>/` instead.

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
| `http://<ip>/api/settings` | JSON `POST` endpoint for WiFi credentials |
| `http://<ip>:81/stream` | Raw MJPEG stream |

## Streaming Defaults

- PSRAM boards default to `VGA`, JPEG quality `12`, and `fb_count = 2` for balanced streaming.
- Non-PSRAM boards default to `QVGA`, JPEG quality `14`, and `fb_count = 1` for lower latency.
- The MJPEG stream is served on port `81` and the UI/API stay on port `80`.

## Hardware

AI-Thinker ESP32-CAM with OV2640.

PSRAM is recommended for smoother VGA streaming, but the firmware also runs without PSRAM using a lower-resolution profile.
