# Engineering notes — ESP32-4848S040 board

The reasoning behind the board library and the numbers its topic files quote. The
complete reading of the vendor's schematic is in
[schematic-description.md](schematic-description.md); this file keeps only the
interpretation. Sections follow the topic files.

## Board — README-board.md

### The panel's configuration SPI

The ST7701S takes 9-bit words: a D/C bit (0 command, 1 parameter) then eight data bits,
MSB first, sampled on SCK's rising edge, with CS framing a whole command and its
parameters. `lcdSpiWrite()` bit-bangs that with `digitalWrite()` — about 1 µs per edge
on the S3, so a 17-byte gamma command takes a few hundred µs, and the whole init table
(about 30 commands) well under 10 ms; the 260 ms `begin()` spends in it are the
controller's own SWRESET and SLPOUT delays. A hardware SPI host would gain nothing at
that size and would have to be torn down for the card afterwards.

The card shares SCK and SDA. `lcdSpiWrite()` calls `pinMode()` on 47/48 every time,
which disconnects them from whatever peripheral the GPIO matrix had them on — the
reason the card must be started after the display and restarted after sleep/wake.
Restoring the previous matrix routing after each write was considered and left out: the
IO_MUX function, input-enable and matrix-output registers would all need saving, and the
three callers are rare enough that "restart the card" is the simpler contract. While
the panel is being configured the card sees clock edges with CS (GPIO42) high, which an
SPI-mode card ignores; in SDMMC mode it sees command-line toggles with bad CRCs, which
the card also ignores (inferred).

### The relays' hold through a warm reset

The approach, carried over from the earlier `chipguy_4848S040_display` library: the
GPIO hold latch (`gpio_hold_en`) lives in the always-on power domain and survives every
reset except power-on and the chip reset EN causes, so an energized relay's pin keeps
driving straight through a watchdog or software reset and through the ROM bootloader's
window before `relayBegin()` runs. The commanded states live in `RTC_NOINIT` memory
behind a magic word, so after a warm reset `relayBegin()` sets each pin's output
register to the held level *before* releasing the latch — no edge on the hand-over —
and after a power-on (magic garbage) it starts all off. GPIO1, 2 and 40 are not
strapping pins, so a held level can't change the boot mode. `gpio_deep_sleep_hold_en()`
extends the latch through deep sleep for GPIO40, which is not an RTC GPIO.

Bench, 2026-11-20 (relay build): relays clicked from
`board.relay()`; with relays 1 and 3 set, `esp_restart()` (reset reason 3) came back
reporting both ON and the hold re-established. With all three relays on, the
contacts stayed closed through the restart, with no drop-out click (owner, by ear).
Not yet checked with a scope: whether a pin glitches for less than a relay's release
time.

### The touch controller's address

The GT911 picks its I²C address from the level of its INT pin when its reset rises:
low → 0x5D, high → 0x14. Here reset is the panel's power-on RC (R16/C22, a ~10 ms time
constant) and INT goes only to the FPC, where the sheet draws it running into ground —
so 0x5D was expected. On the unit examined **both 0x5D and 0x14 acknowledged**, and the
product-ID register read back "911" at 0x5D. Possibilities: a second device at 0x14 on
the panel's FPC, or a GT911 firmware that answers both. `touchReset()` therefore probes
0x5D first. **TODO (bench):** read 0x8140 at 0x14.

### BOOT and the panel's R4

GPIO0 is panel data bit R4 (DB17). Once the RGB peripheral starts it drives GPIO0 as an
output, and the BOOT switch shorts it to ground directly (R2 is only the pull-up). An
S3 output sinks the short at its drive-strength current limit (about 40 mA at the
default drive), within the absolute ratings for a brief press, so the result is a red
LSB stuck low, not damage (inferred).

### The strapping pin on the I²C bus

GPIO45 (SCL) selects VDD_SPI at reset: high → 1.8 V. R3 pulls it high, which on a
3.3 V-flash module would brown out the flash — except that the module has
`VDD_SPI_FORCE` = 1 and `VDD_SPI_TIEH` = 1 burned, which fix VDD_SPI at 3.3 V
regardless of the strap (bench, 2026-11-20, `espefuse summary`). Never re-burn those.

## Power — README-power.md

### Everything runs through the power-bank chip's output

On the sheet, `VOUT-BAT` (U1's VOUT) is the only source for U3 (3.3 V buck), U5
(backlight boost) and U4 (amplifier). `5V` reaches only U1's VIN and H1's 5 V pin. So
U1 is not an add-on charger but in series with the whole board. An IP5306 — whose pinout
U1 matches exactly (VIN, LED1–3, KEY, BAT, SW, VOUT, EP) — passes VIN through to VOUT
when VIN is present and runs its synchronous boost from the cell otherwise; on battery
it turns VOUT off after about 32 s below about 45 mA (IP5306 datasheet, not in the
package). That is what README-power means by "may switch the board off when it
sleeps". The relay units come without a cell, but U1 and the socket are fitted (owner,
2026-11-20).

### Q1 conducts both ways

Q1 (AO3401, P-channel) has its drain on `VIN`, source on `5V`, gate on ground: with a
correct supply on VIN its body diode conducts first, then V_GS ≈ −5 V turns the channel
fully on. Once on, the channel is bidirectional, so `5V` from USB appears on VIN. A
reversed supply on VIN leaves V_GS positive and the body diode reversed — protection
works. With USB present and a lower supply on VIN, current flows from USB into that
supply.

### The backlight

U5 is a 6-pin boost LED driver (VIN, SW, EN, GND, FB, OV) driving the panel's LED
string between `LEDA` and `LEDK`, with R12 as the current-sense resistor on FB. Its EN
is GPIO38 through R13, with R14 to ground, so the backlight is off whenever GPIO38
floats — at reset, in deep sleep — and PWM on EN dims it (the display library uses
1 kHz, 12-bit LEDC: U5 seems to need about 150 µs to start at each pulse, so much faster
PWM leaves it dark over most of the range). Values and part number aren't printed. **TODO (bench):** the
backlight's share of the ~260 mA.

## Sound — README-sound.md

The NS4168's CTRL pin both enables the amplifier and selects the channel: per its
datasheet, below about 0.4 V it is shut down; at mid-levels it plays one channel, near
VDD the other (exact thresholds in the datasheet in the vendor package). R24 (1 MΩ) to
`VOUT-BAT` with only the pin's internal pull-down to oppose it puts CTRL near VDD:
always on, one fixed channel (inferred). No GPIO reaches it, hence the no-op
`ampEnable()`.
