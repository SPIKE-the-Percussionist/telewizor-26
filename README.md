![Telewizor 26' REMIX](images/banner.png)

# Telewizor 26' REMIX

An alternate pattern library: 31 patterns for the Razmasynth Telewizor 26', a black-and-white video synth module for eurorack. It keeps some of my favorite patterns and adds new ones.

This is not the official Razmasynth firmware. It's an alternate set, shared with their permission.

By SPIKE the Percussionist ([@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist)). Telewizor hardware and original firmware by [Razmasynth](#credits).

**[How to install](#how-to-install)**

**[Read the manual (PDF)](Telewizor26_manual.pdf)**: every pattern, and what CV, TRIG and FX do in it.

## The patterns

![All the patterns](images/patterns.png)

| | Pattern | By | What it does |
|---|---|---|---|
| 0 | **Vector Horizon Room** | Razmasynth | A corridor of nested perspective frames rolling up the screen. |
| 1 | **Oscilloscope** | Razmasynth, reworked by [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | The signal at CV IN as one line across the full width, on a dot grid. Auto-fit stretches whatever comes in to fill the screen. |
| 2 | **Vector Horizon** | Razmasynth | A horizon line with a perspective shape that moves along it. |
| 3 | **Brett1** | Razmasynth | CV picks one of about 30 shapes: circles, squares, crosses, checkers, dashes, triangles and invert. Each is drawn on top of the last, so they pile up. |
| 4 | **Brett Drift** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Brett1's shapes as outlines, stamped in the middle. Each quarter of the screen moves out toward its corner, so the echoes open up like a tunnel. |
| 5 | **Brett Kaleido** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A small shape stamped at a bouncing point, mirrored into all four corners. Black specks slowly fade it. |
| 6 | **Brett Geo** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Brett1's idea with a new shape set: diamonds, target rings, starburst, big X, chevrons, double frame, hexagon and dot grid. |
| 7 | **Vipers Mark II** | Razmasynth | The Viper ship flying through light-speed streaks. |
| 8 | **Hyperspace** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Stars rush out from the centre like a jump to light speed, with a saucer hanging in the middle. |
| 9 | **Landing** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A lander comes down past rising stars, its retro flame flickering. |
| 10 | **Rule Automaton** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A one-row cellular automaton: each new bottom row grows from the row above, and the picture scrolls up. |
| 11 | **Warp** | Razmasynth | Lines flash from the centre to random points around dark rings. |
| 12 | **Ligne A** | Razmasynth | Horizontal lines flicker out from the centre at random lengths. |
| 13 | **Snake** | Razmasynth | A ball leaves a trail as the picture slides down, with sparks falling from the top. |
| 14 | **Point JP Quadrachromic** | Razmasynth | A row of checker blocks rising up the screen as stripes. |
| 15 | **Gros Pixels** | Razmasynth | Big 18×18 pixels light up one at a time on a grid and pile up. |
| 16 | **Derezzed** | Razmasynth | A Tron-style perspective grid running to the horizon. |
| 17 | **Point 3** | Razmasynth | Rows of dots (<em>point</em> is French for dot) at the top and bottom, and a line that scrolls up the screen. Hold CV still and it fills up solid white; move it and the white breaks into stripes. |
| 18 | **Canyon** | Razmasynth | Layered ridge lines scrolling sideways. |
| 19 | **Ligne B** | Razmasynth | Ligne A with the picture sliding down, so the lines leave trails. |
| 20 | **Circuit Trace** | Razmasynth, reworked by [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Replaces vecteurY, keeping its idea: a pen draws right-angle traces with a pad at each corner, like a circuit board. Old traces fade. |
| 21 | **10 Print** | Razmasynth | The C64 "10 PRINT" maze: a grid of random / and \ tiles. |
| 22 | **Matrix Rain** | Razmasynth | Falling columns of glyphs. |
| 23 | **Bounce** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A shape whose corners bounce off the edges, each at its own speed, with 5 echoes behind it. |
| 24 | **Game of Life** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Conway's Life on a 60×48 grid: patterns grow, blink, glide and die out. It reseeds itself when it stops. |
| 25 | **Raster Bars** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Four shaded bars swing up and down, overlapping as they pass. The glow is done with dot patterns. |
| 26 | **Flames** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A 1-bit fire flickering, drifting and dying out as it rises. It also reads as water reflections. |
| 27 | **Lightning** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A thick bolt cracks down from the top with thin forks, then burns out. |
| 28 | **Sand** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Grains pour from a spout and build dunes. When the pile reaches the top, the floor opens and it all slides away. |
| 29 | **Orbits** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | A small sun with 2 to 5 moons on tilted orbits, the inner ones faster. Each leaves a fading dotted trail. |
| 30 | **Swarm** | [@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist) | Sixteen specks chase an invisible leader looping round the screen, like a flock of starlings. |

## Files

| | |
|---|---|
| `Telewizor26.hex` | compiled and ready to upload |
| `SPIKE_Telewizor26/` | the full sketch, as it runs on my module |
| `Telewizor26_manual.pdf` | the manual |
| `CHANGES.txt` | what changed from the original firmware, and things learned on the way |
| `new_patterns/` | each new pattern's code on its own, for reading |
| `mock-ups/` | the browser mock-ups the patterns were picked from (download, then open any `.html`) |

## How to install

For the **Telewizor 26'**. You need a USB cable that fits the Arduino Nano on the module and carries data (some only charge).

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
3. Choose **Tools > Processor > ATmega328P**.
4. Choose the module in **Tools > Port**. Not sure which it is? It's the one that disappears when you unplug the cable.

### 3. Save the firmware that's on it now

Installing replaces the module's firmware, so make a copy first. This step uses `avrdude`, which comes with Arduino AVR Boards. It's in:

- **Mac:** `~/Library/Arduino15/packages/arduino/tools/avrdude/`
- **Windows:** `%LOCALAPPDATA%\Arduino15\packages\arduino\tools\avrdude\`

In there, open the version folder, then `bin`. Run it in a terminal, with your own port in place of `PORT`:

```
avrdude -c arduino -b 115200 -p atmega328p -P PORT -U flash:r:my_backup.hex:i
```

### 4. Install

1. In the Arduino IDE, open `SPIKE_Telewizor26/SPIKE_Telewizor26.ino`.
2. Click **Upload** (the arrow) and wait for it to say it's done.

Or skip the sketch and send the ready-made file with `avrdude`:

```
avrdude -c arduino -b 115200 -p atmega328p -P PORT -D -U flash:w:Telewizor26.hex:i
```

### 5. Put it back

Unplug USB **first**. Then reconnect the ribbon cable, the same way round as before, and turn the rack on. **MENU** steps through the patterns, and the module remembers the last one.

### If it doesn't work

- **"not in sync" or it can't connect:** check that every patch cable is out, then try the other bootloader: **ATmega328P (Old Bootloader)** in the IDE, or `-b 57600` with `avrdude`.
- **No port shows up:** try another USB cable. Some Nano copies also need a CH340 driver.
- **"fontALL.h: No such file":** the `TVoutfonts` folder isn't in place (step 1.5).

## Building from the command line

```
arduino-cli compile -b arduino:avr:nano SPIKE_Telewizor26
```

28792 / 30720 bytes of flash, 333 bytes of RAM globals.

## Credits

- **Telewizor** hardware and original firmware: Razmasynth, (c) Benoit Bender & Kévin Tkac 2016/2026
- **Oscilloscope and CV reading**: from TVout-Oscilloscope v1.1, (c) Juerg Wullschleger 2011, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), modified; its fast analog reading is based on code by Anatoly Kuzmenko
- **TVout** library: (c) 2010 Myles Metzer, MIT-style licence (not included here, apart from its header in `data/`)
- **10 Print**: after the Commodore 64 one-liner, see [10print.org](https://10print.org) and the credits in the sketch

## Licence

Shared with Razmasynth's permission under [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/): use it, change it and share it, as long as you give credit and say what you changed. Credit line:

> Telewizor by Razmasynth (Benoit Bender & Kévin Tkac), patterns by SPIKE the Percussionist

Other people's work keeps its own licence:

- the **TVout** header in `SPIKE_Telewizor26/data/` keeps its own MIT-style licence
- the parts from **TVout-Oscilloscope** by Juerg Wullschleger are under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)
