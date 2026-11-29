# sdlcoupe: the SAM Coupé on Linux and macOS through SDL 3

esp32coupe's SAM Coupé (`../esp32coupe/components/coupe`, platform
independent, its keymap too: `coupe_hid_key()`) on the sdlemu runtime
(`../sdlemu`, its CLAUDE.md: the workflow, the Pi, the lessons), the Z80
esp32emu's (`z80`, in T-states with contention, as esp32coupe's
sdkconfig). The machine's own behaviour, lessons and tests are esp32coupe's
`AGENTS.md` (it has no CLAUDE.md); this project is the glue.

## Layout

| Path | What |
|---|---|
| `src/main.c` | The Coupé as an `emu_machine_t`: esp32coupe's `main/main.c` (its only glue file: the Memory row's NVS calls, the ROM and the drives are in it) through `../sdlemu/tools/port_glue.py` and `port_finish.py`, then by hand: `emu/nvs.h` (the tool dropped `nvs.h` without it), the ROM from `~/sdlemu/coupe/roms/coupe.rom` (`emu_rom_read()`, exactly 32 KiB: read into a byte more; esp32coupe's check), the messages, a header comment. No `shutdown()`: the core writes each sector to its file and flushes |
| `CMakeLists.txt` | The core's sources globbed (`CONFIGURE_DEPENDS`); `CONFIG_Z80_TIMING_TSTATES`, `CONFIG_Z80_CONTENTION` (esp32coupe's `sdkconfig.defaults`) |

The name stays `SAM Coupe` (ASCII), as on the boards: the setup screen's
fallback font (SDL's 8 x 8, without SDL3_ttf) has no é. Keep `src/main.c`
in step with esp32coupe's `main/main.c` (sdlemu's CLAUDE.md, "Following
the siblings").

## Build, run, check

```sh
../sdlemu/tools/pi.sh sdlcoupe build
../sdlemu/tools/pi.sh sdlcoupe headless     # or run: the window here
../sdlemu/tools/console.sh i 'k 2c' 'T print 6+7\n' @2 's /tmp/x.png'
```

Console: the runtime's (`h`) and esp32coupe's: `k <hex>` taps a key by
its HID usage (held 120 ms; `k 42` F9: boot, `k 28` Enter, `k 2c`
Space), `K <hex> 0|1` holds one, `T <text>` types (`\n` RETURN; leading
spaces dropped; the ROM's characters, a key every 6 frames, after what's
still being typed: `coupe_type()`, since 2026-11-29, when it replaced a
`tools/keys.py` that turned text into `k` keys). Typing goes wrong where
the machine isn't listening yet:
- The ROM's start-up screen (the colour bars) takes the first key to
  leave it, and after a cold reset (`r`) keys 3 s later were ignored (6 s
  later they worked): wait for it (a picture), then Enter.
- SAM BASIC's `NEW` returns to the start-up screen: the next key only
  leaves it (a LOAD typed then became `oad "hi"`: Missing DEF PROC).
- SAMDOS 2's menu needs a moment after L (Exit to BASIC): keys at once are
  lost. Its letters: B Format New Disk, C the introductory program, E
  Directory, K LOAD File by Number, L Exit to BASIC.
- A syntax error rasps and leaves the line in the editor: the next typed
  line joins it (restart, or delete it).

The web API's drives count from 1: 1 Drive 1, 2 Drive 2. `/api/new?size=`
makes a blank: 819200 an 800 KiB `.mgt`, 737280 a 720 KiB `.cpm`
(unformatted, zeros).

Checked on the Pi (2026-11-29, headless, a scratch data folder and
settings file; esp32coupe d89d7f8; GCC 15.2, no warnings):
- ROM v2.4 (CRC bb23fee4) to its start-up screen at 50 frames a second,
  ~3% of a core; SAM BASIC `PRINT 6+7: FOR I=1 TO 3: PRINT I: NEXT I`
  through the keymap (`=`, `:`); the Memory row at 256 KB ("256K" on the
  start-up screen, 16 pages on the card) and 512 KB; the card's rows.
- SAMDOS 2 (a copy of `~/Development/coupe-dl/test/samdos.dsk`) booted
  with F9 to its menu; in BASIC a program saved (`SAVE "hi"`), `DIR`
  listed it; deleted from memory, the disk ejected and put back through
  the web API, `LOAD "hi"` and RUN ran it; in a new process (the disk
  remembered) F9, `LOAD`, RUN the same.
- A blank 800 KiB disk from the web API, the menu's Format New Disk (in
  Drive 1, warp ~64 times real time), DOS copied on: `samdos2`, 770 K
  free; it booted (`101 no AUTO* file`), took a program, and in a new
  process loaded and ran it.
- Pro-DOS 1.9 (its boot and system zips, unpacked) booted with F9, the
  system disk in Drive 1 and Space: `A>`; `DIR B:` listed Zork I's
  `.cpm`; from `B:` ZORK1 ran ("open mailbox", "read leaflet"). From A:
  it asks for the game disk on A:.
- Sound: PipeWire's dummy output recorded (sdloric's CLAUDE.md): `BEEP
  1,0` ~260 Hz for a second; `SOUND 28,1;0,255;8,100;16,3;20,1` (pairs
  apart by `;`) the SAA1099 at 304 Hz on both sides (15625 x 2^3 / 411)
  for PAUSE 75's 1.5 s.

Not yet: the window by hand, the keyboard by hand (through `k` the keymap
is the one used, but not a real keyboard's events), sound heard, EDSK
images, games and demos beyond the introductory program.
