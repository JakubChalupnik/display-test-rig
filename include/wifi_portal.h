#pragma once

#include <Arduino.h>
#include <DNSServer.h>

class WifiPortal {
public:
    void begin();
    void loop();

    bool saveCredentials(const String& ssid, const String& password);
    void clearCredentials();

    bool   isApMode() const { return _apMode; }
    bool   isConnected() const;
    String ipString() const;
    String ssid() const;
    int    rssi() const;

private:
    void startApMode();

    DNSServer _dns;
    bool      _apMode = false;
    String    _apSsid;
    String    _staSsid;
};
