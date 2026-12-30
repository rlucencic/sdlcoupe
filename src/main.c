/*
 * SAM Coupé emulator with SDL 3.
 *
 * The Pi's side (window, sound, keyboard, setup screen, web page, console,
 * settings, the data folder) is the shared runtime in ../sdlemu, the
 * machine esp32coupe's (its keymap too: coupe_hid_key()); this file plugs
 * the Coupé into it, as esp32coupe's main/main.c does on the boards (and
 * mostly is that file): memory, the ROM, the Memory row, the drives,
 * status; and the gamepads' keys.
 */
#include "coupe.h"
#include "keymap.h"
#include "emu/emu.h"
#include "emu/net.h"
#include "emu/nvs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define ROM_FILE "coupe.rom"
#define NVS_NAMESPACE "coupe"

static coupe_config_t config = {.ram_size = COUPE_RAM_SIZE};
static uint8_t *rom;
static const char *rom_source;
static uint8_t memory_choice = 1;
static uint8_t ext_ram_choice = 0;      /* 0 None, 1 1 MB, 2 2 MB, 3 4 MB */

static int get_memory(void)
{
    return memory_choice;
}

static void set_memory(int index)
{
    if (index < 0 || index > 1 || index == memory_choice) {
        return;
    }
    memory_choice = index;
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK) {
        if (nvs_set_u8(handle, "memory", memory_choice) == ESP_OK) {
            nvs_commit(handle);
        }
        nvs_close(handle);
    }
}

static int get_ext_ram(void)
{
    return ext_ram_choice;
}

static void set_ext_ram(int index)
{
    if (index < 0 || index > 3 || index == ext_ram_choice) {
        return;
    }
    ext_ram_choice = (uint8_t)index;
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK) {
        if (nvs_set_u8(handle, "ext_ram", ext_ram_choice) == ESP_OK) {
            nvs_commit(handle);
        }
        nvs_close(handle);
    }
}

static const char *const memory_names[] = {"256 KB", "512 KB", ""};
static const char *const ext_ram_names[] = {"None", "1 MB", "2 MB", "4 MB", ""};
static const emu_choice_t choices[] = {
    {.label = "Memory", .names = memory_names, .get = get_memory, .set = set_memory},
    {.label = "External RAM", .names = ext_ram_names, .get = get_ext_ram, .set = set_ext_ram},
};

static void reserve_memory(void)
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) == ESP_OK) {
        uint8_t saved;
        if (nvs_get_u8(handle, "memory", &saved) == ESP_OK && saved <= 1) {
            memory_choice = saved;
        }
        if (nvs_get_u8(handle, "ext_ram", &saved) == ESP_OK && saved <= 3) {
            ext_ram_choice = saved;
        }
        nvs_close(handle);
    }
    config.ram = malloc(COUPE_RAM_SIZE);
    config.ext_ram = calloc(1, COUPE_EXT_RAM_MAX);
    rom = malloc(COUPE_ROM_SIZE + 1);   /* (a byte more: a longer file shows) */
    config.rom = rom;
    config.pictures = calloc(2 * COUPE_FRAME_PIXELS, sizeof(uint16_t));
    config.contention = malloc(COUPE_TIMING_BYTES);
    config.audio = malloc(COUPE_AUDIO_BUFFER_FRAMES * 2 * sizeof(int16_t));
}

static bool plausible_rom(const uint8_t *rom)
{
    /* Ignore erased/default partitions. A working ROM 0 starts with DI. */
    return rom[0] == 0xf3 && (rom[0x4000] != 0xff || rom[0x4001] != 0xff);
}

/* coupe.rom in the machine's roms/ folder (~/sdlemu/coupe/roms): 32 KiB
 * exactly, as on the boards' SD card
 */
static bool load_rom(uint8_t *rom)
{
    if (emu_rom_read(ROM_FILE, rom, COUPE_ROM_SIZE + 1) != COUPE_ROM_SIZE || !plausible_rom(rom)) {
        return false;
    }
    rom_source = "the data folder";
    return true;
}

/* MIDI over TCP on 127.0.0.1:2334 (matching sdlste/sdltt) */
static emu_socket_t s_midi_listen = EMU_NO_SOCKET;
static emu_socket_t s_midi_client = EMU_NO_SOCKET;

static void midi_out(uint8_t byte)
{
    if (s_midi_client != EMU_NO_SOCKET) {
        (void)emu_net_send(s_midi_client, &byte, 1);
    }
}

static void midi_poll(void)
{
    static bool opened;
    if (!opened) {
        opened = true;
        emu_socket_t fd = emu_net_listen(false, 2334, 1);
        if (fd != EMU_NO_SOCKET) {
            emu_net_nonblocking(fd);
            s_midi_listen = fd;
        }
    }
    if (s_midi_listen != EMU_NO_SOCKET && s_midi_client == EMU_NO_SOCKET) {
        emu_socket_t c = emu_net_accept(s_midi_listen);
        if (c != EMU_NO_SOCKET) {
            emu_net_nonblocking(c);
            s_midi_client = c;
        }
    }
    if (s_midi_client != EMU_NO_SOCKET) {
        uint8_t buf[64];
        int n = emu_net_recv(s_midi_client, buf, sizeof(buf));
        if (n == 0 || n == -1) {
            emu_net_close(s_midi_client);
            s_midi_client = EMU_NO_SOCKET;
        } else {
            for (int i = 0; i < n; i++) {
                coupe_midi_receive(buf[i]);
            }
        }
    }
}

static void run_frame(void)
{
    midi_poll();
    coupe_run_frame();
}

static bool start(void)
{
    if (!config.ram || !config.rom || !config.pictures || !config.contention || !config.audio) {
        emu_set_message("Not enough memory for the SAM Coupe.");
        return false;
    }
    if (!load_rom(rom)) {
        static char message[1400];
        snprintf(message, sizeof(message), "No ROM: copy the 32 KiB %s into %s.", ROM_FILE, emu_rom_dir());
        emu_set_message(message);
        return false;
    }
    static const size_t ext_sizes[] = {0, 1024 * 1024, 2 * 1024 * 1024, 4 * 1024 * 1024};
    config.ext_ram_size = config.ext_ram && ext_ram_choice <= 3 ? ext_sizes[ext_ram_choice] : 0;
    if (config.ext_ram_size) {
        memset(config.ext_ram, 0, config.ext_ram_size);
    }
    config.ram_size = memory_choice ? COUPE_RAM_SIZE : COUPE_RAM_256K;
    coupe_init(&config);
    coupe_midi_tx(midi_out);
    return true;
}

static void storage(bool mounted)
{
    emu_set_drive_info(mounted ? "Floppy images in coupe/ in the data folder" : "No data folder");
}

static void screen_mode(emu_screen_t *mode)
{
    *mode = (emu_screen_t){.width = COUPE_WIDTH, .height = COUPE_HEIGHT, .hz = COUPE_HZ};
}

static const char *const drive_names[] = {"Drive 1", "Drive 2"};
static const char *const extensions[] = {".mgt", ".dsk", ".cpm", ".sad", ".sdf", NULL};
static const disks_size_t disk_sizes[] = {
    {COUPE_DISK_BYTES, "800 KiB (SAMDOS, MasterDOS)"},
    {737280, "720 KiB (Pro-DOS CP/M)"},
};

static const char *extension_for(uint32_t bytes)
{
    return bytes == 737280 ? ".cpm" : ".mgt";
}

static const disks_config_t disks = {
    .folder = "coupe",
    .extensions = extensions,
    .description = "SAM floppy images (.MGT, .DSK raw or EDSK, .SAD, .SDF, Pro-DOS .CPM)",
    .title = "Floppy disks",
    .button = "Floppy",
    .nvs_namespace = NVS_NAMESPACE,
    .drives = COUPE_DISK_COUNT,
    .drive_names = drive_names,
    .new_prefix = "SAM",
    .new_extension = ".mgt",
    .sizes = disk_sizes,
    .size_count = sizeof(disk_sizes) / sizeof(disk_sizes[0]),
    .extension_for = extension_for,
    .max_upload = 1024 * 1024,         /* EDSK images run to ~880 KB */
    .insert = coupe_disk_insert,
    .eject = coupe_disk_eject,
    .path = coupe_disk_path,
    .write_protected = coupe_disk_write_protected,
    .create = coupe_disk_create,
};

static void status(emu_json_t *json, int section)
{
    if (section == EMU_STATUS_DRIVES) {
        for (int drive = 0; drive < COUPE_DISK_COUNT; drive++) {
            emu_json_drive(json, drive_names[drive], disks_name(drive),
                           coupe_disk_write_protected(drive), false, 0, 0, coupe_disk_kind(drive));
        }
        return;
    }
    coupe_status_t state;
    coupe_get_status(&state);
    char text[640];
    unsigned pages = (unsigned)(config.ram_size / 16384);
    snprintf(text, sizeof(text), "SAM Coupé: a Z80B at 6 MHz, %u KB RAM (%u pages of 16 KB), the ASIC, an SAA1099",
             (unsigned)(config.ram_size / 1024), pages);
    emu_json_row(json, "System", text);
    snprintf(text, sizeof(text), "32 KB from %s; ROM 0 at &amp;0000 %s, ROM 1 at &amp;C000 %s",
             rom_source ? rom_source : "(not loaded yet)",
             (state.lmpr & 0x20) ? "paged out" : "in", (state.lmpr & 0x40) ? "in" : "paged out");
    emu_json_row(json, "ROM", text);

    /* the four 16 KB sections: A and B from LMPR, C and D from HMPR */
    unsigned low = state.lmpr & 31, high = state.hmpr & 31;
    char a_text[24], d_text[24];
    snprintf(a_text, sizeof(a_text), (state.lmpr & 0x20) ? "page %u" : "ROM 0", low);
    snprintf(d_text, sizeof(d_text), (state.lmpr & 0x40) ? "ROM 1" : "page %u", (high + 1) & 31);
    snprintf(text, sizeof(text), "A &amp;0000 %s%s, B &amp;4000 page %u, C &amp;8000 page %u, D &amp;C000 %s%s",
             a_text, (state.lmpr & 0xa0) == 0xa0 ? " (write-protected)" : "", (low + 1) & 31, high, d_text,
             (state.hmpr & 0x80) ? "; C and D on the external memory" : "");
    emu_json_row(json, "Memory", text);

    static const char *const modes[4] = {
        "256 × 192, 2 colours a cell of 8 × 8 (attributes, as a ZX Spectrum)",
        "256 × 192, 2 colours a cell of 8 × 1 (attributes)",
        "512 × 192, 4 colours",
        "256 × 192, 16 colours",
    };
    static const char *const sizes[4] = {"6.75 KB", "12 KB", "24 KB", "24 KB"};
    unsigned mode = (state.vmpr >> 5) & 3, page = state.vmpr & 31;
    unsigned border_colour = (state.border & 7) | ((state.border >> 2) & 8);
    char where[32];
    if (mode >= 2) {
        snprintf(where, sizeof(where), "pages %u-%u", page & 30, (page & 30) + 1);
    } else {
        snprintf(where, sizeof(where), "page %u", page);
    }
    snprintf(text, sizeof(text), "Mode %u: %s; %s in %s; border palette entry %u%s", mode + 1, modes[mode],
             sizes[mode], where, border_colour,
             mode >= 2 && (state.border & 0x80) ? "; the screen off (border bit 7)" : "");
    emu_json_row(json, "Screen", text);

    /* the 16 palette entries as swatches, each one of the 128 colours */
    /* (compact: the boards' whole status reply has 8 KB, esp32emu's STATUS_SIZE) */
    static char swatches[1024];
    size_t n = (size_t)snprintf(swatches, sizeof(swatches), "16 of 128 colours: ");
    for (int i = 0; i < 16 && n < sizeof(swatches); i++) {
        unsigned v = state.clut[i], half = (v >> 3) & 1;
        unsigned r = (((v >> 3) & 4) | (v & 2) | half) * 255 / 7;
        unsigned g = (((v >> 4) & 4) | ((v >> 1) & 2) | half) * 255 / 7;
        unsigned b = (((v >> 2) & 4) | ((v << 1) & 2) | half) * 255 / 7;
        n += (size_t)snprintf(swatches + n, sizeof(swatches) - n,
                              "<b style=\"background:#%02x%02x%02x\">&nbsp;&nbsp;&nbsp;</b> ", r, g, b);
    }
    emu_json_row(json, "Palette", swatches);
    if (state.line_irq < 192) {
        snprintf(text, sizeof(text), "On screen line %u", state.line_irq);
    } else {
        snprintf(text, sizeof(text), "Off (frame interrupt only, 50 Hz)");
    }
    emu_json_row(json, "Line interrupt", text);

    coupe_sound_status_t sound;
    coupe_get_sound(&sound);
    if (!sound.enabled) {
        snprintf(text, sizeof(text), "SAA1099 off%s", sound.beeper ? "; the beeper high" : "");
    } else {
        n = (size_t)snprintf(text, sizeof(text), "SAA1099 on");
        int sounding = 0;
        for (int c = 0; c < 6 && n < sizeof(text); c++) {
            bool tone = sound.tones & (1 << c), noise = sound.noises & (1 << c);
            unsigned left = sound.amplitude[c] & 15, right = sound.amplitude[c] >> 4;
            if ((!tone && !noise) || (left == 0 && right == 0)) {
                continue;
            }
            char what[32];
            if (tone) {
                snprintf(what, sizeof(what), "%u Hz%s", sound.hz[c], noise ? " and noise" : "");
            } else {
                snprintf(what, sizeof(what), "noise");
            }
            n += (size_t)snprintf(text + n, sizeof(text) - n, "%s channel %d: %s, volume %u/%u",
                                  sounding++ ? ";" : ":", c + 1, what, left, right);
        }
        if (!sounding) {
            snprintf(text, sizeof(text), "SAA1099 on, silent");
        }
    }
    emu_json_row(json, "Sound", text);
    emu_json_row(json, "Keyboard", "By position; Shift, Ctrl CNTRL, left Alt SYMBOL, right Alt EDIT, Esc ESC, "
                 "` INV, Caps Lock CAPS, Backspace and Delete DELETE, F1-F10 the SAM's F1-F9 and F0, "
                 "the ISO # key :, keypad + +");
    emu_json_row(json, "Disks", "Two 3.5\" drives (a 1772 each): 800 KB MGT, 720 KB Pro-DOS CP/M (.cpm) and EDSK "
                 "images; F9 boots the disk in Drive 1");
}

static void console_info(char *text, size_t size)
{
    coupe_status_t state;
    coupe_get_status(&state);
    snprintf(text, size, "frames %lu PC $%04X mode %u", (unsigned long)state.frames, state.pc, state.mode);
}

/*   k <hex>            tap a key by its HID usage (0x42 F9: boot the disk)
 *   K <hex> <0|1>      a key down or up
 *   T <text>           type it (\n RETURN), after what's still being typed
 */
static bool console_command(const char *line)
{
    unsigned usage = 0, down = 0;
    if (line[0] == 'T') {
        char text[256];
        const char *s = line + 1;
        while (*s == ' ') {
            s++;
        }
        size_t n = 0;
        for (; *s && n < sizeof(text) - 1; s++) {
            if (s[0] == '\\' && s[1] == 'n') {
                text[n++] = '\n';
                s++;
            } else {
                text[n++] = *s;
            }
        }
        text[n] = 0;
        coupe_type(text);
        return true;
    }
    if (line[0] == 'k' && sscanf(line + 1, "%x", &usage) == 1) {
        coupe_hid_key(usage, true);
        usleep(120 * 1000);
        coupe_hid_key(usage, false);
        return true;
    }
    if (line[0] == 'K' && sscanf(line + 1, "%x %u", &usage, &down) == 2) {
        coupe_hid_key(usage, down != 0);
        return true;
    }
    int dx = 0, dy = 0;
    unsigned buttons = 0;
    if (line[0] == 'M' && sscanf(line + 1, "%d %d %u", &dx, &dy, &buttons) == 3) {
        coupe_mouse(dx, dy, (uint8_t)buttons);
        return true;
    }
    return false;
}

/* Gamepads (the runtime's): joystick 1, which the Coupé reads as keys 6-0
 * (as Sinclair's): 9 up, 8 down, 6 left, 7 right, 0 fire (A or B); Start
 * RETURN, Back SPACE
 */
static const uint8_t gamepad_keys[8] = { 0x26, 0x25, 0x23, 0x24, 0x27, 0x27, 0x28, 0x2C };

static const emu_machine_t machine = {
    /* ASCII, as for the boards' LVGL font: the setup screen's fallback
     * font (SDL's 8 x 8, without SDL3_ttf) has no é
     */
    .name = "SAM Coupe",
    .short_name = "SAM",
    .view_width = 820,
    .scale = EMU_SCALE_NEAREST,
    .reserve_memory = reserve_memory,
    .storage = storage,
    .start = start,
    .reset = coupe_reset,
    .run_frame = run_frame,
    .screen_mode = screen_mode,
    .screen_signature = coupe_screen_signature,
    .render_line = coupe_render_line,
    .audio_hz = COUPE_AUDIO_HZ,
    .audio_render = coupe_audio_render,
    .hid_key = keymap_hid_key,
    .hid_mouse = coupe_mouse,
    .gamepad_keys = gamepad_keys,
    .choices = choices,
    .choice_count = sizeof(choices) / sizeof(choices[0]),
    .disks = &disks,
    .status = status,
    .console_info = console_info,
    .console_command = console_command,
    .typing = coupe_typing,
};

int main(int argc, char **argv)
{
    return emu_main(&machine, argc, argv);
}
