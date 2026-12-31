#pragma once

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <memory>

#include "display_types.h"

struct SpiProbeResult {
    bool   ok = false;
    String reg04_hex;
    String regd3_hex;
    String guess;
    String note;
};

class DisplayManager {
public:
    DisplayManager() = default;
    ~DisplayManager();

    // Load / save persisted display configuration in NVS
    bool loadConfig(DisplayConfig& out);
    void saveConfig(const DisplayConfig& cfg);

    // Tear down any active panel/bus and initialize with new configuration
    bool begin(const DisplayConfig& cfg);

    // Release SPI bus and put all display GPIOs into Hi-Z for safer hot-swapping
    void enterStandby();

    // Toggle hardware reset and re-initialize current configuration
    bool hardReset();

    // Live adjustments without full re-init
    void setBrightness(uint8_t percent);
    void setRotation(uint8_t rotation);
    void setInvert(bool invert);

    // Probe SPI ID registers 0x04 (RDDID) and 0xD3 (ID4) via MISO
    SpiProbeResult probeSpiId();

    bool isInitialized() const { return _initialized; }
    bool isStandby() const { return _standby; }
    const DisplayConfig& config() const { return _cfg; }
    lgfx::LGFX_Device& gfx() { return _gfx; }

private:
    void deinit();
    void floatAllDisplayPins();
    static std::unique_ptr<lgfx::Panel_LCD> createPanel(ControllerType type);
    static String formatBytes(uint32_t raw);
    static String guessController(uint32_t r04, uint32_t rd3);

    lgfx::LGFX_Device                _gfx;
    std::unique_ptr<lgfx::Bus_SPI>   _bus;
    std::unique_ptr<lgfx::Panel_LCD> _panel;
    std::unique_ptr<lgfx::Light_PWM> _light;

    DisplayConfig _cfg;
    bool          _initialized = false;
    bool          _standby     = false;
};
