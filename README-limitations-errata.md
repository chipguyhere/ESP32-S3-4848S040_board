# Limitations and errata — ESP32-4848S040

What this board can't do, does wrong, or can be damaged by — one minute's reading
before you commit to it. Each item links to the file with the detail.

## Hazards

1. **The relays may switch mains — the board's own wiring is not the limit.** The
   relay board behind the main board isn't on the vendor's schematic, so its contact
   ratings and isolation are unknown. Don't assume it's safe for mains loads until
   you've checked the relay markings and creepage on your unit.
   **TODO (schematic):** the relay board.
   [README-board.md](README-board.md#the-relays-relay-build)

2. **Opening the case can break its locking tabs.** The two halves snap together on
   fragile plastic tabs, and prying at the wrong place or in the wrong direction snaps
   them off. What has worked: look straight at the bottom edge of the board, push a
   credit card into the seam between the two holes to spread it, then use the card as a
   lever to lift the front half (the screen side) toward your face.

3. **Pressing BOOT while the display runs shorts a driven pin.** GPIO0 is the panel's
   red bit 0 as well as the BOOT button, which connects it straight to ground. BOOT is
   inside the case, so this only matters with it open; a brief press is survivable.
   The slot button beside the USB-C port is the power-bank chip's key, not BOOT.
   [README-board.md](README-board.md#buttons)

4. **Header P1's VIN is back-fed from USB** (inferred from the schematic). Its
   reverse-protection MOSFET conducts both ways once on, so with USB plugged in a
   lower-voltage supply on P1 is pushed backwards. Power from one source at a time.
   **TODO (bench):** confirm. [README-power.md](README-power.md#power-sources)

## Builds

5. **Relays or sound, not both.** GPIO1, 2 and 40 drive either the relay board or the
   speaker amplifier, chosen by which 0 Ω resistors are fitted. The units sold with
   relays have no amplifier, no speaker and no room for one; changing build means
   moving three resistors. [README-sound.md](README-sound.md#signal-chain)

6. **No battery, despite the schematic.** The schematic and the vendor's photo show a
   lithium-battery socket and a power-bank chip; the units sold with relays have no
   battery and no room for one. Nothing on the board can read a battery, and if the
   power-bank chip is fitted, it may switch the board off by itself when a battery-run
   board sleeps. [README-power.md](README-power.md#power-management-chip)

## Pins and ports

7. **No free GPIO, and no I²C header.** Every pin is taken by the panel, PSRAM, card,
   relays, touch, backlight or serial port. Extra hardware borrows the card slot's
   GPIO41/42 (through a microSD breakout) or a relay line; an I²C sensor needs either
   those two pins or soldering to the touch bus.
   [README-board.md](README-board.md#the-short-version-no-free-gpio-a-few-you-can-borrow)

8. **No native USB.** The ESP32-S3's USB pins (GPIO19/20) are touch I²C and a panel
   data line. The only USB is the CH340C serial bridge: no USB CDC, HID or OTG, and
   **USB CDC On Boot** must stay disabled for `Serial` to reach the USB-C port.
   [README-board.md](README-board.md#the-usb-c-port)

9. **The card shares two wires with the panel's setup channel.** Start the card after
   `lv_setup.begin()`, and restart it after `display.sleep()` / `wake()`; otherwise
   every card access fails, silently.
   [README-sdcard.md](README-sdcard.md#bus-sharing--read-this)

## Display and touch

10. **No software reset for the panel or the touch controller.** Both share one
   power-on RC. The display driver sends a software reset to the panel instead; the
   touch controller can't be reset at all short of a power cycle, and it keeps the
   I²C address it chose at power-on (both 0x5D and 0x14 answered on the unit
   examined). [README-board.md](README-board.md#the-touch-controller)

11. **Touch can't wake the board, and is polled.** The touch controller's interrupt
    reaches no GPIO. [README-power.md](README-power.md#shutting-down-sleeping-waking)

12. **No tearing signal.** The panel is a RAM-less RGB panel streamed continuously from
    PSRAM; there is no TE line and no readback. The display driver double- and
    triple-buffers and flips at the frame boundary, so this costs memory, not tearing.
    [display library README-engineering.md](https://github.com/chipguyhere/ESP32-S3-4848S040_display/blob/main/README-engineering.md)

13. **A software restart with the display running is sometimes followed by a second,
    watchdog reset** during boot (2 of 8 `esp_restart()` calls on the bench). The
    board then boots normally. Cause unknown; harmless as observed. **TODO (bench):**
    reproduce and explain.
    [display README-engineering.md](https://github.com/chipguyhere/ESP32-S3-4848S040_display/blob/main/README-engineering.md#bench-results-on-this-board-2026-11-20)

14. **Nothing can wake it but a timer.** BOOT is the only button on a wake-capable pin,
    and it's a panel data line that also starts the bootloader if held through reset.
    [README-power.md](README-power.md#shutting-down-sleeping-waking)
