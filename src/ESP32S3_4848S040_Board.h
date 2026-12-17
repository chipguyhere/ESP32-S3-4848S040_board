#pragma once

// Board support for the ESP32-4848S040: the Shenzhen Jingcai (Sunton /
// Guition, "JCZN") 4-inch 480x480 86-box wall panel.  ESP32-S3-WROOM-1 N16R8
// (16 MB flash, 8 MB octal PSRAM), ST7701S RGB panel, GT911 capacitive touch,
// microSD, CH340C USB-serial, and -- by build option -- either three relays
// (on a daughter board under header H1) or an NS4168 I2S amplifier.  Pin
// facts are from the vendor's two-sheet schematic and IO table; see
// schematic-description.md.
//
// There is no I/O expander: everything is a plain GPIO.  What this library
// owns:
//   - the shared I2C bus (GPIO19 SDA / GPIO45 SCL): the GT911, nothing else
//     on the board;
//   - the ST7701S's 3-wire (9-bit) configuration SPI: CS GPIO39, SCK GPIO48,
//     SDA GPIO47, bit-banged by lcdSpiWrite().  SCK and SDA are ALSO the
//     microSD slot's CLK and CMD/MOSI -- see lcdSpiWrite();
//   - the relays on GPIO40 / GPIO2 / GPIO1 (relay build), held through warm
//     resets;
//   - the pin map, so sketches don't hard-code it.
//
// The backlight (GPIO38) belongs to the display library, which dims it with
// LEDC PWM.  The panel's reset and the GT911's reset are one RC on the board
// (R16/C22), not a GPIO, and the GT911's INT reaches no GPIO.
//
// GPIO19/20 are the ESP32-S3's native USB D-/D+; here they carry touch SDA
// and a panel data line, so native USB (USB CDC, USB-OTG) is unavailable.
// The USB-C port goes to the CH340C, which is UART0 (GPIO43/44): with
// Tools > USB CDC On Boot: Disabled, that is `Serial`.
//
// Copyright (c) 2024-2026 chipguyhere
// MIT License

#include <Arduino.h>
#include <Wire.h>

// The shared-bus wrapper, vendored from chipguy_Board so this library depends on
// nothing but Wire.  Copy it forward when chipguy_Board's copy changes; do not
// fork it.
#include "chipguy_ThreadsafeWire.h"


class ESP32S3_4848S040_Board {
public:
    // The panel's native resolution.
    static constexpr uint16_t PANEL_WIDTH  = 480;
    static constexpr uint16_t PANEL_HEIGHT = 480;

    // Shared I2C bus (GT911 only).  GPIO19 is also native USB D-.
    static constexpr int      SDA_PIN = 19;
    static constexpr int      SCL_PIN = 45;     // a strapping pin (VDD_SPI voltage); R3 pulls it up
    static constexpr uint32_t I2C_HZ  = 400000;
    static constexpr uint8_t  TOUCH_ADDR     = 0x5D;
    static constexpr uint8_t  TOUCH_ADDR_ALT = 0x14;

    // ST7701S 3-wire configuration SPI.  SCK/SDA are shared with the microSD
    // slot (CLK, CMD/MOSI).
    static constexpr int LCD_CS_PIN  = 39;
    static constexpr int LCD_SCK_PIN = 48;
    static constexpr int LCD_SDA_PIN = 47;

    // Backlight: the LED boost converter's EN pin, through R13; R14 pulls it
    // down, so the backlight is off until something drives GPIO38 high.
    // Owned by the display library (LEDC PWM).
    static constexpr int BACKLIGHT_PIN = 38;

    // microSD (SPI mode; DAT1/DAT2 are pulled up but reach no GPIO; no
    // card-detect).
    static constexpr int SD_CS_PIN   = 42;      // DAT3 / CS
    static constexpr int SD_MOSI_PIN = 47;      // CMD     -- shared with LCD_SDA
    static constexpr int SD_SCK_PIN  = 48;      // CLK     -- shared with LCD_SCK
    static constexpr int SD_MISO_PIN = 41;      // DAT0

    // Relays (relay build: R25/R26/R27 fitted).  HIGH energizes.  The same
    // three GPIOs are the amplifier's I2S lines in the audio build.
    static constexpr int RELAY1_PIN = 40;
    static constexpr int RELAY2_PIN = 2;
    static constexpr int RELAY3_PIN = 1;
    static constexpr uint8_t RELAY_COUNT = 3;

    // NS4168 I2S amplifier (audio build: R21/R22/R23 fitted instead).  Not
    // fitted on the units sold with relays.
    static constexpr int I2S_DOUT_PIN  = 40;
    static constexpr int I2S_LRCLK_PIN = 2;
    static constexpr int I2S_BCLK_PIN  = 1;

    // UART0 to the CH340C (and headers P1, P2, H1).
    static constexpr int UART0_TX_PIN = 43;
    static constexpr int UART0_RX_PIN = 44;

    // BOOT button (also panel data line R4: pressing it while the panel
    // runs only disturbs the picture's red LSB).
    static constexpr int BOOT_PIN = 0;

    // Unused by the board: GPIO35/36/37 are the octal PSRAM's and must not be
    // touched.  Every other GPIO is wired to something above or to the panel.

    ESP32S3_4848S040_Board();

    // Bring up the shared I2C bus and put the board in a known state: LCD CS
    // high, SPI clock/data low.  Does NOT touch the relays (relayBegin() does,
    // so that a warm reset can't glitch them).  Idempotent: the display and
    // touch drivers both call it.  Returns false if the I2C bus fails.
    bool begin(uint32_t i2cHz = I2C_HZ);
    bool begun() const { return _begun; }

    const char* modelName() const { return "ESP32-4848S040"; }
    uint16_t panelWidth() const  { return PANEL_WIDTH; }
    uint16_t panelHeight() const { return PANEL_HEIGHT; }

    // The shared, mutex-protected I2C bus.  Every transaction locks itself;
    // a Guard is needed only to make SEVERAL transactions atomic as a group.
    ThreadsafeWire Wire;

    // Prints every address that acknowledges, one line, to `out`.  Returns
    // the count.
    int scanI2C(Print& out = Serial);

    // ── Panel control (used by the display library) ────────────────────────
    // The panel's reset is an RC (R16/C22): no software reset line.  Kept so
    // code written for other chipguy boards compiles.  The display driver
    // sends SWRESET instead.
    void lcdReset() {}
    // Send one ST7701S command with parameters over the bit-banged 3-wire
    // (9-bit) SPI: D/C bit 0 for the command, 1 for each parameter, sampled
    // on SCK's rising edge.  Always returns true.
    //
    // GPIO47/48 are shared with the microSD slot.  This call takes them back
    // as plain GPIO outputs, so an SD driver started earlier loses its pins
    // until its own begin() runs again.  The display calls it only during
    // display.begin(), sleep() and wake() -- start the card after
    // lv_setup.begin(), and restart it after sleep()/wake().
    bool lcdSpiWrite(uint8_t cmd, const uint8_t* data = nullptr, size_t len = 0);

    // ── Touch ──────────────────────────────────────────────────────────────
    // The GT911 has no reset line or INT under software control (both on
    // the panel's RC reset / unrouted), so it latched its I2C address at
    // power-on from its own floating INT.  This finds it: returns 0x5D or
    // 0x14, or 0 if neither answers.
    uint8_t touchReset();
    uint8_t touchAddress() const { return _touchAddr; }

    // ── Relays (relay build) ───────────────────────────────────────────────
    // Take over the relay pins.  A power-on starts all relays OFF.  After a
    // warm reset (watchdog, panic, esp_restart()) the last commanded states
    // are restored without a glitch: each pin is held by the GPIO hold latch,
    // which only a power-on clears, and the states are kept in RTC memory.
    // Called automatically by the first relay() call.
    void relayBegin();
    // relay is 1..3.  true energizes it.  Out-of-range numbers are ignored.
    void relay(uint8_t relay, bool on);
    bool relayState(uint8_t relay) const;   // last commanded state
    void relaysOff();

    // ── Sound (the chipguy audio API, the same on every board) ─────────────
    // The NS4168's CTRL pin is tied to the 5 V rail through R24 (1 MOhm): it
    // is powered and enabled whenever the board is.  No switch, so these are
    // no-ops; audioPower() returns false meaning "no switch, always on".  On
    // the relay build the amplifier isn't fitted at all.
    bool audioPower(bool on) { (void)on; return false; }
    void ampEnable(bool on) { (void)on; }

private:
    static int _relayPin(uint8_t relay);
    bool _begun = false;
    bool _relaysBegun = false;
    uint8_t _touchAddr = 0;
};

// The one board object every library in the family shares.
inline ESP32S3_4848S040_Board board;
