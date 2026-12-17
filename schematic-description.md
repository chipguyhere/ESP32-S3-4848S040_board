# ESP32-4848S040 — the schematic, as understood

**Source.** Two schematic sheets, `schematic-pg1.png` (1801×1170 px) and
`schematic-pg2.png` (1805×1166 px), from the vendor's download package
"4.0inch_ESP32-4848S040" (Shenzhen Jingcai Intelligent Co., 深圳市晶彩智能有限公司,
"JCZN"; the same pair also ships as `5-IO pin distribution/1.png` and `2.png`). The
drawing style is Altium's, but only the PNG exports are in the package. The title
blocks name the product `ESP32-4848S040` and leave the date (`=CurrentDate`), revision,
file name and page number blank. Sheet 1 holds POWER, 3.3V, USB to TTL, LED Driver and
SD_Car; sheet 2 holds ESP32, LCM, Lithium battery charging, Capacitive touch and Audio.
Also used: the package's IO table (`4.0 inches IO pin distribution.xlsx`), its
"Operating instructions.txt", the spec sheet `ESP32-4848S040 Specifications-EN.pdf`
(SKUs `ESP32-4848S040C_I_Y_1` / `_Y_3`, one or three relays), and the Arduino demo
(`1_2_4.0_LvglWidgets`). No board revision is printed anywhere in the package.

**How it was read.** **Read off images by eye**, from the PNGs enlarged 2× (2026-11-20).
There is no netlist. Connectivity was followed along drawn wires and net labels; the
small print of resistor and capacitor values is often absent (many passives carry only
a reference designator), and where a value is given it is quoted as printed. Places
where judgement was needed are flagged in line. The GPIO assignment (§2) agrees with
the IO table, the vendor demo and the earlier chipguy library that ran on this board,
except where §2 says otherwise.

**Labels.** **TODO (schematic)** — the sheet doesn't settle it; **TODO (bench)** — only
a test settles it; **inferred** — concluded from a part number or value. Facts from
elsewhere are tagged "(IO table)", "(demo)", "(spec)", "(bench, date)". Pin references
are `Ref.pin`; net names are in code font as printed.

This file is the one place that tries to be complete rather than useful. The board
library's [README-board.md](README-board.md), [README-power.md](README-power.md),
[README-sound.md](README-sound.md) and [README-sdcard.md](README-sdcard.md) draw on it,
and [README-engineering.md](README-engineering.md) interprets it.

---

## 1. Bill of materials, by function

### 1.1 Processor and memory (sheet 2, "ESP32")

| Ref | Part | Role |
| --- | --- | --- |
| (module) | ESP32-S3-WROOM-1U-N16R8 (as printed; the spec says WROOM-1) | MCU, 16 MB flash, 8 MB octal PSRAM |
| R1, C1 | 10 kΩ, 0.1 µF 25 V | EN RC (pull-up to 3.3 V, cap to GND) |
| C2 | 0.1 µF 25 V | 3V3 decoupling |
| RST | SW_3X4 tact switch | EN to GND |
| BOOT | SW_3X4 tact switch | GPIO0 to GND |
| R2 | 10 kΩ | GPIO0 pull-up |

The module symbol says "1U" (external-antenna version); the spec text and the product
photos show the PCB-antenna WROOM-1. **TODO (bench):** look. Module pins 28–30
(GPIO35–37) are marked no-connect: they belong to the octal PSRAM.

### 1.2 Power input (sheet 1, "POWER")

| Ref | Part | Role |
| --- | --- | --- |
| P1 | HC-1.25-4PWT (1.25 mm, 4-pin) | 1 `VIN`, 2 `TXD0`, 3 `RXD0`, 4 GND |
| Q1 | AO3401 P-MOSFET | `VIN` (drain, pin 3) → `5V` (source, pin 2); gate (pin 1) to GND: reverse-polarity protection (inferred) |
| D3 | SMBJ6.0CA | bidirectional TVS, `5V` to GND |
| R6, R7 | 0 Ω | `TXD0`/`RXD0` ↔ `U0TXD`/`U0RXD` |
| R31 | 47 kΩ | `RXD0` to GND (read as such; purpose unclear — a pull-down on the receive line, **TODO (schematic)**) |

### 1.3 USB-C and USB-serial (sheet 1, "USB to TTL")

| Ref | Part | Role |
| --- | --- | --- |
| USB1 | USB Type-C receptacle | `VBUS`, `USB-DP`/`USB-DN`, CC1/CC2 |
| R32, R33 | 4.7 kΩ | CC1, CC2 to GND (device role) |
| D1 | 1N5819W Schottky | `VBUS` → `5V` |
| U2 | CH340C | USB-serial; TXD/RXD to `U0RXD`/`U0TXD`; V3 to 3.3 V |
| C8, C9 | 0.1 µF 25 V | U2 VCC and V3 decoupling |
| T1, T2, R8, R9 | NPN pair, 10 kΩ bases | auto-reset: DTR/RTS → `IO0` and `RST` (EN) |

The ESP32-S3's own USB pins (GPIO19/20) don't reach the connector.

### 1.4 Battery charger / power bank (sheet 2, "Lithium battery charging")

| Ref | Part | Role |
| --- | --- | --- |
| U1 | 8-pin + EP power-bank SoC: 1 VIN, 2–4 LED1–3, 5 KEY, 6 BAT, 7 SW, 8 VOUT, 9 EP GND. IP5306 pinout (inferred; no part number printed) | charges one Li-ion cell from `5V`; boosts it to `VOUT-BAT` |
| L2 | inductor | U1.SW → `BAT+` |
| P6 | JST 1.25 mm 2-pin | 2 `BAT+`, 1 `BAT-` (GND) |
| SW1 | 4-pin tact switch, R29 | U1.KEY to GND (the power-bank button) |
| R28, C29, C30 | — | `5V` input filter (R28/C29 RC to GND, C30 bulk) |
| R30, C31, C32 | — | `BAT+` snubber/filter to U1.BAT and GND |

U1.LED1–3 are drawn with no load. `VOUT-BAT` is the board's main supply (§3).
On the relay build U1 (an IP5306, by the owner's recollection) and P6 are fitted,
though the units ship without a cell and the case has no room for one (owner,
2026-11-20). SW1 is fitted, behind a slot in the case beside the USB-C port.
**TODO (bench):** read U1's marking.

### 1.5 Regulators (sheet 1, "3.3V", "LED Driver")

| Ref | Part | Role |
| --- | --- | --- |
| U3 | 6-pin synchronous buck (BS, GND, FB, EN, IN, SW); no part number | `VOUT-BAT` → `3.3V` |
| L3, C17 (1 µF 25 V) | — | U3 inductor and bootstrap cap |
| R18, R19, C23, C24 | — | U3 feedback divider / feed-forward (values not printed) |
| R20 | 10 kΩ | `VOUT-BAT` → `VEN` (U3 enable, always on) |
| D6 | 3-terminal diode pair, drawn between `FS` (L3 output) and `VOUT-BAT` | purpose unclear — **TODO (schematic)** |
| C10, C15 | 10 µF 16 V | `VOUT-BAT` bulk |
| C16, C11, C12 | 10 µF, 10 µF, 0.1 µF | `3.3V` output caps |
| S1–S4 | test points | `VOUT-BAT`, GND, `3.3V`, GND |
| U5 | 6-pin boost LED driver (VIN, SW, EN, GND, FB, OV); no part number | backlight: `VOUT-BAT` → `LEDA`, current sense on `LEDK` |
| L1, D2, C13, C14, C18 (10 µF), C19 | — | U5 boost inductor, diode, output and input caps |
| R11, C20 | — | U5 compensation (SW node to GND via R11/C20, as drawn) |
| R12 | — | `LEDK` current-sense to GND (sets LED current; value not printed) |
| R13 | — | `IO38 BL_CTR` → U5.EN |
| R10 | NC | an alternative EN source, not fitted |
| R14 | — | U5.EN to GND (backlight off by default) |

### 1.6 Panel (sheet 2, "LCM")

| Ref | Part | Role |
| --- | --- | --- |
| LCD1 | 4.0" TFT, 42-pin FPC | ST7701S (spec), 480×480 RGB, with the touch panel's lines on the same FPC |
| R16, C22 (1 µF 25 V) | 10 kΩ / 1 µF | `LCD_RST` power-on RC — the panel's and the touch controller's reset |
| C21 | 0.1 µF 25 V | 3.3 V decoupling |

LCD1 pinout: 1 `LEDA` (VLED+), 2–3 `LEDK` (VLED−), 4 GND, 5 VCC 3.3 V, 6 RST
(`LCD_RST`), 7–8 NC, 9 SDA (GPIO47), 10 SCK (GPIO48), 11 LCD-CS (GPIO39), 12 PCLK
(GPIO21), 13 DE (GPIO18), 14 VS (GPIO17), 15 HS (GPIO16), 16 NC, 17–21 DB1–5 (GPIO4,
5, 6, 7, 15), 22–27 DB6–11 (GPIO8, 20, 3, 46, 9, 10), 28 NC, 29–33 DB13–17 (GPIO11,
12, 13, 14, 0), 34 GND, 35 TP-INT (`TP_INT`), 36 TP-SDA (GPIO19), 37 TP-SCL (GPIO45),
38 TP-RST (`LCD_RST`), 39 VCC 3.3 V, 40–42 GND.

### 1.7 Touch (sheet 2, "Capacitive touch")

| Ref | Part | Role |
| --- | --- | --- |
| FPC1 | 6-pin 1.0 mm FPC (+2 GND tabs) | 1 GND, 2 SDA (GPIO19), 3 SCL (GPIO45), 4 REST (`LCD_RST`), 5 INT (`TP_INT`), 6 VDD 3.3 V |
| R3, R4 | 4.7 kΩ | `TP_SCL`, `TP_SDA` pull-ups to 3.3 V |

GT911 controller (demo; product ID "911" read back, bench 2026-11-20). `TP_INT` reaches
no GPIO; next to FPC1.5 it is drawn running into a GND symbol, so it may be grounded
— **TODO (schematic)**. Its reset is `LCD_RST` (§1.6).

### 1.8 TF / microSD (sheet 1, "SD_Car")

| Ref | Part | Role |
| --- | --- | --- |
| TF1 | push-push microSD socket (自弹式TF卡座) | 1 DAT2, 2 CD/DAT3 (`TF_CS`, GPIO42), 3 CMD (`MCU_MOSI`, GPIO47), 4 VDD 3.3 V, 5 CLK (`TF_CLK`, GPIO48), 6 VSS, 7 DAT0 (`MCU_MISO`, GPIO41), 8 DAT1, 9 CD (no-connect), 10 GND |
| RN1 | 4 × 10 kΩ array | pull-ups to 3.3 V on DAT0, CMD, DAT3, DAT1 |
| R15 | 10 kΩ | DAT2 pull-up to 3.3 V |

CLK has no pull-up. The IO table calls GPIO41 `TF(D1)`; the sheet wires it to DAT0.

### 1.9 Audio, and the relay option (sheet 2, "Audio")

| Ref | Part | Role |
| --- | --- | --- |
| U4 | NS4168 (datasheet in the package) | I²S mono class-D amplifier; 1 CTRL (`SD_MD`), 2 LRCLK, 3 BCLK, 4 DATA, 5 VON, 6 VDD (`VOUT-BAT`), 7 GND, 8 VOP, 9 EP GND |
| R24 | 1 MΩ | `VOUT-BAT` → `SD_MD` (CTRL) |
| L4, L5, C27, C28 | — | output filter to P7 |
| P7 | JST 1.25 mm 2-pin | speaker |
| C25, C26 | — | U4 supply decoupling |
| R21 / R25 | 0 Ω | GPIO40 → `DIN` / `relay1` |
| R22 / R26 | 0 Ω | GPIO2 → `LRCLK` / `relay2` |
| R23 / R27 | 0 Ω | GPIO1 → `BCLK` / `relay3` |

Only one of each pair is fitted: R25–R27 on the relay build, R21–R23 on the audio
build ("Operating instructions.txt"). The relay build examined (bench, 2026-11-20)
drove three relays from GPIO40/2/1.

### 1.10 Headers (sheet 2, "ESP32")

| Ref | Pins |
| --- | --- |
| H1 (2×4) | 1 GND, 2 GND, 3 `relay1`, 4 `U0RXD`, 5 `relay2`, 6 `U0TXD`, 7 `relay3`, 8 `5V` |
| P2 (6-pin + 2 GND tabs) | 1 `U0RXD`, 2 `U0TXD`, 3 `IO9`, 4 `RST`, 5 GND, 6 3.3 V |

H1 carries the relays to the relay board stacked behind (not on these sheets). P2
looks like a factory programming header (inferred); its `IO9` is also panel DB10.

---

## 2. The complete GPIO assignment

| GPIO | Net | Use | Notes |
| --- | --- | --- | --- |
| 0 | `IO0` | panel DB17 (R4) | BOOT button, R2 pull-up; **strapping** |
| 1 | `IO1` | relay 3 / I²S BCLK | R27 / R23 |
| 2 | `IO2` | relay 2 / I²S LRCLK | R26 / R22 |
| 3 | `IO3` | panel DB8 (G2) | **strapping** (JTAG source) |
| 4 | `IO4` | panel DB1 (B0) | |
| 5 | `IO5` | panel DB2 (B1) | |
| 6 | `IO6` | panel DB3 (B2) | |
| 7 | `IO7` | panel DB4 (B3) | |
| 8 | `IO8` | panel DB6 (G0) | |
| 9 | `IO9` | panel DB10 (G4) | also P2 pin 3 |
| 10 | `IO10` | panel DB11 (G5) | |
| 11 | `IO11` | panel DB13 (R0) | |
| 12 | `IO12` | panel DB14 (R1) | |
| 13 | `IO13` | panel DB15 (R2) | |
| 14 | `IO14` | panel DB16 (R3) | |
| 15 | `IO15` | panel DB5 (B4) | |
| 16 | `IO16` | panel HSYNC | |
| 17 | `IO17` | panel VSYNC | |
| 18 | `IO18` | panel DE | |
| 19 | `TP_SDA` | I²C SDA (GT911) | native USB D− (unused as USB); R4 pull-up |
| 20 | `IO20` | panel DB7 (G1) | native USB D+ (unused as USB) |
| 21 | `IO21` | panel PCLK | |
| 35, 36, 37 | — | octal PSRAM | no-connect on the module symbol |
| 38 | `BL_CTR` | backlight enable / PWM | R13 to U5.EN, R14 pull-down |
| 39 | `LCD-CS` | panel SPI CS | |
| 40 | `IO40` | relay 1 / I²S DIN | R25 / R21 |
| 41 | `MCU_MISO` | microSD DAT0 | RN1 pull-up |
| 42 | `TF_CS` | microSD DAT3/CS | RN1 pull-up |
| 43 | `U0TXD` | UART0 TX → CH340C, P1, P2, H1 | |
| 44 | `U0RXD` | UART0 RX ← CH340C, P1, P2, H1 | |
| 45 | `TP_SCL` | I²C SCL (GT911) | **strapping** (VDD_SPI); R3 pulls it up |
| 46 | `IO46` | panel DB9 (G3) | **strapping** (boot mode / ROM log) |
| 47 | `MCU_MOSI` | microSD CMD **and** panel SPI SDA | RN1 pull-up |
| 48 | `TF_CLK` | microSD CLK **and** panel SPI SCK | |

**No GPIO is free.** Strapping pins (from the ESP32-S3 datasheet): GPIO0 (boot mode;
pulled up, so normal boot), GPIO3 (JTAG source; floating by default), GPIO45 (VDD_SPI
voltage: high selects 1.8 V unless eFuse overrides it — here R3 pulls it high, and
the module has `VDD_SPI_FORCE` = 1, `VDD_SPI_TIEH` = 1 burned, fixing VDD_SPI at 3.3 V
regardless of the strap; bench, 2026-11-20, `espefuse summary`), GPIO46 (with GPIO0, boot mode; must not be high during download
mode). RTC-capable GPIOs (0–21) are all panel, I²C or relay pins; GPIO41/42 are not RTC
GPIOs. ADC1 is GPIO1–10, ADC2 GPIO11–20: GPIO1 and 2 (relays) are the only ADC
channels not tied to the panel or I²C.

## 3. Power rails

| Rail | Source | Switchable? | Feeds |
| --- | --- | --- | --- |
| `VBUS` | USB-C | no | D1 → `5V`; U2 (CH340C) VBUS sense |
| `VIN` | P1.1 | no | Q1 → `5V` |
| `5V` | `VBUS` via D1, `VIN` via Q1 | no | U1 VIN; H1.8 (relay board) |
| `BAT+` | P6 (cell) | no | U1 BAT via L2 |
| `VOUT-BAT` | U1 VOUT | only by U1 itself | U3 (3.3 V), U5 (backlight), U4 (amplifier) |
| `3.3V` | U3 buck | no | ESP32, CH340C, panel VCC, touch, card, pull-ups |
| `LEDA` | U5 boost | yes — GPIO38 → U5.EN | panel backlight LEDs |

## 4. What the sheet does not say

- **The relay board.** H1 carries logic-level drive lines; the board behind it (coil
  drivers, contacts, ratings, isolation) isn't drawn. **TODO (schematic).**
- **Which battery parts are fitted** on the relay build: U1, P6 and SW1 are (owner,
  2026-11-20); SW1 is reached through a slot in the case beside the USB-C port, while
  the RST and BOOT switches are inside the case.
- **The chip, as read on the unit examined** (bench, 2026-11-20, `esptool chip-id` /
  `flash-id` / `espefuse summary`): ESP32-S3 (QFN56) revision v0.2, 8 MB embedded
  PSRAM (`PSRAM_VENDOR` AP, 3.3 V), 16 MB flash with JEDEC manufacturer 0x68 and
  device 0x4018 (`FLASH_VENDOR` eFuse not set), 40 MHz crystal. Consistent with
  the N16R8 module. Whether it is the -1U (external antenna, as the symbol says) or
  the -1 (PCB antenna, as the spec says) is **TODO (bench):** look at the module.
- **Part numbers** of U1, U3, U5 and the transistors; most passive values. Only the
  marking on the parts will tell. **TODO (bench).**
- **`TP_INT`**: grounded, floating or pulled. On the unit examined (bench, 2026-11-20)
  the I²C bus acknowledged at **both 0x5D and 0x14**, and the GT911 product ID read
  back from 0x5D. **TODO (bench):** read the ID at 0x14, to tell whether a second
  device is on the bus.
- **The panel's datasheet** (ST7701S timing limits) is not in the package beyond the
  controller's own; the RGB porches come from the vendor demo (h 8/50/10, v 8/20/10,
  12 MHz).
