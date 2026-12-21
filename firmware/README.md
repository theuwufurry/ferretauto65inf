# ferret auto 65 inf: firmware

`bin/split65.bin` is Macrolev firmware (by heiso) adapted for this board.

| File | What |
|---|---|
| `bin/split65.bin` / `.hex` | keyboard firmware (normal build) |
| `bin/split65_test.bin` | hardware tester (shows up as a serial port, not a keyboard) |

## Flash (STM32CubeProgrammer)
1. Hold BOOT0, tap NRST, release BOOT0. The board shows up as "STM32 BOOTLOADER".
2. Choose USB, then click Connect.
3. Open `split65.bin`, set the start address to `0x08000000`, then click Download.
4. Tap NRST or replug the board. It shows up as the keyboard "Macrolev". The web configurator only connects to a device with that exact name.

## Changes from stock Macrolev
- Clock: set for the 25 MHz crystal on the WeAct F411 (stock assumed 26 MHz, which breaks USB). It runs at 96 MHz. If the crystal doesn't start, it falls back to the internal oscillator.
- Key map: generated from the split65 schematics, covering all 69 keys.
- Right half: the DETECT pin (PB0) is checked. Right-half keys are ignored while the cable is unplugged, released if you unplug it mid-press, and recalibrated when it's plugged back in.
- Cable noise: the mux settles for 3 µs before each reading, and the ADC samples for 28 cycles instead of 3.
- A blank chip uses the built-in default settings. Stock Macrolev read erased flash as its config.
- The config layout is unchanged, so the Macrolev web configurator (https://heiso.github.io/macrolev/) still works for actuation and rapid-trigger settings.

## Key map
The base layer is a standard 65% layout, with **Esc** at top-left and **Fn** where right Ctrl would be.

| Fn + | Does |
|---|---|
| Esc | ` ~ |
| 1 ... = | F1 ... F12 |
| Backspace | Mute |
| Delete | Play / Pause |
| Page Up | Home |
| Page Down | End |
| End | Print Screen |
| Up / Down arrow | Volume + / - |
| Left / Right arrow | Previous / Next track |
| Right space | Right Ctrl |

## First boot
- Keep your hands off the keys for about 1 s after plugging in, while each key learns its resting value.
- Press every key fully once so it learns its bottom-out depth.
- If no key does anything, the magnet polarity is reversed for your switches. Toggle "reverse magnet pole" in the web configurator.

## Right-half detection
The right half counts as connected when **either** the DETECT wire (left J3 pin 14) is pulled to GND by the right board,
**or** AOUT2/AOUT3 show real sensor levels (average above 400). With the cable unplugged, R1/R2/R3 (100k) on the left
board pull AOUT2–4 to about 0, so the right half switches off cleanly even without a working DETECT wire.

## Spam guard
If 6 or more keys trigger within 20 ms (a finger on the Black Pill, board flex, a loose socket), the firmware treats it
as a glitch: it releases every key and ignores input until all keys have been back at rest for 300 ms. If readings stay
off for 2 s, it re-calibrates every key from the current levels. A real chord of up to 5 keys, and fast typing, are not affected.

## Hardware tester
Flash `bin/split65_test.bin` the same way. Then open <https://googlechromelabs.github.io/serial-terminal/> in Chrome and connect to it.
It shows the clock and crystal status, a mux-pin check, DETECT, VDDA, a voltmeter on J5 (PA0/PA1/PA2/PB1), and a live 5×16 grid of
raw readings (`*` = pressed, `?` = noisy) with a noise table. Press `b` to re-baseline.
Good board: about 2000 at rest, noise under 15. A bare Black Pill with nothing attached reads random values; that's normal.

## Building
Needs `arm-none-eabi-gcc` and `make`.

```
cd firmware/split65 && make      # -> build/split65.bin
cd firmware/tester  && make      # -> build/split65_test.bin
```

All projects share `firmware/lib/` (STM32 HAL v1.8.x + CMSIS, TinyUSB at commit 542e5b4). Override with `make LIB=/path/to/lib`.
`firmware/hosttest/run.sh` builds and runs a PC-side test of the key map, Fn layer and right-half detect.
