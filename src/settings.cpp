#include "settings.hpp"
#include "config.hpp"
#include <esp_log.h>

static const char* TAG = "Settings";

void Settings::begin() {
    prefs_.begin(Config::kNvsNamespace, false);
    ESP_LOGI(TAG, "NVS opened — ssid='%s'", wifiCreds().ssid.c_str());
}

Settings::WiFiCreds Settings::wifiCreds() const {
    // Preferences API requires non-const instance; cast is safe (read-only op).
    auto& p = const_cast<Preferences&>(prefs_);
    return {
        .ssid     = p.getString("ssid", ""),
        .password = p.getString("password", ""),
    };
}

bool Settings::saveWifiCreds(const String& ssid, const String& password) {
    if (ssid.isEmpty() || ssid.length() > 32) {
        ESP_LOGW(TAG, "saveWifiCreds: invalid ssid length");
        return false;
    }
    prefs_.putString("ssid", ssid);
    prefs_.putString("password", password);
    ESP_LOGI(TAG, "Saved credentials ssid='%s'", ssid.c_str());
    return true;
}

void Settings::reset() {
    prefs_.clear();
    ESP_LOGW(TAG, "All settings erased");
}
