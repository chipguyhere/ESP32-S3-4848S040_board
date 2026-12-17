# chipguy_ESP32-S3-4848S040_board

The **board** library for the **ESP32-4848S040**: a 4-inch square touch screen with an
ESP32-S3 inside, built to fit a wall switch box, sold under names like Sunton and
Guition. It looks after the parts of the board that every program needs to share — the
touch chip's wires, the screen's setup wires, and the **three relays** — and it knows
which pin is which, so your sketch doesn't have to.

Most people only call it for the relays. The display library uses it for everything
else. Install it, and come back here when you want to switch a relay, add a sensor, or
use the memory card.

| Library | What it does |
| --- | --- |
| [`chipguy_ESP32-S3-4848S040_display`](https://github.com/chipguyhere/ESP32-S3-4848S040_display) | the screen, touch and LVGL — **start here** |
| `chipguy_ESP32-S3-4848S040_board` (this one) | the relays, the shared I²C bus, the board's pin names |

---

## Installation

Download this library from GitHub (**Code ▸ Download ZIP**), unzip it, and move the
folder into your Arduino **libraries** folder (`Documents/Arduino/libraries`). Restart
the Arduino IDE. It needs nothing else.

---

## What it gives you

```cpp
#include <ESP32S3_4848S040_Board.h>   // makes the global `board` for you

void setup() {
    board.relayBegin();       // take over the relay pins
    board.relay(1, true);     // switch relay 1 on
}
```

| Call | What it does |
| --- | --- |
| `board.relay(n, on)` | switch relay 1, 2 or 3 on or off |
| `board.relayState(n)` | what relay `n` was last set to |
| `board.relaysOff()` | all three off |
| `board.Wire` | the shared I²C bus — for your own sensors |
| `board.SD_CS_PIN`, `board.RELAY1_PIN`, … | the board's pin numbers, by name |

Open **File ▸ Examples ▸ chipguy_ESP32-S3-4848S040_board ▸ BoardCheck** to see the
touch chip answer and hear each relay click.

### The relays

The board has three relays (some are sold with one). A relay is a switch your program
can flip, for a light or a fan. **They stay switched if your program crashes and
restarts**: only unplugging the power, or pressing the reset button, turns them all
off. That's on purpose, so a light doesn't flicker when the program restarts.

> **Mains voltage is dangerous.** The relays' ratings aren't published. Check the
> markings on the relays on your board before you wire anything that plugs into the
> wall. See [the errata](README-limitations-errata.md).

The details — which pin is which relay, and how the "stay switched" trick works — are in
[README-board.md](README-board.md#the-relays-relay-build).

> **The case breaks easily when you open it.** Its two halves snap together on thin
> plastic tabs. [The errata](README-limitations-errata.md) shows a way to open it
> with a credit card.

### The shared I²C bus

The touch chip talks over the board's **I²C bus** (two wires that many small chips
share). `board.Wire` works like Arduino's `Wire`, but only lets one conversation happen
at a time, so the touch screen and your own code can't get their messages mixed up. The
bus doesn't come out on a connector, though, so adding a sensor takes a little work:
[README-board.md](README-board.md#an-ic-sensor) shows the two ways.

### Memory card

There's a microSD slot. The library doesn't include a card driver. Two of the card's
wires are shared with the screen's setup wires, so **start the card after the
screen**. See [README-sdcard.md](README-sdcard.md).

### What else is on the board

- **No spare pins.** Every one of the ESP32's pins is already used. Adding a part means
  borrowing pins from the card slot or a relay —
  [README-board.md](README-board.md#common-hookups) shows how.
- **One USB-C port** for power, uploading and the serial monitor. Set **USB CDC On
  Boot** to **Disabled**.
- **No speaker and no battery** on the boards sold with relays, even though the
  vendor's drawings show both. See [README-sound.md](README-sound.md) and
  [README-power.md](README-power.md).

---

## Where to go next

- [README-board.md](README-board.md) — developers: the relays, the connectors, which
  pins can be borrowed, and how to add a sensor, button, UART or SPI part.
- [README-sdcard.md](README-sdcard.md) — developers: the card slot's wiring and how to
  mount it alongside the screen.
- [README-power.md](README-power.md) — developers: how the board is powered, the
  battery parts on the drawing, and sleep.
- [README-sound.md](README-sound.md) — developers: the speaker amplifier the other
  build of this board has.
- [README-limitations-errata.md](README-limitations-errata.md) — anyone choosing a
  board: what it can't do, in one page.
- [README-engineering.md](README-engineering.md) — engineers: the reasoning behind the
  numbers, the relay hold, the touch address, the power path.
- [schematic-description.md](schematic-description.md) — engineers and LLMs without
  the drawing: the vendor's schematic, part by part and pin by pin.

---

## License

MIT — see [LICENSE](LICENSE). `chipguy_ThreadsafeWire` is copied unchanged from the
`chipguy_Board` library.
