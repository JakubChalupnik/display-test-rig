#pragma once

#include <Arduino.h>

// =============================================================================
// ESP32-C3 SuperMini Pinout
// Avoids USB pins (GPIO18/19) and boot-strapping pins (GPIO2)
// =============================================================================
constexpr int PIN_SPI_SCK  = 6;   // Native FSPICLK (SPI2)
constexpr int PIN_SPI_MOSI = 7;   // Native FSPID   (SPI2)
constexpr int PIN_SPI_MISO = 1;   // Optional (for SPI ID probing 0x04 / 0xD3)
constexpr int PIN_SPI_CS   = 10;  // Native FSPICS0 (disabled in CS-less Mode 3)
constexpr int PIN_SPI_DC   = 4;   // Data / Command (RS / A0)
constexpr int PIN_SPI_RST  = 5;   // Hardware Reset (RES)
constexpr int PIN_TFT_BLK  = 3;   // Backlight PWM (LEDC)

constexpr int PIN_STATUS_LED = 8; // ESP32-C3 SuperMini onboard LED (active LOW)
constexpr int PIN_BOOT_BTN   = 9; // ESP32-C3 SuperMini onboard BOOT button (active LOW)

// =============================================================================
// Network & System Defaults
// =============================================================================
constexpr const char* MDNS_HOSTNAME       = "display-tester";
constexpr const char* AP_SSID_PREFIX      = "DisplayTester-";
constexpr uint32_t    WIFI_CONNECT_MS     = 10000;
constexpr uint32_t    BTN_LONG_PRESS_MS   = 5000;
constexpr uint32_t    BTN_DEBOUNCE_MS     = 50;

// ESP32-C3 SuperMini clones often suffer WiFi instability at 20 dBm due to
// compact ceramic antenna matching. 8.5 dBm is a well-tested sweet spot.
// Raise to WIFI_POWER_15dBm or WIFI_POWER_19_5dBm if you need longer range.
constexpr bool SUPERMINI_REDUCED_TX_POWER = true;

// Backlight PWM settings
constexpr uint32_t BLK_PWM_FREQ_HZ = 12000;
constexpr uint8_t  BLK_PWM_CHANNEL = 0;

// NVS Namespaces
constexpr const char* NVS_NS_WIFI    = "wifi_cfg";
constexpr const char* NVS_NS_DISPLAY = "disp_cfg";
