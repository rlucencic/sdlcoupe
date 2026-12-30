<h1 align="center">sdlcoupe</h1>

<p align="center">
  <b>A SAM Coupé in an SDL 3 window on Linux or macOS.</b><br>
  Z80B at about 6 MHz, 256 or 512 KB, all four screen modes, the SAA1099's stereo sound, and two
  3½-inch drives for SAMDOS and Pro-DOS disks.
</p>

<p align="center">
  <img alt="Raspberry Pi 5" src="https://img.shields.io/badge/Raspberry%20Pi-5-c51a4a">
  <img alt="Linux arm64 and amd64" src="https://img.shields.io/badge/Linux-arm64%20%7C%20amd64-333">
  <img alt="macOS arm64" src="https://img.shields.io/badge/macOS-arm64-333">
  <img alt="SDL 3" src="https://img.shields.io/badge/SDL-3-1d4ed8">
  <img alt="Z80B" src="https://img.shields.io/badge/CPU-Z80B-555">
  <img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <b>Work in progress:</b> not everything has been tested, and games and demos may or may not
  work satisfactorily.
</p>

<p align="center">
  <img alt="The SAM Coupé Introductory Program from the SAMDOS system disk: SAM the robot in a cap says Hi! Welcome to the SAM Coupé Introductory Program, in mode 4's colours" src="docs/images/intro-demo.png" width="49%">
  <img alt="SAMDOS 2's menu: Backup, Format New Disk, Demonstration Program, Directory, Exit to BASIC and more, yellow letters on blue" src="docs/images/samdos.png" width="49%">
  <br>
  <img alt="Zork I under Pro-DOS's CP/M in mode 3: West of House, the mailbox opened, the leaflet read: WELCOME TO ZORK" src="docs/images/zork.png" width="49%">
  <img alt="The setup screen in the window: Memory 256 KB or 512 KB, the sound, Floppy and Start" src="docs/images/setup.png" width="49%">
  <br>
  <sub>The introductory program and SAMDOS 2's menu from its system disk; Zork I under Pro-DOS's
  CP/M; the setup screen.</sub>
</p>

sdlcoupe runs [esp32coupe](https://github.com/rlucencic/esp32coupe)'s SAM Coupé on 64-bit Linux (arm64 and amd64) and Apple Silicon macOS. SDL 3 provides the window, sound and input. The machine is the
same code as on the ESP32 boards: esp32coupe's platform-independent core and
[esp32emu](https://github.com/rlucencic/esp32emu)'s Z80 core, on
[sdlemu](https://github.com/rlucencic/sdlemu), the family's desktop runtime: a setup
screen in the window, sound, the host's keyboard, a web page on your network and a
console.

It belongs to the SDL desktop family of the ESP32 emulators:
[sdlzx](https://github.com/rlucencic/sdlzx) (ZX Spectrum),
[sdlcpc](https://github.com/rlucencic/sdlcpc) (Amstrad CPC),
[sdlcbm](https://github.com/rlucencic/sdlcbm) (Commodore 64 and 128),
[sdlcoco](https://github.com/rlucencic/sdlcoco) (Tandy Color Computer 2 and 3),
[sdlgs](https://github.com/rlucencic/sdlgs) (Apple IIGS),
[sdlmsx](https://github.com/rlucencic/sdlmsx) (MSX1 and MSX2),
[sdlxl](https://github.com/rlucencic/sdlxl) (Atari 800XL and 130XE),
[sdlste](https://github.com/rlucencic/sdlste) (Atari STE),
[sdlpc](https://github.com/rlucencic/sdlpc) (IBM PC/XT and PC/AT),
[sdlmac](https://github.com/rlucencic/sdlmac) (Macintosh Plus, SE, Classic),
[sdlmac2](https://github.com/rlucencic/sdlmac2) (Macintosh LC and II),
[sdlmac3](https://github.com/rlucencic/sdlmac3) (Macintosh LC II and LC III),
[sdlarc](https://github.com/rlucencic/sdlarc) (Acorn Archimedes),
[sdlami](https://github.com/rlucencic/sdlami) (Amiga 500, 2000, 600, 1200),
[sdlql](https://github.com/rlucencic/sdlql) (Sinclair QL),
[sdlelectron](https://github.com/rlucencic/sdlelectron) (Acorn Electron),
[sdloric](https://github.com/rlucencic/sdloric) (Oric Atmos),
[sdlpcw](https://github.com/rlucencic/sdlpcw) (Amstrad PCW).

## Features

**The machine**
- The Z80B at about 6 MHz with the ASIC's memory contention, 256 or 512 KB of RAM in 16 KB
  pages, the 32 KB ROM (v2.4 used for the checks). Full speed on the Pi 5 with about 3% of one
  core
- All four screen modes: modes 1 and 2 with attributes, mode 3 at 512 × 192 in four colours,
  mode 4 at 256 × 192 in sixteen; the palette's 16 entries from 128 colours, line interrupts,
  palette, border and mode changes taken line by line
- Stereo sound from the SAA1099's six tone channels and two noise generators, and the beeper

**Disks**
- Two drives, a 1772-style controller each, reading and writing in place:
  - raw 800 KB `.mgt` and `.dsk` images (SAMDOS, MasterDOS);
  - raw 720 KB `.cpm` and `.dsk` images in Pro-DOS's CP/M format;
  - extended `.dsk` images (EDSK), any sector IDs and sizes (the Pro-DOS 1.8 and Lite boot
    disks)
- Formatting (Write Track) where the image's layout allows: SAMDOS's Format New Disk on a new
  blank 800 KB image, DOS copied on, boots
- New blank 800 KB and 720 KB images from the setup screen or the web page
- **F9** (or `BOOT`) boots the disk in Drive 1: SAMDOS 2, or a Pro-DOS boot disk for CP/M

**Around it**
- **A window** of its own on the Pi's desktop (X11 or Wayland), resizable, full screen
  with Ctrl+Alt+F; the picture with its border, sharp pixels
- **Setup screen** in the window, first thing at start and any time with Ctrl+Alt+M:
  the memory, the sound's volume, the drives (insert, eject, new blank disks), Start / Back /
  Restart, Reset
- **The computer's keyboard**: symbolic US / Apple ISO mapping (typed characters match the SAM Coupé)
- **Web page** at `http://<the Pi>:8080/`: drop images (or ZIP files) onto it, insert them,
  make blank ones, and watch the machine and its drives live: paging, the screen mode, the
  palette, the SAA1099's channels
- **Sound** through SDL (PipeWire, PulseAudio or ALSA), the machine paced by the clock
- **Console** on the terminal and on `127.0.0.1:6400`: keys, typing, media, screenshots

## Getting started

### 1. What you need

- 64-bit Linux (including Raspberry Pi 5), Apple Silicon macOS, or Windows x64 or ARM64
  (Visual Studio's C compiler) with SDL 3.4 or newer. See
  [desktop build dependencies](https://github.com/rlucencic/sdlemu#building).
- [esp32emu](https://github.com/rlucencic/esp32emu), [sdlemu](https://github.com/rlucencic/sdlemu)
  and [esp32coupe](https://github.com/rlucencic/esp32coupe), cloned next to this project
- The ROM (below)

### 2. Build

```sh
git clone https://github.com/rlucencic/esp32emu.git
git clone https://github.com/rlucencic/sdlemu.git
git clone https://github.com/rlucencic/esp32coupe.git
git clone https://github.com/rlucencic/sdlcoupe.git && cd sdlcoupe
cmake -S . -B build -G Ninja && cmake --build build
```

### 3. ROM

The 32 KB SAM Coupé ROM as `coupe.rom` in the data folder's `coupe/roms/`
(`~/sdlemu/coupe/roms`), as in esp32coupe's
[roms/README.md](https://github.com/rlucencic/esp32coupe/blob/main/roms/README.md). Not part of
this repository.

### 4. First start

1. `build/sdlcoupe`: the setup screen opens in a window.
2. Choose the memory and click **Start**; press **Enter** at the ROM's start-up screen for SAM
   BASIC.
3. Put disk images into `~/sdlemu/coupe/`, drop them on the window or the web page, and insert
   them on the setup screen's **Floppy** page. A SAMDOS system disk in Drive 1 and **F9**: it
   boots. [World of SAM](https://www.worldofsam.org/products/samdos) has the SAMDOS system
   disks, the [Pro-DOS pages](http://www.samcoupe-pro-dos.co.uk/prodosdisk.html) Pro-DOS and
   its CP/M disks (boot disk in Drive 1, F9, the system disk in Drive 1 when it asks, Space).

## Using it

| To | Do |
|---|---|
| Get back to the setup screen | Ctrl+Alt+M (the machine waits meanwhile) |
| Full screen | Ctrl+Alt+F |
| Run as fast as it goes (warp) | Ctrl+Alt+W, again for real speed: a disk's format in seconds |
| Take a screenshot | Ctrl+Alt+S (into `~/sdlemu/screenshots`), or the console's `s` |
| Insert a disk | The setup screen's **Floppy** page, drop it on the window or the web page, or name it on the command line: `build/sdlcoupe samdos.mgt` |
| Start straight into the machine | `build/sdlcoupe -S`, with the setup screen's rows as `--choice`: `build/sdlcoupe -S --choice "Memory=256 KB"` |

Disks live in `~/sdlemu/coupe/`, settings in `~/.config/sdlemu/settings.ini`; the inserted
disks are remembered across starts. `build/sdlcoupe --help` lists the options.

Keyboard, symbolic (US / Apple ISO layout): typed letters, digits and symbols match the SAM
Coupé's characters (including `` ` `` and `~`). Special keys: Ctrl is CNTRL, left Alt SYMBOL,
right Alt EDIT, Esc ESC, Caps Lock CAPS, Backspace and Delete DELETE, F1-F9 the SAM's F1-F9 and
F10 its F0, the keypad's + its +. A gamepad is joystick 1, keys 6-0 to the SAM (the d-pad or
the left stick, any button fire; Start RETURN, Back SPACE).

## How it works

```mermaid
flowchart LR
  subgraph emu [Emulation thread]
    EMU["Emulation<br>Z80B · ASIC · SAA1099<br>two 1772 drives"]
  end
  subgraph main [Main thread]
    WIN["Window · setup screen<br>SDL 3"]
  end
  subgraph others [Other threads]
    WEB[Web page :8080]
    CON[Console :6400]
  end
  EMU -- picture --> WIN
  EMU -- sound --> SND[SDL audio]
  WIN -- keys --> EMU
  DATA[("~/sdlemu<br>coupe · coupe/roms")]
  EMU <--> DATA
  WEB <--> DATA
```

- **[esp32coupe](https://github.com/rlucencic/esp32coupe)'s `components/coupe`**: the SAM
  Coupé, platform independent (its keyboard map too): the same code runs on the ESP32 boards.
- **`src/main.c`**: the glue, esp32coupe's `main/main.c` ported: memory, the ROM, the memory
  choice, the drives and status.
- **[sdlemu](https://github.com/rlucencic/sdlemu)**: the window, the setup screen, sound,
  input, the web page, the console, the data folder and the settings.
- **[esp32emu](https://github.com/rlucencic/esp32emu)**: the Z80 core.

## Development

```sh
../sdlemu/tools/pi.sh sdlcoupe build      # from another computer: sync to the Pi, build there
../sdlemu/tools/pi.sh sdlcoupe run        # its window on this computer (ssh -C -Y)
../sdlemu/tools/pi.sh sdlcoupe headless   # no window: drive it through the console
../sdlemu/tools/console.sh i 'k 2c' 'T print 6+7\n' @2 's /tmp/shot.png'   # a key, typing, a picture
```

`CLAUDE.md` has the details: the layout, how it was ported, the checks; esp32coupe's own
`AGENTS.md` has the machine's.

## Limitations

- Checked on the Pi through its console and screenshots: SAM BASIC at 256 and 512 KB, SAMDOS 2
  booting, saving and loading across a remount and a restart, a blank disk formatted and booted,
  Pro-DOS's CP/M with Zork I, the beeper's and the SAA1099's sound recorded. Not yet by hand
  in the window, with the sound heard, or with games.
- As esp32coupe: memory contention, interrupts and floppy timings are approximate; cassette,
  MIDI, the mouse, external RAM and the SAA1099's envelopes are not there yet; SAD, SDF and TD0
  images aren't read.
- Over X forwarding (`ssh -Y`) every changed picture crosses the network.

## Credits

- The Z80 core is esp32emu's own
- The ROM: MGT's (Miles Gordon Technology), not part of this repository
- The SAM Coupé's hardware as MGT's technical manual and SAM Drive manual describe it;
  [SAMdisk's](https://simonowen.com/samdisk/formats/) and
  [SimCoupe's](https://github.com/simonowen/simcoupe/blob/main/Manual.md) notes on the disk
  image formats
- [SDL](https://libsdl.org) 3 for the window, the sound and the input

## Licence

[MIT](LICENSE). The ROM and the system disks are not covered by it.
