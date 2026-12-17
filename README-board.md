# What's on the board — ESP32-4848S040

For developers wiring something to the board: the relays, the headers, which pins our
libraries already use, and how to get an I²C sensor, a button, an extra output, a
UART or an SPI device onto a board that has **no GPIO left over**. Pin facts come from
the vendor's two-sheet schematic, its IO table and its demo code; the full narration
is in [schematic-description.md](schematic-description.md).

The board is an **ESP32-S3-WROOM-1 N16R8** (16 MB flash, 8 MB octal PSRAM) behind a
4-inch 480×480 RGB panel, in an 86 mm square case that fits a European / Chinese
"86-box" wall back-box. It has a GT911 touch controller, a microSD slot, a CH340C
USB-serial chip and, depending on the build, **either three relays or a speaker
amplifier** — they share the same three GPIOs.

From the vendor's spec sheet: the module measures 86.5 × 86.5 × 37.8 mm and weighs
about 200 g; the panel's active area is 71.8 × 70.2 mm, viewing angle over 60°;
operating temperature −20 to 70 °C (storage −30 to 80 °C); 5 V, about 260 mA. It is
sold as `ESP32-4848S040C_I_Y_3` (three relays) and `ESP32-4848S040C_I_Y_1` (one).

## The short version: no free GPIO, a few you can borrow

The 16-bit RGB panel takes 20 GPIOs (its configuration SPI two more, shared with the
card), the octal PSRAM takes 3, and the rest go to the card slot, the relays (or the
amplifier), the touch controller, the backlight and the serial port. Nothing is left
unassigned, and **the I²C bus is not brought out to any header**. What you can borrow:

| Borrow | Pins | You lose | Where they come out |
| --- | --- | --- | --- |
| The card slot's CS and data-out | GPIO42, GPIO41 | the microSD card | only on the slot's contacts — use a microSD breakout ("SD sniffer") card |
| A relay's drive line | GPIO40, GPIO2, GPIO1 | that relay (it switches with your signal) | H1, to the relay board |
| The console UART | GPIO43, GPIO44 | the serial monitor while you use it | P1, H1, P2 |

GPIO41 and GPIO42 are the easy pair: the board already pulls both up to 3.3 V with
10 kΩ (RN1), and nothing else on the board drives them. With no card in the slot they
are ordinary GPIOs. GPIO47 and GPIO48, the card's other two lines, are also the
panel's configuration wires; they are free after `lv_setup.begin()` but the display
takes them back in `display.sleep()` / `wake()`
([README-sdcard.md](README-sdcard.md#bus-sharing--read-this)).

## The relays (relay build)

Three relays sit on a small board stacked behind the main one, connected through the
8-pin header **H1**. The main board only supplies a logic-level drive line per relay
plus 5 V and ground; the relay board's driver transistors, coils and contacts are not
on the vendor's schematic. **TODO (schematic):** the relay board — contact ratings,
driver, whether it is isolated.

| Relay | GPIO | Fitted resistor | H1 pin |
| --- | --- | --- | --- |
| 1 | GPIO40 | R25 | 3 |
| 2 | GPIO2 | R26 | 5 |
| 3 | GPIO1 | R27 | 7 |

**HIGH energizes** (measured 2026-11-20: relays clicked on and off from
`board.relay()` on a relay-build unit). The vendor sells a one-relay SKU too
(`…_Y_1`); which GPIO its single relay uses is **TODO (bench)** — probably relay 1.

```cpp
#include <ESP32S3_4848S040_Board.h>

void setup() {
    board.relayBegin();          // restores held states after a warm reset; all off after power-on
    board.relay(1, true);        // energize relay 1
    board.relay(1, false);
    bool on = board.relayState(2);
    board.relaysOff();
}
```

**They hold through a warm reset.** A watchdog reset, a panic or `esp_restart()` does
not drop an energized relay: each pin is latched by the ESP32's GPIO hold, and the
commanded states are kept in RTC memory so `relayBegin()` picks up where it left off
(checked 2026-11-20: relays 1 and 3 set, `esp_restart()`, both reported ON after the
reboot), and the contacts stay closed straight through the reset — no drop-out click
(owner, 2026-11-20, all three relays on through BoardCheck's restart). A power-on, or
the RST button (it pulls EN, a full chip reset), starts with all relays off.

Don't drive GPIO1, 2 or 40 yourself with `pinMode()` on the relay build: the hold
latch ignores writes, and the relay board responds to whatever you put there.

## Headers

| Header | Pins | What it's for |
| --- | --- | --- |
| **P1** (HC-1.25-4P, 1.25 mm) | 1 VIN (5 V in) · 2 TXD0 (GPIO43) · 3 RXD0 (GPIO44) · 4 GND | power and console in one plug |
| **H1** (2×4) | 1 GND · 2 GND · 3 relay 1 · 4 RXD0 · 5 relay 2 · 6 TXD0 · 7 relay 3 · 8 5 V | the relay board |
| **P2** (6-pin) | 1 RXD0 · 2 TXD0 · 3 GPIO9 · 4 RST (EN) · 5 GND · 6 3.3 V | factory programming (inferred) |
| **P6** (JST 1.25 mm, 2-pin) | BAT+ / BAT− | battery — see [README-power.md](README-power.md) |
| **P7** (JST 1.25 mm, 2-pin) | speaker | audio build only |

- **P1** feeds 5 V in through a reverse-protection transistor (Q1, with a 6 V TVS
  across the rail) and carries UART0 straight through 0 Ω links. See
  [README-power.md](README-power.md#power-sources) before powering from it.
- **P2's GPIO9 is a panel data line** (green bit 4). Don't use it.
- **No header carries 3.3 V and a free GPIO together**, and none carries I²C.

## Common hookups

### An I²C sensor

There's no I²C header. Two ways:

- **A second bus on the card slot's spare pins** (no card): `Wire1.begin(41, 42);`
  through a microSD breakout. Both pins already have 10 kΩ pull-ups to 3.3 V, which
  is enough at 100 kHz over short wires.
- **Join the touch controller's bus** — SDA **GPIO19**, SCL **GPIO45**, 4.7 kΩ
  pull-ups already fitted — by soldering to R4 / R3 or the touch FPC. Use
  `board.Wire`, the shared, thread-safe bus, not `Wire`. Addresses taken: **0x5D and
  0x14** (both answered on the unit examined; see
  [README-engineering.md](README-engineering.md#the-touch-controllers-address)).

### A button

**GPIO41 or GPIO42** to GND (pull-up already fitted): `pinMode(41, INPUT);` and read
LOW as pressed. The board has no button a sketch can use from outside the case — see
[Buttons](#buttons).

### An extra output (LED, relay driver)

**GPIO41 or GPIO42**, `pinMode(42, OUTPUT)`, 3.3 V, about 20 mA comfortably. On the
relay build, an unused relay *is* an extra output.

### A second UART

`Serial1.begin(115200, SERIAL_8N1, 41, 42);` — RX on GPIO41, TX on GPIO42, through a
microSD breakout. UART0 (P1 / H1) is the console and the CH340C's; you can use it for
a device only if you give up the serial monitor, and the CH340C's TX stays connected
to RX.

### An SPI device

Share the card's bus: SCK **48**, MOSI **47**, MISO **41**, and give the device
**GPIO42** as CS — which means no card at the same time, because 42 is the card's CS.
Our libraries use no SPI host, so `FSPI` and `HSPI` are both free. Start it after
`lv_setup.begin()`, for the same reason as the card
([README-sdcard.md](README-sdcard.md#bus-sharing--read-this)).

## The touch controller

A GT911 on I²C (SDA 19, SCL 45, 400 kHz). Its reset is tied to the panel's reset — an
RC that fires only at power-on — and its interrupt line reaches no GPIO, so touch is
polled and can't wake the board. The display library drives it; nothing to do here.

## The card slot

microSD in SPI (or 1-bit SDMMC) mode on GPIO41/42/47/48, two of them shared with the
panel's configuration wires. Details in [README-sdcard.md](README-sdcard.md).

## Buttons

The only button you can reach with the case closed is **SW1, the IP5306's KEY**,
behind the small slot beside the USB-C port. **BOOT and RST are on the PCB inside the
case** and can only be pressed with it open (owner, 2026-11-20). The CH340C's
auto-reset makes neither necessary for uploading.

- **SW1** (side slot) — the power-bank chip's KEY. It talks only to the IP5306, not
  the ESP32, and does nothing while USB or P1 power is present (checked: no reset, no
  GPIO change). See [README-power.md](README-power.md#buttons).
- **BOOT** (inside; GPIO0, 10 kΩ pull-up, LOW when pressed). It is **also the panel's
  red bit 0 (R4)** while the display runs: the RGB peripheral drives GPIO0 as an
  output, so the button can't be read then, and pressing it shorts that output to
  ground for as long as it's held. Before the display starts it reads normally —
  BoardCheck prints "BOOT pressed". Held through reset, it enters the bootloader.
- **RST** (inside) on EN — a full reset, which also drops the relays; not readable.

## The USB-C port

USB goes to the **CH340C** USB-serial bridge (UART0, GPIO43/44), with the usual
two-transistor auto-reset, so uploads need no button presses. The ESP32-S3's own USB
pins (GPIO19/20) are used for touch and the panel, so there's no native USB: no USB
CDC, HID or OTG. Set **Tools ▸ USB CDC On Boot: Disabled**, and `Serial` is the
USB-C port. The default 921600 upload speed worked on the unit examined.

## Pins our libraries use

| GPIO | Use | Library |
| --- | --- | --- |
| 0, 3–18, 20, 21, 46 | RGB panel: data, HSYNC, VSYNC, DE, PCLK | display |
| 38 | backlight (PWM) | display |
| 39, 47, 48 | panel configuration SPI (CS, SDA, SCK) — at begin/sleep/wake only | board (for display) |
| 19, 45 | I²C: GT911 touch | board |
| 1, 2, 40 | relays 3, 2, 1 (or I²S) | board |
| 41, 42, 47, 48 | microSD (MISO, CS, MOSI, SCK) | — (yours) |
| 43, 44 | UART0 / console | Arduino core |
| 35, 36, 37 | octal PSRAM | ESP-IDF — never touch |

The full assignment with net names is in
[schematic-description.md §2](schematic-description.md#2-the-complete-gpio-assignment).
