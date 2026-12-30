# sdlcoupe to-do

## Roadmap (2026-12-30)

- [x] Add SAM mouse support. (Done 2026-12-30: 9-nibble SAM Mouse protocol on port `$FFFE` in `esp32coupe/components/coupe/coupe.c`, wired to `.hid_mouse` and console `M dx dy buttons` in `sdlcoupe`.)
- [x] Add external RAM expansion (1–4 MB). (Done 2026-12-30: `EXMPR_C`/`EXMPR_D` ports `$80`/`$81` and `HMPR` bit 7 mapping in `esp32coupe`, `External RAM` None/1/2/4 MB choice in `sdlcoupe`.)
- [x] Add MIDI over TCP. (Done 2026-12-30: MIDI ports `$F4`/`$F5` in `esp32coupe`, wired to TCP `127.0.0.1:2334` in `sdlcoupe`.)
- [x] Add `.SAD` disk image format. (Done 2026-12-30: readable/writable `.SAD` 22-byte header parser in `esp32coupe/floppy.c` and `.sad` extension in `sdlcoupe`.)
- [x] Add `.SDF` disk image format. (Done 2026-12-30: readable/writable `.SDF` 80-83 track 6144-byte-per-track parser with ID/data CRC and deleted-DAM flags in `esp32coupe/floppy.c` and `.sdf` extension in `sdlcoupe`.)
