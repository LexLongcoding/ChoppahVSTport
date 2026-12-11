/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH's break bank v1 (PRD 8.3): how tools/prep_breaks.py lays breaks out in flash. Little-endian.
 *
 *   bank header (16 B) | slot table (nslots x 168 B) | IMA ADPCM data (each slot's, 4-byte aligned)
 *
 * The CRC-32 (IEEE, as zlib's) covers everything after the header. An upload writes the data and the slot table
 * first and the header last, so a cut upload leaves either the old bank or no valid header (PRD A-62). */
#pragma once
#include <stdint.h>

#define BANK_MAGIC 0x31424843u           /* "CHB1" */
#define BANK_VERSION 1u
#define BANK_VERSION2 2u                 /* v2 (PRD_PACKS 3.2, CHOPPAH 1.7): after the slot table a u32 count of chunks,
                                          * each {tag u32, len u32, data, zeros to 4 bytes}, then the slots' ADPCM; a v2
                                          * bank may hold chunks and no slots (bank 2 with the overlay alone) */
#define CHK_PACK 0x4B434150u             /* "PACK": bank_pack_t */
#define CHK_SSET 0x54455353u             /* "SSET": bank_sset_t a slot, in the slots' order (bank 1's, then bank 2's) */
/* ("CHAN", "SCNE", "GRUV", "EVNT", "GROO": MATHCORE's chain, scenes and groove, removed 6 Dec 2026; a pack that still carries
 * them is read without them) */
#define CHK_THEM 0x4D454854u             /* "THEM": the screen's colours, 8 x RGB565 (bg panel text dim hi mid wave warn)
                                          * then 16 bytes reserved */
#define CHK_OVLY 0x594C564Fu             /* "OVLY": the overlay, bank_ovly_t then its IMA ADPCM */
#define CHK_LOOP 0x504F4F4Cu             /* "LOOP" (1.8, docs/PRD_LAYER.md 6): u32 n (<= 4), n x bank_loop_t, then the
                                          * ADPCM of the loops not in OVLY; loop 0 may be OVLY's (LPF_OVLY) */
#define CHK_SHEX 0x58454853u             /* "SHEX": per-shot chromatic flag, root and ADSR */
#define CHK_SHOT 0x544F4853u             /* "SHOT" (1.8): u32 n (<= 16), n x bank_shot_t, then their ADPCM */
/* ("FILL", 2.0's fills: removed 6 Dec 2026; a pack that still carries one is read without it) */
#define CHK_PADS 0x53444150u             /* "PADS" (1.8): the ARP page's 11 effect pads, each brk_fxslot_t (20 B: rsv[0]
                                          * its TARGET) then brk_fxx_t (36 B): 616 bytes. Without it: the FM-1's own */
#define CHK_KMAP 0x50414D4Bu             /* "KMAP" (1.9, docs/PRD_LAYER.md 3.7): what each of ARP's 11 black keys plays,
                                          * 4 bytes a key: kind (BKK_*), index (the loop, the shot), 2
                                          * reserved: 44 bytes. Without it (or a kind it doesn't know): its effect pad */
/* the pack's sound and its patterns (1.11, docs/PRD_PACKS.md §3.5): set when the pack comes in, the user's to change */
#define CHK_FXCH 0x48435846u             /* "FXCH": the FX chain as the settings keep it: brk_fx_t (116 B: slots 1-4),
                                          * brk_mbc_t x 4 (320 B), brk_fxx_t x 4 (144 B), then slots 5 and 6:
                                          * brk_fxslot_t x 2 (40 B), brk_mbc_t x 2 (160 B), brk_fxx_t x 2 (72 B): 852 bytes */
#define CHK_SLCE 0x45434C53u             /* "SLCE": the slices: brk_keyset_t x 16 (64 B: each white key's loop), brk_slicefx_t
                                          * x 16 (64 B: each slice's own effect and level), brk_padset_t (48 B: the pads'
                                          * own settings): 176 bytes */
#define CHK_PATN 0x4E544150u             /* "PATN": the patterns, the recorder's image as GETREC reads it (the PAT2 table,
                                          * 272 B, then its events, 4 bytes each) */
#define CHK_MIDI 0x4944494Du             /* "MIDI": v1, flags, count, duration_ms, tempo_us, then 8-byte timed events */
#define BKK_FX 0u                        /* the key's own effect pad (pad n for black key n) */
#define BKK_LOOP 1u                      /* L1..L4 (index 0..3): tap latches, hold plays while held */
#define BKK_SHOT 2u                      /* S1..S16 (index 0..15): a one-shot */
#define BKK_FILL 3u                      /* (a MATHCORE scene until 6 Dec 2026: read as the key's effect pad) */
#define BKK_OFF 4u                       /* nothing */
#define BKK_N 5u
#define KMAP_BYTES 44u
#define BANK_SLOTS 16u
#define BANK_SLICES 32u

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t nslots;
    uint32_t data_size;                  /* bytes after the header */
    uint32_t crc32;
} bank_header_t;                         /* 16 bytes */

typedef struct {
    char name[12];                       /* NUL-padded, upper case */
    uint32_t bpm_x100;
    uint32_t rate;                       /* Hz */
    uint32_t len;                        /* samples */
    uint32_t data_off;                   /* from the bank's start */
    uint32_t data_len;                   /* bytes of ADPCM: (len + 1) / 2 */
    uint8_t bars;
    uint8_t nslices;
    uint16_t rsv;
    uint32_t slice[BANK_SLICES + 1];     /* sample offsets, slice[nslices] = len */
} bank_slot_t;                           /* 168 bytes */

typedef struct {
    uint8_t id[16];                      /* the pack's UUID */
    char name[16], author[16];           /* NUL-padded, upper case */
    uint32_t created, updated;           /* Unix seconds */
} bank_pack_t;                           /* 56 bytes */

typedef struct {
    uint8_t loop_steps;                  /* 4, 8, 16 or 32 (the whole break): the loop's window, 16ths */
    uint8_t loop_start;                  /* 0..31: where it starts */
    int8_t pitch;                        /* -24..+24 semitones, on top of the global pitch */
    int8_t gain_db;                      /* -24..+12 */
    uint16_t bpm_x100;                   /* the tempo it was played at, over the slot's (0: the slot's) */
    uint8_t swing;                       /* 50..75 %, 0: the global swing */
    uint8_t rsv;
    uint8_t roles[32];                   /* slice i's role bits (1 << ROLE_*), 0xFF: heard (the Slice Map's own) */
} bank_sset_t;                           /* 40 bytes */

typedef struct {
    uint32_t rate, len, bpm_x100;        /* Hz, samples, the tempo it was played at */
    uint8_t bars;                        /* 4, 8 or 16 */
    uint8_t rsv[3];
} bank_ovly_t;                           /* 16 bytes, then (len + 1) / 2 bytes of ADPCM */

enum { LPF_AUTO = 1, LPF_OVLY = 2 };    /* a loop on when PLAY starts; its ADPCM is the OVLY chunk's */
typedef struct {
    char name[8];                        /* NUL-padded, upper case */
    uint32_t rate, len, bpm_x100;        /* Hz, samples, the tempo it was played at */
    uint32_t data_off;                   /* its ADPCM: from the chunk's data (unused with LPF_OVLY) */
    uint8_t bars, flags;                 /* 1..32; LPF_* */
    uint8_t level;                       /* 0..100 % */
    int8_t filter;                       /* -50 low-pass .. 0 .. +50 high-pass */
    uint8_t quant;                       /* LYQ_* (brk.h) */
    uint8_t wstart, wbars;               /* its window: first bar (0..), bars (0: all) */
    uint8_t rsv;
} bank_loop_t;                           /* 32 bytes */
enum { SHF_CUT = 1 };                    /* the break silent while it sounds (a fill) */
typedef struct {
    char name[8];
    uint32_t rate, len, bpm_x100;        /* bpm_x100 0: none (its pitch stays its own); else it follows the tempo */
    uint32_t data_off;                   /* its ADPCM: from the chunk's data */
    uint8_t level, mode, choke, quant;   /* 0..100; SHM_*; 0..4; SHQ_* */
    int8_t pitch;                        /* -24..+24 */
    uint8_t decay, flags, rsv;           /* 0 none, 1 long .. 31 short; SHF_* */
} bank_shot_t;                           /* 32 bytes */


_Static_assert(sizeof(bank_loop_t) == 32, "bank loop");
_Static_assert(sizeof(bank_shot_t) == 32, "bank shot");
_Static_assert(sizeof(bank_header_t) == 16, "bank header");
_Static_assert(sizeof(bank_pack_t) == 56, "bank pack");
_Static_assert(sizeof(bank_sset_t) == 40, "bank sset");
_Static_assert(sizeof(bank_ovly_t) == 16, "bank ovly");
_Static_assert(sizeof(bank_slot_t) == 168, "bank slot");
