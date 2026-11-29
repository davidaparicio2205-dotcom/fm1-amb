/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 David (davidaparicio2205-dotcom): HALF-LIGHT, AMB-1's four-era fork */
/* AMB-1 app: the project (everything that is saved), the app's entry points and its half of the contract with
 * fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "amb.h"
#include "diag.h"

#define APP_NAME "HALF-LIGHT"
#define APP_TAGLINE "four eras of night music"
#define APP_BY "by CONEX"                        /* v2.3: under the name, on the splash and the intro (provisional: this
                                                  * one line changes it everywhere) */
#define APP_SPLASH                       /* app_splash (visuals.c): the name on the night, not on paper */
void app_splash(void);
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#ifdef APP_VERSION                       /* a release build passes its own (tools/build.py --release) */
#define EN_VERSION APP_VERSION
#else
#define EN_VERSION "DEV"
#endif

/* the store: the project at 0xFC000 and the panel calibration at 0xDC000, where AMB-1 0.9 kept them (an update keeps
 * the pieces) */
enum { OBJ_PROJ, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}
#define PROJ_MAGIC 0x314F4E45u           /* "ENO1" */
#define PROJ_FORMAT 8u                   /* 8: v2.3 (the drum EQ and the bells' voice, by piece: 9 settings more,
                                          * so 6 and 7 are read as their own layout and carried over whole);
                                          * 7: v2.2 (the EQ and the Visuals' knobs, the player's: in format 6's
                                          * spare bytes, so 6 loads whole with them flat); 6: v2 (the master, the
                                          * textures, the cuts, LIVE: never kept); 5 (the eras) is kept whole, v2's
                                          * settings from the recipes; 3 and 4 keep the
                                          * player's own (Tune, MIDI out, lights, piece) over the new recipes;
                                          * anything else gives the defaults */
#define NPIECES EN_NPIECES

typedef struct {
    int16_t par[P_NPARAMS];
    uint16_t pool;
} slot_t;

typedef struct {
    uint32_t magic, format;
    int16_t par[P_NPARAMS];              /* the piece playing, as it is now (amb.h P_*) */
    uint16_t pool;                       /* its scale, relative to the root (bit 0 = the root) */
    uint8_t leds;                        /* lights: 0 off, 1 keys and the buttons' glow, 2 keys only */
    uint8_t piece;                       /* which piece */
    uint8_t rsv0[2];
    slot_t slot[NPIECES];                /* every piece as it was left (Tune and MIDI out are global) */
    int8_t eq_gain[4];                   /* v2.2: the general EQ (global, the room's): each band's gain, half dB */
    uint8_t eq_freq[4];                  /* each band's frequency, an index into EQ_HZ (project.c) */
    uint8_t vis[4];                      /* the Visuals page's knobs: speed, complexity, zoom, reactivity, 0..100 */
    uint8_t rsv[4];                      /* room to grow (format 6's 16 bytes, 12 now taken) */
} project_t;

extern project_t proj;

void project_defaults(void);
int project_load(void);                  /* 0 = loaded; else defaults are in place */
int project_save(void);                  /* 0 = saved and verified */
void project_apply(void);                /* every value to the engine (boot, load) */
const char *piece_name(int i);
void project_piece(int i);               /* the playing piece kept, piece i taken up as it was left */
void project_piece_reset(void);          /* the playing piece back to its recipe (the EQ stays: the room's) */
void project_eq_flat(void);              /* the EQ flat again (its frequencies kept) */

void ui_init(void);
void ui_frame(void);
void ui_input_only(void);
int ui_dirty(void);
void ui_say(const char *a, const char *b);

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved project (or the defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's part (app/host.c): AMB-1's checks, its commands, the screen reader's dump */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#define APP_HOST_SPEAKDUMP
void app_speak_dump(void);
#define APP_HOST_REBOOT
void app_host_reboot(void);              /* the project forgotten, as RAM is at a restart */
