# ESP32-C3 SPI Display Viewing-Angle Tester

A compact bench tool built on an **ESP32-C3 SuperMini** for dynamically testing small SPI TFT displays (**ILI9341, ILI9342, ILI9488, ILI9163, ST7789, ST7735S**) and evaluating their **viewing angles**, gamma/grayscale inversion, color shift, sharpness, and backlight uniformity via a local web UI.

---

## Features
- **Runtime Controller Switching (No Recompile):** Uses `LovyanGFX` to dynamically tear down and initialize `ILI9341`, `ILI9342`, `ILI9488`, `ILI9163`, `ST7789`, and `ST7735S` panels with arbitrary resolutions, X/Y offsets, rotations, inversion, RGB/BGR order, and SPI clock speeds.
- **Live Color & Geometry Tuning:** One-click live **Invert Colors** and **BGR/RGB** toggles, plus instant-apply X/Y offset tuning for ST7735S and ILI9163 GRAM variants.
- **7-Pin CS-Less ST7789 Support:** Automatically switches to **SPI Mode 3** when `CS Pin Enabled` is turned off.
- **7 Viewing-Angle Test Patterns:**
  - Viewing-Angle Dashboard (1 px frame, `12h/6h/9h/3h` TN axis markers, 16-step grayscale, RGB gradients, dark/light contrast text)
  - Grayscale & Opposing Gamma Ramps (exposes TN grayscale inversion immediately)
  - Color & Skin-Tone Chart
  - UI / Text Legibility (Dark & Light themes)
  - Solid Full-Screen Color Fill (bleed, IPS glow, uniformity, RGB/BGR check)
  - Pixel Pitch & Fine Grid
- **Hands-Free Operation:** Web auto-cycle timer or short-press the onboard **BOOT** button (`GPIO9`) to step through patterns while tilting the screen.
- **SPI ID Probing:** Reads `0x04` (`RDDID`) and `0xD3` (`ID4`) over MISO (`GPIO1`) to help identify unknown panels.
- **Safe Swap (Hi-Z) Mode:** Releases the SPI bus and floats all display GPIOs before unplugging a screen.
- **WiFi + SoftAP Fallback:** Connects to saved WiFi (`http://display-tester.local`), or opens SoftAP `DisplayTester-XXXX` (`http://192.168.4.1`) with captive portal.

---

## Hardware Wiring (ESP32-C3 SuperMini)

| Signal | ESP32-C3 SuperMini Pin | Display Label Aliases | Notes |
| :--- | :--- | :--- | :--- |
| **3.3V** | `3V3` | `VCC`, `VDD` | Add a 100–470 µF + 100 nF cap across `3V3` & `GND` for WiFi stability |
| **GND** | `GND` | `GND` | Common ground |
| **SCK** | `GPIO6` | `SCL`, `CLK`, `SCLK` | Native SPI2 clock |
| **MOSI** | `GPIO7` | `SDA`, `SDI`, `DIN` | Native SPI2 data out |
| **CS** | `GPIO10` | `CS`, `SS` | Leave unconnected for 7-pin CS-less ST7789 (uncheck *CS Pin Enabled*) |
| **DC** | `GPIO4` | `DC`, `RS`, `A0` | Data / Command |
| **RST** | `GPIO5` | `RES`, `RST`, `RESET` | Hardware reset |
| **BLK** | `GPIO3` | `BLK`, `BL`, `LED` | 12 kHz PWM backlight control *(see note below)* |
| **MISO** | `GPIO1` | `SDO`, `MISO` | Optional; only needed for **Probe SPI ID** |

### Important Hardware Notes
1. **Backlight (`BLK` / `LED`) Current:**
   - Modules with a logic-level `BLK` pin (most 7/8-pin ST7789 and ST7735S boards) drive an onboard transistor and draw `< 1 mA` — safe to wire directly to `GPIO3`.
   - Modules whose `LED` pin connects directly to the backlight LEDs (common on 2.4"–3.5" red ILI9341/ILI9488 PCBs) can draw **30–80 mA**, which exceeds ESP32-C3's GPIO current limit. For those modules, wire `LED` through a **100 Ω resistor to 3.3V** (fixed brightness) or add a small NPN/N-MOSFET on `GPIO3`.
2. **Powering 3.3V vs 5V Displays:**
   - Keep `VCC` on **3.3V** by default (most ST7789/ST7735S boards have no onboard regulator and will be damaged by 5V).
   - Some large red ILI9341/ILI9488 modules have an onboard 3.3V LDO on `VCC` and may appear dim on 3.3V unless their `J1` solder jumper is bridged (or `VCC` is fed from `5V` while SPI signals stay 3.3V).
3. **Swapping Displays Without a MOSFET:**
   - Click **Safe Swap (Hi-Z)** in the Web UI before disconnecting a display, or unplug USB while rewiring.

---

## Build & Flash (PlatformIO)

```bash
# Build firmware
pio run

# Upload to ESP32-C3 SuperMini over USB-C
pio run -t upload

# Open serial monitor (115200 baud, native USB CDC)
pio device monitor
```

> **Note:** On a brand-new ESP32-C3 SuperMini, hold **BOOT** (`GPIO9`), tap **RST**, and release **BOOT** if the board isn't automatically entering download mode on the first flash.

---

## First-Time Usage
1. Power the board via USB-C. With no saved WiFi, it starts an open SoftAP **`DisplayTester-XXXX`**.
2. Connect from your phone or laptop and open **`http://192.168.4.1`** (or configure your home WiFi under **3. WiFi Settings**; afterward open **`http://display-tester.local`**).
3. Pick a **Module Preset** (or expand **Advanced Panel & Bus Overrides**) and click **Initialize Display**.
4. Use the **Viewing-Angle Test Patterns**, **Rotation**, and **Backlight PWM** slider to inspect TN vs. IPS performance.

### Onboard Button & LED
- **Short press `BOOT` (`GPIO9`):** Cycle to the next test pattern.
- **Hold `BOOT` for 5 seconds:** Clear saved WiFi credentials and reboot into SoftAP mode.
- **LED (`GPIO8`):**
  - **1 Hz blink:** SoftAP mode
  - **Double pulse / 2 s:** Standby (Safe Swap Hi-Z)
  - **Single brief pulse / 2 s:** WiFi connected & display active
