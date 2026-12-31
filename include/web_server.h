#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

// Include LovyanGFX (via display_mgr.h) BEFORE WebServer.h/FS.h so LovyanGFX
// matches LGFXBase.cpp's base class under LTO (avoids -Wodr / -Wlto-type-mismatch).
#include "display_mgr.h"
#include "display_types.h"
#include "wifi_portal.h"

#include <WebServer.h>

class TesterWebServer {
public:
    TesterWebServer(
        DisplayManager& disp,
        WifiPortal& wifi,
        PatternState& pattern
    );

    void begin();
    void loop();

private:
    void populateStatus(JsonObject obj);
    void sendStatusJson(bool ok = true);
    void redrawCurrent();

    void handleRoot();
    void handleStatus();
    void handlePresets();
    void handleInit();
    void handleStandby();
    void handleReset();
    void handleRotation();
    void handleInvert();
    void handleBacklight();
    void handlePattern();
    void handleProbe();
    void handleWifi();
    void handleNotFound();

    WebServer       _server{80};
    DisplayManager& _disp;
    WifiPortal&     _wifi;
    PatternState&   _pattern;
    bool            _rebootPending = false;
    uint32_t        _rebootAtMs    = 0;
};
