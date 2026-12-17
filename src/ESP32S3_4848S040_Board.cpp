// ESP32S3_4848S040_Board - shared I2C bus, panel SPI, relays and pin map for
// the ESP32-4848S040.  See the header.
//
// Copyright (c) 2024-2026 chipguyhere
// MIT License

#include "ESP32S3_4848S040_Board.h"
#include "esp_attr.h"
#include "driver/gpio.h"

ESP32S3_4848S040_Board::ESP32S3_4848S040_Board()
    : Wire(::Wire, SDA_PIN, SCL_PIN, "I2C") {}

bool ESP32S3_4848S040_Board::begin(uint32_t i2cHz) {
    if (_begun) return true;

    // Panel SPI idle: CS high (deselected), clock and data low.
    pinMode(LCD_CS_PIN, OUTPUT);
    digitalWrite(LCD_CS_PIN, HIGH);
    pinMode(LCD_SCK_PIN, OUTPUT);
    digitalWrite(LCD_SCK_PIN, LOW);
    pinMode(LCD_SDA_PIN, OUTPUT);
    digitalWrite(LCD_SDA_PIN, LOW);

    if (!Wire.begin(SDA_PIN, SCL_PIN, i2cHz)) {
        Serial.println("ESP32S3_4848S040_Board: I2C bus failed to start");
        return false;
    }
    _begun = true;
    return true;
}

int ESP32S3_4848S040_Board::scanI2C(Print& out) {
    begin();
    int n = 0;
    out.print("I2C:");
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (Wire.probe(a)) {
            out.printf(" 0x%02X", a);
            if (a == TOUCH_ADDR || a == TOUCH_ADDR_ALT) out.print("(GT911)");
            n++;
        }
    }
    if (!n) out.print(" nothing answers");
    out.println();
    return n;
}

// ── Panel ─────────────────────────────────────────────────────────────────

bool ESP32S3_4848S040_Board::lcdSpiWrite(uint8_t cmd, const uint8_t* data, size_t len) {
    // Retake the pins: an SD driver may have routed 47/48 to an SPI or SDMMC
    // peripheral since begin().  pinMode() puts them back on plain GPIO.
    pinMode(LCD_SCK_PIN, OUTPUT);
    pinMode(LCD_SDA_PIN, OUTPUT);
    pinMode(LCD_CS_PIN, OUTPUT);
    digitalWrite(LCD_SCK_PIN, LOW);
    digitalWrite(LCD_CS_PIN, LOW);
    for (size_t w = 0; w <= len; w++) {
        uint16_t word = (w == 0) ? cmd : (0x100 | data[w - 1]);
        for (int bit = 8; bit >= 0; bit--) {      // D/C bit first, then MSB first
            digitalWrite(LCD_SDA_PIN, (word >> bit) & 1);
            digitalWrite(LCD_SCK_PIN, HIGH);      // ST7701S samples on the rising edge
            digitalWrite(LCD_SCK_PIN, LOW);
        }
    }
    digitalWrite(LCD_CS_PIN, HIGH);
    digitalWrite(LCD_SDA_PIN, LOW);
    return true;
}

// ── Touch ─────────────────────────────────────────────────────────────────

uint8_t ESP32S3_4848S040_Board::touchReset() {
    begin();
    _touchAddr = Wire.probe(TOUCH_ADDR) ? TOUCH_ADDR
               : Wire.probe(TOUCH_ADDR_ALT) ? TOUCH_ADDR_ALT : 0;
    return _touchAddr;
}

// ── Relays ────────────────────────────────────────────────────────────────
//
// Relay state survives a warm reset through two mechanisms:
//
// 1. GPIO pad hold (gpio_hold_en).  The latch lives in the always-on domain
//    and is cleared only by a power-on reset or gpio_hold_dis() -- not by a
//    watchdog or software reset -- so a held pad keeps driving its level
//    straight through the reset and the boot window before relayBegin().
//    A held pad ignores register writes, so a change releases the latch,
//    writes, and re-latches.
//
// 2. RTC slow memory (RTC_NOINIT), guarded by a magic value: garbage after a
//    power-on (start all OFF), intact after a warm reset (restore).  It lets
//    relayBegin() drive each pin to the held level before releasing the old
//    latch, so the hand-over has no edge.
//
// GPIO1, 2 and 40 are not strapping pins (0, 3, 45, 46), so a relay held on
// across a reset cannot change the boot mode.
static RTC_NOINIT_ATTR uint32_t s_relayMagic;
static RTC_NOINIT_ATTR uint32_t s_relayMask;      // bit (relay-1) = energized
static const uint32_t RELAY_MAGIC = 0x52454C59;   // 'RELY'

int ESP32S3_4848S040_Board::_relayPin(uint8_t relay) {
    switch (relay) {
        case 1: return RELAY1_PIN;
        case 2: return RELAY2_PIN;
        case 3: return RELAY3_PIN;
        default: return -1;
    }
}

void ESP32S3_4848S040_Board::relayBegin() {
    if (_relaysBegun) return;
    _relaysBegun = true;
    if (s_relayMagic != RELAY_MAGIC) {
        s_relayMagic = RELAY_MAGIC;
        s_relayMask = 0;
    }
    // Keep the digital pads latched through deep sleep too.
    gpio_deep_sleep_hold_en();
    for (uint8_t r = 1; r <= RELAY_COUNT; r++) {
        int pin = _relayPin(r);
        bool on = (s_relayMask >> (r - 1)) & 1;
        pinMode(pin, OUTPUT);
        digitalWrite(pin, on ? HIGH : LOW);
        gpio_hold_dis((gpio_num_t)pin);
        gpio_hold_en((gpio_num_t)pin);
    }
}

void ESP32S3_4848S040_Board::relay(uint8_t relay, bool on) {
    int pin = _relayPin(relay);
    if (pin < 0) return;
    relayBegin();
    gpio_hold_dis((gpio_num_t)pin);
    digitalWrite(pin, on ? HIGH : LOW);
    gpio_hold_en((gpio_num_t)pin);
    if (on) s_relayMask |=  (1u << (relay - 1));
    else    s_relayMask &= ~(1u << (relay - 1));
}

bool ESP32S3_4848S040_Board::relayState(uint8_t relay) const {
    if (_relayPin(relay) < 0 || s_relayMagic != RELAY_MAGIC) return false;
    return (s_relayMask >> (relay - 1)) & 1;
}

void ESP32S3_4848S040_Board::relaysOff() {
    for (uint8_t r = 1; r <= RELAY_COUNT; r++) relay(r, false);
}
