#include <Arduino.h>
#include <ArduinoOTA.h>
#include <esp_log.h>

#include "config.hpp"
#include "settings.hpp"
#include "camera.hpp"
#include "network.hpp"
#include "webserver.hpp"

static const char* TAG = "Main";

static Settings  settings;
static Camera    camera;
static WiFiConn  network;
static WebServer* server{nullptr};

void setup() {
    Serial.begin(115200);
    Serial.println();
    ESP_LOGI(TAG, "=== ESP32-CAM booting ===");
    ESP_LOGI(TAG, "SDK: %s  Heap: %u B", ESP.getSdkVersion(), ESP.getFreeHeap());

    pinMode(Config::kLedPin, OUTPUT);
    digitalWrite(Config::kLedPin, LOW);

    settings.begin();

    if (!camera.begin()) {
        ESP_LOGE(TAG, "Camera init failed — halting");
        while (true) {
            digitalWrite(Config::kLedPin, HIGH); delay(100);
            digitalWrite(Config::kLedPin, LOW);  delay(100);
        }
    }

    network.begin(settings.wifiCreds());

    server = new WebServer(camera, settings, network);
    server->begin();

    ESP_LOGI(TAG, "Ready — http://%s", network.localIP().c_str());
    ESP_LOGI(TAG, "Stream — http://%s:81/stream", network.localIP().c_str());
    digitalWrite(Config::kLedPin, LOW);
}

void loop() {
    ArduinoOTA.handle();
    delay(1);
}
