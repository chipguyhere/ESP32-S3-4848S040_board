/*******************************************************************************
 * ESP32-4848S040 BoardCheck
 *
 * Checks what the board library can see, and exercises the outputs a person
 * can hear or see, with a running commentary on Serial:
 *   - which I2C addresses answer (the GT911 touch controller should, at 0x5D
 *     or 0x14);
 *   - the GT911's product ID;
 *   - whether the relays survived a warm reset (type "r" to restart);
 *   - each relay clicking on and off in turn (relay build);
 *   - the BOOT button (GPIO0): readable here because the display isn't running
 *     -- with the display on, GPIO0 is a panel data line.
 * Then it repeats the scan every 5 seconds.  Type 1, 2 or 3 to toggle a
 * relay, 0 for all off, r to restart and watch the relays hold.
 *
 * There is no display code here: the panel stays dark.
 *
 * Arduino IDE board settings:
 *   - Board: ESP32S3 Dev Module
 *   - USB CDC On Boot: Disabled  (Serial is UART0: the CH340C behind USB-C)
 *   - Flash Size: 16MB (128Mb), PSRAM: OPI PSRAM
 *
 * Copyright (c) 2026 chipguyhere
 * MIT License
 ******************************************************************************/

#include <ESP32S3_4848S040_Board.h>

static void gt911Id() {
    uint8_t a = board.touchReset();
    if (!a) { Serial.println("GT911: no answer at 0x5D or 0x14"); return; }
    uint8_t id[4] = {0};
    {
        ThreadsafeWire::Guard g(board.Wire);
        board.Wire.beginTransmission(a);
        board.Wire.write(0x81);      // product ID register 0x8140, high byte first
        board.Wire.write(0x40);
        board.Wire.endTransmission();
        board.Wire.requestFrom(a, (size_t)4);
        for (int i = 0; i < 4 && board.Wire.available(); i++) id[i] = board.Wire.read();
    }
    Serial.printf("GT911 at 0x%02X: product ID \"%.4s\"\n", a, (const char*)id);
}

static void showRelays() {
    Serial.printf("Relays: 1=%s 2=%s 3=%s\n",
                  board.relayState(1) ? "ON" : "off",
                  board.relayState(2) ? "ON" : "off",
                  board.relayState(3) ? "ON" : "off");
}

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.printf("\n%s BoardCheck (reset reason %d)\n", board.modelName(), (int)esp_reset_reason());

    board.begin();
    board.relayBegin();   // restores the held states after a warm reset
    showRelays();
    board.scanI2C();
    gt911Id();

    // Click each relay on for half a second, then restore what was there.
    for (uint8_t r = 1; r <= ESP32S3_4848S040_Board::RELAY_COUNT; r++) {
        bool was = board.relayState(r);
        Serial.printf("Relay %u on...\n", r);
        board.relay(r, true);
        delay(500);
        board.relay(r, was);
        delay(300);
    }
    showRelays();
    Serial.println("Type 1/2/3 to toggle a relay, 0 for all off, r to restart.");
    pinMode(ESP32S3_4848S040_Board::BOOT_PIN, INPUT);   // R2 pulls it up
}

void loop() {
    static uint32_t last = 0;
    while (Serial.available()) {
        char c = Serial.read();
        if (c >= '1' && c <= '3') {
            uint8_t r = c - '0';
            board.relay(r, !board.relayState(r));
            showRelays();
        } else if (c == '0') {
            board.relaysOff();
            showRelays();
        } else if (c == 'r') {
            Serial.println("Restarting -- energized relays should stay energized.");
            Serial.flush();
            esp_restart();
        }
    }
    static bool bootWas = false;
    bool boot = digitalRead(ESP32S3_4848S040_Board::BOOT_PIN) == LOW;
    if (boot != bootWas) {
        bootWas = boot;
        Serial.println(boot ? "BOOT pressed" : "BOOT released");
        delay(20);   // debounce
    }
    if (millis() - last > 5000) {
        last = millis();
        board.scanI2C();
    }
}
