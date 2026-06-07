#include "camera.hpp"
#include <Arduino.h>
#include <esp_log.h>

static const char* TAG = "Camera";

bool Camera::begin() {
    camera_config_t cfg{};

    // AI-Thinker ESP32-CAM pin map
    cfg.ledc_channel = LEDC_CHANNEL_0;
    cfg.ledc_timer   = LEDC_TIMER_0;
    cfg.pin_d0       = 5;
    cfg.pin_d1       = 18;
    cfg.pin_d2       = 19;
    cfg.pin_d3       = 21;
    cfg.pin_d4       = 36;
    cfg.pin_d5       = 39;
    cfg.pin_d6       = 34;
    cfg.pin_d7       = 35;
    cfg.pin_xclk     = 0;
    cfg.pin_pclk     = 22;
    cfg.pin_vsync    = 25;
    cfg.pin_href     = 23;
    cfg.pin_sccb_sda = 26;
    cfg.pin_sccb_scl = 27;
    cfg.pin_pwdn     = 32;
    cfg.pin_reset    = -1;

    cfg.xclk_freq_hz = 20'000'000;
    cfg.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        cfg.frame_size   = FRAMESIZE_UXGA;
        cfg.jpeg_quality = 10;
        cfg.fb_count     = 2;
        ESP_LOGI(TAG, "PSRAM found — high quality mode");
    } else {
        cfg.frame_size   = FRAMESIZE_SVGA;
        cfg.jpeg_quality = 12;
        cfg.fb_count     = 1;
        ESP_LOGW(TAG, "No PSRAM — reduced quality mode");
    }

    esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: 0x%x", err);
        return false;
    }

    sensor_t* s = esp_camera_sensor_get();
    s->set_vflip(s, 1);
    s->set_hmirror(s, 0);

    ready_ = true;
    ESP_LOGI(TAG, "Camera ready");
    return true;
}

camera_fb_t* Camera::capture() {
    return esp_camera_fb_get();
}

void Camera::returnFrame(camera_fb_t* fb) {
    if (fb) esp_camera_fb_return(fb);
}
