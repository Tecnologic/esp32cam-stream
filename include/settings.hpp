#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "config.hpp"

/// @defgroup settings Persistent settings via NVS
/// @{

/**
 * @brief Thin wrapper around Preferences for typed, validated WiFi credentials.
 *
 * All methods are synchronous and safe to call from the Arduino loop.
 */
class Settings {
public:
    struct WiFiCreds {
        String ssid;
        String password;
    };

    /// Loads settings from NVS. Call once in setup().
    void begin();

    /// @return Stored credentials, or empty strings if never set.
    WiFiCreds wifiCreds() const;

    /**
     * @brief Persist WiFi credentials across power cycles.
     * @param ssid      Network SSID (1–32 chars).
     * @param password  Network password (empty for open networks).
     * @return true on success.
     */
    bool saveWifiCreds(const String& ssid, const String& password);

    /// Erases all stored settings.
    void reset();

private:
    Preferences prefs_;
};

/// @}
