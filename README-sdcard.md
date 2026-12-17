# TF / microSD card slot — ESP32-4848S040

For developers mounting the card with the driver of their choice. The board libraries
don't drive the slot and include no filesystem; this file gives the wiring, and the one
rule that keeps the card and the panel apart.

## Pinout

| Slot pin | Schematic net | GPIO | SPI role | SDMMC role | Pull-up |
| --- | --- | --- | --- | --- | --- |
| CLK | `TF_CLK` | **GPIO48** | SCK | CLK | none |
| CMD | `MCU_MOSI` | **GPIO47** | MOSI | CMD | 10 kΩ (RN1) |
| DAT0 | `MCU_MISO` | **GPIO41** | MISO | D0 | 10 kΩ (RN1) |
| CD/DAT3 | `TF_CS` | **GPIO42** | CS | D3 (unused in 1-bit) | 10 kΩ (RN1) |
| DAT1 | — | — | — | not wired to the ESP32 | 10 kΩ (RN1) |
| DAT2 | — | — | — | not wired to the ESP32 | 10 kΩ (R15) |
| CD (switch) | — | — | — | not connected — no card-detect | — |

The pull-ups are on the board, so no software pull-ups are needed. The slot is a
push-push type. Source: the vendor's schematic
([schematic-description.md §1.8](schematic-description.md#18-tf--microsd-sheet-1-sd_car)),
which settles what its IO table left open: the table labels GPIO41 `TF(D1)`, but the
sheet wires it to **DAT0**, as SPI mode needs. Only four lines reach the ESP32, so
4-bit SDMMC isn't possible.

**TODO (bench):** mount a card in SPI and in 1-bit SDMMC mode on this board.

## Bus sharing — read this

**GPIO47 and GPIO48 are also the panel's configuration wires.** The ST7701S panel takes
its pixels over the 16-bit RGB bus, but its register setup goes in over a separate
3-wire SPI that the board library **bit-bangs** on **GPIO39 (CS), GPIO48 (SCK) and
GPIO47 (SDA)**. Those last two are the card's CLK and CMD.

It works because the panel only needs that link at three moments:

- `display.begin()` (inside `lv_setup.begin()`), to configure the panel;
- `display.sleep()` and `display.wake()`, to put it to sleep and back.

The rest of the time GPIO39 stays high, the panel ignores the shared lines, and the
card has them. Each of those three calls takes 47/48 back as plain GPIO outputs, so:

1. **Start the card after `lv_setup.begin()`.** Started earlier, the card driver loses
   its pins to the panel init, and every access fails afterwards — silently, no crash.
2. **After `display.sleep()` or `display.wake()`, start the card driver again**
   (`SD.end(); SD.begin(...)`), or don't call them while a card is in use.

GPIO41 and GPIO42 are not shared with anything.

## SPI hosts already in use

| Host | Arduino name (S3) | Used by | For |
| --- | --- | --- | --- |
| `SPI2_HOST` | `FSPI` | — | free |
| `SPI3_HOST` | `HSPI` | — | free |
| LCD_CAM | — | display library | RGB panel pixel stream |
| SPI0/SPI1 | — | ESP-IDF | flash and octal PSRAM — never touch |

Our libraries use **no SPI host**: the panel's setup is bit-banged and its pixels go
over LCD_CAM. The card's pins are not on either host's IOMUX set, so it goes through
the GPIO matrix, which caps SPI at about 40 MHz — more than a card in SPI mode uses.
SDMMC 1-bit also works through the matrix on the S3, with the same pins and the same
ordering rule.

## Strapping and loaded pins

None of 41, 42, 47, 48 is a strapping pin, so a card in the slot at reset doesn't
affect boot.

## Starting points

```cpp
// SPI on SPI2_HOST -- Arduino core.  AFTER lv_setup.begin().
#include <SPI.h>
#include <SD.h>
SPIClass sdSPI(FSPI);

void setup() {
    lv_setup.begin();                                   // the panel init uses 47/48 first
    sdSPI.begin(/*sck*/ 48, /*miso*/ 41, /*mosi*/ 47, /*cs*/ 42);
    bool ok = SD.begin(/*cs*/ 42, sdSPI);
}
```

```cpp
// SDMMC 1-bit -- Arduino core.  AFTER lv_setup.begin().
#include <SD_MMC.h>
SD_MMC.setPins(/*clk*/ 48, /*cmd*/ 47, /*d0*/ 41);
bool ok = SD_MMC.begin("/sdcard", /*mode1bit=*/ true);
```

The pin numbers are also in `ESP32S3_4848S040_Board` (`SD_CS_PIN`, `SD_MOSI_PIN`,
`SD_SCK_PIN`, `SD_MISO_PIN`). Neither snippet is a supported API of these libraries;
they're the calls that match the wiring.
