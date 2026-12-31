#include "web_server.h"
#include "presets.h"
#include "test_patterns.h"
#include "web_ui_html.h"

static uint32_t parseHexColor(const String& hex, uint32_t fallback) {
    String s = hex;
    s.trim();
    if (s.startsWith("#")) s.remove(0, 1);
    if (s.length() != 6) return fallback;
    char* endp = nullptr;
    uint32_t val = strtoul(s.c_str(), &endp, 16);
    if (!endp || *endp != '\0') return fallback;
    return val & 0xFFFFFF;
}

static String formatHexColor(uint32_t rgb) {
    char buf[8];
    snprintf(buf, sizeof(buf), "#%06lx", static_cast<unsigned long>(rgb & 0xFFFFFF));
    return String(buf);
}

TesterWebServer::TesterWebServer(
    DisplayManager& disp,
    WifiPortal& wifi,
    PatternState& pattern
) : _disp(disp), _wifi(wifi), _pattern(pattern) {}

void TesterWebServer::begin() {
    _server.on("/",             HTTP_GET,  [this]() { handleRoot(); });
    _server.on("/api/status",   HTTP_GET,  [this]() { handleStatus(); });
    _server.on("/api/presets",  HTTP_GET,  [this]() { handlePresets(); });
    _server.on("/api/init",     HTTP_POST, [this]() { handleInit(); });
    _server.on("/api/standby",  HTTP_POST, [this]() { handleStandby(); });
    _server.on("/api/reset",    HTTP_POST, [this]() { handleReset(); });
    _server.on("/api/rotation", HTTP_POST, [this]() { handleRotation(); });
    _server.on("/api/invert",   HTTP_POST, [this]() { handleInvert(); });
    _server.on("/api/backlight",HTTP_POST, [this]() { handleBacklight(); });
    _server.on("/api/pattern",  HTTP_POST, [this]() { handlePattern(); });
    _server.on("/api/probe",    HTTP_GET,  [this]() { handleProbe(); });
    _server.on("/api/wifi",     HTTP_POST, [this]() { handleWifi(); });
    _server.onNotFound([this]() { handleNotFound(); });

    _server.begin();
    Serial.println("[HTTP] Web server started on port 80.");
}

void TesterWebServer::loop() {
    _server.handleClient();
    if (_rebootPending && millis() >= _rebootAtMs) {
        ESP.restart();
    }
}

void TesterWebServer::redrawCurrent() {
    if (_disp.isInitialized()) {
        TestPatternRenderer::render(_disp, _pattern, _wifi.ipString());
    }
}

void TesterWebServer::populateStatus(JsonObject root) {
    const auto& cfg = _disp.config();

    JsonObject disp = root["display"].to<JsonObject>();
    disp["initialized"] = _disp.isInitialized();
    disp["standby"]     = _disp.isStandby();
    disp["controller"]  = controllerToString(cfg.controller);
    disp["width"]       = cfg.width;
    disp["height"]      = cfg.height;
    disp["offset_x"]    = cfg.offset_x;
    disp["offset_y"]    = cfg.offset_y;
    disp["rotation"]    = cfg.rotation;
    disp["invert"]      = cfg.invert;
    disp["rgb_order"]   = cfg.rgb_order;
    disp["cs_enabled"]  = cfg.cs_enabled;
    disp["use_miso"]    = cfg.use_miso;
    disp["bl_invert"]   = cfg.bl_invert;
    disp["spi_freq_hz"] = cfg.spi_freq_hz;
    disp["brightness"]  = cfg.brightness;

    JsonObject pat = root["pattern"].to<JsonObject>();
    pat["type"]         = patternToString(_pattern.pattern);
    pat["solid"]        = formatHexColor(_pattern.solid_rgb888);
    pat["show_overlay"] = _pattern.show_overlay;
    pat["auto_cycle"]   = _pattern.auto_cycle;
    pat["cycle_sec"]    = _pattern.cycle_sec;

    JsonObject net = root["wifi"].to<JsonObject>();
    net["ap_mode"] = _wifi.isApMode();
    net["ssid"]    = _wifi.ssid();
    net["ip"]      = _wifi.ipString();
    net["rssi"]    = _wifi.rssi();
}

void TesterWebServer::sendStatusJson(bool ok) {
    JsonDocument doc;
    doc["ok"] = ok;
    populateStatus(doc["status"].to<JsonObject>());
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void TesterWebServer::handleRoot() {
    _server.send_P(200, "text/html", WEB_UI_HTML);
}

void TesterWebServer::handleStatus() {
    JsonDocument doc;
    populateStatus(doc.to<JsonObject>());
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void TesterWebServer::handlePresets() {
    JsonDocument doc;
    JsonArray arr = doc["presets"].to<JsonArray>();
    for (size_t i = 0; i < DISPLAY_PRESET_COUNT; ++i) {
        const auto& p = DISPLAY_PRESETS[i];
        JsonObject o = arr.add<JsonObject>();
        o["id"]          = p.id;
        o["name"]        = p.name;
        o["controller"]  = controllerToString(p.controller);
        o["width"]       = p.width;
        o["height"]      = p.height;
        o["offset_x"]    = p.offset_x;
        o["offset_y"]    = p.offset_y;
        o["invert"]      = p.invert;
        o["rgb_order"]   = p.rgb_order;
        o["cs_enabled"]  = p.cs_enabled;
        o["spi_freq_hz"] = p.spi_freq_hz;
    }
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void TesterWebServer::handleInit() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid_json\"}");
        return;
    }

    DisplayConfig cfg = _disp.config();
    if (doc["controller"].is<const char*>()) {
        ControllerType c;
        if (stringToController(doc["controller"].as<const char*>(), c)) {
            cfg.controller = c;
        }
    }
    cfg.width       = doc["width"]       | cfg.width;
    cfg.height      = doc["height"]      | cfg.height;
    cfg.offset_x    = doc["offset_x"]    | cfg.offset_x;
    cfg.offset_y    = doc["offset_y"]    | cfg.offset_y;
    cfg.rotation    = doc["rotation"]    | cfg.rotation;
    cfg.invert      = doc["invert"]      | cfg.invert;
    cfg.rgb_order   = doc["rgb_order"]   | cfg.rgb_order;
    cfg.cs_enabled  = doc["cs_enabled"]  | cfg.cs_enabled;
    cfg.use_miso    = doc["use_miso"]    | cfg.use_miso;
    cfg.bl_invert   = doc["bl_invert"]   | cfg.bl_invert;
    cfg.spi_freq_hz = doc["spi_freq_hz"] | cfg.spi_freq_hz;
    cfg.brightness  = doc["brightness"]  | cfg.brightness;

    bool ok = _disp.begin(cfg);
    if (ok) {
        redrawCurrent();
    }
    sendStatusJson(ok);
}

void TesterWebServer::handleStandby() {
    _disp.enterStandby();
    sendStatusJson(true);
}

void TesterWebServer::handleReset() {
    bool ok = _disp.hardReset();
    if (ok) {
        redrawCurrent();
    }
    sendStatusJson(ok);
}

void TesterWebServer::handleRotation() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"ok\":false}");
        return;
    }
    uint8_t rot = (doc["rotation"] | 0) & 0x03;
    _disp.setRotation(rot);
    redrawCurrent();
    sendStatusJson(true);
}

void TesterWebServer::handleInvert() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"ok\":false}");
        return;
    }
    bool inv = doc["invert"] | _disp.config().invert;
    _disp.setInvert(inv);
    sendStatusJson(true);
}

void TesterWebServer::handleBacklight() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"ok\":false}");
        return;
    }
    int rawBl = doc["brightness"] | 80;
    uint8_t bl = static_cast<uint8_t>(constrain(rawBl, 0, 100));
    _disp.setBrightness(bl);
    sendStatusJson(true);
}

void TesterWebServer::handlePattern() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"ok\":false}");
        return;
    }

    if (doc["type"].is<const char*>()) {
        PatternType p;
        if (stringToPattern(doc["type"].as<const char*>(), p)) {
            _pattern.pattern = p;
        }
    }
    if (doc["solid"].is<const char*>()) {
        _pattern.solid_rgb888 = parseHexColor(doc["solid"].as<const char*>(), _pattern.solid_rgb888);
    }
    _pattern.show_overlay = doc["show_overlay"] | _pattern.show_overlay;
    _pattern.auto_cycle   = doc["auto_cycle"]   | _pattern.auto_cycle;
    int rawSec            = doc["cycle_sec"]    | static_cast<int>(_pattern.cycle_sec);
    _pattern.cycle_sec    = static_cast<uint16_t>(constrain(rawSec, 2, 60));

    redrawCurrent();
    sendStatusJson(true);
}

void TesterWebServer::handleProbe() {
    SpiProbeResult r = _disp.probeSpiId();
    // Re-render current test pattern if panel remained initialized
    redrawCurrent();

    JsonDocument doc;
    doc["ok"]    = r.ok;
    doc["reg04"] = r.reg04_hex;
    doc["regd3"] = r.regd3_hex;
    doc["guess"] = r.guess;
    doc["note"]  = r.note;

    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void TesterWebServer::handleWifi() {
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"ok\":false}");
        return;
    }

    String action = doc["action"] | "";
    if (action == "save") {
        String ssid = doc["ssid"] | "";
        String pass = doc["password"] | "";
        if (ssid.length() == 0) {
            _server.send(400, "application/json", "{\"ok\":false,\"error\":\"empty_ssid\"}");
            return;
        }
        _wifi.saveCredentials(ssid, pass);
        _server.send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
        _rebootPending = true;
        _rebootAtMs    = millis() + 800;
        return;
    }

    if (action == "clear") {
        _wifi.clearCredentials();
        _server.send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
        _rebootPending = true;
        _rebootAtMs    = millis() + 800;
        return;
    }

    _server.send(400, "application/json", "{\"ok\":false,\"error\":\"unknown_action\"}");
}

void TesterWebServer::handleNotFound() {
    // Captive portal redirect in SoftAP mode
    if (_wifi.isApMode()) {
        _server.sendHeader("Location", String("http://") + _wifi.ipString() + "/", true);
        _server.send(302, "text/plain", "");
        return;
    }
    _server.send(404, "text/plain", "Not Found");
}
