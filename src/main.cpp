#include <Arduino.h>

#include "config.h"
#include "display_mgr.h"
#include "display_types.h"
#include "test_patterns.h"
#include "web_server.h"
#include "wifi_portal.h"

static DisplayManager  g_disp;
static WifiPortal      g_wifi;
static PatternState    g_pattern;
static TesterWebServer g_web(g_disp, g_wifi, g_pattern);

// Button & timer tracking
static bool     g_btnDown       = false;
static bool     g_longHandled   = false;
static uint32_t g_btnDownMs     = 0;
static uint32_t g_lastCycleMs   = 0;

static void advancePattern() {
    uint8_t next = (static_cast<uint8_t>(g_pattern.pattern) + 1) %
                   static_cast<uint8_t>(PatternType::COUNT);
    g_pattern.pattern = static_cast<PatternType>(next);
    if (g_disp.isInitialized()) {
        TestPatternRenderer::render(g_disp, g_pattern, g_wifi.ipString());
    }
    Serial.printf("[PAT] Switched to '%s'\n", patternToString(g_pattern.pattern));
}

static void handleBootButton() {
    const bool pressed = (digitalRead(PIN_BOOT_BTN) == LOW);
    const uint32_t now = millis();

    if (pressed && !g_btnDown) {
        g_btnDown     = true;
        g_longHandled = false;
        g_btnDownMs   = now;
    } else if (pressed && g_btnDown && !g_longHandled) {
        if ((now - g_btnDownMs) >= BTN_LONG_PRESS_MS) {
            g_longHandled = true;
            Serial.println("[BTN] Long press: clearing WiFi credentials & rebooting...");
            for (int i = 0; i < 6; ++i) {
                digitalWrite(PIN_STATUS_LED, LOW);
                delay(70);
                digitalWrite(PIN_STATUS_LED, HIGH);
                delay(70);
            }
            g_wifi.clearCredentials();
            ESP.restart();
        }
    } else if (!pressed && g_btnDown) {
        uint32_t held = now - g_btnDownMs;
        g_btnDown = false;
        if (!g_longHandled && held >= BTN_DEBOUNCE_MS) {
            advancePattern();
            g_lastCycleMs = now;
        }
    }
}

static void updateStatusLed() {
    const uint32_t now = millis();
    bool ledOn = false;

    if (g_wifi.isApMode()) {
        // AP mode: 1 Hz blink
        ledOn = ((now / 500) % 2) == 0;
    } else if (g_disp.isStandby()) {
        // Standby: double pulse every 2 s
        uint32_t phase = now % 2000;
        ledOn = (phase < 100) || (phase >= 250 && phase < 350);
    } else {
        // Connected & active: brief heartbeat every 2 s
        ledOn = (now % 2000) < 80;
    }

    // ESP32-C3 SuperMini onboard LED on GPIO8 is active LOW
    digitalWrite(PIN_STATUS_LED, ledOn ? LOW : HIGH);
}

void setup() {
    Serial.begin(115200);
    delay(400);
    Serial.println("\n=== ESP32-C3 SPI Display Viewing-Angle Tester ===");

    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, HIGH); // Off (active LOW)
    pinMode(PIN_BOOT_BTN, INPUT_PULLUP);

    g_wifi.begin();

    // Auto-restore last used display config if previously saved, otherwise wait safely in Hi-Z
    DisplayConfig savedCfg;
    if (g_disp.loadConfig(savedCfg)) {
        Serial.println("[BOOT] Restoring last saved display configuration...");
        if (g_disp.begin(savedCfg)) {
            TestPatternRenderer::render(g_disp, g_pattern, g_wifi.ipString());
        }
    } else {
        Serial.println("[BOOT] No saved display config yet. Waiting in Safe Swap (Hi-Z) mode.");
        g_disp.enterStandby();
    }

    g_web.begin();
    g_lastCycleMs = millis();
}

void loop() {
    g_wifi.loop();
    g_web.loop();
    handleBootButton();
    updateStatusLed();

    if (g_pattern.auto_cycle && g_disp.isInitialized()) {
        uint32_t now = millis();
        if ((now - g_lastCycleMs) >= (static_cast<uint32_t>(g_pattern.cycle_sec) * 1000UL)) {
            g_lastCycleMs = now;
            advancePattern();
        }
    }

    delay(2);
}
