#pragma once

#include <Arduino.h>

enum class ControllerType : uint8_t {
    ILI9341 = 0,
    ILI9342 = 1,
    ST7789  = 2,
    ST7735S = 3,
    ILI9488 = 4,
    ILI9163 = 5,
};

enum class PatternType : uint8_t {
    VIEWING_DASHBOARD = 0,
    GRAYSCALE_RAMP    = 1,
    COLOR_CHART       = 2,
    UI_TEXT_DARK      = 3,
    UI_TEXT_LIGHT     = 4,
    SOLID_COLOR       = 5,
    PIXEL_GRID        = 6,
    COUNT             = 7,
};

struct DisplayConfig {
    ControllerType controller   = ControllerType::ST7789;
    uint16_t       width        = 240;
    uint16_t       height       = 240;
    int16_t        offset_x     = 0;
    int16_t        offset_y     = 0;
    uint8_t        rotation     = 0;       // 0..3
    bool           invert       = true;    // IPS panels typically need true
    bool           rgb_order    = false;   // false = BGR (common), true = RGB
    bool           cs_enabled   = true;    // false = CS-less SPI Mode 3 (7-pin ST7789)
    bool           use_miso     = true;    // false if MISO line is unconnected/floating
    bool           bl_invert    = false;   // true for active-low backlight modules
    uint32_t       spi_freq_hz  = 20000000;
    uint8_t        brightness   = 80;      // 0..100 %
};

struct PatternState {
    PatternType pattern         = PatternType::VIEWING_DASHBOARD;
    uint32_t    solid_rgb888    = 0x808080; // 50% gray default for solid screen
    bool        auto_cycle      = false;
    uint16_t    cycle_sec       = 5;
    bool        show_overlay    = true;
};

struct DisplayPreset {
    const char*    id;
    const char*    name;
    ControllerType controller;
    uint16_t       width;
    uint16_t       height;
    int16_t        offset_x;
    int16_t        offset_y;
    bool           invert;
    bool           rgb_order;
    bool           cs_enabled;
    uint32_t       spi_freq_hz;
};

inline const char* controllerToString(ControllerType c) {
    switch (c) {
        case ControllerType::ILI9341: return "ILI9341";
        case ControllerType::ILI9342: return "ILI9342";
        case ControllerType::ST7789:  return "ST7789";
        case ControllerType::ST7735S: return "ST7735S";
        case ControllerType::ILI9488: return "ILI9488";
        case ControllerType::ILI9163: return "ILI9163";
        default:                      return "ST7789";
    }
}

inline bool stringToController(const String& s, ControllerType& out) {
    String u = s;
    u.toUpperCase();
    if (u == "ILI9341") { out = ControllerType::ILI9341; return true; }
    if (u == "ILI9342") { out = ControllerType::ILI9342; return true; }
    if (u == "ST7789")  { out = ControllerType::ST7789;  return true; }
    if (u == "ST7735S" || u == "ST7735") { out = ControllerType::ST7735S; return true; }
    if (u == "ILI9488") { out = ControllerType::ILI9488; return true; }
    if (u == "ILI9163" || u == "ILI9163C") { out = ControllerType::ILI9163; return true; }
    return false;
}

inline const char* patternToString(PatternType p) {
    switch (p) {
        case PatternType::VIEWING_DASHBOARD: return "dashboard";
        case PatternType::GRAYSCALE_RAMP:    return "grayscale";
        case PatternType::COLOR_CHART:       return "colors";
        case PatternType::UI_TEXT_DARK:      return "text_dark";
        case PatternType::UI_TEXT_LIGHT:     return "text_light";
        case PatternType::SOLID_COLOR:       return "solid";
        case PatternType::PIXEL_GRID:        return "grid";
        default:                             return "dashboard";
    }
}

inline bool stringToPattern(const String& s, PatternType& out) {
    String l = s;
    l.toLowerCase();
    if (l == "dashboard")  { out = PatternType::VIEWING_DASHBOARD; return true; }
    if (l == "grayscale")  { out = PatternType::GRAYSCALE_RAMP;    return true; }
    if (l == "colors")     { out = PatternType::COLOR_CHART;       return true; }
    if (l == "text_dark")  { out = PatternType::UI_TEXT_DARK;      return true; }
    if (l == "text_light") { out = PatternType::UI_TEXT_LIGHT;     return true; }
    if (l == "solid")      { out = PatternType::SOLID_COLOR;       return true; }
    if (l == "grid")       { out = PatternType::PIXEL_GRID;        return true; }
    return false;
}
