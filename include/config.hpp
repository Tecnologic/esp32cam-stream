#pragma once

#include <Arduino.h>

/// @defgroup config Build-time configuration
/// @{

namespace Config {

constexpr const char* kDefaultApSSID     = "ESP32-CAM";
constexpr const char* kDefaultApPassword = "esp32cam";
constexpr const char* kOtaPassword       = "esp32cam_ota";
constexpr const char* kHostname          = "esp32cam";

constexpr uint16_t kWebPort      = 80;
constexpr uint16_t kStreamPort   = 81;
constexpr uint32_t kWifiTimeout  = 15'000;  ///< ms before falling back to AP

constexpr uint8_t kLedPin        = 4;   ///< Built-in flash LED (active HIGH)

/// NVS namespace used for persisted settings.
constexpr const char* kNvsNamespace = "cam_cfg";

} // namespace Config

/// @}
