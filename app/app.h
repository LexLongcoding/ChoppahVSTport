/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c) and its settings. */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "brk.h"
#include "brk_fx.h"
#include "build_version.h"

#define APP_NAME "CHOPPAH"
#define APP_TAGLINE "AMEN CHOPPER"
#define APP_DEFAULT_TEMPO_X10 1600u     /* 160 BPM */
#define APP_SPLASH_RGB RGB(255, 184, 70)
#define APP_SYS_TEXT                     /* the platform's own screens (crash, safe mode, update, calibration) write in
                                          * CHOPPAH's faces (app_sys_* in app.c): fm1-base's own 15- and 31-pixel ones
                                          * stay out of the flash (28 KB) */
#define APP_SPLASH                       /* the first screen at power-on is the app's (app_splash) */
void app_splash(void);
#define APP_PALETTE 1u                   /* gfx.c's amber */
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_DIM_LEVELS                   /* expose adjustable dim pulse; slice-role LEDs use its 500 ns minimum */
#define APP_CANVAS_PX (240u * 60u)       /* draw in strips of 60 rows at most: the pool goes to the breaks (and the
                                          * Bluetooth audio queue) */
#ifdef APP_VERSION
#define CH_VERSION APP_VERSION
#else
#define CH_VERSION "DEV"
#endif

/* MIDI and Bluetooth (PRD N-1, N-2, N-5): the GLOBAL page's clock in / out and Bluetooth MIDI. The platform calls
 * app_loop every pass of the main loop (MIDI in), app_tick at 1 kHz (clock out on time); Bluetooth starts at
 * power-on as the saved setting says, advertising as "CHOPPAH XXXX" */
#define APP_LOOP
#define APP_OVERLOAD                     /* the render over 90 % of its time: the FX chain sheds slots (PRD E-7) */
void app_loop(void);
#define APP_TICK
void app_tick(void);
int app_ble_at_boot(void);
#define APP_BLE_AT_BOOT (app_ble_at_boot())
#define BLE_DEVICE_NAME "CHOPPAH"

/* the store (PRD 8.4): settings in Felucca's settings pair, the panel calibration where every fm1-base firmware
 * keeps it. The break bank will take 0x97000..0xD9FFF and PLAT_XDATA1 (M5), patterns 0xDA000 (M2). */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_PAT, OBJ_RSV4, OBJ_MQ, OBJ_NOBJ };   /* OBJ_BLE: Bluetooth's address and
                                         * pairing; OBJ_PAT: the 16 patterns; OBJ_RSV4: MATHCORE's scenes until 6 Dec
                                         * 2026 (no longer read or written); OBJ_MQ: the pack's own state */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xDA000u, 0xD6000u, 0xD8000u}

/* backup and restore over USB (fm1.toml backup = true: fm1-base device/backup.c, PRD_PACKS §10.12): the settings, the 16
 * patterns, the pack's own state (its loop settings, keys and layer), all or nothing, the FM-1 asking RESTORE FROM USB? first.
 * Never the panel's calibration (the unit's) nor Bluetooth's pairings (OBJ_BLE: this FM-1's, and a backup may be
 * shared on choppah.app). The pack's banks are the hub's section of the same file (fm1link.js READ / BEGIN..COMMIT),
 * restored before it. The image's version follows the objects: a new magic in one of them, a new version here */
#define APP_BACKUP_OBJS {OBJ_SETTINGS, OBJ_PAT, OBJ_MQ}
#define APP_BACKUP_MAGIC 0x4B424843u     /* "CHBK" */
#define APP_BACKUP_VERSION 2u          /* (2: MATHCORE's scenes out, 6 Dec 2026) */
#define APP_BACKUP_WHAT "REPLACES SETTINGS"
int app_backup_playing(void);            /* 1: playing (a restore refused: STOP FIRST) */
void app_backup_flush(void);             /* a backup starts, stopped: what isn't saved yet, saved (SAVE's) */
void app_backup_hold(int on);            /* a backup streams: SAVE waits */
void app_backup_restored(void);          /* a restore done: everything from the flash again */

/* the pool: the break playing, decoded to 16-bit PCM (PRD 8.2). M1 has one buffer; M5 adds the second */
#define CH_PCM_MAX 106496u               /* samples: 4.8 s at 22.05 kHz (2 bars at 99.4 BPM and up: Funky Drummer) */
#define CH_RATE 22050u                   /* the built-in break's rate */

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen */
int arp_chromatic_note(uint32_t key, uint32_t *shot, uint8_t *note);

/* the break manager's SysEx (ui/main.c app_sysex: the pack, PRD S-003) */
#define APP_SYSEX
int app_sysex(const uint8_t *p, uint32_t n);

/* the host simulator's own commands (app_host_cmd in app.c) */
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#define APP_HOST_FAILS                   /* expect_bpm's failures, counted into the run's */
int app_host_fails(void);
#define APP_HOST_EXPECT                  /* expect page / gpage / kpage / seq_lane / fx_focus / fx_on / lane_kick /
                                          * lane_hat / pattern / brk / brk_next / help / drums_chain / lobo */
int app_expect(const char *what, int *got);
