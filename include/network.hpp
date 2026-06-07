#pragma once

#include <Arduino.h>
#include "settings.hpp"

/// @defgroup network WiFi connection management
/// @{

/**
 * @brief Manages STA + AP WiFi modes with automatic fallback.
 *
 * Attempts to connect to stored credentials; if that fails within the
 * configured timeout it falls back to a softAP so the device is always
 * reachable.
 */
class WiFiConn {
public:
    enum class Mode { STA, AP };

    /**
     * @brief Connect using stored credentials, fall back to AP on failure.
     * @param creds  Credentials loaded from Settings.
     */
    void begin(const Settings::WiFiCreds& creds);

    Mode currentMode() const { return mode_; }
    String localIP() const;

private:
    void startAP();
    void startSTA(const String& ssid, const String& password);

    Mode mode_{Mode::AP};
};

/// @}
