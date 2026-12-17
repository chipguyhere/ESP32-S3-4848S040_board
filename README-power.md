# Power — ESP32-4848S040

For developers deciding how to power the board and what it can and can't switch off.
From the vendor's schematic
([schematic-description.md §1.2–1.5](schematic-description.md#1-bill-of-materials-by-function))
unless marked measured.

The schematic draws a whole power-bank circuit — a lithium-battery connector, a
charge/boost chip and its button — and the vendor's product photo labels a "Lithium
battery" socket on the side. **The units sold with relays come without a battery and
with no room in the case for one.** Whether the power-bank chip itself is fitted on
those units: **yes** — the IP5306 and the battery socket are both there (owner,
2026-11-20, from memory; **TODO (bench):** read the marking to confirm). It matters,
because on this schematic every rail is fed *through* it.

## Power characteristics at a glance

### Power sources

**USB?** **Yes, the whole board runs.** The one USB-C port (the CH340C's) feeds the
5 V rail through a Schottky diode (D1, 1N5819).

**Other inputs?** **Yes: header P1, pin 1 (VIN), 5 V.** It reaches the 5 V rail
through Q1, a P-channel MOSFET (AO3401) placed for reverse-polarity protection, with a
6 V TVS (D3) across the rail (inferred). Once Q1 conducts, it conducts both ways, so
with USB plugged in, P1's VIN carries the USB 5 V back out; a supply on P1 that sits
below that is pushed backwards. Use one source at a time. **TODO (bench):** confirm.
The spec sheet gives **5 V, about 260 mA**.

**Battery?** **No, not as sold.** The schematic has a 2-pin JST 1.25 mm battery
socket (P6) and an IP5306-style power-bank chip (U1, inferred from its pinout: VIN,
LED1–3, KEY, BAT, SW, VOUT) that charges a single lithium cell and boosts it back to
5 V. On the relay build there's no battery and no space for one.

**Can software tell which source is powering it?** **No.** No source, and nothing from
U1, reaches a GPIO.

### Power management chip

**PMIC?** **Partly: U1, a power-bank SoC with no connection to the ESP32** (no I²C, no
status line). Inferred from the IP5306 pinout it matches: it charges the cell from
5 V, boosts the cell to 5 V when external power is absent, protects the cell from
over-discharge on its own, and lights up to four LEDs (LED1–3; not placed on this
board as far as the sheet shows). **TODO (bench):** read the chip's marking.

**Every rail comes from U1's output**, the net `VOUT-BAT`: the 3.3 V buck, the
backlight's boost converter and the speaker amplifier all hang off it, not off the
5 V rail directly. So the board is always powered *through* U1. IP5306-class parts
pass the input through while external power is present, and switch to the boost
converter when it goes away (inferred). On battery, these chips **switch their output
off by themselves when the load stays light** (about 50 mA for half a minute, on an
IP5306) — which a sleeping ESP32 will be. Moot on the units sold, which have no cell.

**Battery measurement?** **No.** Nothing measures the cell: no ADC divider, no gauge.
Charging can't be seen or controlled from software either.

### Shutting down, sleeping, waking

**Can the board turn itself off?** **No.** The only way to stop it drawing is to remove
power (or, on battery with U1 fitted, U1's own light-load shutdown, which software
can't command — see above).

**Deep sleep?** **Yes**, as an ESP32-S3. GPIO38 floats in deep sleep and R14 pulls the
backlight converter's enable low, so the backlight goes off by itself; the panel, the
3.3 V buck, the CH340C and the touch controller stay powered. The relays keep their
state (the pins are held through deep sleep, see
[README-board.md](README-board.md#the-relays-relay-build)). Send `display.sleep()` first
to put the panel controller to sleep too. **TODO (bench):** current in deep sleep.

**What can wake it?** A timer. **Not the touch screen**: the GT911's interrupt reaches no
GPIO. **Not the BOOT button in practice**: GPIO0 is wake-capable (RTC GPIO), but
holding BOOT through the wake reset starts the bootloader. GPIO41/42 (card slot,
pulled up) could carry an external wake button; neither is an RTC GPIO, so only
`gpio` light-sleep wake applies to them, not deep sleep.

### Buttons

**Power button?** **Partly: SW1, the IP5306's KEY**, behind the small slot beside the
USB-C port — the only button reachable with the case closed (owner, 2026-11-20). It
talks only to U1: on an IP5306 a short press turns the boost output on and two presses
turn it off, on battery only; with external power present the output stays on, and
pressing it does nothing visible (bench, 2026-11-20: no reset, no GPIO change).
Software can't see it.

**BOOT as a user button?** **No.** It's on the PCB inside the case, and GPIO0 is the
panel's red bit 0 while the display runs, so it can't be read then. See
[README-board.md](README-board.md#buttons).

**Reset button?** **Yes**, on EN, inside the case; not readable by software.

### Peripheral power switches

**What can software switch?** Only the **backlight** (GPIO38, PWM-dimmable). The
panel, the touch controller, the card and the CH340C have no switches, and neither
the panel nor the touch controller has a reset line software can reach (one RC resets
both at power-on). The relays' coils are switched, of course, by the relays' own pins.

### Power consumption

| State | Current at 5 V | How measured |
| --- | --- | --- |
| Running, backlight 100 % | about 260 mA (vendor spec) | **TODO (bench)** |
| Running, backlight off | **TODO (bench)** | — |
| Each relay energized | **TODO (bench)** (adds its coil current) | — |
| Deep sleep, panel asleep | **TODO (bench)** | — |

### Recommendations

- **Always on, on USB or P1:** nothing to configure. Dim the backlight
  (`display.setBacklight(percent)`) for less heat and current.
- **On a 5 V pack:** use USB or P1, not both.
- **Sleep:** deep sleep on a timer, after `display.sleep()`. Expect the floor to be set
  by the parts that can't be switched off. Don't count on sleeping on battery: if U1 is
  fitted it may cut the power for being too light a load.
