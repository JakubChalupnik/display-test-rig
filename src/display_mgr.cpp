#include "display_mgr.h"
#include "config.h"

#include <Preferences.h>
#include <driver/gpio.h>

DisplayManager::~DisplayManager() {
    deinit();
}

bool DisplayManager::loadConfig(DisplayConfig& out) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS_DISPLAY, true)) {
        return false;
    }
    if (!prefs.isKey("ctrl")) {
        prefs.end();
        return false;
    }

    uint8_t ctrl = prefs.getUChar("ctrl", static_cast<uint8_t>(ControllerType::ST7789));
    if (ctrl <= static_cast<uint8_t>(ControllerType::ILI9163)) {
        out.controller = static_cast<ControllerType>(ctrl);
    }
    out.width       = prefs.getUShort("w", 240);
    out.height      = prefs.getUShort("h", 240);
    out.offset_x    = prefs.getShort("ox", 0);
    out.offset_y    = prefs.getShort("oy", 0);
    out.rotation    = prefs.getUChar("rot", 0) & 0x03;
    out.invert      = prefs.getBool("inv", true);
    out.rgb_order   = prefs.getBool("rgb", false);
    out.cs_enabled  = prefs.getBool("cs", true);
    out.use_miso    = prefs.getBool("miso", true);
    out.bl_invert   = prefs.getBool("blinv", false);
    out.spi_freq_hz = prefs.getUInt("freq", 20000000);
    out.brightness  = prefs.getUChar("bl", 80);

    prefs.end();
    return true;
}

void DisplayManager::saveConfig(const DisplayConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NS_DISPLAY, false)) {
        return;
    }
    prefs.putUChar("ctrl", static_cast<uint8_t>(cfg.controller));
    prefs.putUShort("w", cfg.width);
    prefs.putUShort("h", cfg.height);
    prefs.putShort("ox", cfg.offset_x);
    prefs.putShort("oy", cfg.offset_y);
    prefs.putUChar("rot", cfg.rotation & 0x03);
    prefs.putBool("inv", cfg.invert);
    prefs.putBool("rgb", cfg.rgb_order);
    prefs.putBool("cs", cfg.cs_enabled);
    prefs.putBool("miso", cfg.use_miso);
    prefs.putBool("blinv", cfg.bl_invert);
    prefs.putUInt("freq", cfg.spi_freq_hz);
    prefs.putUChar("bl", cfg.brightness);
    prefs.end();
}

std::unique_ptr<lgfx::Panel_LCD> DisplayManager::createPanel(ControllerType type) {
    switch (type) {
        case ControllerType::ILI9341: return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ILI9341());
        case ControllerType::ILI9342: return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ILI9342());
        case ControllerType::ST7789:  return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ST7789());
        case ControllerType::ST7735S: return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ST7735S());
        case ControllerType::ILI9488: return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ILI9488());
        case ControllerType::ILI9163: return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ILI9163());
        default:                      return std::unique_ptr<lgfx::Panel_LCD>(new lgfx::Panel_ST7789());
    }
}

void DisplayManager::deinit() {
    if (_initialized) {
        _gfx.setBrightness(0);
        _gfx.sleep();
        _gfx.waitDisplay();
    }

    _gfx.setPanel(nullptr);

    if (_panel) {
        _panel->setBus(nullptr);
        _panel->setLight(nullptr);
        _panel.reset();
    }

    if (_bus) {
        _bus->release();
        _bus.reset();
    }

    _light.reset();
    _initialized = false;
}

void DisplayManager::floatAllDisplayPins() {
    const int pins[] = {
        PIN_SPI_SCK,
        PIN_SPI_MOSI,
        PIN_SPI_MISO,
        PIN_SPI_CS,
        PIN_SPI_DC,
        PIN_SPI_RST,
        PIN_TFT_BLK,
    };
    for (int pin : pins) {
        gpio_reset_pin(static_cast<gpio_num_t>(pin));
        pinMode(pin, INPUT);
    }
}

bool DisplayManager::begin(const DisplayConfig& cfg) {
    deinit();

    // Sanitize configuration bounds
    _cfg = cfg;
    _cfg.width       = constrain(cfg.width, 32, 480);
    _cfg.height      = constrain(cfg.height, 32, 480);
    _cfg.rotation    = cfg.rotation & 0x03;
    _cfg.brightness  = constrain(cfg.brightness, 0, 100);
    _cfg.spi_freq_hz = constrain(cfg.spi_freq_hz, 1000000UL, 40000000UL);
    _standby         = false;

    // 1. Configure SPI2 Bus
    _bus.reset(new lgfx::Bus_SPI());
    auto bcfg = _bus->config();
    bcfg.spi_host    = SPI2_HOST;
    bcfg.spi_mode    = _cfg.cs_enabled ? 0 : 3; // 7-pin CS-less ST7789 requires SPI Mode 3
    bcfg.freq_write  = _cfg.spi_freq_hz;
    bcfg.freq_read   = 8000000;
    bcfg.spi_3wire   = false;
    bcfg.use_lock    = true;
    bcfg.dma_channel = SPI_DMA_CH_AUTO;
    bcfg.pin_sclk    = PIN_SPI_SCK;
    bcfg.pin_mosi    = PIN_SPI_MOSI;
    bcfg.pin_miso    = (_cfg.use_miso && _cfg.cs_enabled) ? PIN_SPI_MISO : -1;
    bcfg.pin_dc      = PIN_SPI_DC;
    _bus->config(bcfg);

    // 2. Configure Panel
    _panel = createPanel(_cfg.controller);
    auto pcfg = _panel->config();
    pcfg.pin_cs           = _cfg.cs_enabled ? PIN_SPI_CS : -1;
    pcfg.pin_rst          = PIN_SPI_RST;
    pcfg.pin_busy         = -1;
    pcfg.panel_width      = _cfg.width;
    pcfg.panel_height     = _cfg.height;
    // ST7735S / ILI9163 default to 132x162 GRAM in LovyanGFX, which causes
    // shifts on panels strapped for 128x160 or 128x128 GRAM.
    if (_cfg.controller == ControllerType::ILI9163 &&
        _cfg.width == 128 && _cfg.height == 128 &&
        _cfg.offset_x == 0 && _cfg.offset_y == 32) {
        // Common 1.44" Red PCB V1.1 ILI9163C: 128x160 GRAM, visible rows 32..159
        pcfg.memory_width  = 128;
        pcfg.memory_height = 160;
    } else if ((_cfg.controller == ControllerType::ST7735S ||
                _cfg.controller == ControllerType::ILI9163) &&
               _cfg.offset_x == 0 && _cfg.offset_y == 0) {
        pcfg.memory_width  = _cfg.width;
        pcfg.memory_height = _cfg.height;
    } else {
        uint16_t minW = static_cast<uint16_t>(_cfg.width  + max<int16_t>(0, _cfg.offset_x));
        uint16_t minH = static_cast<uint16_t>(_cfg.height + max<int16_t>(0, _cfg.offset_y));
        if (minW > pcfg.memory_width)  pcfg.memory_width  = minW;
        if (minH > pcfg.memory_height) pcfg.memory_height = minH;
    }
    pcfg.offset_x         = _cfg.offset_x;
    pcfg.offset_y         = _cfg.offset_y;
    pcfg.offset_rotation  = 0;
    pcfg.dummy_read_pixel = 8;
    pcfg.dummy_read_bits  = 1;
    pcfg.readable         = (_cfg.use_miso && _cfg.cs_enabled);
    pcfg.invert           = _cfg.invert;
    pcfg.rgb_order        = _cfg.rgb_order;
    pcfg.dlen_16bit       = false;
    pcfg.bus_shared       = false;
    _panel->config(pcfg);
    _panel->setBus(_bus.get());

    // 3. Configure Backlight PWM
    _light.reset(new lgfx::Light_PWM());
    auto lcfg = _light->config();
    lcfg.pin_bl      = PIN_TFT_BLK;
    lcfg.invert      = _cfg.bl_invert;
    lcfg.freq        = BLK_PWM_FREQ_HZ;
    lcfg.pwm_channel = BLK_PWM_CHANNEL;
    _light->config(lcfg);
    _panel->setLight(_light.get());

    // 4. Attach and Initialize
    _gfx.setPanel(_panel.get());
    bool ok = _gfx.init();
    if (!ok) {
        Serial.println("[DISP] Panel init failed!");
        deinit();
        return false;
    }

    _initialized = true;
    _gfx.setRotation(_cfg.rotation);
    setBrightness(_cfg.brightness);
    _gfx.fillScreen(TFT_BLACK);

    saveConfig(_cfg);
    Serial.printf(
        "[DISP] Init OK: %s %ux%u (off %d,%d) rot=%u inv=%d rgb=%d cs=%d freq=%luHz\n",
        controllerToString(_cfg.controller),
        _cfg.width, _cfg.height,
        _cfg.offset_x, _cfg.offset_y,
        _cfg.rotation,
        _cfg.invert ? 1 : 0,
        _cfg.rgb_order ? 1 : 0,
        _cfg.cs_enabled ? 1 : 0,
        static_cast<unsigned long>(_cfg.spi_freq_hz)
    );
    return true;
}

void DisplayManager::enterStandby() {
    deinit();
    floatAllDisplayPins();
    _standby = true;
    Serial.println("[DISP] Standby active (SPI released, display pins Hi-Z).");
}

bool DisplayManager::hardReset() {
    // Explicit hardware reset pulse before full re-init
    pinMode(PIN_SPI_RST, OUTPUT);
    digitalWrite(PIN_SPI_RST, LOW);
    delay(25);
    digitalWrite(PIN_SPI_RST, HIGH);
    delay(120);
    return begin(_cfg);
}

void DisplayManager::setBrightness(uint8_t percent) {
    _cfg.brightness = constrain(percent, 0, 100);
    if (_initialized) {
        uint8_t pwm = static_cast<uint8_t>((_cfg.brightness * 255U) / 100U);
        _gfx.setBrightness(pwm);
    }
}

void DisplayManager::setRotation(uint8_t rotation) {
    _cfg.rotation = rotation & 0x03;
    if (_initialized) {
        _gfx.setRotation(_cfg.rotation);
        saveConfig(_cfg);
    }
}

void DisplayManager::setInvert(bool invert) {
    _cfg.invert = invert;
    if (_initialized && _panel) {
        // Panel_LCD::setInvert() XORs its argument with _panel->config().invert
        _gfx.invertDisplay(_cfg.invert ^ _panel->config().invert);
        saveConfig(_cfg);
    }
}

String DisplayManager::formatBytes(uint32_t raw) {
    char buf[16];
    snprintf(
        buf, sizeof(buf), "%02X %02X %02X %02X",
        static_cast<unsigned>((raw >> 0)  & 0xFF),
        static_cast<unsigned>((raw >> 8)  & 0xFF),
        static_cast<unsigned>((raw >> 16) & 0xFF),
        static_cast<unsigned>((raw >> 24) & 0xFF)
    );
    return String(buf);
}

String DisplayManager::guessController(uint32_t r04, uint32_t rd3) {
    auto hasPair = [](uint32_t val, uint8_t a, uint8_t b) -> bool {
        uint8_t bytes[4] = {
            static_cast<uint8_t>((val >> 0)  & 0xFF),
            static_cast<uint8_t>((val >> 8)  & 0xFF),
            static_cast<uint8_t>((val >> 16) & 0xFF),
            static_cast<uint8_t>((val >> 24) & 0xFF),
        };
        for (int i = 0; i < 3; ++i) {
            if (bytes[i] == a && bytes[i + 1] == b) return true;
        }
        return false;
    };

    if ((r04 == 0x00000000 || r04 == 0xFFFFFFFF) &&
        (rd3 == 0x00000000 || rd3 == 0xFFFFFFFF)) {
        return "No response (MISO unconnected, CS-less module, or write-only)";
    }

    if (hasPair(rd3, 0x93, 0x41)) return "ILI9341";
    if (hasPair(rd3, 0x93, 0x42)) return "ILI9342";
    if (hasPair(rd3, 0x94, 0x88)) return "ILI9488";
    if (hasPair(rd3, 0x91, 0x63) || hasPair(r04, 0x54, 0x80)) return "ILI9163";
    if (hasPair(r04, 0x85, 0x85) || hasPair(r04, 0x85, 0x52)) return "ST7789";
    if (hasPair(r04, 0x7C, 0x89) || hasPair(r04, 0x5C, 0x89)) return "ST7735S";

    return "Unknown (inspect raw bytes)";
}

SpiProbeResult DisplayManager::probeSpiId() {
    SpiProbeResult res;

    // If initialized with CS & MISO active, read directly from current panel
    if (_initialized && _panel && _cfg.cs_enabled && _cfg.use_miso) {
        _gfx.startWrite();
        uint32_t r04 = _panel->readCommand(0x04, 0, 4);
        uint32_t rd3 = _panel->readCommand(0xD3, 0, 4);
        _gfx.endWrite();

        res.ok        = true;
        res.reg04_hex = formatBytes(r04);
        res.regd3_hex = formatBytes(rd3);
        res.guess     = guessController(r04, rd3);
        res.note      = "Read via active SPI bus (MISO on GPIO" + String(PIN_SPI_MISO) + ")";
        return res;
    }

    // Otherwise run a temporary 4 MHz probe bus, then restore previous state
    bool wasInit    = _initialized;
    bool wasStandby = _standby;
    DisplayConfig saved = _cfg;

    deinit();

    lgfx::Bus_SPI probeBus;
    auto bcfg = probeBus.config();
    bcfg.spi_host    = SPI2_HOST;
    bcfg.spi_mode    = 0;
    bcfg.freq_write  = 4000000;
    bcfg.freq_read   = 4000000;
    bcfg.spi_3wire   = false;
    bcfg.use_lock    = true;
    bcfg.dma_channel = SPI_DMA_CH_AUTO;
    bcfg.pin_sclk    = PIN_SPI_SCK;
    bcfg.pin_mosi    = PIN_SPI_MOSI;
    bcfg.pin_miso    = PIN_SPI_MISO;
    bcfg.pin_dc      = PIN_SPI_DC;
    probeBus.config(bcfg);

    lgfx::Panel_ILI9341 probePanel;
    auto pcfg = probePanel.config();
    pcfg.pin_cs   = PIN_SPI_CS;
    pcfg.pin_rst  = PIN_SPI_RST;
    pcfg.readable = true;
    probePanel.config(pcfg);
    probePanel.setBus(&probeBus);

    lgfx::LGFX_Device probeGfx;
    probeGfx.setPanel(&probePanel);

    if (probeGfx.init()) {
        probeGfx.startWrite();
        uint32_t r04 = probePanel.readCommand(0x04, 0, 4);
        uint32_t rd3 = probePanel.readCommand(0xD3, 0, 4);
        probeGfx.endWrite();

        res.ok        = true;
        res.reg04_hex = formatBytes(r04);
        res.regd3_hex = formatBytes(rd3);
        res.guess     = guessController(r04, rd3);
        res.note      = "Temporary 4 MHz probe on CS=GPIO" + String(PIN_SPI_CS) +
                        ", MISO=GPIO" + String(PIN_SPI_MISO);
    } else {
        res.ok    = false;
        res.guess = "Probe bus init failed";
        res.note  = "Check wiring";
    }

    probeGfx.setPanel(nullptr);
    probePanel.setBus(nullptr);
    probeBus.release();

    if (wasInit) {
        begin(saved);
    } else if (wasStandby) {
        floatAllDisplayPins();
        _standby = true;
    }

    return res;
}
