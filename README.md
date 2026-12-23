# CYB3RPUNK StP

12 cyberpunk patterns for the Razmasynth Telewizor FR-4, a black-and-white video synth module for eurorack.

By SPIKE the Percussionist ([@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist)). Telewizor hardware and original firmware by [Razmasynth](#credits).

![The title screen](images/title.png)

**[How to install](#how-to-install)**

**[Read the manual (PDF)](CYB3RPUNK_StP_manual.pdf)**: every pattern, and what CV, TRIG and FX do in it.

## The patterns

All twelve patterns by [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist).

![All the patterns](images/patterns.png)

| | Pattern | What it does |
|---|---|---|
| 0 | **Cyberspace** | The grid rushes towards you from the horizon. Above it an octahedron turns inside a dashed ring of ICE. |
| 1 | **Optic** | An android's eye: a tick ring, two turning arcs and an aperture with six blades. The small trace at the bottom left is the CV itself. |
| 2 | **Terminal** | Lines of hex type themselves in, two columns of eight digits. The address at the top left counts up 0010 with each line. |
| 3 | **Network** | A map of 11 nodes with packets hopping along the links. Nodes are taken over one by one, and the links between them go solid. When all are taken, a new network appears: a star, three clusters or a mesh. Top left: nodes taken, in hex (B = 11). |
| 4 | **Circuit board** | A chip with 12 traces running out to their pads and pulses racing along them. The chip shows the CV in hex, 0000 to FFFF. |
| 5 | **Radar scope** | A beam sweeps round the range rings. Contacts light up as it passes, then fade. Top left: how many contacts, in hex. |
| 6 | **Orbit globe** | A turning wireframe globe with two satellites. |
| 7 | **Tunnel** | Frames rush out from a centre that drifts, so the tunnel bends. |
| 8 | **ICE breaker** | A data core behind four walls of ICE. A probe drills in, the wall crumbles, then shatters. When the core falls, the screen flashes and the ICE rebuilds. |
| 9 | **Signal intercept** | A radio spy's waterfall: the live spectrum along the top and its history falling down the screen. Stations come and go. |
| 10 | **Origin 源** | The kanji for source or origin, as a neon outline in a broken ring over sliding stripes. It is drawn in by a clock hand, and again about once a minute. |
| 11 | **Kodokushi 孤独死** | A lonely death: dying alone, unnoticed. The three characters come one at a time and crumble into dust that settles at the bottom. The small word on the right shows which one you are on. |

## Files

| | |
|---|---|
| `CYB3RPUNK_StP.hex` | compiled and ready to upload |
| `SPIKE_Telewizor_Cyberpunk/` | the full sketch, as it runs on my module |
| `CYB3RPUNK_StP_manual.pdf` | the manual |
| `OFL_Noto_fonts.txt` | the licence of the Noto fonts the kanji were made from |

## How to install

For the **Telewizor FR-4 Edition**. Not tested on the newer Telewizor 26'. You need a USB cable that fits the Arduino Nano on the module and carries data (some only charge).

> **First: rack power off. Then take the module out, and unplug the ribbon cable and every patch cable.** Never connect USB while the module has rack power. A patched cable can also make the upload fail.

### 1. Get ready

1. On this page, click **Code**, then **Download ZIP**, and unzip it.
2. Install the [Arduino IDE](https://www.arduino.cc/en/software) and open it.
3. In **Tools > Board > Boards Manager**, install **Arduino AVR Boards**.
4. In **Tools > Manage Libraries**, install **TVout** (1.0.2).
5. In your `Documents/Arduino/libraries` folder, open `TVout` and copy the `TVoutfonts` folder that's inside it up into `libraries`, next to `TVout`.

### 2. Connect the module

1. Plug the module into your computer by USB.
2. Choose **Tools > Board > Arduino AVR Boards > Arduino Nano**.
3. Choose **Tools > Processor > ATmega328P (Old Bootloader)**.
4. Choose the module in **Tools > Port**. Not sure which it is? It's the one that disappears when you unplug the cable.

### 3. Save the firmware that's on it now

Installing replaces the module's firmware, so make a copy first. This step uses `avrdude`, which comes with Arduino AVR Boards. It's in:

- **Mac:** `~/Library/Arduino15/packages/arduino/tools/avrdude/`
- **Windows:** `%LOCALAPPDATA%\Arduino15\packages\arduino\tools\avrdude\`

In there, open the version folder, then `bin`. Run it in a terminal, with your own port in place of `PORT`:

```
avrdude -c arduino -b 57600 -p atmega328p -P PORT -U flash:r:my_backup.hex:i
```

### 4. Install

1. In the Arduino IDE, open `SPIKE_Telewizor_Cyberpunk/SPIKE_Telewizor_Cyberpunk.ino`.
2. Click **Upload** (the arrow) and wait for it to say it's done.

Or skip the sketch and send the ready-made file with `avrdude`:

```
avrdude -c arduino -b 57600 -p atmega328p -P PORT -D -U flash:w:CYB3RPUNK_StP.hex:i
```

### 5. Put it back

Unplug USB **first**. Then reconnect the ribbon cable, the same way round as before, and turn the rack on. **MENU** steps through the patterns, and the module remembers the last one.

### If it doesn't work

- **"not in sync" or it can't connect:** check that every patch cable is out, then try the other bootloader: **ATmega328P** in the IDE, or `-b 115200` with `avrdude`.
- **No port shows up:** try another USB cable. Some Nano copies also need a CH340 driver.
- **"fontALL.h: No such file":** the `TVoutfonts` folder isn't in place (step 1.5).
- **The picture stays inverted, or MENU acts up:** your buttons are wired the other way. Change `#define FR4_BUTTONS 1` to `0` in the sketch and upload it again. The `.hex` is the `1` version.

## Building from the command line

```
arduino-cli compile -b arduino:avr:nano SPIKE_Telewizor_Cyberpunk
```

29904 / 30720 bytes of flash, 339 bytes of RAM globals.

## Credits

- **Telewizor** hardware and original firmware: Razmasynth, (c) Benoit Bender & Kévin Tkac 2016/2026
- **CV reading**: from TVout-Oscilloscope v1.1, (c) Juerg Wullschleger 2011, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), modified; its fast analog reading is based on code by Anatoly Kuzmenko
- **TVout** library: (c) 2010 Myles Metzer, MIT-style licence (not included here)
- **Kanji**: made from the Noto fonts, SIL Open Font License 1.1 (`OFL_Noto_fonts.txt`)

## Licence

Shared with Razmasynth's permission under [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/): use it, change it and share it, as long as you give credit and say what you changed. Credit line:

> Telewizor by Razmasynth (Benoit Bender & Kévin Tkac), patterns by SPIKE the Percussionist

Other people's work keeps its own licence:

- the parts from **TVout-Oscilloscope** by Juerg Wullschleger are under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)
- the **kanji** come from the Noto fonts, under the SIL Open Font License 1.1 (`OFL_Noto_fonts.txt`)
