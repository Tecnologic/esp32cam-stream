#pragma once

#include <esp_camera.h>

/// @defgroup camera Camera hardware abstraction
/// @{

/**
 * @brief Initialises and owns the ESP32-CAM OV2640 hardware.
 *
 * Uses the AI-Thinker pin-map by default.
 */
class Camera {
public:
    /// @return true if the sensor initialised successfully.
    bool begin();

    /// @return A captured frame buffer; caller must call returnFrame().
    camera_fb_t* capture();

    /// Returns a frame buffer to the driver pool.
    void returnFrame(camera_fb_t* fb);

    bool isReady() const { return ready_; }

private:
    bool ready_{false};
};

/// @}
