/*
 * Symbolic US-keyboard mapping onto the SAM Coupé's matrix via coupe_hid_key().
 *
 * Letters, digits 1-5, space, Enter, Backspace/Delete, Esc, Tab, Caps Lock,
 * cursor keys, F1-F10 and modifiers pass straight through to the SAM matrix.
 * Punctuation and shifted digits 6-0 are translated to the exact SAM Coupé key
 * and modifier (plain, SHIFT or SYMBOL) that produces the same character on a
 * standard US/macOS keyboard, temporarily forcing or suppressing SAM SHIFT and
 * SYMBOL as needed while the key is held.
 */
#include "keymap.h"
#include "coupe.h"

enum {
    MOD_PASS = 0,       /* leave SAM modifiers as physically held */
    MOD_PLAIN,          /* force SAM SHIFT=up, SYMBOL=up */
    MOD_SHIFT,          /* force SAM SHIFT=down, SYMBOL=up */
    MOD_SYM,            /* force SAM SHIFT=up, SYMBOL=down */
};

typedef struct {
    uint8_t sam;        /* HID usage in coupe_hid_key()'s matrix (0 = none) */
    uint8_t mod;        /* MOD_* */
} key_map_t;

static const key_map_t plain_map[0x66] = {
    [0x2f] = { 0x15, MOD_SYM   },   /* [  -> Symbol+R */
    [0x30] = { 0x17, MOD_SYM   },   /* ]  -> Symbol+T */
    [0x31] = { 0x35, MOD_SHIFT },   /* \  -> Shift+INV */
    [0x34] = { 0x24, MOD_SHIFT },   /* '  -> Shift+7 */
    [0x35] = { 0x0f, MOD_SYM   },   /* `  -> Symbol+L */
    [0x38] = { 0x2d, MOD_SHIFT },   /* /  -> Shift+- */
    [0x54] = { 0x2d, MOD_SHIFT },   /* KP / */
    [0x55] = { 0x57, MOD_SHIFT },   /* KP * */
    [0x56] = { 0x2d, MOD_PLAIN },   /* KP - */
    [0x57] = { 0x57, MOD_PLAIN },   /* KP + */
    [0x59] = { 0x1e, MOD_PLAIN },   /* KP 1 */
    [0x5a] = { 0x1f, MOD_PLAIN },   /* KP 2 */
    [0x5b] = { 0x20, MOD_PLAIN },   /* KP 3 */
    [0x5c] = { 0x21, MOD_PLAIN },   /* KP 4 */
    [0x5d] = { 0x22, MOD_PLAIN },   /* KP 5 */
    [0x5e] = { 0x23, MOD_PLAIN },   /* KP 6 */
    [0x5f] = { 0x24, MOD_PLAIN },   /* KP 7 */
    [0x60] = { 0x25, MOD_PLAIN },   /* KP 8 */
    [0x61] = { 0x26, MOD_PLAIN },   /* KP 9 */
    [0x62] = { 0x27, MOD_PLAIN },   /* KP 0 */
    [0x63] = { 0x37, MOD_PLAIN },   /* KP . */
    [0x64] = { 0x0f, MOD_SYM   },   /* ISO ` (left of Z) -> Symbol+L (0x60 / £ on SAM) */
};

static const key_map_t shifted_map[0x66] = {
    [0x23] = { 0x0b, MOD_SYM   },   /* ^  (Shift+6) -> Symbol+H */
    [0x24] = { 0x23, MOD_SHIFT },   /* &  (Shift+7) -> Shift+6 */
    [0x25] = { 0x57, MOD_SHIFT },   /* *  (Shift+8) -> Shift++ */
    [0x26] = { 0x25, MOD_SHIFT },   /* (  (Shift+9) -> Shift+8 */
    [0x27] = { 0x26, MOD_SHIFT },   /* )  (Shift+0) -> Shift+9 */
    [0x2d] = { 0x2e, MOD_SHIFT },   /* _  (Shift+-) -> Shift+= */
    [0x2e] = { 0x57, MOD_PLAIN },   /* +  (Shift+=) -> + */
    [0x2f] = { 0x09, MOD_SYM   },   /* {  (Shift+[) -> Symbol+F */
    [0x30] = { 0x0a, MOD_SYM   },   /* }  (Shift+]) -> Symbol+G */
    [0x31] = { 0x26, MOD_SYM   },   /* |  (Shift+\) -> Symbol+9 */
    [0x33] = { 0x32, MOD_PLAIN },   /* :  (Shift+;) -> : */
    [0x34] = { 0x34, MOD_PLAIN },   /* "  (Shift+') -> " */
    [0x35] = { 0x27, MOD_SHIFT },   /* ~  (Shift+`) -> Shift+0 */
    [0x36] = { 0x14, MOD_SYM   },   /* <  (Shift+,) -> Symbol+Q */
    [0x37] = { 0x1a, MOD_SYM   },   /* >  (Shift+.) -> Symbol+W */
    [0x38] = { 0x1b, MOD_SYM   },   /* ?  (Shift+/) -> Symbol+X */
    [0x64] = { 0x27, MOD_SHIFT },   /* ~  (ISO Shift+`, left of Z) -> Shift+0 */
};

static bool phys_lshift, phys_rshift, phys_lctrl, phys_rctrl, phys_lalt, phys_ralt;
static bool cur_shift, cur_sym, cur_ctrl, cur_edit;
static int force_shift, suppress_shift, force_sym, suppress_sym;
static uint8_t key_count[256];
static key_map_t held[256];

static void sync_mods(void)
{
    bool shift = (force_shift > 0) || ((phys_lshift || phys_rshift) && suppress_shift == 0);
    bool sym   = (force_sym > 0)   || (phys_lalt && suppress_sym == 0);
    bool ctrl  = phys_lctrl || phys_rctrl;
    bool edit  = phys_ralt;

    if (shift != cur_shift) {
        cur_shift = shift;
        coupe_hid_key(0xe1, shift);
    }
    if (sym != cur_sym) {
        cur_sym = sym;
        coupe_hid_key(0xe2, sym);
    }
    if (ctrl != cur_ctrl) {
        cur_ctrl = ctrl;
        coupe_hid_key(0xe0, ctrl);
    }
    if (edit != cur_edit) {
        cur_edit = edit;
        coupe_hid_key(0xe6, edit);
    }
}

static void apply_mod_override(uint8_t mod, int delta)
{
    switch (mod) {
    case MOD_PLAIN:
        suppress_shift += delta;
        suppress_sym += delta;
        break;
    case MOD_SHIFT:
        force_shift += delta;
        suppress_sym += delta;
        break;
    case MOD_SYM:
        suppress_shift += delta;
        force_sym += delta;
        break;
    default:
        break;
    }
}

static void sam_key_ref(uint8_t sam, bool down)
{
    if (sam == 0) {
        return;
    }
    bool was = key_count[sam] > 0;
    if (down) {
        key_count[sam]++;
    } else if (key_count[sam] > 0) {
        key_count[sam]--;
    }
    bool now = key_count[sam] > 0;
    if (was != now) {
        coupe_hid_key(sam, now);
    }
}

void keymap_hid_key(uint8_t usage, bool pressed)
{
    switch (usage) {
    case 0xe0: phys_lctrl  = pressed; sync_mods(); return;
    case 0xe1: phys_lshift = pressed; sync_mods(); return;
    case 0xe2: phys_lalt   = pressed; sync_mods(); return;
    case 0xe4: phys_rctrl  = pressed; sync_mods(); return;
    case 0xe5: phys_rshift = pressed; sync_mods(); return;
    case 0xe6: phys_ralt   = pressed; sync_mods(); return;
    case 0xe3:
    case 0xe7:
        return;
    default:
        break;
    }

    if (pressed) {
        if (held[usage].sam != 0) {
            return;
        }
        key_map_t m = { usage, MOD_PASS };
        bool raw = phys_lctrl || phys_rctrl || phys_lalt || phys_ralt;
        if (!raw && usage < sizeof(plain_map) / sizeof(plain_map[0])) {
            key_map_t mapped = (phys_lshift || phys_rshift) ? shifted_map[usage] : plain_map[usage];
            if (mapped.sam != 0) {
                m = mapped;
            }
        }
        held[usage] = m;
        apply_mod_override(m.mod, 1);
        sync_mods();
        sam_key_ref(m.sam, true);
    } else {
        key_map_t m = held[usage];
        if (m.sam == 0) {
            return;
        }
        held[usage] = (key_map_t){ 0, 0 };
        sam_key_ref(m.sam, false);
        apply_mod_override(m.mod, -1);
        sync_mods();
    }
}
