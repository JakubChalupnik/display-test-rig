#include "wifi_portal.h"
#include "config.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>

void WifiPortal::begin() {
    Preferences prefs;
    String savedSsid;
    String savedPass;

    if (prefs.begin(NVS_NS_WIFI, true)) {
        savedSsid = prefs.getString("ssid", "");
        savedPass = prefs.getString("pass", "");
        prefs.end();
    }

    if (savedSsid.length() > 0) {
        Serial.printf("[WIFI] Connecting to '%s'...\n", savedSsid.c_str());
        WiFi.mode(WIFI_STA);
        if (SUPERMINI_REDUCED_TX_POWER) {
            WiFi.setTxPower(WIFI_POWER_8_5dBm);
        }
        WiFi.setHostname(MDNS_HOSTNAME);
        WiFi.begin(savedSsid.c_str(), savedPass.c_str());

        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && (millis() - start) < WIFI_CONNECT_MS) {
            delay(200);
            Serial.print(".");
        }
        Serial.println();

        if (WiFi.status() == WL_CONNECTED) {
            _apMode  = false;
            _staSsid = savedSsid;
            Serial.printf("[WIFI] Connected! IP: %s  RSSI: %d dBm\n",
                          WiFi.localIP().toString().c_str(), WiFi.RSSI());

            if (MDNS.begin(MDNS_HOSTNAME)) {
                MDNS.addService("http", "tcp", 80);
                Serial.printf("[WIFI] mDNS ready: http://%s.local\n", MDNS_HOSTNAME);
            }
            return;
        }
        Serial.println("[WIFI] STA connection timed out, falling back to SoftAP.");
    } else {
        Serial.println("[WIFI] No saved WiFi credentials, starting SoftAP.");
    }

    startApMode();
}

void WifiPortal::startApMode() {
    WiFi.disconnect(true, false);
    WiFi.mode(WIFI_AP);
    if (SUPERMINI_REDUCED_TX_POWER) {
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
    }

    uint64_t mac = ESP.getEfuseMac();
    char suffix[8];
    snprintf(suffix, sizeof(suffix), "%04X", static_cast<unsigned>((mac >> 32) & 0xFFFF));
    _apSsid = String(AP_SSID_PREFIX) + suffix;

    WiFi.softAP(_apSsid.c_str());
    delay(150);
    _dns.start(53, "*", WiFi.softAPIP());
    _apMode = true;

    Serial.printf("[WIFI] AP active: SSID='%s'  IP=%s\n",
                  _apSsid.c_str(), WiFi.softAPIP().toString().c_str());
}

void WifiPortal::loop() {
    if (_apMode) {
        _dns.processNextRequest();
    }
}

bool WifiPortal::saveCredentials(const String& ssid, const String& password) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS_WIFI, false)) {
        return false;
    }
    prefs.putString("ssid", ssid);
    prefs.putString("pass", password);
    prefs.end();
    Serial.printf("[WIFI] Saved credentials for '%s'.\n", ssid.c_str());
    return true;
}

void WifiPortal::clearCredentials() {
    Preferences prefs;
    if (prefs.begin(NVS_NS_WIFI, false)) {
        prefs.clear();
        prefs.end();
    }
    Serial.println("[WIFI] Cleared saved credentials.");
}

bool WifiPortal::isConnected() const {
    return !_apMode && (WiFi.status() == WL_CONNECTED);
}

String WifiPortal::ipString() const {
    return _apMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
}

String WifiPortal::ssid() const {
    return _apMode ? _apSsid : _staSsid;
}

int WifiPortal::rssi() const {
    return _apMode ? 0 : WiFi.RSSI();
}
