#include "network.hpp"
#include "config.hpp"
#include <WiFi.h>
#include <esp_log.h>

static const char* TAG = "Network";

void WiFiConn::begin(const Settings::WiFiCreds& creds) {
    if (!creds.ssid.isEmpty()) {
        startSTA(creds.ssid, creds.password);
    } else {
        ESP_LOGI(TAG, "No stored credentials — starting AP");
        startAP();
    }
}

void WiFiConn::startSTA(const String& ssid, const String& password) {
    ESP_LOGI(TAG, "Connecting to SSID '%s'", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(Config::kHostname);
    WiFi.begin(ssid.c_str(), password.c_str());

    const uint32_t deadline = millis() + Config::kWifiTimeout;
    while (WiFi.status() != WL_CONNECTED && millis() < deadline) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        mode_ = Mode::STA;
        ESP_LOGI(TAG, "Connected — IP %s", WiFi.localIP().toString().c_str());
    } else {
        ESP_LOGW(TAG, "STA connection failed, falling back to AP");
        startAP();
    }
}

void WiFiConn::startAP() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(Config::kDefaultApSSID, Config::kDefaultApPassword);
    mode_ = Mode::AP;
    ESP_LOGI(TAG, "AP started — IP %s  SSID '%s'",
             WiFi.softAPIP().toString().c_str(), Config::kDefaultApSSID);
}

String WiFiConn::localIP() const {
    return (mode_ == Mode::STA)
        ? WiFi.localIP().toString()
        : WiFi.softAPIP().toString();
}
