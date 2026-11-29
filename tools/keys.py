#!/usr/bin/env python3
"""keys.py TEXT...: console.sh arguments that type TEXT on sdlcoupe.

The Coupé's console has no typing command, only `k <HID usage>` (a key
held 120 ms through esp32coupe's keymap, by position, as a keyboard's
would be). This turns text into those, a key every 0.25 s (so a repeated
letter is let go between), with the host harness's table: \\n Enter, \\b
F9, '"' the ' key, ':' the ISO # key (the SAM's own colon key), '+' the
keypad's. Letters are typed unshifted (SAM BASIC takes its keywords in
small letters). Printed NUL-separated:

    mapfile -d '' keys < <(tools/keys.py 'PRINT 6+7\\n')
    ../sdlemu/tools/console.sh "${keys[@]}" @2 's /tmp/shot.png'
"""
import sys

SPECIAL = {' ': 0x2C, '+': 0x57, '"': 0x34, '.': 0x37, ':': 0x32, ',': 0x36, '-': 0x2D, '=': 0x2E,
           ';': 0x33}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = []
    for text in sys.argv[1:]:
        i = 0
        while i < len(text):
            c = text[i]
            if c == '\\' and i + 1 < len(text) and text[i + 1] in 'nb':
                usage = 0x28 if text[i + 1] == 'n' else 0x42
                i += 1
            elif 'a' <= c.lower() <= 'z':
                usage = 4 + ord(c.lower()) - ord('a')
            elif '0' <= c <= '9':
                usage = 0x27 if c == '0' else 0x1E + ord(c) - ord('1')
            elif c in SPECIAL:
                usage = SPECIAL[c]
            else:
                sys.exit(f"no key for {c!r}")
            out += [f"k {usage:02x}", "@0.25"]
            i += 1
    sys.stdout.write("\0".join(out) + "\0")


if __name__ == "__main__":
    main()
