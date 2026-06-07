#pragma once

#include <ESPAsyncWebServer.h>
#include "camera.hpp"
#include "settings.hpp"
#include "network.hpp"

/// @defgroup webserver HTTP endpoints & MJPEG stream
/// @{

/**
 * @brief Hosts the web UI, MJPEG stream, settings API, and OTA endpoint.
 *
 * Two AsyncWebServer instances are used: port 80 for the UI/API and
 * port 81 for the MJPEG stream to avoid head-of-line blocking.
 */
class WebServer {
public:
    WebServer(Camera& cam, Settings& settings, WiFiConn& network);

    /// Registers all routes and starts both servers.
    void begin();

private:
    void handleStream(AsyncWebServerRequest* req);
    void handleIndex(AsyncWebServerRequest* req);
    void handleGetSettings(AsyncWebServerRequest* req);
    void handleSaveSettings(AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total);
    void handleStatus(AsyncWebServerRequest* req);

    Camera&   cam_;
    Settings& settings_;
    WiFiConn&  network_;

    AsyncWebServer ui_{80};
    AsyncWebServer stream_{81};
};

/// @}
