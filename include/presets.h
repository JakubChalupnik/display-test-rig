#pragma once

#include "display_types.h"
#include <stddef.h>

// Common SPI TFT modules with typical offsets, color inversion, and CS config.
// Users can override any parameter manually in the Web UI.
static constexpr DisplayPreset DISPLAY_PRESETS[] = {
    // id, name, controller, w, h, ox, oy, invert, rgb_order, cs_enabled, spi_hz
    {
        "st7789_240x320_tn",
        "ST7789 2.4\"/2.8\" 240x320 TN (Red PCB)",
        ControllerType::ST7789, 240, 320, 0, 0, false, false, true, 20000000
    },
    {
        "st7789_240x320",
        "ST7789 2.0\"/2.4\" 240x320 IPS",
        ControllerType::ST7789, 240, 320, 0, 0, true, false, true, 20000000
    },
    {
        "st7789_240x240_cs",
        "ST7789 1.3\"/1.54\" 240x240 (8-pin w/ CS)",
        ControllerType::ST7789, 240, 240, 0, 0, true, false, true, 20000000
    },
    {
        "st7789_240x240_nocs",
        "ST7789 1.3\" 240x240 (7-pin CS-less Mode 3)",
        ControllerType::ST7789, 240, 240, 0, 0, true, false, false, 20000000
    },
    {
        "st7789_240x280",
        "ST7789 1.69\" 240x280 Rounded IPS",
        ControllerType::ST7789, 240, 280, 0, 20, true, false, true, 20000000
    },
    {
        "st7789_135x240",
        "ST7789 1.14\" 135x240 IPS",
        ControllerType::ST7789, 135, 240, 52, 40, true, false, true, 20000000
    },
    {
        "st7789_172x320",
        "ST7789 1.47\" 172x320 IPS",
        ControllerType::ST7789, 172, 320, 34, 0, true, false, true, 20000000
    },
    {
        "st7789_170x320",
        "ST7789 1.9\" 170x320 IPS",
        ControllerType::ST7789, 170, 320, 35, 0, true, false, true, 20000000
    },
    {
        "ili9341_240x320",
        "ILI9341 2.2\"/2.4\"/2.8\"/3.2\" 240x320",
        ControllerType::ILI9341, 240, 320, 0, 0, false, false, true, 20000000
    },
    {
        "ili9342_320x240",
        "ILI9342 2.0\" 320x240 Landscape",
        ControllerType::ILI9342, 320, 240, 0, 0, true, false, true, 20000000
    },
    {
        "st7735s_128x160_00",
        "ST7735S 1.8\" 128x160 (0,0 Red/Black Tab)",
        ControllerType::ST7735S, 128, 160, 0, 0, false, false, true, 20000000
    },
    {
        "st7735s_128x160_21",
        "ST7735S 1.8\" 128x160 (2,1 Green Tab)",
        ControllerType::ST7735S, 128, 160, 2, 1, false, false, true, 20000000
    },
    {
        "st7735s_128x128",
        "ST7735S 1.44\" 128x128 (2,3)",
        ControllerType::ST7735S, 128, 128, 2, 3, false, false, true, 20000000
    },
    {
        "st7735s_80x160_ips",
        "ST7735S 0.96\" 80x160 Mini IPS",
        ControllerType::ST7735S, 80, 160, 26, 1, true, false, true, 20000000
    },
    {
        "ili9163_128x128_v11",
        "ILI9163 1.44\" 128x128 (0,32 Red PCB V1.1)",
        ControllerType::ILI9163, 128, 128, 0, 32, false, false, true, 20000000
    },
    {
        "ili9163_128x128_00",
        "ILI9163 1.44\" 128x128 (0,0)",
        ControllerType::ILI9163, 128, 128, 0, 0, false, false, true, 20000000
    },
    {
        "ili9163_128x128_21",
        "ILI9163 1.44\" 128x128 (2,1 Offset)",
        ControllerType::ILI9163, 128, 128, 2, 1, false, false, true, 20000000
    },
    {
        "ili9163_128x160",
        "ILI9163 1.8\" 128x160",
        ControllerType::ILI9163, 128, 160, 0, 0, false, false, true, 20000000
    },
    {
        "ili9488_320x480",
        "ILI9488 3.5\"/4.0\" 320x480 SPI",
        ControllerType::ILI9488, 320, 480, 0, 0, false, false, true, 20000000
    },
};

static constexpr size_t DISPLAY_PRESET_COUNT =
    sizeof(DISPLAY_PRESETS) / sizeof(DISPLAY_PRESETS[0]);
