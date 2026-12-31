#include "test_patterns.h"

static uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8)  |
           static_cast<uint32_t>(b);
}

static uint32_t gray(uint8_t v) {
    return rgb(v, v, v);
}

void TestPatternRenderer::render(
    DisplayManager& disp,
    const PatternState& state,
    const String& ipLabel
) {
    if (!disp.isInitialized()) {
        return;
    }

    auto& gfx = disp.gfx();
    const auto& cfg = disp.config();

    gfx.startWrite();
    gfx.setTextWrap(false);

    switch (state.pattern) {
        case PatternType::VIEWING_DASHBOARD:
            drawViewingDashboard(gfx, cfg, ipLabel, state.show_overlay);
            break;
        case PatternType::GRAYSCALE_RAMP:
            drawGrayscaleRamp(gfx);
            break;
        case PatternType::COLOR_CHART:
            drawColorChart(gfx);
            break;
        case PatternType::UI_TEXT_DARK:
            drawUiTextTest(gfx, cfg, ipLabel, true);
            break;
        case PatternType::UI_TEXT_LIGHT:
            drawUiTextTest(gfx, cfg, ipLabel, false);
            break;
        case PatternType::SOLID_COLOR:
            drawSolidColor(gfx, state.solid_rgb888, state.show_overlay);
            break;
        case PatternType::PIXEL_GRID:
            drawPixelGrid(gfx);
            break;
        default:
            drawViewingDashboard(gfx, cfg, ipLabel, state.show_overlay);
            break;
    }

    gfx.endWrite();
}

void TestPatternRenderer::drawViewingDashboard(
    lgfx::LGFX_Device& gfx,
    const DisplayConfig& cfg,
    const String& ipLabel,
    bool showOverlay
) {
    const int w = gfx.width();
    const int h = gfx.height();
    const bool compact = (w < 150 || h < 150);

    gfx.fillScreen(rgb(0, 0, 0));

    // 1 px perimeter frame + colored corner alignment ticks
    gfx.drawRect(0, 0, w, h, rgb(255, 255, 255));
    const int tick = compact ? 5 : 8;
    gfx.drawFastHLine(1, 1, tick, rgb(255, 0, 0));
    gfx.drawFastVLine(1, 1, tick, rgb(255, 0, 0));
    gfx.drawFastHLine(w - 1 - tick, 1, tick, rgb(0, 255, 0));
    gfx.drawFastVLine(w - 2, 1, tick, rgb(0, 255, 0));
    gfx.drawFastHLine(1, h - 2, tick, rgb(0, 128, 255));
    gfx.drawFastVLine(1, h - 1 - tick, tick, rgb(0, 128, 255));
    gfx.drawFastHLine(w - 1 - tick, h - 2, tick, rgb(255, 255, 0));
    gfx.drawFastVLine(w - 2, h - 1 - tick, tick, rgb(255, 255, 0));

    // Directional clock markers (critical for identifying 6h/12h TN viewing axis)
    gfx.setFont(&fonts::Font0);
    gfx.setTextSize(1);
    gfx.setTextColor(rgb(255, 220, 80), rgb(0, 0, 0));
    gfx.setTextDatum(lgfx::textdatum_t::top_center);
    gfx.drawString("12h", w / 2, 3);
    gfx.setTextDatum(lgfx::textdatum_t::bottom_center);
    gfx.drawString("6h", w / 2, h - 3);
    gfx.setTextDatum(lgfx::textdatum_t::middle_left);
    gfx.drawString("9", 3, h / 2);
    gfx.setTextDatum(lgfx::textdatum_t::middle_right);
    gfx.drawString("3", w - 3, h / 2);

    // Inner working area
    const int mx = compact ? 10 : 14;
    const int iw = w - mx * 2;
    int y = compact ? 13 : 16;

    // Header info line
    if (showOverlay) {
        gfx.setFont(&fonts::Font0);
        gfx.setTextColor(rgb(180, 230, 255), rgb(0, 0, 0));
        gfx.setTextDatum(lgfx::textdatum_t::top_center);
        String hdr = String(controllerToString(cfg.controller)) + " " +
                     String(w) + "x" + String(h) + " R" + String(cfg.rotation);
        gfx.drawString(hdr, w / 2, y);
        y += 11;
    }

    const int availH = (h - 13) - y;
    const int grayH  = max(14, (availH * 18) / 100);
    const int swatchH = max(14, (availH * 18) / 100);
    const int gradH  = max(12, (availH * 21) / 100);
    const int gap    = compact ? 3 : 5;

    // 1. 16-step grayscale bar (exposes TN grayscale inversion immediately)
    const int steps = 16;
    for (int i = 0; i < steps; ++i) {
        int x0 = mx + (iw * i) / steps;
        int x1 = mx + (iw * (i + 1)) / steps;
        uint8_t v = static_cast<uint8_t>((i * 255) / (steps - 1));
        gfx.fillRect(x0, y, max(1, x1 - x0), grayH, gray(v));
    }
    gfx.drawRect(mx, y, iw, grayH, gray(96));
    y += grayH + gap;

    // 2. Primary + Secondary + W/K color blocks
    const uint32_t palette[8] = {
        rgb(255, 0, 0),     // R
        rgb(0, 255, 0),     // G
        rgb(0, 0, 255),     // B
        rgb(0, 255, 255),   // C
        rgb(255, 0, 255),   // M
        rgb(255, 255, 0),   // Y
        rgb(255, 255, 255), // W
        rgb(0, 0, 0),       // K
    };
    for (int i = 0; i < 8; ++i) {
        int x0 = mx + (iw * i) / 8;
        int x1 = mx + (iw * (i + 1)) / 8;
        gfx.fillRect(x0, y, max(1, x1 - x0), swatchH, palette[i]);
    }
    gfx.drawRect(mx, y, iw, swatchH, gray(96));
    y += swatchH + gap;

    // 3. Smooth R / G / B gradients
    const int barH = max(3, gradH / 3);
    for (int x = 0; x < iw; ++x) {
        uint8_t v = static_cast<uint8_t>((x * 255) / max(1, iw - 1));
        gfx.drawFastVLine(mx + x, y,            barH, rgb(v, 0, 0));
        gfx.drawFastVLine(mx + x, y + barH,     barH, rgb(0, v, 0));
        gfx.drawFastVLine(mx + x, y + barH * 2, barH, rgb(0, 0, v));
    }
    y += barH * 3 + gap;

    // 4. Dual contrast text area (Dark-on-Light & Light-on-Dark)
    const int boxH = (h - 13) - y;
    if (boxH >= 18) {
        const int halfW = iw / 2;
        // Left: Dark background with White / 50% / 25% text
        gfx.fillRect(mx, y, halfW - 1, boxH, rgb(0, 0, 0));
        gfx.drawRect(mx, y, halfW - 1, boxH, gray(80));

        // Right: White background with Black / 50% / 75% text
        gfx.fillRect(mx + halfW + 1, y, iw - halfW - 1, boxH, rgb(255, 255, 255));

        const int lx = mx + (halfW - 1) / 2;
        const int rx = mx + halfW + 1 + (iw - halfW - 1) / 2;

        gfx.setTextDatum(lgfx::textdatum_t::middle_center);
        if (!compact && boxH >= 48) {
            gfx.setFont(&fonts::Font2);
            gfx.setTextColor(rgb(255, 255, 255), rgb(0, 0, 0));
            gfx.drawString("100% W", lx, y + boxH / 4);
            gfx.setTextColor(rgb(0, 0, 0), rgb(255, 255, 255));
            gfx.drawString("0% K", rx, y + boxH / 4);

            gfx.setFont(&fonts::Font0);
            gfx.setTextColor(gray(128), rgb(0, 0, 0));
            gfx.drawString("50% Gray", lx, y + (boxH * 55) / 100);
            gfx.setTextColor(gray(128), rgb(255, 255, 255));
            gfx.drawString("50% Gray", rx, y + (boxH * 55) / 100);

            gfx.setTextColor(gray(64), rgb(0, 0, 0));
            gfx.drawString("25% Low", lx, y + (boxH * 80) / 100);
            gfx.setTextColor(gray(192), rgb(255, 255, 255));
            gfx.drawString("75% Low", rx, y + (boxH * 80) / 100);
        } else {
            gfx.setFont(&fonts::Font0);
            gfx.setTextColor(rgb(255, 255, 255), rgb(0, 0, 0));
            gfx.drawString("Aa100", lx, y + boxH / 3);
            gfx.setTextColor(gray(90), rgb(0, 0, 0));
            gfx.drawString("Aa35", lx, y + (boxH * 2) / 3);

            gfx.setTextColor(rgb(0, 0, 0), rgb(255, 255, 255));
            gfx.drawString("Aa0", rx, y + boxH / 3);
            gfx.setTextColor(gray(165), rgb(255, 255, 255));
            gfx.drawString("Aa65", rx, y + (boxH * 2) / 3);
        }
    }

    // Subtle IP label at bottom-right if space permits
    if (showOverlay && !compact && ipLabel.length() > 0) {
        gfx.setFont(&fonts::Font0);
        gfx.setTextDatum(lgfx::textdatum_t::bottom_right);
        gfx.setTextColor(gray(140), rgb(0, 0, 0));
        gfx.drawString(ipLabel, w - 4, h - 3);
    }
}

void TestPatternRenderer::drawGrayscaleRamp(lgfx::LGFX_Device& gfx) {
    const int w = gfx.width();
    const int h = gfx.height();
    gfx.fillScreen(rgb(0, 0, 0));

    const int band1H = (h * 22) / 100;
    const int band2H = (h * 22) / 100;
    const int band3H = (h * 34) / 100;
    const int band4Y = band1H + band2H + band3H;
    const int band4H = h - band4Y;

    // Band 1: Smooth 0 -> 255 horizontal ramp
    for (int x = 0; x < w; ++x) {
        uint8_t v = static_cast<uint8_t>((x * 255) / max(1, w - 1));
        gfx.drawFastVLine(x, 0, band1H, gray(v));
    }

    // Band 2: Reversed 255 -> 0 horizontal ramp (makes gamma inversion pop!)
    for (int x = 0; x < w; ++x) {
        uint8_t v = static_cast<uint8_t>(255 - (x * 255) / max(1, w - 1));
        gfx.drawFastVLine(x, band1H, band2H, gray(v));
    }

    // Band 3: 16 discrete steps
    const int steps = 16;
    const int b3Y = band1H + band2H;
    for (int i = 0; i < steps; ++i) {
        int x0 = (w * i) / steps;
        int x1 = (w * (i + 1)) / steps;
        uint8_t v = static_cast<uint8_t>((i * 255) / (steps - 1));
        gfx.fillRect(x0, b3Y, max(1, x1 - x0), band3H, gray(v));
    }

    // Band 4: Black-crush (left) & White-clip (right) target squares
    const int halfW = w / 2;
    gfx.fillRect(0, band4Y, halfW, band4H, rgb(0, 0, 0));
    gfx.fillRect(halfW, band4Y, w - halfW, band4H, rgb(255, 255, 255));

    const uint8_t darkLevels[3]  = {15, 32, 55};
    const uint8_t lightLevels[3] = {240, 223, 200};
    const int pad = max(3, min(halfW, band4H) / 10);
    const int sqW = max(6, (halfW - pad * 4) / 3);
    const int sqH = max(6, band4H - pad * 2);

    for (int i = 0; i < 3; ++i) {
        gfx.fillRect(pad + i * (sqW + pad), band4Y + pad, sqW, sqH, gray(darkLevels[i]));
        gfx.fillRect(halfW + pad + i * (sqW + pad), band4Y + pad, sqW, sqH, gray(lightLevels[i]));
    }

    gfx.drawFastHLine(0, band1H, w, rgb(255, 80, 80));
    gfx.drawFastHLine(0, b3Y, w, rgb(255, 80, 80));
    gfx.drawFastHLine(0, band4Y, w, rgb(255, 80, 80));
}

void TestPatternRenderer::drawColorChart(lgfx::LGFX_Device& gfx) {
    const int w = gfx.width();
    const int h = gfx.height();
    gfx.fillScreen(gray(40));

    // 4x4 Macbeth-inspired + primary/neutral reference patches
    static constexpr uint32_t PATCHES[16] = {
        0x735244, 0xC29682, 0x627A9D, 0x576C43, // Dark skin, Light skin, Sky, Foliage
        0x8580B1, 0x67BDAA, 0xD67E2C, 0x505BA6, // Blue flower, Bluish green, Orange, Purplish blue
        0xC15A63, 0x5E3C6C, 0x9DBC40, 0xE0A32E, // Moderate red, Purple, Yellow-green, Orange-yellow
        0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF  // Pure R, G, B, White
    };

    const int cols = 4;
    const int rows = 4;
    const int gap = max(2, min(w, h) / 48);
    const int cellW = (w - gap * (cols + 1)) / cols;
    const int cellH = (h - gap * (rows + 1)) / rows;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int x = gap + c * (cellW + gap);
            int y = gap + r * (cellH + gap);
            gfx.fillRect(x, y, cellW, cellH, PATCHES[r * cols + c]);
        }
    }
}

void TestPatternRenderer::drawUiTextTest(
    lgfx::LGFX_Device& gfx,
    const DisplayConfig& cfg,
    const String& ipLabel,
    bool darkMode
) {
    const int w = gfx.width();
    const int h = gfx.height();
    const bool compact = (w < 150 || h < 150);

    const uint32_t bg      = darkMode ? rgb(12, 16, 24)    : rgb(246, 248, 252);
    const uint32_t cardBg  = darkMode ? rgb(24, 32, 46)    : rgb(255, 255, 255);
    const uint32_t border  = darkMode ? rgb(56, 72, 96)    : rgb(200, 208, 220);
    const uint32_t fgMain  = darkMode ? rgb(242, 246, 255) : rgb(18, 24, 36);
    const uint32_t fgMuted = darkMode ? rgb(140, 158, 184) : rgb(92, 106, 128);
    const uint32_t accent  = darkMode ? rgb(56, 189, 248)  : rgb(14, 116, 214);
    const uint32_t okCol   = darkMode ? rgb(52, 211, 153)  : rgb(16, 148, 96);
    const uint32_t warnCol = darkMode ? rgb(251, 191, 36)  : rgb(202, 128, 0);

    gfx.fillScreen(bg);

    // Top status bar
    const int barH = compact ? 16 : 22;
    gfx.fillRect(0, 0, w, barH, accent);
    gfx.setFont(&fonts::Font0);
    gfx.setTextSize(1);
    gfx.setTextDatum(lgfx::textdatum_t::middle_left);
    gfx.setTextColor(rgb(255, 255, 255), accent);
    gfx.drawString(controllerToString(cfg.controller), 5, barH / 2);

    gfx.setTextDatum(lgfx::textdatum_t::middle_right);
    String blTxt = "BL " + String(cfg.brightness) + "%";
    gfx.drawString(blTxt, w - 5, barH / 2);

    const int pad = compact ? 4 : 8;
    int y = barH + pad;

    // Metric card (large crisp digits)
    const int cardH = compact ? 38 : 54;
    if (y + cardH < h) {
        gfx.fillRoundRect(pad, y, w - pad * 2, cardH, 5, cardBg);
        gfx.drawRoundRect(pad, y, w - pad * 2, cardH, 5, border);

        gfx.setFont(&fonts::Font0);
        gfx.setTextDatum(lgfx::textdatum_t::top_left);
        gfx.setTextColor(fgMuted, cardBg);
        gfx.drawString("ANGLE LEGIBILITY", pad + 6, y + 5);

        gfx.setFont(compact ? &fonts::Font2 : &fonts::Font4);
        gfx.setTextColor(fgMain, cardBg);
        gfx.setTextDatum(lgfx::textdatum_t::bottom_left);
        gfx.drawString("24.8 C", pad + 6, y + cardH - 5);

        if (!compact && w >= 200) {
            gfx.setFont(&fonts::Font2);
            gfx.setTextColor(okCol, cardBg);
            gfx.setTextDatum(lgfx::textdatum_t::bottom_right);
            gfx.drawString("OK 12.6V", w - pad - 6, y + cardH - 8);
        }
        y += cardH + pad;
    }

    // Typography & thin-line readability section
    gfx.drawFastHLine(pad, y, w - pad * 2, border);
    y += 5;

    gfx.setTextDatum(lgfx::textdatum_t::top_left);
    if (y + 18 < h) {
        gfx.setFont(&fonts::Font2);
        gfx.setTextColor(fgMain, bg);
        gfx.drawString("AaBbCc 0123456789", pad, y);
        y += 18;
    }
    if (y + 12 < h) {
        gfx.setFont(&fonts::Font0);
        gfx.setTextColor(fgMain, bg);
        gfx.drawString("Small 8pt crisp text test", pad, y);
        y += 12;
    }
    if (y + 12 < h) {
        gfx.setTextColor(fgMuted, bg);
        gfx.drawString("Muted secondary label text", pad, y);
        y += 14;
    }

    // Progress / signal bars (checks color contrast on thin elements)
    if (y + 22 < h) {
        const int barW = w - pad * 2;
        const int bH = compact ? 6 : 9;
        gfx.fillRect(pad, y, barW, bH, cardBg);
        gfx.fillRect(pad, y, (barW * 78) / 100, bH, okCol);
        gfx.drawRect(pad, y, barW, bH, border);
        y += bH + 5;

        if (y + bH < h) {
            gfx.fillRect(pad, y, barW, bH, cardBg);
            gfx.fillRect(pad, y, (barW * 45) / 100, bH, warnCol);
            gfx.drawRect(pad, y, barW, bH, border);
            y += bH + 6;
        }
    }

    // Bottom info line
    if (h - y >= 12) {
        gfx.setFont(&fonts::Font0);
        gfx.setTextDatum(lgfx::textdatum_t::bottom_left);
        gfx.setTextColor(fgMuted, bg);
        String foot = String(w) + "x" + String(h) + " " + ipLabel;
        gfx.drawString(foot, pad, h - 3);
    }
}

void TestPatternRenderer::drawSolidColor(
    lgfx::LGFX_Device& gfx,
    uint32_t rgb888,
    bool showOverlay
) {
    const int w = gfx.width();
    const int h = gfx.height();
    gfx.fillScreen(rgb888);

    if (!showOverlay) {
        return;
    }

    uint8_t r = (rgb888 >> 16) & 0xFF;
    uint8_t g = (rgb888 >> 8)  & 0xFF;
    uint8_t b = (rgb888 >> 0)  & 0xFF;
    int luma = (r * 299 + g * 587 + b * 114) / 1000;
    uint32_t fg = (luma > 128) ? rgb(0, 0, 0) : rgb(255, 255, 255);

    char hexBuf[16];
    snprintf(hexBuf, sizeof(hexBuf), "#%02X%02X%02X", r, g, b);

    gfx.setFont(&fonts::Font0);
    gfx.setTextSize(1);
    gfx.setTextDatum(lgfx::textdatum_t::bottom_right);
    gfx.setTextColor(fg, rgb888);
    gfx.drawString(hexBuf, w - 4, h - 3);
}

void TestPatternRenderer::drawPixelGrid(lgfx::LGFX_Device& gfx) {
    const int w = gfx.width();
    const int h = gfx.height();
    const int hw = w / 2;
    const int hh = h / 2;

    gfx.fillScreen(rgb(0, 0, 0));

    // Top-Left: 1 px checkerboard (pixel pitch & sharpness)
    for (int y = 0; y < hh; ++y) {
        for (int x = (y & 1); x < hw; x += 2) {
            gfx.writePixel(x, y, rgb(255, 255, 255));
        }
    }

    // Top-Right: 4 px checkerboard
    for (int y = 0; y < hh; y += 4) {
        for (int x = hw; x < w; x += 4) {
            if ((((x - hw) / 4) + (y / 4)) & 1) {
                gfx.fillRect(x, y, min(4, w - x), min(4, hh - y), rgb(255, 255, 255));
            }
        }
    }

    // Bottom-Left: 1 px horizontal stripes
    for (int y = hh; y < h; y += 2) {
        gfx.drawFastHLine(0, y, hw, rgb(255, 255, 255));
    }

    // Bottom-Right: 1 px vertical stripes
    for (int x = hw; x < w; x += 2) {
        gfx.drawFastVLine(x, hh, h - hh, rgb(255, 255, 255));
    }

    // Alignment crosshair + 1 px perimeter border
    gfx.drawFastHLine(0, hh, w, rgb(255, 0, 0));
    gfx.drawFastVLine(hw, 0, h, rgb(0, 255, 0));
    gfx.drawRect(0, 0, w, h, rgb(0, 180, 255));
}
