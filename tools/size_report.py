#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""CHOPPAH: what takes the room in the firmware, from the linked ELF's section headers and symbol table.

  tools/size_report.py SECTIONS.txt SYMBOLS.txt [IMAGE_BYTES] [VERSION]
    SECTIONS.txt: objdump -h app/build/choppah.elf    SYMBOLS.txt: objdump -t app/build/choppah.elf
    IMAGE_BYTES:  the build's "image N B" line (./build.sh), measured against the app slot (APP_SLOT)

Prints the image against the app slot, the sections, the symbols by family (the break bank, fonts, the engine, the FX
chain, the screens, the platform, Bluetooth...) and the biggest symbols. Symbol sizes are what the linker placed: code
and constant data in flash; the RAM images (.data, .ram_text) are stored LZMA-packed in the package (boot_pack), so
they cost the flash less than their size here. The release attaches it as choppah-size-X.Y.txt (release.yml).
After LOAF BREAKER's tools/size_report.py (FLEXOR-R/loaf-breaker, MPL-2.0).
"""
import re
import sys
from collections import defaultdict

APP_SLOT = 0x8DFBC          # 581,564 B: base/tools/fm1pkg_make.py's app slot (CLAUDE.md)
RAM = 98_304                # .data + .bss
POOL = 344_064

FAMILIES = [   # (family, regex on the symbol's name), first match wins
    ("breaks (the built-in bank)", r"^CH_BANK|bank_data"),
    ("pictures (splash, logo, theme)", r"^(SPLASH|TITLE|LOGO|EGG|PIC)_|_png$|^img_"),
    ("fonts", r"(?i)font|glyph|barlow"),
    ("words (the screen reader's tables)", r"(?i)^words?_|_words$|^WORD|^sr_|^speak|screen_text"),
    ("Bluetooth (MIDI, LINK)", r"(?i)^ble|_ble|bt_|l2cap|att_|gatt|smp_|hci|^link_"),
    ("FX chain (six slots, BAND GATE, MB comp, reverb, delay...)",
     r"^(brk_fx|fx_|dl_|svf|eq_|mb_|mbc|verb|rev_|rv_|pfx_|st_chain|dub_|comb|allpass|knee|tape|clip|gate_|bg_|draw_fx)"),
    ("split (BAR, BEAT, ROLES, PHRASE, ROULETTE)", r"(?i)split|^brk_half|^brk_phrase"),
    ("Slice Map (roles)", r"^(roles_|brk_role|slot_roles)"),
    ("overlay and one-shots (the layer)", r"^(brk_overlay|brk_shots|ly_|layer_|bk_kind|draw_layer|key_short)"),
    ("break engine (slices, pads, voices)", r"^(brk|voice|grain|hermite|on_step|roll|pad_?set|key_?set|slx|chop_|pcm_|abuf)"),
    ("break decoder (ADPCM)", r"(?i)adpcm"),
    ("maths (exp2, sin...)", r"^brk_(exp2|log2|sin|tanh|pow|math|clamp)|exp2f|log2f|sinf|cosf|powf|sqrtf"),
    ("recorder and EDIT (sessions, overdub)", r"^(rc_|rec_|ed_|edit_|pats?_|count_click)"),
    ("packs (v2 chunks, themes, sound)", r"^(pk_|mq|slot_|th_|theme|snd_from|up_|chg_|evac|break_poll|wave_build)"),
    ("snapshots (backup)", r"(?i)backup|^bk_|^bu_|chbk"),
    ("screens and controls (UI)", r"^(draw_|ui$|ui_|seq_|lane_|sl_|global_|mix_|rt_|route|tap|tp_|intro|title|mark|"
                                  r"wave|skin|logo|splash|app_|say|text_|int_text|tenths|knob|page|tab|meter|version|"
                                  r"keys_|pads?_|reset|break_|settings|changed|set$|undo|midi_|ext|clock|transport|"
                                  r"leds|input|frame|demo|arp_|foot_)"),
    ("platform: screen and drawing", r"(?i)lcd|gfx|panel|spi|dma|blit|canvas|cv_|pal$|palette"),
    ("platform: USB (MIDI, SysEx, install)", r"(?i)usb|uac|ota|hid|uart|midi|sysex"),
    ("platform: storage and flash", r"(?i)store|flash|sfc|norflash|spiflash|xip|crc"),
    ("platform: audio and timers", r"(?i)audio|i2s|dac|adc|codec|timer|tick|irq|isr"),
    ("platform: boot, crash, system", r"(?i)boot|crash|sys_|safe|watchdog|stack|panic|start|main|os_|task|lzma"),
    ("C library", r"^(mem|str|__|_?[a-z]*printf|abs|div|mod)"),
]


RAM_ONLY = (".bss", ".pool", ".noinit", ".cache_ram", ".sbss", ".stack", ".heap")   # no bytes in the image


def sections(path):
    out, raw = [], []
    for ln in open(path, errors="ignore"):
        m = re.match(r"\s*\d+\s+(\S+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)", ln)
        if m:
            out.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))
            raw.append(ln.rstrip())
    return out, raw


def symbols(path):
    out = []
    for ln in open(path, errors="ignore"):
        m = re.match(r"^([0-9a-fA-F]+)\s.{7}\s*(\S+)\s+([0-9a-fA-F]+)\s+(.+)$", ln.rstrip("\n"))
        if not m or m.group(2) in ("*ABS*", "*UND*", "*COM*"):
            continue
        size = int(m.group(3), 16)
        if size:
            out.append((m.group(4).split()[-1], m.group(2), size))
    return out


def family(name):
    base = re.sub(r"\.(lto_priv|constprop|isra|part|cold)\.\d+.*$", "", name)
    for fam, rx in FAMILIES:
        if re.search(rx, base):
            return fam
    return "other"


def ram(sec):
    return sec.startswith(RAM_ONLY) or sec == "*COM*"


def table(title, syms, top):
    print(f"\n{title}")
    for n, sec, sz in sorted(syms, key=lambda s: -s[2])[:top]:
        print(f"  {sz:9,d} B  {sec:12} {family(n):44} {n}")


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    (secs, raw), syms = sections(sys.argv[1]), symbols(sys.argv[2])
    image = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[3] else 0
    version = sys.argv[4] if len(sys.argv) > 4 else ""
    print(f"CHOPPAH {version} size report".replace("  ", " "))
    size = {n: sz for n, sz, _ in secs}
    print()
    if image:
        print(f"FLASH  image {image:,d} B of the app slot's {APP_SLOT:,d} B: {APP_SLOT - image:,d} B left "
              f"({100 * image / APP_SLOT:.1f} % used)")
    bss = size.get(".data", 0) + size.get(".bss", 0)
    if bss:
        print(f"RAM    .data + .bss {bss:,d} B of {RAM:,d} B: {RAM - bss:,d} B left")
    if ".pool" in size:
        print(f"POOL   {size['.pool']:,d} B of {POOL:,d} B: {POOL - size['.pool']:,d} B left (the build wants 8 KB spare)")
    print("\nSECTIONS (objdump -h: index, name, size, VMA, LMA, file offset, alignment)")
    for ln in raw:
        print("  " + ln.strip())
    seen = set()
    syms = [s for s in syms if not (s[0], s[2]) in seen and not seen.add((s[0], s[2]))]
    flash = [s for s in syms if not ram(s[1])]
    fams = defaultdict(lambda: [0, 0])
    for n, sec, sz in flash:
        f = fams[family(n)]
        f[0] += sz
        f[1] += 1
    total = sum(v[0] for v in fams.values()) or 1
    print(f"\nFLASH BY FAMILY (code and constants, symbols' sizes: {total:,d} B in all"
          + (f"; the image is {image:,d} B" if image else "") + ")")
    for fam, (sz, n) in sorted(fams.items(), key=lambda kv: -kv[1][0]):
        print(f"  {sz:9,d} B  {100 * sz / total:5.1f} %  {n:5d} symbols  {fam}")
    table("THE 70 BIGGEST IN FLASH", flash, 70)
    table("THE 40 BIGGEST IN RAM (.data, .bss, .pool, .noinit)", [s for s in syms if ram(s[1]) or s[1] == ".data"], 40)
    print("\nTHE BIGGEST 'other' IN FLASH (to sort into families)")
    for n, sec, sz in sorted((s for s in flash if family(s[0]) == "other"), key=lambda s: -s[2])[:40]:
        print(f"  {sz:9,d} B  {sec:12} {n}")


if __name__ == "__main__":
    main()
