#pragma once

#include <Arduino.h>
#include "display_mgr.h"
#include "display_types.h"

class TestPatternRenderer {
public:
    static void render(
        DisplayManager& disp,
        const PatternState& state,
        const String& ipLabel
    );

private:
    static void drawViewingDashboard(
        lgfx::LGFX_Device& gfx,
        const DisplayConfig& cfg,
        const String& ipLabel,
        bool showOverlay
    );
    static void drawGrayscaleRamp(lgfx::LGFX_Device& gfx);
    static void drawColorChart(lgfx::LGFX_Device& gfx);
    static void drawUiTextTest(
        lgfx::LGFX_Device& gfx,
        const DisplayConfig& cfg,
        const String& ipLabel,
        bool darkMode
    );
    static void drawSolidColor(
        lgfx::LGFX_Device& gfx,
        uint32_t rgb888,
        bool showOverlay
    );
    static void drawPixelGrid(lgfx::LGFX_Device& gfx);
};
