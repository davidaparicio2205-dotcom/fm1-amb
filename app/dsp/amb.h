/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument: a generative ambient garden. Four layers draw on one pool of notes (a scale:
 * the root plus up to eleven more pitch classes) and one chord that drifts slowly through it:
 *
 *   PAD     four breathing voices: each swells in, hangs and fades on its own cycle (unequal lengths,
 *           as the loops of Music for Airports), taking its note of the chord as it starts, so the
 *           chord forms and dissolves. Two colours, by piece: a filtered Rhodes (FM, blooming brighter
 *           as it swells) or Voices (saws through two formants, as "2/1"); then a soft low-pass and an
 *           ensemble chorus. The chord moves every DRIFT (20 s .. 5 min): voices on shared
 *           notes hold, the others breathe in anew.
 *   BELLS   soft two-operator FM bells played by four tape loops of unequal length (13, 17, 23, 29
 *           quarter notes), each holding a short phrase that shifts against the others, each its own
 *           shade of bell. EVOLVE changes a note now and then; DENSITY sets how many notes a loop holds.
 *   BASS    a sine and its sub-octave on the chord's root (now and then its fifth), gliding.
 *   PULSE   a soft thump, a closed hat and an open hat, each on its own Euclidean pattern (16, 12 and 7
 *           sixteenths): polyrhythms. HITS sets how many; the patterns turn and change around it.
 *
 * Over it all, the ARC: a slow tide, minutes long, between sparse (fewer bells, a darker vowel, a quieter
 * pulse, more reverb) and full; MOTION sets how far it goes. And rests: with EVOLVE, the pulse
 * sits out a few bars, the bass a chord, a bell loop a pass.
 * Then, after Discreet Music's chain, an Echoplex (160 ms, fed back) and a tape loop (to ~5.6 s, two
 * heads, each repeat darker), and Dattorro's plate (from FoMni), fed generously: the space is most of
 * what is heard.
 * FREEZE holds the chord and lets the plate ring on forever.
 *
 * Threads: en_render() runs in the audio interrupt. Everything else posts commands, which the render
 * drains at the start of a block; the state below marked (UI) is written by the render and only read
 * elsewhere. Float only, no libm: fastmath.h. */
#pragma once
#include <stdint.h>

#define EN_SR 44100.0f
#define EN_NLOOP 4                     /* bell tape loops */
#define EN_LOOP_MAX 29
#define EN_NDRUM 3                     /* pulse: thump, closed hat, open hat */
#define EN_NPAD 4                      /* pad voices */

/* modes: pools relative to the root (bit i: root + i semitones) */
enum { MODE_IONIAN, MODE_DORIAN, MODE_PHRYGIAN, MODE_LYDIAN, MODE_MIXOLYDIAN, MODE_AEOLIAN, MODE_PENT_MAJ,
       MODE_PENT_MIN, EN_NMODES };
extern const char *const EN_MODE_NAME[EN_NMODES];
extern const uint16_t EN_MODE_POOL[EN_NMODES];
extern const char *const EN_NOTE_NAME[12];
extern const uint8_t EN_LOOP_LEN[EN_NLOOP];
extern const uint8_t EN_DRUM_N[EN_NDRUM];

/* parameters: value ranges in en_param_info() */
enum {
    P_PAD, P_BELLS, P_BASS, P_PULSE,                  /* layer levels */
    P_DENSITY, P_EVOLVE, P_DRIFT, P_PATTERN,          /* motion; PATTERN: which of the eight fixed grooves */
    P_ECHO, P_ETIME, P_REVERB, P_SIZE,                /* space */
    P_BRIGHT, P_SWELL, P_BTONE, P_MOTION,             /* tone */
    P_TUNE, P_MIDI, P_TEMPO, P_ROOT, P_MODE, P_BOCT,  /* setup, panel encoders, bell octave */
    P_PADTONE,                                        /* the pad's colour: Rhodes, Voices, Strings, Formant */
    P_BASSOCT, P_GLIDE, P_FIFTH,                      /* bass: its octave, its glide, how often it leans on the fifth */
    P_SWING, P_HATS,                                  /* pulse: swing, the hats' colour */
    P_CHORUS, P_PHASER, P_GLITCH, P_ROOM,             /* colour: the pad's chorus and phaser, the bells' stutter, the
                                                       * snare's gated room */
    P_TRIM,                                           /* the piece's output level, dB (the recipe's; on no page) */
    /* v2 (format 6): every default sounds as before (bypassed, or an offset of 0) */
    P_HPF, P_LPF, P_RES, P_DRIVE,                     /* the master: high-pass, low-pass, their resonance, drive */
    P_PCUT, P_PWIDTH, P_AIR, P_PATK,                  /* pad texture: cutoff, width, air, attack */
    P_BDECAY, P_METAL, P_SPREAD,                      /* bell texture (its third knob is P_GLITCH: the stutter) */
    P_BDRIVE, P_BCUT, P_BSUB, P_BGRAIN,               /* bass texture */
    P_KICK, P_SNARE, P_HATDEC, P_CRUSH,               /* drum texture */
    P_CUTS, P_CUTSTYLE,                               /* the era's cuts: how many; whose (the recipe's: on no page) */
    P_REPEAT, P_TSTOP, P_WASH, P_DJF,                 /* LIVE: never kept, neutral at a piece change and at boot */
    /* v2.3 (format 8): the drums' own EQ (gains in half dB; frequencies, an index into EN_EQ_HZ), the bells' voice */
    P_DEQ0, P_DEQ1, P_DEQ2, P_DEQ3, P_DEQF0, P_DEQF1, P_DEQF2, P_DEQF3, P_BVOICE,
    P_NPARAMS
};
#define P_LIVE0 P_REPEAT                              /* the first of LIVE's */
#define P_LIVE1 P_DJF                                 /* and the last */
static inline int en_param_live(int p) { return p >= P_LIVE0 && p <= P_LIVE1; }
/* the EQs' frequencies (v2.2's general EQ, v2.3's drum EQ): sixth-octave steps, 40 Hz .. 16 kHz */
#define EN_EQ_NHZ 53
#define EN_EQ_MAX 30                                  /* v2.4: both EQs' gains, half dB: +-15 dB (v2.2, v2.3: +-12) */
extern const uint16_t EN_EQ_HZ[EN_EQ_NHZ];
enum { EN_BV_BELLS, EN_BV_PIANO, EN_BV_FELT, EN_NBV };   /* the bells' voices */
typedef struct {
    const char *name;
    int16_t lo, hi, def;
} en_param_t;
const en_param_t *en_param_info(int i);
void en_param_text(int i, int v, char *buf);   /* the value as the screen shows it (10 bytes) */

/* commands (main loop -> render) */
void en_init(void);
void en_set(int param, int value);
int en_get(int param);                         /* v2.4: what the engine holds now (the diagnostics) */
void en_pool(uint32_t pool);                   /* the scale, relative to the root (bit 0 always set) */
void en_play(int on);                          /* the garden grows / rests (the tails ring on) */
void en_next(void);                            /* the next chord: on the next bar (now while resting) */
void en_freeze(int on);
void en_seed(uint32_t s);                      /* stir some entropy into the generators */
void en_panic(void);                           /* everything quiet, now */
void en_regrow(void);                          /* a new piece: fresh loops, the home chord */
void en_duck(void);                            /* v2.3: the output down (15 ms) before the commands after it, then up
                                                * (30 ms): a piece's change, all its settings at once, without a click */
void en_hold(int on);                          /* v2.4.1: the output down (15 ms) and held at silence while on, back
                                                * (30 ms) when off: a save's flash erase, unheard */
extern volatile uint8_t en_held;               /* the output held at silence (the hold reached it) */
/* LIVE on the keyboard (v2.1): what the key held now plays, momentarily; EN_LK_NONE lets go (back to the live sound on
 * the grid). And LIVE's two continuous amounts, 0..100: the repeat's mix (100: the repeat alone) and its decay (each
 * pass quieter). None of it is kept. */
enum { EN_LK_NONE = -1, EN_LK_REP4, EN_LK_REP8, EN_LK_REP16, EN_LK_REP32, EN_LK_REP8T, EN_LK_STOP, EN_LK_STOPF,
       EN_LK_REV, EN_LK_PITCH, EN_LK_DRUMS, EN_LK_CRUSH, EN_LK_GATE, EN_LK_N };
void en_live_key(int act);
/* v2.3: the key held (EN_LK_NONE: none; never Slow's) and Slow's keys at once (0 none, 1 Slow, 2 Slow fast): Slow plays
 * over the rest. en_live_key(EN_LK_STOP or EN_LK_STOPF) is Slow alone, as in v2.1 */
void en_live_keys(int act, int slow);
extern volatile uint8_t en_slow;               /* Slow's key held: 0, 1, 2 fast */
extern volatile float en_rep_ph;               /* where in its slice the repeat plays, 0..1 (0: none) */
extern volatile uint8_t en_rep_st;             /* the repeat: 0 idle, 1 armed (waiting for the grid), 2 recording, 3 looping */
extern volatile float en_rep_speed;            /* its reading's speed, signed: -1 reversed, down to 0.5 the pitch key */
extern volatile float en_gate_g;               /* the gate key's gain now, 0..1 */
enum { EN_LA_MIX, EN_LA_DECAY };
void en_live_amt(int which, int v);
extern volatile int8_t en_live_act;             /* the action playing now (EN_LK_NONE: none) */
/* MIDI clock in (as FoMni): ticks drive the 1/16 grid (6 a step) while they keep coming */
enum { EN_CLK_TICK, EN_CLK_START, EN_CLK_CONTINUE, EN_CLK_STOP };
void en_clock(int msg);

/* the render (audio ISR): n stereo frames, 24-bit in int32; gain Q12 (the MASTER pot) */
void en_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12);

/* MIDI out, from the render: the app sends it (USB); status, data 1, data 2 */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2);

/* state for the screen (UI) */
extern volatile uint8_t en_playing, en_frozen, en_ext;
extern volatile uint8_t en_chord[EN_NPAD];     /* the chord's notes (MIDI), pad voices' targets */
extern volatile uint8_t en_chord_root;         /* the chord's root, MIDI pitch class 0..11 */
extern volatile uint8_t en_chord_n;            /* its distinct tones: 3 or 4 */
extern volatile float en_drift;                /* 0..1: how far to the next chord */
extern volatile float en_pad_level, en_bass_level;
extern volatile uint8_t en_loop_pos[EN_NLOOP];
extern volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];   /* -1 rest, else the slot's offset */
extern volatile float en_loop_glow[EN_NLOOP];  /* 0..1: a bell just rang from this loop */
extern volatile uint8_t en_drum_pos[EN_NDRUM];
extern volatile uint32_t en_drum_pat[EN_NDRUM];/* bit i: a hit on step i */
extern volatile float en_drum_glow[EN_NDRUM];
extern volatile float en_snare_glow;           /* v2.3: 1 at a snare's hit (drum 2's glow is the open hat's too) */
extern volatile uint32_t en_bars;              /* sixteenths played since start (for tests) */
extern volatile float en_arc;                  /* the arc, -1 sparse .. +1 full (times Motion) */
extern volatile uint8_t en_pulse_rest;         /* the pulse is sitting a few bars out */
extern volatile uint8_t en_pad_note[EN_NPAD];  /* the note each voice sings now (MIDI) */
extern volatile float en_pad_amp[EN_NPAD];     /* and how loud */
extern volatile float en_meter[4];             /* the layers' levels now (pad, bells, bass, pulse), 0..~1, for the mixer */
extern volatile uint8_t en_rep_slice, en_rep_n;/* LIVE's repeat: the slice playing (0..n-1) of n, 0 n: none */
extern volatile float en_tape_speed;           /* LIVE's tape stop: 1 running .. 0 stopped */
extern volatile uint8_t en_guard;
extern volatile float en_out_level;           /* v2.3: the output's peak now, held (0..1 of full scale) */
extern volatile uint8_t en_cut_n;              /* the era's cuts begun so far (wrapping): the Visuals' glitches */
extern volatile uint32_t en_cut_total;          /* (v2.4) the era's cuts begun since the start (the diagnostics) */
extern volatile uint8_t en_cut_why;             /* (v2.4) why none now: 1 off, 2 Slow, 4 a repeat, 8 the guard */
/* v2.2, the general EQ (global, the player's): band 0 low shelf, 1 and 2 peaks, 3 high shelf; gain in half dB
 * (-24..24), frequency in Hz. Flat (all 0) is bit for bit the sound without it */
void en_eq(int band, int gain_hdb, int hz);
float en_eq_resp(float hz);                    /* its response now at hz, dB (gliding: as heard) */
void en_eq_state(int band, float *db, float *hz);
extern volatile uint8_t en_eq_scope;           /* 1 while the EQ page is up: the output measured by band */
/* v2.3, the drum EQ (P_DEQ*, the drums' bus): its response now, its state; its analyser while its page is up */
float en_deq_resp(float hz);
void en_deq_state(int band, float *db, float *hz);
extern volatile uint8_t en_deq_scope;
extern volatile float en_deq_band[4];
extern volatile float en_eq_band[4];           /* that measure, 0..~1.5 */              /* the CPU guard: how many of v2's costs are set aside now (0..4) */
/* the render's cost by part, in ticks of en_ticks (the device's plat_ticks24): the last render's, and the largest since
 * en_prof_reset; parts: pad, bass, bells, drums (and the room), space (echo, plate), master and LIVE, cuts. */
#define EN_NPROF 7
extern uint32_t (*en_ticks)(void);             /* 0: not measured (the host) */
extern volatile uint32_t en_prof_last[EN_NPROF], en_prof_max[EN_NPROF];
void en_prof_reset(void);
/* the master's filters as they are now (gliding, the DJ filter in them): Hz, 0 when off; and their Q (for the screen) */
void en_master_state(float *hp_hz, float *lp_hz, float *q);

/* the pure parts, for the tests and the screen */
uint32_t en_euclid(int k, int n, int rot);     /* Bjorklund's pattern, as a bitmask (bit 0 = step 0) */
int en_scale(uint32_t pool, int *steps);       /* the pool's pitch classes (relative), ascending; count */
/* the chord on scale degree deg: its tones (MIDI pitch classes, absolute), 3 or 4 of them; count */
int en_chord_tones(uint32_t pool, int root, int deg, int *pcs);
/* voice leading: new pad notes for the tones, each voice moving as little as possible, all in lo..hi */
void en_voice_lead(const int *from, const int *pcs, int ntones, int *to, int lo, int hi);
const char *en_chord_name(const int *pcs, int n, char *buf);   /* "Em7", "Dsus4", "C" ... */

/* the pieces: recipes for every parameter (Tune and MIDI out included, but they are the player's) */
#define EN_NPIECES 8
#define EN_NERAS 4                             /* the pieces in pairs: piece i is of era i / 2 */
const char *en_piece_name(int i);
const char *en_era_name(int era);
void en_piece(int i, int16_t *par, uint16_t *pool);

#ifdef EN_HOST
/* the host's render harness (tests/host/render.c): what the output stage saw, before the soft limiter */
typedef struct {
    float pre_max;                               /* the largest |x| into the tanh */
    uint32_t sat, nonfinite, denorm;             /* samples past 1.0 into it (deep in its knee); NaN or inf; subnormal */
    /* the era's cuts (tools/metrics.py, "cuts on the grid"): how many, how many started off the grid (by more than 1 ms
     * from a 32nd), and, a bar each (to 1024 bars), the 32nds of the bar where a cut started */
    uint32_t frames, cuts, cuts_off_grid, nbars;
    float fake_load;                             /* > 0: the guard sees this load (of a block) instead of timing it */
    uint32_t drum_mute;                          /* (v2.4.2) bit d: drum voice d silent (0 kick, 1 closed hat, 2 snare / open hat) */
    uint32_t guard_max;                          /* the guard's most steps set aside */
    uint32_t steps;                              /* (v2.4.3) the sixteenths played: the clock, Slow's tempo */
    uint32_t tstop_jumps, rep_starts;            /* v2.3: Slow's reading jumped (a re-catch); LIVE's repeats begun */
    uint32_t bar_cuts[1024];
} en_host_stats_t;
extern en_host_stats_t en_host;
#endif
