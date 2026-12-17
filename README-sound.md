# Sound — ESP32-4848S040

For developers who want a beep or a sample out of the board. **On the units sold with
relays there is no sound hardware**: the amplifier isn't fitted, its GPIOs drive the
relays, and the case has no room for a speaker. This file describes the **audio
build** the schematic also allows, from the schematic and the amplifier's datasheet
(in the vendor package) — nothing here has been tried on a board.

## Sound characteristics at a glance

### Signal chain

**Output device?** **A 2-pin speaker connector, P7** (JST 1.25 mm), audio build only.
The NS4168 is made for 4–8 Ω speakers (datasheet).

**What makes the signal?** **An NS4168** (U4): a mono class-D amplifier with an
I²S input — no separate DAC or codec, and no I²C control. Its pins:

| NS4168 | Net | GPIO | Fitted resistor (audio build) |
| --- | --- | --- | --- |
| DATA | DIN | GPIO40 | R21 (relay build: R25 → relay 1 instead) |
| LRCLK | LRCLK | GPIO2 | R22 (relay build: R26 → relay 2) |
| BCLK | BCLK | GPIO1 | R23 (relay build: R27 → relay 3) |
| CTRL | SD_MD | — | R24, 1 MΩ to the 5 V rail |

The vendor's note: "if audio is needed, move the 0 Ω resistors R25, R26 and R27 to
R21, R22 and R23". The two builds are exclusive: **sound or relays, not both.**

**Amplifier?** **Yes — the NS4168 is the amplifier**, on the 5 V rail (`VOUT-BAT`).
Its gain is fixed by the chip (datasheet), not by resistors. **Enable pin reachable?**
**No:** CTRL is tied to 5 V through 1 MΩ, so the amplifier is on whenever the board is,
and CTRL's level selects which I²S channel it plays (left, by the datasheet's
CTRL-voltage table, inferred — **TODO (bench)**).

**Mono or stereo?** **Mono.** Send the same data on both channels, or the one CTRL
selects.

**Input path?** **No** microphone or line-in.

### Getting samples out

**Driver:** the ESP32's I²S peripheral in standard (Philips) mode, 16-bit, BCLK 1,
LRCLK (WS) 2, DOUT 40, no MCLK — a starting point, not a supported API:

```cpp
#include <ESP_I2S.h>
I2SClass i2s;
i2s.setPins(/*bclk*/ 1, /*ws*/ 2, /*dout*/ 40);
i2s.begin(I2S_MODE_STD, 22050, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
```

**Conflicts:** on the audio build, none with our libraries. Never run I²S on the relay
build: those pins drive the relay board.

**Volume:** none in hardware; scale samples in software.

### Limits that keep it clean

**Amplitude, pops, idle noise:** **Unknown — TODO (bench)** on an audio-build board.
Because the amplifier can't be turned off, idle hiss is whatever it produces with no
clock; stopping I²S mid-sample may click. ESP8266Audio users: use an output class that
keeps I²S running between tracks.

### Recommendations

- On the relay build: none — there's no sound.
- The chipguy audio API: **`board.audioPower(on)`** is a no-op returning `false`
  ("no switch, always on"), and **`board.ampEnable(on)`** is a no-op — on both builds,
  so audio sketches compile unchanged.
