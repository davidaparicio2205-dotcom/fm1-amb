/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 David (davidaparicio2205-dotcom): the four eras (pad colours, chorus, phaser, gated room,
 * bell stutter, the bass's swell, the fixed kick) */
/* The instrument (amb.h). One compilation unit, -O2. */
#include "amb.h"
#include "fastmath.h"

#if defined EN_HOST || defined PLAT_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const EN_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const EN_MODE_NAME[EN_NMODES] = {"Ionian", "Dorian", "Phrygian", "Lydian", "Mixolyd.", "Aeolian",
                                             "Pent maj", "Pent min"};
#define B(a, b, c, d, e, f, g) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g))
const uint16_t EN_MODE_POOL[EN_NMODES] = {
    B(0, 2, 4, 5, 7, 9, 11), B(0, 2, 3, 5, 7, 9, 10), B(0, 1, 3, 5, 7, 8, 10), B(0, 2, 4, 6, 7, 9, 11),
    B(0, 2, 4, 5, 7, 9, 10), B(0, 2, 3, 5, 7, 8, 10), B(0, 2, 4, 7, 9, 9, 9),  B(0, 3, 5, 7, 10, 10, 10)};
#undef B
const uint8_t EN_LOOP_LEN[EN_NLOOP] = {13, 17, 23, 29};
const uint8_t EN_DRUM_N[EN_NDRUM] = {16, 16, 16};

static const en_param_t PARAMS[P_NPARAMS] = {
    {"Pad", 0, 100, 60},      {"Bells", 0, 100, 65},    {"Bass", 0, 100, 45},     {"Pulse", 0, 100, 40},
    {"Density", 0, 100, 40},  {"Evolve", 0, 100, 35},   {"Drift", 0, 100, 25},    {"Pattern", 0, 7, 2},
    {"Echo", 0, 100, 45},     {"Echo time", 0, 5, 3},   {"Reverb", 0, 100, 65},   {"Size", 0, 100, 80},
    {"Bright", 0, 100, 40},   {"Swell", 0, 100, 60},    {"Bell tone", 0, 100, 50}, {"Motion", 0, 100, 50},
    {"Tune", -50, 50, 0},     {"MIDI out", 0, 1, 1},    {"Tempo", 30, 120, 72},   {"Root", 0, 11, 2},
    {"Mode", 0, EN_NMODES - 1, 1}, {"Bell oct", -2, 2, 0}, {"Pad tone", 0, 3, 0},
    {"Bass oct", -1, 1, 0},   {"Glide", 0, 100, 20},    {"Fifth", 0, 100, 35},
    {"Swing", 0, 100, 0},     {"Hats", 0, 100, 50},
    {"Chorus", 0, 100, 0},    {"Phaser", 0, 100, 0},    {"Glitch", 0, 100, 0},    {"Room", 0, 100, 0},
    {"Trim", -12, 12, 0},
    {"HP", 0, 100, 0},        {"LP", 0, 100, 100},      {"Res", 0, 100, 20},      {"Drive", 0, 100, 0},
    {"Cutoff", -50, 50, 0},   {"Width", 0, 100, 50},    {"Air", 0, 100, 0},       {"Attack", -50, 50, 0},
    {"Decay", -50, 50, 0},    {"Metal", 0, 100, 0},     {"Spread", 0, 100, 50},
    {"Drive", 0, 100, 0},     {"Cutoff", 0, 100, 100},  {"Sub", -50, 50, 0},      {"Grain", 0, 100, 0},
    {"Kick", -50, 50, 0},     {"Snare", -50, 50, 0},    {"Hat decay", -50, 50, 0}, {"Crush", 0, 100, 0},
    {"Cuts", 0, 100, 0},      {"Cut style", 0, EN_NERAS - 1, 0},
    {"Repeat", 0, 4, 0},      {"Slow", 0, 100, 0},      {"Wash", 0, 100, 0},      {"DJ filter", -50, 50, 0},
    {"Low", -30, 30, 0},      {"Low mid", -30, 30, 0},  {"High mid", -30, 30, 0}, {"High", -30, 30, 0},
    {"Low Hz", 0, 12, 4},     {"Low mid Hz", 8, 28, 16}, {"High mid Hz", 28, 46, 39}, {"High Hz", 42, 52, 48},
    {"Voice", 0, EN_NBV - 1, 0},
};
const uint16_t EN_EQ_HZ[EN_EQ_NHZ] = {40, 45, 50, 56, 63, 71, 80, 90, 100, 112, 125, 140, 160, 180, 200, 224, 250, 280,
                                      315, 350, 400, 450, 500, 560, 630, 710, 800, 900, 1000, 1120, 1250, 1400, 1600,
                                      1800, 2000, 2240, 2500, 2800, 3000, 3500, 4000, 4500, 5000, 5600, 6300, 7100,
                                      8000, 9000, 10000, 11200, 12500, 14000, 16000};
const en_param_t *en_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }

/* the pieces: eight recipes for the whole garden (the FM-1's PRESETS, the web app's cards), two an era
 * (docs/ERA_BIBLE.md: what each era is after, and why each value). Tune and MIDI out are taken from here by neither:
 * they belong to the player, not the piece.
 * PT the pad's colour: 0 Rhodes, 1 Voices, 2 Strings, 3 Formant. Pat the groove (0 none, 1 heartbeat, 2 half-time,
 * 3 '80s pop, 4 four on the floor, 5 UK dance, 6 two-step, 7 broken). BO the bass's octave. Cho Pha Gli Roo: chorus,
 * phaser, the bells' glitch, the snare's gated room. Trm: the piece's level, dB (the eight within 2 dB of each other)
 *                   Pad Bel Bas Pul  Den Evo Dri Pat  Ech ET Rev Siz  Bri Swe Ton Mot  Tun MI Tem Rt Md Oc  PT BO Gli Fif  Swi Hat  Cho Pha Gli Roo  Trm */
static const struct {
    const char *name;
    int8_t v[P_NPARAMS];
} PIECES[EN_NPIECES] = {
    /* era 1, after dark: monochrome, intimate; Juno chorus and a guitar's phaser on the pad, a heartbeat */
    {"Monochrome",   {60, 34, 44, 26, 25, 20, 70, 1, 58, 4, 78, 86, 30, 80, 30, 45, 0, 1, 64, 9, 5, 0, 1, 0, 30, 15, 0, 25, 55, 45, 0, 0, -5}},
    {"Night Bus",    {54, 40, 50, 42, 35, 30, 55, 3, 54, 3, 66, 78, 38, 65, 40, 45, 0, 1, 90, 9, 1, 0, 2, 0, 25, 10, 0, 40, 60, 30, 0, 45, 4}},
    /* era 2, the long glow: big pads, soft piano, neon haze (the two pieces the player likes best: kept) */
    {"Pale Piano",   {55, 20, 30, 0, 20, 25, 60, 0, 50, 3, 90, 95, 55, 80, 30, 60, 0, 1, 66, 5, 3, 0, 0, 0, 20, 35, 0, 30, 0, 0, 0, 0, -6}},
    {"Neon Fog",     {60, 34, 48, 36, 35, 35, 45, 3, 50, 2, 74, 82, 46, 70, 45, 65, 0, 1, 84, 0, 0, 0, 1, 0, 20, 10, 0, 40, 0, 0, 0, 0, -1}},
    /* era 3, clean signal: a formant choir floating, then the machine; soft synth strings */
    {"Glass Choir",  {62, 30, 42, 26, 30, 45, 50, 2, 42, 3, 62, 72, 52, 60, 35, 85, 0, 1, 72, 7, 4, -1, 3, 0, 30, 10, 0, 30, 30, 0, 25, 0, 4}},
    {"Glitch Garden", {48, 52, 44, 40, 55, 55, 30, 5, 45, 1, 48, 58, 56, 40, 22, 80, 0, 1, 112, 2, 1, -1, 2, 0, 15, 10, 30, 35, 20, 0, 70, 0, 6}},
    /* era 4, cut and paste: fragments, two-step garage, cold electronics, uneasy bells */
    {"Fragments",    {38, 46, 50, 34, 45, 75, 25, 7, 55, 5, 55, 70, 46, 30, 22, 90, 0, 1, 100, 6, 2, -1, 1, 0, 55, 10, 0, 35, 0, 0, 55, 0, 6}},
    {"Static Folk",  {42, 40, 52, 42, 55, 85, 20, 6, 48, 2, 48, 58, 50, 40, 35, 95, 0, 1, 112, 4, 7, 0, 3, 0, 40, 10, 55, 35, 25, 0, 45, 0, 8}},
};

/* the era's cuts, a piece (docs/ERA_BIBLE.md: the cuts) */
static const int8_t PIECE_CUTS[EN_NPIECES] = {10, 20, 8, 10, 30, 45, 55, 60};   /* the quiet ones <= 10 */
static const char *const ERA_NAME[EN_NERAS] = {"After Dark", "Long Glow", "Clean Signal", "Cut & Paste"};
const char *en_era_name(int e) { return ERA_NAME[(unsigned)e < EN_NERAS ? e : 0]; }

const char *en_piece_name(int i) { return PIECES[(unsigned)i < EN_NPIECES ? i : 0].name; }
void en_piece(int i, int16_t *par, uint16_t *pool)
{
    int p;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < P_NPARAMS; p++)              /* the v2 settings: their defaults (today's sound), the piece's cuts */
        par[p] = p <= P_TRIM ? PIECES[i].v[p] : PARAMS[p].def;
    par[P_CUTS] = PIECE_CUTS[i];
    par[P_CUTSTYLE] = (int16_t)(i / 2);
    *pool = EN_MODE_POOL[PIECES[i].v[P_MODE]];
}

static const char *const PADTONE_NAME[4] = {"Rhodes", "Voices", "Strings", "Formant"};
static const char *const BVOICE_NAME[EN_NBV] = {"Bells", "Piano", "Felt"};
static const char *const PATTERN_NAME[8] = {"None", "Heart", "Half", "'80s", "Four", "UK", "2-step", "Broken"};
static const char *const ETIME_NAME[6] = {"1/4.", "1/2", "1/2.", "1 bar", "2 bars", "4 bars"};
static const float ETIME_BEATS[6] = {1.5f, 2.0f, 3.0f, 4.0f, 8.0f, 16.0f};
static const char *const REPEAT_NAME[5] = {"Off", "1/4", "1/8", "1/16", "1/32"};
static float hp_hz(float x) { return 20.0f * fm_exp2f(x * 6.6439f); }            /* 0..1: 20 Hz .. 2 kHz */
static float lp_hz(float x) { return 20000.0f * fm_exp2f(-x * 7.0589f); }        /* 0..1: 20 kHz .. 150 Hz */

static char *itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

static float drift_secs(int v) { return 20.0f * fm_exp2f((float)v * 0.039069f); }   /* 20 s .. 5 min */

void en_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    const char *s = 0;
    if (i == P_ETIME)
        s = ETIME_NAME[(unsigned)v < 6u ? v : 0];
    else if (i == P_MIDI)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_PADTONE)
        s = PADTONE_NAME[(unsigned)v < 4u ? v : 0];
    else if (i == P_PATTERN)
        s = PATTERN_NAME[(unsigned)v < 8u ? v : 0];
    else if (i == P_MODE)
        s = EN_MODE_NAME[(unsigned)v < EN_NMODES ? v : 0];
    else if (i == P_ROOT)
        s = EN_NOTE_NAME[(unsigned)v < 12u ? v : 0];
    else if (i == P_REPEAT)
        s = REPEAT_NAME[(unsigned)v < 5u ? v : 0];
    else if (i == P_CUTSTYLE)
        s = ERA_NAME[(unsigned)v < EN_NERAS ? v : 0];
    else if ((i == P_HPF || i == P_DRIVE || i == P_AIR || i == P_BDRIVE || i == P_BGRAIN || i == P_CRUSH ||
              i == P_CUTS || i == P_TSTOP || i == P_WASH) && v == 0)
        s = "Off";
    else if ((i == P_LPF || i == P_BCUT) && v == 100)
        s = "Open";
    else if (i == P_DJF && v == 0)
        s = "Flat";
    else if (i >= P_DEQ0 && i <= P_DEQ3 && v == 0)
        s = "0 dB";
    else if (i == P_BVOICE)
        s = BVOICE_NAME[(unsigned)v < EN_NBV ? v : 0];
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if (i == P_DRIFT) {
        int sec = (int)(drift_secs(v) + 0.5f);
        if (sec < 60) {
            b = itoa_s(sec, b);
            *b++ = 's';
            *b = 0;
        } else {
            b = itoa_s(sec / 60, b);
            *b++ = ':';
            *b++ = (char)('0' + sec % 60 / 10);
            *b++ = (char)('0' + sec % 10);
            *b = 0;
        }
        return;
    }
    if (i == P_SWING) {                          /* as a swing percentage: 50% (straight) .. 75% */
        b = itoa_s(50 + v / 4, b);
        *b++ = '%';
        *b = 0;
        return;
    }
    if (i >= P_DEQ0 && i <= P_DEQ3) {            /* half dB: "+3.5dB" */
        int a = v < 0 ? -v : v;
        *b++ = v < 0 ? '-' : '+';
        b = itoa_s(a / 2, b);
        *b++ = '.';
        *b++ = a & 1 ? '5' : '0';
        *b++ = 'd', *b++ = 'B';
        *b = 0;
        return;
    }
    if (i == P_HPF || i == P_LPF || (i >= P_DEQF0 && i <= P_DEQF3)) {   /* the cutoff, as heard: "120Hz", "4.2k" */
        float f = i == P_HPF ? hp_hz((float)v * 0.01f)
                  : i == P_LPF ? lp_hz((float)(100 - v) * 0.01f)
                               : (float)EN_EQ_HZ[(unsigned)v < EN_EQ_NHZ ? v : 0];
        int hz = (int)(f + 0.5f);
        if (hz < 1000) {
            b = itoa_s(hz, b);
            *b++ = 'H', *b++ = 'z';
        } else if (hz < 10000) {
            b = itoa_s(hz / 1000, b);
            *b++ = '.';
            *b++ = (char)('0' + hz / 100 % 10);
            *b++ = 'k';
        } else {
            b = itoa_s(hz / 1000, b);
            *b++ = 'k';
        }
        *b = 0;
        return;
    }
    if (i == P_DJF) {                            /* left the low-pass, right the high-pass */
        *b++ = v < 0 ? 'L' : 'H';
        *b++ = 'P';
        *b++ = ' ';
        itoa_s(v < 0 ? -v : v, b);
        return;
    }
    if ((i == P_TUNE || i == P_BOCT || i == P_BASSOCT || i == P_TRIM || i == P_PCUT || i == P_PATK || i == P_BDECAY ||
         i == P_BSUB || i == P_KICK || i == P_SNARE || i == P_HATDEC) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ------------------------------------------------------- the pure parts --- */
uint32_t en_euclid(int k, int n, int rot)
{
    /* Bjorklund's algorithm (as Toussaint's "The Euclidean Algorithm Generates Traditional Musical
     * Rhythms"): k groups "x" and n - k groups ".", the remainders folded onto the heads until at most
     * one remains. Groups are bit strings, LSB first: (bits, length). */
    uint32_t gb[32], m = 0;
    uint8_t gl[32];
    int ng, heads, tails, i, pos = 0;
    if (n <= 0 || n > 32 || k <= 0)
        return 0;
    if (k > n)
        k = n;
    for (i = 0; i < n; i++) {
        gb[i] = i < k ? 1u : 0u;
        gl[i] = 1;
    }
    ng = n;
    heads = k;
    tails = n - k;
    while (tails > 1 && heads > 0) {
        int pairs = heads < tails ? heads : tails;
        for (i = 0; i < pairs; i++) {           /* a tail onto each head */
            gb[i] |= gb[ng - pairs + i] << gl[i];
            gl[i] = (uint8_t)(gl[i] + gl[ng - pairs + i]);
        }
        if (heads > tails) {                    /* the unpaired heads become the new tails */
            tails = heads - pairs;
            heads = pairs;
        } else {
            tails -= pairs;
            heads = pairs;
        }
        ng = heads + tails;
    }
    for (i = 0; i < ng; i++) {
        uint32_t j;
        for (j = 0; j < gl[i]; j++)
            if (gb[i] >> j & 1u)
                m |= 1u << (((pos + (int)j + rot) % n + n) % n);
        pos += gl[i];
    }
    return m;
}

int en_scale(uint32_t pool, int *steps)
{
    int i, m = 0;
    pool |= 1u;
    for (i = 0; i < 12; i++)
        if (pool >> i & 1u)
            steps[m++] = i;
    return m;
}

int en_chord_tones(uint32_t pool, int root, int deg, int *pcs)
{
    static const uint8_t OFF[7] = {0, 2, 4, 6, 1, 3, 5};   /* stacked thirds, then what's left */
    int st[12], m = en_scale(pool, st), want, n = 0, i, j;
    want = m >= 6 ? 4 : 3;
    deg = ((deg % m) + m) % m;
    for (i = 0; i < 7 && n < want; i++) {
        int pc = (root + st[(deg + OFF[i]) % m]) % 12, dup = 0;
        for (j = 0; j < n; j++)
            dup |= pcs[j] == pc;
        if (!dup)
            pcs[n++] = pc;
    }
    return n;
}

static int nearest(int from, int pc, int lo, int hi)    /* the note of class pc nearest from, in lo..hi */
{
    int n = from + ((pc - from) % 12 + 12) % 12;          /* at or above */
    if (n - from > 6)
        n -= 12;
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}

void en_voice_lead(const int *from, const int *pcs, int nt, int *to, int lo, int hi)
{
    static const uint8_t PERM[24][4] = {
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1},
        {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0},
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0},
        {3, 0, 1, 2}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};
    int t[4], p, v, best = 1 << 30;
    for (v = 0; v < 4; v++)
        t[v] = pcs[v < nt ? v : 0];                        /* three tones: the root doubled */
    for (p = 0; p < 24; p++) {
        int c = 0, n[4], a, b;
        for (v = 0; v < 4; v++) {
            n[v] = nearest(from[v], t[PERM[p][v]], lo, hi);
            c += n[v] > from[v] ? n[v] - from[v] : from[v] - n[v];
        }
        for (a = 0; a < 4; a++)                            /* no two voices on one note */
            for (b = a + 1; b < 4; b++)
                if (n[a] == n[b])
                    c += 40;
        if (c < best) {
            best = c;
            for (v = 0; v < 4; v++)
                to[v] = n[v];
        }
    }
}

const char *en_chord_name(const int *pcs, int n, char *buf)
{
    uint32_t iv = 0;
    int i, k = 0, third, fifth;
    const char *q = "", *r = EN_NOTE_NAME[pcs[0] % 12];
    for (i = 1; i < n; i++)
        iv |= 1u << ((pcs[i] - pcs[0] + 12) % 12);
    third = iv >> 4 & 1u ? 4 : iv >> 3 & 1u ? 3 : 0;
    fifth = iv >> 7 & 1u ? 7 : iv >> 6 & 1u ? 6 : iv >> 8 & 1u ? 8 : 0;
    if (third == 4) {
        q = fifth == 8 ? "aug" : iv >> 11 & 1u ? "M7" : iv >> 10 & 1u ? "7" : iv >> 9 & 1u ? "6"
            : iv >> 2 & 1u ? "add9" : "";
    } else if (third == 3) {
        if (fifth == 6)
            q = iv >> 10 & 1u ? "m7b5" : iv >> 9 & 1u ? "dim7" : "dim";
        else
            q = iv >> 10 & 1u ? "m7" : iv >> 11 & 1u ? "mM7" : iv >> 9 & 1u ? "m6" : iv >> 2 & 1u ? "madd9" : "m";
    } else {
        q = iv >> 5 & 1u ? (iv >> 10 & 1u ? "7sus4" : "sus4") : iv >> 2 & 1u ? "sus2" : "5";
    }
    while (*r)
        buf[k++] = *r++;
    while (*q)
        buf[k++] = *q++;
    buf[k] = 0;
    return buf;
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_POOL, C_PLAY, C_NEXT, C_FREEZE, C_SEED, C_PANIC, C_CLOCK, C_REGROW, C_LIVE, C_LAMT, C_EQG, C_EQF, C_DUCK,
       C_HOLD };
#define QN 128u                                 /* a piece change posts ~62 */
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t c, int a, int b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;                                   /* full: dropped (never, at the UI's rate) */
    q[w % QN] = c << 24 | ((uint32_t)a & 0xFFu) << 16 | ((uint32_t)b & 0xFFFFu);
    BARRIER();
    q_w = w + 1;
}
void en_set(int p, int v) { post(C_SET, p, v); }
void en_pool(uint32_t pool) { post(C_POOL, 0, (int)(pool & 0xFFFu)); }
void en_play(int on) { post(C_PLAY, on, 0); }
void en_next(void) { post(C_NEXT, 0, 0); }
void en_freeze(int on) { post(C_FREEZE, on, 0); }
void en_seed(uint32_t s) { post(C_SEED, 0, (int)(s & 0xFFFFu)); }
void en_panic(void) { post(C_PANIC, 0, 0); }
void en_clock(int msg) { post(C_CLOCK, msg, 0); }
void en_regrow(void) { post(C_REGROW, 0, 0); }
void en_live_key(int act) { post(C_LIVE, act + 1, 0); }
void en_live_keys(int act, int slow) { post(C_LIVE, act + 1, slow); }
void en_live_amt(int which, int v) { post(C_LAMT, which, v); }
void en_duck(void) { post(C_DUCK, 0, 0); }
void en_hold(int on) { post(C_HOLD, on != 0, 0); }
void en_eq(int band, int gain_hdb, int hz)
{
    post(C_EQG, band & 3, gain_hdb < -EN_EQ_MAX ? -EN_EQ_MAX : gain_hdb > EN_EQ_MAX ? EN_EQ_MAX : gain_hdb);
    post(C_EQF, band & 3, hz < 20 ? 20 : hz > 20000 ? 20000 : hz);
}
static void eq_target(int b, int which, int v);
static void deq_target(int b, int which, int v);
static void live_key(int act, int slow);
static int16_t live_amt[2] = {100, 0};

/* -------------------------------------------------------------- state --- */
volatile uint8_t en_playing, en_frozen, en_ext;
volatile uint8_t en_chord[EN_NPAD], en_chord_root, en_chord_n;
volatile float en_drift, en_pad_level, en_bass_level;
volatile uint8_t en_loop_pos[EN_NLOOP];
volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];
volatile float en_loop_glow[EN_NLOOP];
volatile uint8_t en_drum_pos[EN_NDRUM];
volatile uint32_t en_drum_pat[EN_NDRUM];
volatile float en_drum_glow[EN_NDRUM];
volatile float en_snare_glow;
volatile uint32_t en_bars;
volatile float en_arc;
volatile uint8_t en_pulse_rest;
volatile uint8_t en_pad_note[EN_NPAD];
volatile float en_pad_amp[EN_NPAD];

#ifdef EN_HOST
en_host_stats_t en_host;
#endif
#ifndef HL_V22                                   /* the null test's switch: v2.3's and v2.4's chosen sound changes off */
#define HL_V22 0
#endif
#define KICK_GAIN (1.25f * 1.4125f * 1.2589f)    /* (v2.2's 1.25, +3 dB; and +2 dB for what the soft clip takes) */
#define KICK_H2 0.7f                             /* (v2.2's 0.4; 0.8 lifted Static Folk's kick to 87 Hz) */
#define KICK_CLICK 0.35f                         /* the click's level, a full-strength hit */
#define KICK_CLICK_DEC 0.99247f                  /* exp(-1 / (3 ms)) a sample */
/* v2.4.2, the kit's balance (measured, each voice alone against the mix, LUFS: v2.2's snare sat ~10 dB under the kick,
 * its hats ~30 dB under the mix, close to unheard; kick and snare are usually about as prominent as each other): the
 * kick's peaks rounded a little (a cubic soft clip: odd harmonics, what a small speaker and the ear take as the kick),
 * the snare 4 dB up, both hats 8 dB up. HL_V22: v2.2's */
#if HL_V22
#define KICK_SAT 1.0f
#define SNARE_UP 1.0f
#define HAT_UP 1.0f
#else
#define KICK_SAT 0.85f
#define SNARE_UP 1.585f
#define HAT_UP 2.512f
#endif
static int16_t par[P_NPARAMS];
int en_get(int p) { return p >= 0 && p < P_NPARAMS ? par[p] : 0; }   /* v2.4: the engine's own (the diagnostics) */
static uint32_t pool = 0xAADu;                  /* Ionian until told */
static int nsteps, steps[12];                   /* the scale */
static int deg;                                 /* the chord's scale degree */
static int chord_pcs[4], chord_nt;
static float tunefac = 1.0f;
/* v2.4.3: Slow on the Master's knob, part way, is the whole garden played slower (as a record on a slower turntable):
 * its clock and every pitch together, so the pattern stays itself, never spliced (v2.1..v2.4.2 slowed the tape after
 * the mix, which had to jump back to the live sound every second or two). 1 is as written, down to 0.5 (an octave);
 * at 95 and over the tape's crawl takes over, as Live's Slow keys. */
static float vsp = 1.0f;
static uint32_t rng = 0x9E3779B9u;

static uint32_t rnd(void)                       /* Marsaglia's xorshift (Xorshift RNGs, 2003): shifts 13, 17, 5 */
{
    uint32_t x = rng;
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    rng = x ^ (x << 5);
    return rng;
}
static float frand(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static int irand(int n) { return n > 0 ? (int)((rnd() >> 8) % (uint32_t)n) : 0; }

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (par[P_MIDI])
        en_midi_out(st, d1, d2);
}

static float mtof(float n) { return 440.0f * tunefac * vsp * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

/* a sine table: 1024 points a turn, plus one */
#define SN 1024
static float sint[SN + 1];
static inline float sine(float ph)              /* ph in turns, any value >= 0 */
{
    float x = (ph - (float)(int)ph) * (float)SN;
    int i = (int)x;
    float f = x - (float)i;
    return sint[i] + (sint[i + 1] - sint[i]) * f;
}

/* ------------------------------------------------- slow random motion --- */
#define NMOD 9                                  /* 0..5 the pads', 6..8 the echo's */
#define NMOD_PAD 6
static struct {
    float v, tgt, rate;
    uint32_t left;                              /* samples until a new target */
} mod[NMOD];

static void mods_step(uint32_t n)
{
    int i;
    for (i = 0; i < NMOD; i++) {
        if (mod[i].left <= n) {
            float secs = 7.0f + 33.0f * frand();
            mod[i].tgt = frand() * 2.0f - 1.0f;
            mod[i].left = (uint32_t)(secs * EN_SR);
            mod[i].rate = (float)n / (secs * EN_SR * 0.5f);
        } else {
            mod[i].left -= n;
        }
        mod[i].v += (mod[i].tgt - mod[i].v) * fm_minf(mod[i].rate, 1.0f);
    }
}
static float motion;                            /* 0..1: Motion */

/* ---------------------------------------------------------------- pad --- */
/* Breathing voices, as the sung tape loops of Music for Airports' "2/1": each voice swells in, hangs
 * and fades on its own cycle (unequal lengths, set by Swell), taking its note of the chord as it
 * starts, so the chord forms and dissolves rather than sitting there. The timbre: two saws a few
 * cents apart through two formant band-passes, a vowel that Bright moves from "oo" through "ah" to
 * "eh", with a little of the first formant's low-pass for body. */
typedef struct {
    float ph[2], inc[2];
    float note, target;                         /* MIDI: the note of this breath, the next one's */
    float t, rate, peak, amp;                   /* t 0..1 through the breath, per 32 samples */
    float ic[4];                                /* the two filters' states */
    float c1[4], c2[4];                         /* their coefficients: a1, a2, a3, k */
    float vib, pan;
    float hf;                                   /* a handoff's fade: 1 normal */
    uint8_t midi_note, hand;                    /* hand: 1 fading out of the old key, 2 into the new */
    uint8_t voices;                             /* this breath's colour: 0 Rhodes, 1 Voices, 2 Strings, 3 Formant */
} pad_t;
static pad_t pad[EN_NPAD];
static float pad_gate, pad_gain, pad_vol, bright, swell;
static const float PAD_PAN[EN_NPAD] = {-0.55f, -0.18f, 0.18f, 0.55f};
static const float BREATH[EN_NPAD] = {1.0f, 1.21f, 1.43f, 1.67f};    /* unequal cycles, as 2/1's 12..20 s loops */
static const float START_T[EN_NPAD] = {0.0f, 0.9f, 0.82f, 0.95f};    /* the first breaths overlap */
static const float VOWEL[4][2] = {{320.0f, 800.0f}, {480.0f, 900.0f}, {730.0f, 1090.0f}, {530.0f, 1840.0f}};
static float arcm;                              /* the slow arc, -1 sparse .. +1 full, times Motion */

static float patk_r = 0.4f;                     /* Attack: the breath's rise, a part of it (0.4: as before) */
static float breath(float t);
static float breath_a(float t)                  /* the breath with Attack's rise: hang 0.15, then the fall to 0.9 */
{
    float r = patk_r, f = 0.75f - r;
    if (t < r)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t / r);
    if (t < r + 0.15f)
        return 1.0f;
    if (t < 0.9f)
        return 0.5f + 0.5f * fm_cosf(FM_PI * (t - r - 0.15f) / f);
    return 0.0f;
}
#define BREATH(t) (par[P_PATK] ? breath_a(t) : breath(t))
static float breath(float t)                    /* rise, hang, fall, a short rest */
{
    if (t < 0.4f)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t * 2.5f);
    if (t < 0.55f)
        return 1.0f;
    if (t < 0.9f)
        return 0.5f + 0.5f * fm_cosf(FM_PI * (t - 0.55f) * (1.0f / 0.35f));
    return 0.0f;
}

static void svf_coefs(float *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 40.0f, 16000.0f) * (1.0f / EN_SR));
    c[0] = 1.0f / (1.0f + g * (g + k));
    c[1] = g * c[0];
    c[2] = g * c[1];
    c[3] = k;
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2);
static void pad_breathe(pad_t *v, int i)        /* a new breath: its length, its strength, its note */
{
    float secs = (4.0f + 0.12f * swell) * BREATH[i] * (0.85f + 0.3f * frand());
    v->rate = 32.0f / (secs * EN_SR);
    v->peak = 0.6f + 0.4f * frand();
    if (en_playing && v->midi_note)
        midi(0x80, v->midi_note, 0);
    v->note = v->target;
    v->voices = (uint8_t)par[P_PADTONE];
    v->midi_note = (uint8_t)v->target;
    if (en_playing)
        midi(0x90, v->midi_note, (uint32_t)(50.0f + 40.0f * v->peak));
}

/* a new key (piece, root, scale): the voices still singing the old one fade out in about a second and
 * breathe again on the new chord; a voice at rest just takes its new note. Chord drift doesn't do
 * this: there the old notes are meant to hang over */
#define HAND_STEP (32.0f / (1.0f * EN_SR))
static void pad_handoff(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->amp > 0.002f && ((float)v->midi_note != v->target || v->voices != par[P_PADTONE]))
            v->hand = 1;
        else if (!v->hand)
            v->note = v->target;
    }
}

/* a chord change: a voice singing a note the new chord doesn't have fades out in about a second and
 * breathes in on its new note; a voice on a shared note holds it to the end of its breath */
static void pad_leave(void)
{
    int i, k;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        int pc = v->midi_note % 12, shared = 0;
        for (k = 0; k < chord_nt; k++)
            shared |= chord_pcs[k] == pc;
        if (v->amp > 0.002f && !shared && !v->hand)
            v->hand = 1;
        else if (v->amp <= 0.002f && !v->hand)
            v->note = v->target;
    }
}

static void pad_coefs(pad_t *v, int i)          /* every 32 samples: the breath, pitch, the vowel */
{
    float f, vw, f1, f2;
    int a;
    if (v->hand == 1) {                         /* out of the old key */
        v->hf -= HAND_STEP;
        if (v->hf <= 0.0f) {
            v->hf = 0.0f;
            v->hand = 2;
            v->t = 0.15f;                       /* a breath already rising, on the new chord */
            pad_breathe(v, i);
        }
    } else if (v->hand == 2) {                  /* into the new */
        v->hf += HAND_STEP * 0.6f;
        if (v->hf >= 1.0f) {
            v->hf = 1.0f;
            v->hand = 0;
        }
    }
    v->t += v->rate;
    if (v->t >= 1.0f) {
        v->t -= 1.0f;
        pad_breathe(v, i);
    }
    v->vib += (4.6f + 0.4f * (float)i) * 32.0f / EN_SR;
    if (v->vib >= 1.0f)
        v->vib -= 1.0f;
    f = mtof(v->note + 0.08f * motion * mod[i].v);                          /* a slow drift, as tape */
    if (v->voices == 2) {                       /* Strings: two saws 8 cents apart, through a gentle low-pass */
        v->inc[0] = f * 0.99539f * (1.0f / EN_SR);
        v->inc[1] = f * 1.00463f * (1.0f / EN_SR);
        if (par[P_PWIDTH] != 50) {               /* Width: the saws' detune, 0 .. 16 cents */
            float w = (float)par[P_PWIDTH] * 0.02f;
            v->inc[0] = f * (1.0f - 0.00461f * w) * (1.0f / EN_SR);
            v->inc[1] = f * (1.0f + 0.00463f * w) * (1.0f / EN_SR);
        }
        svf_coefs(v->c1, 520.0f * fm_exp2f(bright * 0.02f + 0.5f * arcm + 0.4f * BREATH(v->t)), 1.1f);
        return;
    }
    v->inc[0] = f * 0.99856f * (1.0f / EN_SR);  /* -2.5 and +2.5 cents */
    v->inc[1] = f * 1.00144f * (1.0f / EN_SR);
    if (par[P_PWIDTH] != 50) {
        float w = (float)par[P_PWIDTH] * 0.02f;
        v->inc[0] = f * (1.0f - 0.00144f * w) * (1.0f / EN_SR);
        v->inc[1] = f * (1.0f + 0.00144f * w) * (1.0f / EN_SR);
    }
    if (v->voices == 3) {                       /* Formant: a vowel that wanders on its own, two narrow resonances */
        float w = fm_clampf(0.5f + 0.45f * mod[(i + 1) % NMOD_PAD].v + 0.25f * arcm + (bright - 50.0f) * 0.004f, 0.0f, 1.0f) * 2.999f;
        a = (int)w;
        w -= (float)a;
        f1 = VOWEL[a][0] + (VOWEL[a + 1][0] - VOWEL[a][0]) * w;
        f2 = VOWEL[a][1] + (VOWEL[a + 1][1] - VOWEL[a][1]) * w;
        svf_coefs(v->c1, f1 * (1.0f + 0.04f * (float)i), 0.16f);
        svf_coefs(v->c2, f2 * (1.0f - 0.03f * (float)i), 0.14f);
        return;
    }
    vw = fm_clampf((float)bright * 0.01f + 0.25f * arcm + 0.2f * motion * mod[(i + 2) % NMOD_PAD].v, 0.0f, 1.0f) * 2.999f;
    a = (int)vw;
    vw -= (float)a;
    f1 = VOWEL[a][0] + (VOWEL[a + 1][0] - VOWEL[a][0]) * vw;
    f2 = VOWEL[a][1] + (VOWEL[a + 1][1] - VOWEL[a][1]) * vw;
    svf_coefs(v->c1, f1 * (1.0f + 0.03f * (float)i), 0.45f);
    svf_coefs(v->c2, f2 * (1.0f - 0.02f * (float)i), 0.3f);
}

static inline float blep_saw(float t, float dt)
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t / dt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) / dt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* ------------------------------------------------------------------ bass --- */
static struct {
    float ph, inc, note, target, amp, sw;       /* sw: the swell at a chord change, 0.25 .. 1 */
    int32_t dip;                                /* samples left of the dip before the swell */
    uint8_t midi_note, rest;                    /* rest: sitting this chord out */
} bass = {.sw = 1.0f};
static float bass_vol, glide_k = 1.0f / (0.25f * EN_SR);      /* glide_k: 1 / the glide's time in samples */
static inline float softclip(float x)            /* a cubic soft clip: x - 4x^3/27, 1 at |x| >= 1.5 (no division) */
{
    x = fm_clampf(x, -1.5f, 1.5f);
    return x * (1.0f - 0.148148f * x * x);
}

/* ----------------------------------------------------------------- bells --- */
#define NBELL 6
typedef struct {
    float cph, mph, cinc, minc, amp, adec, idx, idec, att, gl, gr;
    float rs;                                   /* its send to the plate (0.7; a Long Glow shimmer's more) */
    int32_t wait;
    uint8_t on, note, loop;
    uint8_t voice;                               /* (v2.3) EN_BV_*: the voice it was struck with */
} bell_t;
static bell_t bell[NBELL];
static float bell_vol, btone;
/* v2.3, the bells' other voices (P_BVOICE): a piano, and a felt piano, played by the same loops an octave lower.
 * Additive: four partials of a string (stretched by its stiffness, f_n = n f (1 + B n^2 / 2)), each falling in two
 * stages (the prompt sound, then the aftersound), the higher ones and the higher notes sooner; a second string a
 * little sharp beating against the first; the hammer a short burst of low-passed noise (the felt's softer, darker,
 * longer: the mechanism heard). Its own state, the strike's (bell_t keeps the rest) */
#define PN_N 4
#ifndef PN_GAIN
#define PN_GAIN 2.9f                             /* as loud as the bells (the renders' loudness, the eight pieces) */
#endif
typedef struct {
    float ph[PN_N], inc[PN_N], as[PN_N], af[PN_N], ds[PN_N], df[PN_N];   /* phases, increments, the two stages' levels
                                                  * and their decays (log2, a sample) */
    float ph2, inc2;                             /* the second string */
    float hn, hd, hk, hz;                        /* the hammer: its level, decay, low-pass, state */
    float ar, a1;                                /* the strike's rise; the first partial's level at the strike */
} pn_t;
static pn_t pn[NBELL];
static int8_t loop_note[EN_NLOOP][EN_LOOP_MAX];
static uint8_t loop_vel[EN_NLOOP][EN_LOOP_MAX], loop_pos[EN_NLOOP];
static const uint8_t LOOP_BASE[EN_NLOOP] = {72, 67, 79, 62};     /* each loop's register */
static const float LOOP_PAN[EN_NLOOP] = {-0.6f, 0.35f, 0.7f, -0.25f};
static const float RATIO[5] = {1.0f, 2.0f, 3.0f, 3.5f, 4.77f};

/* ----------------------------------------------------------------- pulse --- */
typedef struct {
    float ph, inc, inc_end, amp, adec, idx, x1, x2, att, pend;
    uint32_t mph[4];                            /* the hats' four square waves, integer phases (the sign bit is the wave) */
    int32_t wait;                               /* swing: samples until a hit that waits (pend: its velocity) */
    uint8_t on, note, snare, pkind;             /* snare: the second voice rings as a snare, not an open hat */
} drum_t;
static drum_t drum[EN_NDRUM];
static uint8_t drum_pos[EN_NDRUM];
static uint32_t drum_pat[EN_NDRUM];
static float pulse_vol, swing, hat_f = 0.9f, hat_open = 0.42f;
static float step_len, pulse_left;               /* a sixteenth, in samples; to the next MIDI clock pulse */
static uint32_t noise = 22222u;
static const uint8_t DRUM_GM[EN_NDRUM] = {36, 42, 46};          /* kick, closed hat, open hat */
/* the hats' metal: four square waves at the 808's inharmonic ratios (Hz / EN_SR) */
/* (as 32-bit phase steps: 304.4, 369.6, 522.7 and 800 Hz, f / 44100 * 2^32) */
static const uint32_t HAT_INC[4] = {29645987u, 35995916u, 50906562u, 77913238u};

/* ------------------------------------------------------------------ space --- */
static float echo_send, rev_send, echo_len, echo_len_t, echo_fb = 0.55f, trim = 1.0f;
/* colour (the Colour page): the pad's chorus and phaser, the snare's gated room (render_room), 0..1 */
#define CH_N 512                                 /* the chorus's delays: 11.6 ms a side */
static float ch_buf[2][CH_N];
static float chorus, phaser, room;
static int32_t gate_hold;                        /* samples the room's gate stays open */
static void room_init(void);
static void tame_init(void);
static float rev_in_gain = 1.0f;                /* falls to 0 while frozen */

/* -------------------------------------------------------------- harmony --- */
static void scale_set(void)
{
    nsteps = en_scale(pool, steps);
}

static int bell_note(int l, int off)            /* a loop slot's note, from the chord's degree */
{
    int d = deg + off, oct = d / nsteps, s = steps[d % nsteps], base, root = par[P_ROOT], n;
    base = LOOP_BASE[l] - ((LOOP_BASE[l] - root) % 12 + 12) % 12;   /* the root at or below the register */
    n = base + s + 12 * oct + 12 * par[P_BOCT];
    while (n > 103)
        n -= 12;
    while (n < 36)
        n += 12;
    return n;
}

static void pad_retarget(void)                  /* the chord's tones to the four voices */
{
    int from[4], to[4], i;
    chord_nt = en_chord_tones(pool, par[P_ROOT], deg, chord_pcs);
    for (i = 0; i < EN_NPAD; i++)
        from[i] = (int)(pad[i].target + 0.5f);
    en_voice_lead(from, chord_pcs, chord_nt, to, 48, 77);
    for (i = 0; i < EN_NPAD; i++) {             /* each voice takes its note at its next breath */
        pad[i].target = (float)to[i];
        en_chord[i] = (uint8_t)to[i];
    }
    en_chord_root = (uint8_t)chord_pcs[0];
    en_chord_n = (uint8_t)chord_nt;
}

static void bass_to(int pc)
{
    int n = 31 + (pc + 5) % 12 + 12 * par[P_BASSOCT];   /* G1..F#2, deeper than before; an octave down or up */
    bass.target = (float)n;
    if (en_playing && bass.midi_note != n) {
        midi(0x82, bass.midi_note, 0);
        midi(0x92, (uint32_t)n, 80);
    }
    bass.midi_note = (uint8_t)n;
}

static float drift_left, drift_total, evolve;   /* evolve: Evolve, 0..1 */
static uint8_t change_pending, fifth_done;

static void drift_reset(void)
{
    drift_total = drift_secs(par[P_DRIFT]) * (0.7f + 0.6f * frand()) * EN_SR;
    drift_left = drift_total;
    fifth_done = 0;
}

static void chord_change(void)                  /* to another degree: the near, strong moves first */
{
    static const float W7[7] = {4.0f, 2.0f, 1.0f, 3.0f, 3.0f, 3.0f, 0.4f};
    float w[12], sum = 0.0f, r;
    int i;
    for (i = 0; i < nsteps; i++) {
        w[i] = i == deg ? 0.0f : nsteps == 7 ? W7[i] : i == 0 ? 3.0f : 1.5f;
        sum += w[i];
    }
    r = frand() * sum;
    for (i = 0; i < nsteps; i++) {
        r -= w[i];
        if (r <= 0.0f && w[i] > 0.0f)
            break;
    }
    if (i >= nsteps)
        i = deg == 0 ? (nsteps > 1 ? 1 : 0) : 0;
    deg = i;
    pad_retarget();
    pad_leave();
    bass.dip = (int32_t)(0.15f * EN_SR);        /* the bass breathes with the change: a dip, then the swell */
    bass_to(chord_pcs[0]);
    /* Evolve: the bass sometimes sits a chord out, more often when the arc is sparse */
    bass.rest = frand() < evolve * 0.1f + 0.25f * fm_maxf(-arcm, 0.0f);
    drift_reset();
}

/* ------------------------------------------------------------- the loops --- */
static int rand_offset(void)                    /* scale steps above the chord's degree */
{
    if (frand() < 0.72f) {                      /* a chord tone, sometimes an octave up */
        int o = 2 * irand(chord_nt);
        return o + (frand() < 0.3f ? nsteps : 0);
    }
    return 1 + 2 * irand(3);                    /* a passing note: the 2nd, 4th or 6th */
}

static int loop_count(int l)
{
    int i, c = 0;
    for (i = 0; i < EN_LOOP_LEN[l]; i++)
        c += loop_note[l][i] >= 0;
    return c;
}

static int loop_target(void)                    /* 0..5 notes: Density, swelled and thinned by the arc */
{
    float d = (float)par[P_DENSITY] * 0.05f * (1.0f + 0.8f * arcm);
    return (int)(fm_clampf(d, 0.0f, 5.0f) + frand());
}
static uint8_t loop_rest[EN_NLOOP];             /* this pass: silent (Evolve) */

static void loop_add(int l)
{
    int len = EN_LOOP_LEN[l], i, s;
    for (i = 0; i < 8; i++) {
        s = irand(len);
        if (loop_note[l][s] < 0) {
            loop_note[l][s] = (int8_t)rand_offset();
            loop_vel[l][s] = (uint8_t)(50 + irand(50));
            return;
        }
    }
}

static int loop_pick(int l)                     /* a random sounding slot, -1 none */
{
    int len = EN_LOOP_LEN[l], i, s = irand(len);
    for (i = 0; i < len; i++, s = (s + 1) % len)
        if (loop_note[l][s] >= 0)
            return s;
    return -1;
}

static void loop_publish(int l)
{
    int i;
    for (i = 0; i < EN_LOOP_MAX; i++)
        en_loop_note[l][i] = i < EN_LOOP_LEN[l] ? loop_note[l][i] : -1;
}

static void loop_regrow(int l)
{
    int i, n = loop_target();
    for (i = 0; i < EN_LOOP_MAX; i++)
        loop_note[l][i] = -1;
    for (i = 0; i < n; i++)
        loop_add(l);
    loop_publish(l);
}

static void loop_pass(int l)                    /* the end of a pass: grow, prune, evolve */
{
    int c = loop_count(l), t = loop_target(), s;
    for (; c < t; c++)                          /* Density: to its count by the end of a pass */
        loop_add(l);
    for (; c > t && (s = loop_pick(l)) >= 0; c--)
        loop_note[l][s] = -1;
    loop_rest[l] = frand() < evolve * 0.15f + 0.15f * fm_maxf(-arcm, 0.0f);
    if (frand() < evolve * 0.7f && (s = loop_pick(l)) >= 0) {
        if (frand() < 0.5f) {
            loop_note[l][s] = (int8_t)rand_offset();             /* another note */
        } else {
            int d = irand(EN_LOOP_LEN[l]);                       /* the same note, elsewhere */
            if (loop_note[l][d] < 0) {
                loop_note[l][d] = loop_note[l][s];
                loop_vel[l][d] = loop_vel[l][s];
                loop_note[l][s] = -1;
            }
        }
    }
    loop_publish(l);
}

/* each loop its own bell: index, decay and ratio a little apart, so the four can be told apart */
static const float LOOP_IDX[EN_NLOOP] = {1.0f, 0.55f, 1.5f, 0.8f}, LOOP_DEC[EN_NLOOP] = {1.0f, 1.35f, 0.75f, 1.6f};
static const int8_t LOOP_RAT[EN_NLOOP] = {0, 0, 1, -1};

static float bell_short = 1.0f;                 /* a stutter's strikes ring short (0.25): fewer voices at once */
/* (v2.3) a piano's strike: note n (the bells' own), the bells' t60 (with Decay and a stutter's
 * shortening in it) setting the first partial's. Bell tone: the hammer's hardness (brighter), Metal: the string's
 * stiffness (more stretched, more metallic), Spread and the stutter as the bells'. */
static void piano_strike(int i, int n, float vel, float t60)
{
    static const float LG[PN_N] = {0.0f, 1.0f, 1.585f, 2.0f};   /* log2 of the partials' numbers */
    pn_t *q = &pn[i];
    bell_t *v = &bell[i];
    const int felt = v->voice == EN_BV_FELT;
    const float reg = fm_clampf((float)(n - 60) * (1.0f / 24.0f), -1.0f, 1.0f),
                f = v->cinc,                     /* (the bell's own note) */
                B = 0.0002f + 0.0003f * fm_maxf(reg, 0.0f) + (float)par[P_METAL] * 0.00004f,
                hard = fm_clampf(0.35f + 0.5f * btone + 0.35f * vel, 0.0f, 1.2f),
                p = (felt ? 2.6f : 1.6f) - (felt ? 0.6f : 1.0f) * hard,   /* the partials' fall: 1 / n^p */
                t1 = t60 * (felt ? 0.75f : 1.35f) * fm_clampf(1.15f - 0.45f * reg, 0.5f, 1.6f);
    float sum = 0.0f;
    int k;
    for (k = 0; k < PN_N; k++) {
        const float m = (float)(k + 1), a = fm_exp2f(-p * LG[k]),
                    tn = t1 / (1.0f + 0.55f * (float)k * (1.0f + 0.5f * reg));   /* the higher, the sooner */
        q->ph[k] = 0.0f;
        q->inc[k] = f * m * (1.0f + 0.5f * B * m * m);
        {   /* warm on the FM-1's speaker: a partial above 1.8 kHz softer as it goes up (as the top bells), where a
             * pure partial pierces */
            const float fh = q->inc[k] * EN_SR, w = fh > 1800.0f ? 1800.0f / fh : 1.0f;
            if (q->inc[k] > 0.45f)
                q->inc[k] = 0.0f, q->as[k] = q->af[k] = 0.0f;   /* (above Nyquist: silent) */
            else
                q->af[k] = 0.55f * a * w * w, q->as[k] = 0.45f * a * w * w;
        }
        q->ds[k] = -9.9548f / (tn * EN_SR);      /* (log2 of each sample's decay: -60 dB in tn) */
        q->df[k] = -9.9548f / (tn * 0.16f * EN_SR);
        sum += a;
    }
    for (k = 0; k < PN_N; k++) {                 /* the strike's level: vel, whatever the hardness */
        q->af[k] *= vel / sum;
        q->as[k] *= vel / sum;
    }
    q->a1 = q->af[0] + q->as[0];
    q->ph2 = 0.25f;
    q->inc2 = q->inc[0] * 1.0007f;               /* the second string, 1.2 cents sharp */
    q->hn = vel * (felt ? 0.10f : 0.13f) * (0.6f + 0.6f * hard);
    q->hd = fm_expf(-6.9f / ((felt ? 0.03f : 0.012f) * EN_SR));
    q->hk = felt ? 0.10f : 0.32f;
    q->hz = 0.0f;
    q->ar = felt ? 0.006f : 0.03f;               /* the rise: ~4 ms felt, ~1 ms */
}
static float bell_rs = 0.7f;                    /* the next strike's plate send */
static void bell_voice(int l, int n, float vel, int32_t wait)
{
    int i, best = 0, ri;
    float lo = 9.0f, t60, p;
    bell_t *v;
    for (i = 0; i < NBELL; i++) {               /* a free voice, or the quietest */
        float a = bell[i].on ? bell[i].amp : -1.0f;
        if (a < lo) {
            lo = a;
            best = i;
        }
    }
    v = &bell[best];
    if (v->on)
        midi(0x81, v->note, 0);
    v->on = 1;
    v->note = (uint8_t)n;
    v->loop = (uint8_t)l;
    v->cph = v->mph = 0.0f;
    v->cinc = mtof((float)n) * (1.0f / EN_SR);
    ri = par[P_BTONE] * 5 / 101 + LOOP_RAT[l];
    v->minc = v->cinc * RATIO[ri < 0 ? 0 : ri > 4 ? 4 : ri];
    if (par[P_METAL])                            /* Metal: the modulator off its ratio, to +0.41: inharmonic */
        v->minc = v->cinc * (RATIO[ri < 0 ? 0 : ri > 4 ? 4 : ri] + (float)par[P_METAL] * 0.0041f);
    /* the top of the register softer: above G6 a pure partial pierces (2..6 kHz), -2 dB a semitone */
    v->amp = n > 91 ? vel * fm_db2lin(-2.0f * (float)(n - 91)) : vel;
    t60 = 4.2f - (float)(n - 60) * 0.06f;       /* the low bells ring longer */
    t60 = fm_clampf(t60, 1.6f, 5.0f) * LOOP_DEC[l] * bell_short;
    if (par[P_BDECAY])                           /* Decay: x1/2 .. x2 */
        t60 *= fm_exp2f((float)par[P_BDECAY] * 0.02f);
    v->adec = fm_expf(-6.9f / (t60 * EN_SR));
    /* Bell tone: 0 a round, nearly pure tone; 100 a long metallic clang (index in radians, as turns) */
    v->idx = (0.15f + 6.5f * btone * btone) * LOOP_IDX[l] * (0.6f + 0.4f * vel) * (1.0f / FM_TWO_PI);
    /* the high bells softer in their overtones: their sidebands land in 2..6 kHz, where FM turns harsh */
    v->idx *= fm_clampf((100.0f - (float)n) * (1.0f / 32.0f), 0.3f, 1.0f);
    v->idec = fm_expf(-6.9f / ((0.35f + 2.6f * btone) * EN_SR));
    v->att = 0.0f;
    p = par[P_SPREAD] != 50 ? (fm_clampf(LOOP_PAN[l] * (float)par[P_SPREAD] * 0.02f, -1.0f, 1.0f) + 1.0f) * (FM_PI / 4.0f)
                            : (LOOP_PAN[l] + 1.0f) * (FM_PI / 4.0f);   /* Spread: 0 (centre) .. twice */
    v->gl = fm_cosf(p);
    v->gr = fm_sinf(p);
    v->wait = wait;
    v->rs = bell_rs;
    v->voice = (uint8_t)par[P_BVOICE];
    if (v->voice != EN_BV_BELLS)
        piano_strike((int)(v - bell), n, vel, t60);
    en_loop_glow[l] = 1.0f;
    midi(0x91, (uint32_t)n, (uint32_t)(vel * 110.0f));
}

static float glitch;                            /* Glitch: 0..1 */
static void cuts_bell(int l, int n, float vel, int32_t wait);
static void bell_ring(int l, int slot)
{
    int n = bell_note(l, loop_note[l][slot]);
    float vel = (float)loop_vel[l][slot] * 0.01f;
    int32_t wait = irand(2600);                 /* a human hand: up to 60 ms late */
    bell_voice(l, n, vel, wait);
    if (par[P_CUTS] && par[P_CUTSTYLE] == 1)
        cuts_bell(l, n, vel, wait);
    /* Glitch: now and then the bell stutters, as a buffer caught repeating: 2..3 more strikes on the 32nd notes, each
     * quieter and short, the last sometimes an octave up. On the grid (no human lateness after the first), so it stays
     * in time */
    if (glitch > 0.0f && frand() < glitch * 0.3f) {
        int r, reps = 2 + irand(2);
        int32_t st = (int32_t)(step_len * 0.5f);
        float g = vel;
        bell_short = 0.25f;
        for (r = 1; r <= reps; r++) {
            int nn = (r == reps && n + 12 <= 103 && frand() < glitch * 0.5f) ? n + 12 : n;
            g *= 0.62f;
            bell_voice(l, nn, g, wait + r * st);
        }
        bell_short = 1.0f;
        return;
    }
    if (n + 12 <= 103 && frand() < 0.08f + 0.12f * fm_maxf(arcm, 0.0f))
        bell_voice(l, n + 12, vel * 0.4f, wait + 300 + irand(2000));   /* now and then, its octave */
}

/* ---------------------------------------------------------------- pulse --- */
/* the grooves: fixed, never random. PATTERN picks one of eight (0 = none). Each is a bar of 16 sixteenths, and a bit
 * is a hit on that step: kick, closed hat, snare (the second voice, on the backbeat) and open hat. The bass never
 * plays a line: it is the deep drone the ambient pieces want, in every groove. The patterns are this firmware's own
 * (docs/ERA_BIBLE.md: the self-audit), written as the genre's common figures, not from any record. */
typedef struct { uint16_t kick, hat, snr, open; } groove_t;
static const groove_t GROOVE[8] = {
    {0x0000, 0x0000, 0x0000, 0x0000},   /* 0 none */
    {0x0001, 0x0000, 0x0000, 0x0000},   /* 1 heartbeat: one kick a bar */
    {0x0101, 0x4444, 0x0000, 0x0000},   /* 2 half-time: kick on 1 and 3, soft offbeat hats */
    {0x0501, 0x5555, 0x1010, 0x0000},   /* 3 pop '80s: kick 1, 3 and the and of 3; snare 2 and 4 */
    {0x1111, 0xAAAA, 0x0000, 0x4444},   /* 4 four on the floor */
    {0x0441, 0xFFFF, 0x1010, 0x0000},   /* 5 UK dance: a broken kick, busy hats */
    {0x0481, 0xAAAA, 0x1010, 0x8000},   /* 6 garage two-step: shuffled with Swing */
    {0x0909, 0x24A4, 0x0000, 0x0000},   /* 7 broken: fixed, but fragmented */
};
static uint16_t groove_snr;

static void drums_pattern(void)                 /* PATTERN: which groove */
{
    int d, gi = par[P_PATTERN];
    const groove_t *g = &GROOVE[gi < 0 ? 0 : (gi > 7 ? 7 : gi)];
    drum_pat[0] = g->kick;
    drum_pat[1] = g->hat;
    drum_pat[2] = (uint32_t)g->snr | g->open;
    groove_snr = g->snr;
    for (d = 0; d < EN_NDRUM; d++)
        en_drum_pat[d] = drum_pat[d];
}

/* the kick's note: the piece's root (not the chord's: the kick stays put), in E1..A#1 (41..58 Hz), else its fifth */
static int kick_note(void)
{
    int pc = par[P_ROOT], n = 28 + (pc - 4 + 12) % 12;
    if (n > 34)
        n = 28 + (pc + 7 - 4 + 12) % 12;
    return n;
}

static void drum_fire(int d, float vel)
{
    drum_t *v = &drum[d];
#ifdef EN_HOST
    if (en_host.drum_mute >> d & 1u)
        return;                                  /* (the host's: a voice measured apart) */
#endif
    v->on = 1;
    v->amp = vel;
    v->att = 0.0f;
    switch (d) {
    case 0: {                                   /* thump: the piece's root, low, falling into place */
        float f = mtof((float)kick_note());
#if !HL_V22
        v->idx = KICK_CLICK * vel;               /* (v2.4.2: its click, rising from nothing) */
        v->x2 = 0.0f;
#endif
        v->note = DRUM_GM[0];
        if (par[P_KICK])                         /* Kick: longer and deeper (+), shorter and higher (-): 3 semitones */
            f *= fm_exp2f(-(float)par[P_KICK] * 0.005f);
        v->inc = f * 4.0f * (1.0f / EN_SR);       /* a deeper fall in pitch: more punch */
        v->inc_end = f * (1.0f / EN_SR);
        v->adec = fm_expf(-6.9f / ((par[P_KICK] ? 0.38f * fm_exp2f((float)par[P_KICK] * 0.02f) : 0.38f) * EN_SR));
        break;
    }
    case 1:                                     /* closed hat: short; it chokes the open one */
        v->note = DRUM_GM[1];
        v->adec = fm_expf(-6.9f / ((par[P_HATDEC] ? 0.06f * fm_exp2f((float)par[P_HATDEC] * 0.03f) : 0.06f) * EN_SR));
        if (!drum[2].snare)
            drum[2].adec = fm_expf(-6.9f / (0.02f * EN_SR));
        break;
    default:
        if (v->pkind) {                         /* snare: a short body and a burst of noise, with room around it */
            v->note = 38;
            v->snare = 1;
            v->ph = 0.0f;
            v->adec = fm_expf(-6.9f / (0.20f * EN_SR));
            gate_hold = (int32_t)(0.22f * EN_SR);   /* the gated room opens */
        } else {                                /* open hat: a long, soft "tss" */
            v->note = DRUM_GM[2];
            v->snare = 0;
            v->adec = fm_expf(-6.9f / ((par[P_HATDEC] ? hat_open * fm_exp2f((float)par[P_HATDEC] * 0.03f) : hat_open) * EN_SR));
        }
        break;
    }
    en_drum_glow[d] = 1.0f;
    if (d == 2 && drum[2].snare)
        en_snare_glow = 1.0f;                    /* (v2.3: the Visuals tell the snare from the open hat) */
    midi(0x99, v->note, (uint32_t)(vel * 100.0f));
    midi(0x89, v->note, 0);
}

static void drum_hit(int d, float vel, int off, int kind)  /* off: an off sixteenth, which Swing delays */
{
    int32_t w = off ? (int32_t)(swing * step_len) : 0;
    drum[d].pkind = (uint8_t)kind;
    if (w > 0) {
        drum[d].wait = w;
        drum[d].pend = vel;
    } else {
        drum_fire(d, vel);
    }
}

static int32_t drums_wait(void)                 /* samples to the next hit that waits; 0: none */
{
    int32_t m = 0;
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (!m || drum[d].wait < m))
            m = drum[d].wait;
    return m;
}

static void drums_wait_step(int32_t k)          /* k samples went by: hits whose wait is over */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (drum[d].wait -= k) <= 0) {
            drum[d].wait = 0;
            drum_fire(d, drum[d].pend);
        }
}

/* the grid: one call a sixteenth (MIDI clock: 6 ticks) */
static uint32_t sixteenth;
static void tick(void)
{
    int d, l;                                   /* the pulse: the same hits at the same strength every bar */
    for (d = 0; d < EN_NDRUM; d++) {
        if (drum_pat[d] >> drum_pos[d] & 1u) {  /* the same hits, the same strength, every bar */
            float vel;
            int kind = 0;
            if (d == 0) {
                vel = drum_pos[0] == 0 ? 1.0f : 0.8f;
            } else if (d == 1) {
                vel = (drum_pos[1] & 3) == 2 ? 0.75f : ((drum_pos[1] & 1) ? 0.4f : 0.55f);
            } else {
                kind = (int)(groove_snr >> drum_pos[2] & 1u);
                vel = kind ? 0.9f : 0.6f;
            }
            drum_hit(d, vel, (int)(sixteenth & 1u), kind);
        }
        en_drum_pos[d] = drum_pos[d];
        if (++drum_pos[d] >= EN_DRUM_N[d])
            drum_pos[d] = 0;
    }
    if ((sixteenth & 3u) == 0u) {               /* the loops step in quarter notes */
        for (l = 0; l < EN_NLOOP; l++) {
            int s = loop_pos[l];
            if (loop_note[l][s] >= 0 && !loop_rest[l])
                bell_ring(l, s);
            en_loop_pos[l] = (uint8_t)s;
            if (++loop_pos[l] >= EN_LOOP_LEN[l]) {
                loop_pos[l] = 0;
                loop_pass(l);
            }
        }
    }
    if ((sixteenth & 15u) == 0u && change_pending && !en_frozen) {   /* chords move on the bar */
        change_pending = 0;
        chord_change();
    }
    sixteenth++;
    en_bars = sixteenth;
#ifdef EN_HOST
    en_host.steps++;
#endif
}

/* ------------------------------------------------- reverb: Dattorro's plate --- */
/* J. Dattorro, "Effect Design, Part 1", JAES 1997 (as in FoMni): a predelay, four input diffusers,
 * then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping lowpass, an
 * allpass and a delay, feeding the other half. Stereo out from seven taps a side. The paper's lengths
 * are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 1323                                   /* 30 ms */
#define EXC DS(16)
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
static float pl_buf[DL_TOTAL] EN_POOL;
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_decay_t = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;

static inline float tap(const dl_t *d, int k)
{
    int j = d->i - k;
    return d->b[j < 0 ? j + d->n : j];
}
static inline void push(dl_t *d, float x)
{
    d->b[d->i] = x;
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], DS(3163)), fb_r = tap(&dl[L_D2L], DS(3720));
    push(&dl[L_PRE], in);
    x = tap(&dl[L_PRE], PRE_N);
    pl_bw += 0.6f * (x - pl_bw);
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {
        float s = lfo_s + 0.0001f * lfo_c, c = lfo_c - 0.0001f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += 0.45f * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += 0.45f * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], DS(2656), pl_damp_r * pl_decay, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], DS(266)) + tap(&dl[L_D1R], DS(2974)) - tap(&dl[L_AP2R], DS(1913)) +
                  tap(&dl[L_D2R], DS(1996)) - tap(&dl[L_D1L], DS(1990)) - tap(&dl[L_AP2L], DS(187)) -
                  tap(&dl[L_D2L], DS(1066)));
    *or_ = 0.6f * (tap(&dl[L_D1L], DS(353)) + tap(&dl[L_D1L], DS(3627)) - tap(&dl[L_AP2L], DS(1228)) +
                   tap(&dl[L_D2L], DS(2673)) - tap(&dl[L_D1R], DS(2111)) - tap(&dl[L_AP2R], DS(335)) -
                   tap(&dl[L_D2R], DS(121)));
}

static void plate_init(void)
{
    float *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0.0f;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
}

/* ------------------------------------------------- echo: tape and Echoplex --- */
/* After Discreet Music's chain: an Echoplex (a short, smearing echo, ~160 ms, fed back) and a tape loop
 * (long: up to ~5.6 s, synced to the tempo), each repeat a little darker and thinner, with a little
 * wow. The tape runs at a quarter rate (11 kHz, 16-bit, mono): it loses its highs anyway. Two heads:
 * the first plays the loop's length, the second a part of it (3/4 at first). With Motion the echo
 * evolves: each head wanders across the field, the feedback leans now on one head, now on the other
 * (the repeats fall in changing patterns, left and right), and now and then the second head slides to
 * another part of the loop, as a head moved by hand (the repeats bend a little in pitch on the way).
 * The Echoplex has a second tap, for the right. */
#define TAPE_N 62000                             /* 5.6 s at 11.025 kHz */
#define TAPE_SR 11025.0f
static int16_t tape[TAPE_N] EN_POOL;
static int tape_w, tape_ph;
static float tape_acc, tape_lp, tape_hp, tape_p1, tape_p2, tape_c1, tape_c2;
static const float HEAD2[5] = {0.75f, 0.6667f, 0.625f, 0.5f, 0.375f};   /* the second head's parts */
static float head2 = 0.75f, head2_t = 0.75f, head2_v;   /* its place (of the loop), target, speed */
static float fb_lean;                            /* 0..1: how much of the feedback is the second head's */
static float hg[4] = {1.0f, 0.0f, 0.0f, 1.0f};   /* the heads' pan gains: 1 left, 1 right, 2 left, 2 right */
/* LIVE borrows the tape (a 1/4 or 1/8 repeat, the tape stop): the echo fades out (echo_g), the tape stops
 * (tape_hold) and is LIVE's; given back, it is wiped (tape_wipe: samples left) before the echo comes back */
static float echo_g = 1.0f;
static uint8_t tape_hold;
static int32_t tape_wipe;
static uint32_t head_left;                       /* samples until the second head may move */
#define PLEX_N 7100                              /* 160 ms at 44.1 kHz */
#define PLEX_TAP 2700                            /* the right's tap: ~100 ms */
static int16_t plex[PLEX_N];
static int plex_w;
static float plex_lp, plex_lp2;

static inline float tape_read(float d)           /* d quarter-rate samples ago */
{
    int k = (int)d, i0, i1;
    float f = d - (float)k, a, c;
    i0 = tape_w - k;
    i1 = i0 - 1;
    if (i0 < 0)
        i0 += TAPE_N;
    if (i1 < 0)
        i1 += TAPE_N;
    a = (float)tape[i0];
    c = (float)tape[i1];
    return (a + (c - a) * f) * (1.0f / 12000.0f);
}
static inline int16_t s16(float x)
{
    x *= 12000.0f;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
}

static void echo_time(void)
{
    int i = par[P_ETIME];
    float beat, t;
    if (par[P_TEMPO] <= 0)
        return;                                  /* not yet (en_init applies in order) */
    beat = 60.0f / (float)par[P_TEMPO];
    t = ETIME_BEATS[i] * beat;
    while (t * TAPE_SR > (float)(TAPE_N - 8) && i > 0)
        t = ETIME_BEATS[--i] * beat;             /* too long for the tape: the next shorter */
    if (t * TAPE_SR > (float)(TAPE_N - 8))
        t = (float)(TAPE_N - 8) / TAPE_SR;
    echo_len_t = t * TAPE_SR;
    if (echo_len <= 0.0f)
        echo_len = echo_len_t;
}

/* once a chunk: where the heads sit in the field, how the feedback leans, the second head's slide */
static void heads_step(uint32_t n)
{
    float p, want, vmax;
    int i;
    for (i = 0; i < 2; i++) {
        p = fm_clampf((i ? 0.7f : -0.7f) + 0.9f * motion * mod[6 + i].v, -1.0f, 1.0f);
        p = (p + 1.0f) * (FM_PI / 4.0f);
        hg[2 * i] = fm_cosf(p);
        hg[2 * i + 1] = fm_sinf(p);
    }
    fb_lean = 0.25f * motion * (1.0f + mod[8].v);
    if (head_left <= n) {
        head_left = (uint32_t)((20.0f + 40.0f * frand()) * EN_SR);
        if (en_playing && !en_frozen && frand() < motion)
            head2_t = HEAD2[(int)(frand() * 4.999f)];
    } else {
        head_left -= n;
    }
    /* its speed (a part of the loop per tape sample): at most a bend of ~14 cents, easing in and out */
    vmax = 0.008f / fm_maxf(echo_len, 100.0f);
    want = fm_clampf((head2_t - head2) * (1.0f / (2.0f * TAPE_SR)), -vmax, vmax);
    head2_v += (want - head2_v) * fm_minf((float)n * (1.0f / EN_SR), 1.0f);
}

/* one sample of both: the input (a mono send) to the tape's heads (el, er) and the Echoplex (xl, xr) */
static inline void echoes(float in, float *el, float *er, float *xl, float *xr)
{
    float y = (float)plex[plex_w] * (1.0f / 12000.0f);         /* the Echoplex: 160 ms, fed back, darker */
    int t = plex_w - PLEX_TAP;
    plex_lp += 0.35f * (y - plex_lp);
    plex_lp2 += 0.35f * ((float)plex[t < 0 ? t + PLEX_N : t] * (1.0f / 12000.0f) - plex_lp2);
    plex[plex_w] = s16(in + 0.55f * plex_lp);
    if (++plex_w >= PLEX_N)
        plex_w = 0;
    *xl = plex_lp;
    *xr = plex_lp2;
    if (tape_hold) {                             /* lent to LIVE: no echo from it */
        *el = *er = 0.0f;
        return;
    }
    tape_acc += in + 0.3f * plex_lp;
    if (++tape_ph >= 4) {                        /* the tape, a quarter of the time */
        float d, h1, h2, fb;
        tape_ph = 0;
        echo_len += (echo_len_t - echo_len) * 0.001f;
        head2 += head2_v;
        d = echo_len * (1.0f + 0.003f * motion * mod[5].v);   /* wow */
        if (d > (float)(TAPE_N - 4))
            d = (float)(TAPE_N - 4);
        h1 = tape_read(d);
        h2 = tape_read(d * head2);
        tape_lp += 0.55f * (h1 + fb_lean * (h2 - h1) - tape_lp);   /* each time round: darker, thinner */
        tape_hp += 0.03f * (tape_lp - tape_hp);
        fb = tape_lp - tape_hp;
        if (++tape_w >= TAPE_N)
            tape_w = 0;
        tape[tape_w] = s16(tape_acc * 0.25f + echo_fb * fb);
        tape_acc = 0.0f;
        tape_p1 = tape_c1;
        tape_p2 = tape_c2;
        tape_c1 = h1;
        tape_c2 = h2;
    }
    {   /* between the tape's samples: a line from the last to the next; then to the field */
        float f = (float)tape_ph * 0.25f;
        float h1 = tape_p1 + (tape_c1 - tape_p1) * f, h2 = tape_p2 + (tape_c2 - tape_p2) * f;
        *el = hg[0] * h1 + hg[2] * h2;
        *er = hg[1] * h1 + hg[3] * h2;
        if (echo_g < 1.0f) {                     /* fading for LIVE, or back from it */
            *el *= echo_g;
            *er *= echo_g;
        }
    }
}

/* ------------------------------------------------------------ parameters --- */
static int pulse;
static uint32_t ext_age;

static void tempo_set(void) { step_len = EN_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f * vsp); }   /* (Slow's speed) */

static void apply(int p, int v)
{
    const en_param_t *pi = &PARAMS[p];
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    switch (p) {
    case P_PAD: pad_vol = (float)(v * v) * 0.0001f; break;
    case P_BELLS: bell_vol = (float)(v * v) * 0.0001f; break;
    case P_BASS: bass_vol = (float)(v * v) * 0.0001f; break;
    case P_PULSE: pulse_vol = (float)(v * v) * 0.0001f; break;
    case P_PATTERN: drums_pattern(); break;
    case P_CHORUS: chorus = (float)v * 0.01f; break;
    case P_PHASER: phaser = (float)v * 0.01f; break;
    case P_GLITCH: glitch = (float)v * 0.01f; break;
    case P_ROOM: room = (float)v * 0.01f; break;
    case P_TRIM: trim = fm_db2lin((float)v); break;
    case P_PATK: patk_r = fm_clampf(0.4f * fm_exp2f((float)v * 0.024f), 0.15f, 0.6f); break;
    case P_BASSOCT:
        if (nsteps)
            bass_to(bass.midi_note % 12);
        break;
    case P_GLIDE: glide_k = 1.0f / ((0.02f + 0.012f * (float)v) * EN_SR); break;   /* 20 ms .. 1.2 s */
    case P_SWING: swing = (float)v * 0.005f; break;      /* the off sixteenths up to half a step late */
    case P_HATS:
        hat_f = 0.55f + 0.0070f * (float)v;               /* the high-pass: ~4 kHz dark .. ~10 kHz bright */
        hat_open = 0.6f - 0.0035f * (float)v;             /* the open hat: long and soft .. short and crisp */
        break;
    case P_DRIFT:
        if (drift_total > 0.0f) {                /* keep the progress, at the new pace */
            float frac = drift_left / drift_total;
            drift_total = drift_secs(v) * EN_SR;
            drift_left = frac * drift_total;
        }
        break;
    case P_ECHO: echo_send = (float)(v * v) * 0.0001f; break;
    case P_ETIME: echo_time(); break;
    case P_REVERB: rev_send = (float)(v * v) * 0.0001f; break;
    case P_SIZE:
        pl_decay_t = 0.6f + 0.375f * (float)v * 0.01f;     /* to 0.975: a long hall */
        echo_fb = 0.5f + 0.32f * (float)v * 0.01f;
        break;
    case P_BRIGHT: bright = (float)v; break;
    case P_SWELL: swell = (float)v; break;
    case P_EVOLVE: evolve = (float)v * 0.01f; break;
    case P_BTONE: btone = (float)v * 0.01f; break;
    case P_PADTONE: pad_handoff(); break;        /* the voices cross over as they did for a new key */
    case P_MOTION: motion = (float)v * 0.01f; break;
    case P_BOCT:                                 /* let it be heard now: a bell from the first loop */
        if (en_playing && nsteps) {
            int l, k;
            for (l = 0; l < EN_NLOOP; l++)
                for (k = 0; k < EN_LOOP_LEN[l]; k++)
                    if (loop_note[l][k] >= 0) {
                        bell_ring(l, k);
                        return;
                    }
        }
        break;
    case P_TUNE: tunefac = fm_exp2f((float)v * (1.0f / 1200.0f)); break;
    case P_TEMPO:
        tempo_set();
        echo_time();
        break;
    case P_ROOT:
        if (nsteps) {
            pad_retarget();
            pad_handoff();
            bass_to(chord_pcs[0]);
        }
        break;
    case P_MIDI:
        if (!v)
            en_midi_out(0xB0, 123, 0);
        break;
    case P_DEQ0: case P_DEQ1: case P_DEQ2: case P_DEQ3: deq_target(p - P_DEQ0, 0, v); break;
    case P_DEQF0: case P_DEQF1: case P_DEQF2: case P_DEQF3: deq_target(p - P_DEQF0, 1, EN_EQ_HZ[v]); break;
    default: break;
    }
}

static void pool_set(uint32_t p)
{
    pool = (p | 1u) & 0xFFFu;
    scale_set();
    if (deg >= nsteps)
        deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
}

static void regrow(void)                        /* a new piece: fresh loops, home chord, patterns home */
{
    int l;
    for (l = 0; l < EN_NLOOP; l++) {
        loop_regrow(l);
        loop_rest[l] = 0;
    }
    deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
    bass.rest = 0;
    en_pulse_rest = 0;
    drums_pattern();
    drift_reset();
    change_pending = 0;
}

static void notes_off(void)
{
    int i;
    for (i = 0; i < 4; i++)
        en_midi_out(0xB0 | (uint32_t)i, 123, 0);
    en_midi_out(0xB9, 123, 0);
}

static void quiet(void)
{
    int i;
    for (i = 0; i < NBELL; i++)
        bell[i].on = 0;
    for (i = 0; i < EN_NDRUM; i++)
        drum[i].on = 0, drum[i].wait = 0;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].amp = 0.0f;
    bass.amp = 0.0f;
    notes_off();
}

void en_init(void)
{
    int i;
    for (i = 0; i <= SN; i++)
        sint[i] = fm_sinf((float)i * (FM_TWO_PI / (float)SN));
    plate_init();
    room_init();
    tame_init();
    for (i = 0; i < CH_N; i++)
        ch_buf[0][i] = ch_buf[1][i] = 0.0f;
    for (i = 0; i < TAPE_N; i++)
        tape[i] = 0;
    for (i = 0; i < PLEX_N; i++)
        plex[i] = 0;
    tape_w = plex_w = tape_ph = 0;
    head2 = head2_t = 0.75f;
    head2_v = 0.0f;
    echo_len = 0.0f;
    q_r = q_w = 0;
    for (i = 0; i < NMOD; i++) {
        mod[i].v = mod[i].tgt = 0.0f;
        mod[i].left = 0;
    }
    for (i = 0; i < EN_NPAD; i++) {
        pad[i].note = pad[i].target = (float)(50 + 7 * i);
        pad[i].pan = PAD_PAN[i];
        pad[i].amp = 0.0f;
        pad[i].ph[0] = 0.0f;
        pad[i].ph[1] = 0.37f;
        pad[i].vib = 0.3f * (float)i;
        pad[i].midi_note = 0;
        pad[i].hf = 1.0f;
        pad[i].hand = 0;
    }
    arcm = 0.0f;
    pad_gain = 0.0f;
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    pool_set(EN_MODE_POOL[par[P_MODE]]);
    for (i = 0; i < EN_NPAD; i++)
        pad[i].note = pad[i].target;
    bass.note = bass.target;
    for (i = 0; i < EN_NLOOP; i++) {
        loop_pos[i] = 0;
        loop_regrow(i);
    }
    drums_pattern();
    drift_reset();
    pl_decay = pl_decay_t;
}

/* ------------------------------------------------------------ transport --- */
static void live_grid(int at);
static void cuts_grid(int at);
static void clock_pulse(void)
{
    if (pulse == 0)
        tick();
    if (pulse == 0 || pulse == 3) {              /* the sixteenths and the 32nds: LIVE's repeat and the cuts start on them */
        live_grid(pulse);
        cuts_grid(pulse);
    }
    if (!en_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    int i;
    if (from_top) {
        pulse = 0;
        sixteenth = 0;
        for (i = 0; i < EN_NDRUM; i++)
            drum_pos[i] = 0;
        for (i = 0; i < EN_NLOOP; i++)
            loop_pos[i] = 0;
    }
    pulse_left = 0.0f;
    en_playing = 1;
    pad_gate = 1.0f;
    for (i = 0; i < EN_NPAD; i++)               /* from silence: the breaths start over, overlapping */
        if (pad[i].amp < 1e-4f) {
            pad[i].t = START_T[i];
            pad[i].midi_note = 0;
            pad_breathe(&pad[i], i);
        }
    if (bass.amp < 1e-4f)
        bass.note = bass.target;
    midi(0x92, bass.midi_note, 80);
    if (!en_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void play_stop(void)
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        drum[d].wait = 0;                        /* a swung hit still waiting stays unplayed */
    for (d = 0; d < NBELL; d++)                  /* (v2.3) and a bell's strike still waiting (a stutter's, the cuts'):
                                                  * it struck in the fade, a small pop */
        if (bell[d].on && bell[d].wait > 0)
            bell[d].on = 0;
    en_playing = 0;
    pad_gate = 0.0f;
    if (!en_ext)
        midi(0xFC, 0, 0);
    notes_off();
}

/* v2.3, a piece's change without a click: its settings all land at once (the pad's colour among them, under voices
 * sounding), so the UI posts a duck first. The output goes down (15 ms), and only then are the commands after it taken;
 * then it comes back (30 ms) */
static uint8_t dk_wait;                          /* commands held until the output is down */
static float dk_g = 1.0f, dk_t = 1.0f;
static uint8_t dk_hold;                          /* (v2.4.1) held down: a save (en_hold) */
volatile uint8_t en_held;
static void drain(void)
{
    if (dk_wait) {
        if (dk_g > 0.0f)
            return;
        dk_wait = 0;
        dk_t = dk_hold ? 0.0f : 1.0f;
    }
    while (q_r != q_w) {
        uint32_t c = q[q_r % QN];
        int a = (int)(c >> 16 & 0xFFu), b = (int)(int16_t)(c & 0xFFFFu);
        BARRIER();
        q_r++;
        switch (c >> 24) {
        case C_SET:
            if (a < P_NPARAMS)
                apply(a, b);
            break;
        case C_POOL: pool_set((uint32_t)b & 0xFFFu); break;
        case C_PLAY:
            if (a && !en_playing)
                play_start(1);
            else if (!a && en_playing)
                play_stop();
            break;
        case C_NEXT:
            if (en_playing)
                change_pending = 1;
            else
                chord_change();
            break;
        case C_FREEZE: en_frozen = (uint8_t)(a != 0); break;
        case C_SEED:
            rng ^= (uint32_t)(b & 0xFFFF) * 2654435761u;
            if (!rng)
                rng = 1u;
            break;
        case C_CLOCK:
            en_ext = 1;
            ext_age = 0;
            if (a == EN_CLK_TICK) {
                if (en_playing)
                    clock_pulse();
            } else if (a == EN_CLK_START) {
                play_start(1);
            } else if (a == EN_CLK_CONTINUE) {
                if (!en_playing)
                    play_start(0);
            } else if (en_playing) {
                play_stop();
            }
            break;
        case C_PANIC: quiet(); break;
        case C_REGROW: regrow(); break;
        case C_LIVE: live_key(a - 1, b); break;
        case C_LAMT:
            if (a == 0 || a == 1)
                live_amt[a] = (int16_t)(b < 0 ? 0 : b > 100 ? 100 : b);
            break;
        case C_EQG: eq_target(a, 0, b); break;
        case C_EQF: eq_target(a, 1, b); break;
        case C_HOLD:                             /* v2.4.1: down and held (a save), or back */
            dk_hold = (uint8_t)a;
            dk_t = a ? 0.0f : 1.0f;
            if (!a)
                en_held = 0;
            break;
        case C_DUCK:
            dk_t = 0.0f;
            dk_wait = 1;
            return;                              /* the rest once the output is down */
        }
    }
}

/* --------------------------------------------------------------- render --- */
/* v2's CPU fallbacks (docs/V2_DECISIONS.md): if a piece's worst audio block passes 85 % at 120 MHz with everything new at
 * its costliest, these are taken out in this order, one at a time, only as far as needed. 1: in (as designed). */
#ifndef HL_AIR
#define HL_AIR 1                                 /* 1st: the pad's Air */
#endif
#ifndef HL_HP_RES
#define HL_HP_RES 1                              /* 2nd: 0 makes the master's high-pass one pole, without resonance */
#endif
#ifndef HL_CRUSH_SR
#define HL_CRUSH_SR 1                            /* 3rd: 0 keeps Crush's bits, without its sample hold */
#endif
/* the guard (v2.1): only against a real risk of an xrun. The device times its render (en_ticks: TIMER4, 24 MHz, the
 * block's real time the budget). When the render's load, smoothed as the platform's (16 blocks), passes 88 %, or one
 * block alone passes 95 % (v2.3: 80 % and 90 %), the least audible of v2's costs is set aside, one at a time (one a
 * block at most): 1 Air,
 * 2 Crush's sample hold, 3 new cuts (and the cut buffer's recording), 4 the bass's Grain and Drive (v2.3: 1 also the
 * pad's flares' tamer, 2 also the piano's two upper partials and second string; v2.4: 3 is the drum EQ on the drums'
 * sends instead, the era's cuts never set aside: they are the eras' own sound). Under 75 % (v2.3: 70 %) for 2 s
 * the last comes back. What the player is turning (the master, the DJ filter, Wash, LIVE) is never touched, nor the
 * eras' sound; the header shows a small mark while anything is set aside. 0: no guard */
#ifndef HL_GUARD
#define HL_GUARD 1
#endif
/* v2.3: sooner, from the FM-1's own numbers (its load jumps the moment Slow is pressed over a repeat, with the piano
 * and both EQs on: 5 xruns at a peak of 96 % with v2.2's 88 % and 95 %) */
#define GUARD_AVG 0.80f
#define GUARD_ONE 0.90f
static uint8_t guard;                            /* how many steps are set aside now (0: none, at most 4) */
volatile uint8_t en_guard;                       /* (for the screen and the gate) */
#define BLK 256
static float mixl[BLK], mixr[BLK], rsend[BLK], esend[BLK], gsend[BLK];   /* gsend: the snare's, to its room */

/* the pad's bus: a 12 dB low-pass, darker than it sounds on paper (Brian Eno darkened everything: the
 * Synthi's filter below half, then tape). Then, by piece, the colour page's two effects:
 *   PHASER   four first-order all-passes a side, swept together from ~250 Hz to ~2.2 kHz by a slow sine (8 s), a
 *            little fed back, half wet at 100: the swirl of a phased guitar (era 1).
 *   CHORUS   a Juno-style chorus: each side a delay of 2.5..6 ms swept by one triangle (0.45 Hz), the right's in
 *            antiphase, mixed in under the dry (the dry is kept whole, so the sum to mono only thickens).
 * At 0 both are skipped. (AMB-1 had no chorus: against pure tones a modulated delay beats, on the FM-1's speaker
 * above all; here it is a colour a piece asks for, light, and the pieces that want calm leave it off.) */
static float padl[BLK], padr[BLK];
static float pad_cut_g = 1.0f, pad_cut_t = 1.0f;  /* the pad's gain under the era's cuts, and its target */
static float cut_wow;                             /* After Dark's wow: its phase (the cuts) */
static float plp[4];
static int ch_w;
static float ch_lfo, ch_dir = 1.0f;
static float ph_z[2][4], ph_fb[2], ph_lfo;

/* v2.3, the pad's resonances tamed, only where they flare (the player: "some of the pad's frequencies shoot up and
 * hurt a little"). In the renders the pad's 2..6 kHz rise now and then 8 to 16 dB over their own median for a second or
 * two (Glass Choir's and Static Folk's formants, Glitch Garden's strings), with the rest of the pad where it was.
 * The measure: the pad (both sides summed) through a 4th-order high-pass at 2 kHz, its power a chunk at a time (rising
 * in 5 ms, falling in 60 ms), against its own average over 30 s and against the whole pad's power. While it stands
 * more than TAME_OVER dB above its average, or above TAME_CEIL of the pad (-24 dB: only Glass Choir's and Glitch
 * Garden's pads pass it, a tenth of the time), the band is held at that line, never taken down more than 6 dB, by
 * subtracting part of a band-pass at 2.6 kHz (Q 0.6) from each side. Below, nothing changes; nor for a band too quiet
 * to hear (under -40 dB of the pad). HL_V22: the null test's switch, v2.3's chosen change to the
 * sound off (this; v2.4 took the drums' weight back out) */
#ifndef TAME_OVER
#define TAME_OVER 3.0f                           /* dB over the band's own 30 s */
#endif
#define TAME_CEIL 0.004f                         /* and the band's share of the pad's power: -24 dB */
static float tm_a1, tm_a2, tm_a3, tm_h1, tm_h2, tm_h3, tm_z[2][2], tm_d[2][2], tm_eb, tm_et, tm_avg, tm_k;
static void tame_init(void)
{
    float g = fm_tanf(FM_PI * 2600.0f / EN_SR), k = 1.0f / 0.6f;
    tm_a1 = 1.0f / (1.0f + g * (g + k));
    tm_a2 = g * tm_a1;
    tm_a3 = g * tm_a2;
    g = fm_tanf(FM_PI * 2000.0f / EN_SR), k = 1.41421f;
    tm_h1 = 1.0f / (1.0f + g * (g + k));
    tm_h2 = g * tm_h1;
    tm_h3 = g * tm_h2;
}
static void pad_bus(uint32_t n)
{
    const float fc = par[P_PCUT] ? fm_clampf(700.0f * fm_exp2f(bright * 0.03f + 0.6f * arcm + (float)par[P_PCUT] * 0.04f),
                                             80.0f, 16000.0f)   /* Cutoff: +-2 octaves */
                                 : fm_clampf(700.0f * fm_exp2f(bright * 0.03f + 0.6f * arcm), 300.0f, 9000.0f);
    const float c = 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / EN_SR));
    float pa = 0.0f, pmix = phaser * 0.5f, cmix = chorus * 0.75f, wow = 0.0f;
    uint32_t j;
    const int pcut = pad_cut_g != 1.0f || pad_cut_t != 1.0f;
    float tk = tm_k, tk_d = 0.0f, tm_sb = 0.0f, tm_st = 0.0f;
    const int tame = !HL_V22 && guard < 1;      /* (the guard's first step sets it aside: v2.3) */
    if (tame) {   /* the band's share, from the chunk before: the next amount, reached across this chunk */
        const float share = tm_eb / (tm_et + 1e-12f);
        float kt = 0.0f;
        if (share > 1e-4f && tm_avg > 0.0f) {
            const float over = fm_maxf(3.0103f * fm_log2f(tm_eb / tm_avg) - TAME_OVER,    /* (dB of power) */
                                       3.0103f * fm_log2f(share * (1.0f / TAME_CEIL)));
            if (over > 0.0f)
                kt = 1.0f - fm_db2lin(-fm_minf(over, 6.0f));   /* held at the line */
        }
        tm_avg += (tm_eb - tm_avg) * fm_minf((float)n / (30.0f * EN_SR), 1.0f);
        tk_d = (kt - tm_k) / (float)(n ? n : 1u);
        tm_k = kt;
    }
    if (par[P_CUTS] > 0 && par[P_CUTSTYLE] == 0)     /* After Dark's wow: the chorus's delay swayed, up to 1.2 ms */
        wow = 1.2f * (float)par[P_CUTS] * 0.01f * (EN_SR / 1000.0f) * sine(cut_wow);
    if (phaser > 0.0f) {                         /* the sweep, once a chunk (a chunk is at most 5.8 ms) */
        float f, t;
        ph_lfo += (float)n * (1.0f / (8.0f * EN_SR));
        if (ph_lfo >= 1.0f)
            ph_lfo -= 1.0f;
        f = 250.0f * fm_exp2f(3.15f * (0.5f + 0.5f * sine(ph_lfo)));
        t = fm_tanf(FM_PI * f * (1.0f / EN_SR));
        pa = (t - 1.0f) / (t + 1.0f);
    }
    for (j = 0; j < n; j++) {
        float l, r;
        int s;
        plp[0] += c * (padl[j] - plp[0]);
        plp[1] += c * (plp[0] - plp[1]);
        plp[2] += c * (padr[j] - plp[2]);
        plp[3] += c * (plp[2] - plp[3]);
        l = plp[1];
        r = plp[3];
        if (phaser > 0.0f) {
            float x[2], y;
            int k;
            x[0] = l, x[1] = r;
            for (s = 0; s < 2; s++) {
                y = x[s] + 0.35f * ph_fb[s];
                for (k = 0; k < 4; k++) {        /* y = a x + z; z = x - a y (a first-order all-pass) */
                    float o = pa * y + ph_z[s][k];
                    ph_z[s][k] = y - pa * o;
                    y = o;
                }
                ph_fb[s] = y;
                x[s] += pmix * y;
            }
            l = x[0], r = x[1];
        }
        if (chorus > 0.0f) {
            float dl, dr, fl, fr;
            int il, ir, a, b;
            ch_buf[0][ch_w] = l;
            ch_buf[1][ch_w] = r;
            ch_lfo += ch_dir * (0.45f * 2.0f / EN_SR);
            if (ch_lfo > 1.0f)
                ch_lfo = 1.0f, ch_dir = -1.0f;
            else if (ch_lfo < 0.0f)
                ch_lfo = 0.0f, ch_dir = 1.0f;
            dl = (2.5f + 3.5f * ch_lfo) * (EN_SR / 1000.0f);
            dr = (2.5f + 3.5f * (1.0f - ch_lfo)) * (EN_SR / 1000.0f);
            if (wow != 0.0f)
                dl += 2.0f + wow, dr += 2.0f + wow;
            il = (int)dl, ir = (int)dr;
            fl = dl - (float)il, fr = dr - (float)ir;
            a = (ch_w - il) & (CH_N - 1), b = (a - 1) & (CH_N - 1);
            l += cmix * (ch_buf[0][a] + (ch_buf[0][b] - ch_buf[0][a]) * fl);
            a = (ch_w - ir) & (CH_N - 1), b = (a - 1) & (CH_N - 1);
            r += cmix * (ch_buf[1][a] + (ch_buf[1][b] - ch_buf[1][a]) * fr);
            ch_w = (ch_w + 1) & (CH_N - 1);
        }
        if (pcut) {                              /* the cuts: the pad dipped, cut or gated (2 ms ramps) */
            pad_cut_g += (pad_cut_t - pad_cut_g) * 0.012f;
            l *= pad_cut_g;
            r *= pad_cut_g;
        }
        if (tame) {                              /* the resonances tamed: the band out, by tm_k (gliding) */
            float x[2] = {l, r};
            float m = l + r, d = m;
            for (s = 0; s < 2; s++) {            /* the measure: two high-passes in a row, on the sum */
                float *z = tm_d[s], v3 = d - z[1], v1 = tm_h1 * z[0] + tm_h2 * v3, v2 = z[1] + tm_h2 * z[0] + tm_h3 * v3;
                z[0] = 2.0f * v1 - z[0];
                z[1] = 2.0f * v2 - z[1];
                d = d - 1.41421f * v1 - v2;
            }
            tm_sb += d * d;
            tm_st += m * m;
            for (s = 0; s < 2; s++) {
                float *z = tm_z[s], v3 = x[s] - z[1], v1 = tm_a1 * z[0] + tm_a2 * v3, v2 = z[1] + tm_a2 * z[0] + tm_a3 * v3;
                z[0] = 2.0f * v1 - z[0];
                z[1] = 2.0f * v2 - z[1];
                x[s] -= tk * v1;
            }
            tk += tk_d;
            l = x[0], r = x[1];
        }
        mixl[j] += l * 0.8f;
        mixr[j] += r * 0.8f;
        rsend[j] += (l + r) * 0.6f;
        esend[j] += (l + r) * 0.2f;
    }
    if (pcut && pad_cut_t == 1.0f && pad_cut_g > 0.999f)
        pad_cut_g = 1.0f;
    if (tame) {
        const float mb = tm_sb / (float)(n ? n : 1u), mt = tm_st / (float)(n ? n : 1u);
        const float ka = fm_minf((float)n / (0.005f * EN_SR), 1.0f), kr = fm_minf((float)n / (0.06f * EN_SR), 1.0f);
        tm_eb += (mb - tm_eb) * (mb > tm_eb ? ka : kr);
        tm_et += (mt - tm_et) * (mt > tm_et ? ka : kr);
        tm_z[0][0] = fm_flush(tm_z[0][0]), tm_z[0][1] = fm_flush(tm_z[0][1]);
        tm_z[1][0] = fm_flush(tm_z[1][0]), tm_z[1][1] = fm_flush(tm_z[1][1]);
        tm_d[0][0] = fm_flush(tm_d[0][0]), tm_d[0][1] = fm_flush(tm_d[0][1]);
        tm_d[1][0] = fm_flush(tm_d[1][0]), tm_d[1][1] = fm_flush(tm_d[1][1]);
        tm_eb = fm_flush(tm_eb), tm_et = fm_flush(tm_et);
        if (tm_avg <= 0.0f && tm_eb > 1e-12f)
            tm_avg = tm_eb;                      /* the first sound: its own average */
        tm_avg = fm_flush(tm_avg);
    }
    if (HL_AIR && guard < 1 && par[P_AIR] > 0) {              /* Air: breath noise, 3..9 kHz, as loud as the voices sing */
        static uint32_t an = 0x1234567u;
        static float ah[2], az[2];
        float e = 0.0f, g;
        int i;
        for (i = 0; i < EN_NPAD; i++)
            e += pad[i].amp;
        g = e * pad_vol * (float)par[P_AIR] * 0.00045f;
        for (j = 0; j < n; j++) {
            int s;
            for (s = 0; s < 2; s++) {
                float x;
                an = an * 1664525u + 1013904223u;
                x = (float)(int32_t)an * (1.0f / 2147483648.0f);
                ah[s] += 0.35f * (x - ah[s]);    /* the high-pass: the noise less its low */
                az[s] += 0.72f * (x - ah[s] - az[s]);   /* then its top softened */
            }
            mixl[j] += az[0] * g;
            mixr[j] += az[1] * g;
            rsend[j] += (az[0] + az[1]) * g * 0.5f;
        }
        ah[0] = fm_flush(ah[0]), ah[1] = fm_flush(ah[1]), az[0] = fm_flush(az[0]), az[1] = fm_flush(az[1]);
    }
    for (j = 0; j < 4; j++)
        plp[j] = fm_flush(plp[j]);
    for (j = 0; j < 2; j++) {
        int k;
        ph_fb[j] = fm_flush(ph_fb[j]);
        for (k = 0; k < 4; k++)
            ph_z[j][k] = fm_flush(ph_z[j][k]);
    }
}

static void render_pad(uint32_t n)
{
    int i;
    float lvl = 0.0f;
    uint32_t j0;
    for (j0 = 0; j0 < n; j0++)
        padl[j0] = padr[j0] = 0.0f;
    const float g = pad_vol * 0.5f;
    pad_gain += (pad_gate - pad_gain) * fm_minf((float)n / ((pad_gate > 0.0f ? 2.0f : 5.0f) * EN_SR), 1.0f);
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        float p0 = v->ph[0], p1 = v->ph[1], amp = v->amp, s0 = v->ic[0], s1 = v->ic[1], s2 = v->ic[2], s3 = v->ic[3],
              gl, gr, pn, tgt = 0.0f, idx = 0.0f;
        uint32_t j;
        if (amp < 1e-5f && pad_gain < 1e-4f) {
            v->amp = 0.0f;
            continue;
        }
        pn = fm_clampf(v->pan + 0.35f * motion * mod[(i + 3) % NMOD_PAD].v, -1.0f, 1.0f);
        if (par[P_PWIDTH] != 50)                 /* Width: the voices' spread, 0 (mono) .. twice */
            pn = fm_clampf(pn * (float)par[P_PWIDTH] * 0.02f, -1.0f, 1.0f);
        gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        for (j = 0; j < n; j++) {
            float x, v1, v2, v3, b1, l1, b2;
            if (!(j & 31u)) {
                float br;
                pad_coefs(v, i);
                br = BREATH(v->t);
                tgt = br * v->peak * pad_gain * v->hf;
                /* the Rhodes blooms: more overtones as the breath swells (index in turns) */
                idx = (0.04f + 0.1f * bright * 0.01f + 0.1f * br) * (1.0f + 0.4f * arcm);
                if (amp < 1e-4f && tgt < 1e-4f) {   /* silent between breaths: only the phases go on, 32 samples */
                    p0 += v->inc[0] * 32.0f;
                    p0 -= (float)(int)p0;
                    p1 += v->inc[1] * 32.0f;
                    p1 -= (float)(int)p1;
                    amp = 0.0f;
                    j += 31u;
                    continue;
                }
            }
            if (!v->voices) {                    /* FM, the modulator at the carrier's pitch: a Rhodes */
                float m = sine(p0) * idx;
                x = (sine(p0 + m + 1.0f) + 0.12f * sine(2.0f * p0)) * 1.2f;   /* one carrier: no beating */
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
                amp += (tgt - amp) * 0.01f;
                x *= amp;
                padl[j] += x * gl;
                padr[j] += x * gr;
                continue;
            }
            if (v->voices == 2) {                /* Strings: two detuned saws, a 12 dB low-pass (a string machine) */
                x = blep_saw(p0, v->inc[0]) + blep_saw(p1, v->inc[1]);
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
                p1 += v->inc[1];
                if (p1 >= 1.0f)
                    p1 -= 1.0f;
                v3 = x - s1;
                v1 = v->c1[0] * s0 + v->c1[1] * v3;
                v2 = s1 + v->c1[1] * s0 + v->c1[2] * v3;
                s0 = 2.0f * v1 - s0;
                s1 = 2.0f * v2 - s1;
                amp += (tgt - amp) * 0.01f;
                x = v2 * 0.62f * amp;
                padl[j] += x * gl;
                padr[j] += x * gr;
                continue;
            }
            if (v->voices == 3) {                /* Formant: a buzz through two narrow vowel resonances (a vocoder's
                                                  * choir, without the speech) */
                x = 1.4f * blep_saw(p0, v->inc[0]);
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
            } else {
                /* as Discreet Music's Synthi: a mellow triangle (a sine's neighbour), a little saw in it */
                x = (p0 < 0.5f ? 4.0f * p0 - 1.0f : 3.0f - 4.0f * p0) * 1.4f + 0.45f * blep_saw(p0, v->inc[0]) + 0.6f * sine(p0);
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
            }
            v3 = x - s1;                         /* the first formant: TPT SVF (Zavalishin), bp and lp */
            v1 = v->c1[0] * s0 + v->c1[1] * v3;
            v2 = s1 + v->c1[1] * s0 + v->c1[2] * v3;
            s0 = 2.0f * v1 - s0;
            s1 = 2.0f * v2 - s1;
            b1 = v1 * v->c1[3];
            l1 = v2;
            v3 = x - s3;                         /* the second */
            v1 = v->c2[0] * s2 + v->c2[1] * v3;
            v2 = s3 + v->c2[1] * s2 + v->c2[2] * v3;
            s2 = 2.0f * v1 - s2;
            s3 = 2.0f * v2 - s3;
            b2 = v1 * v->c2[3];
            amp += (tgt - amp) * 0.01f;
            if (v->voices == 3)
                x = (b1 + 0.8f * b2 + 0.12f * l1) * 1.5f * amp;
            else
                x = (b1 + 0.5f * b2 + 0.45f * l1) * amp;
            padl[j] += x * gl;                   /* to the pad's bus: smoothed and chorused below */
            padr[j] += x * gr;
        }
        v->ic[0] = fm_flush(s0);
        v->ic[1] = fm_flush(s1);
        v->ic[2] = fm_flush(s2);
        v->ic[3] = fm_flush(s3);
        v->amp = amp;
        v->ph[0] = p0;
        v->ph[1] = p1;
        en_pad_note[i] = (uint8_t)v->note;
        en_pad_amp[i] = amp;
        lvl = fm_maxf(lvl, amp);
    }
    en_pad_level = lvl;
    pad_bus(n);
}

/* the bass: a deep drone on the chord's root, a sine with its sub-octave and a little of the 2nd and 3rd harmonics
 * (they carry it on small speakers). It comes in slowly (2.5 s) and, at each chord change, breathes: a short dip
 * (150 ms, down to a quarter) while it glides to the new root, then a slow swell back (1.5 s, 10..90 %) */
static void render_bass(uint32_t n)
{
    uint32_t j;
    const float g = bass_vol * 0.42f, tgt = en_playing && !bass.rest ? 1.0f : 0.0f,
                rate = tgt > 0.0f ? 1.0f / (2.5f * EN_SR) : 1.0f / (4.0f * EN_SR);
    float ph = bass.ph, amp = bass.amp, sw = bass.sw, inc, sw_t, sw_k;
    if (amp < 1e-5f && !en_playing) {
        bass.amp = 0.0f;
        en_bass_level = 0.0f;
        return;
    }
    if (bass.dip > 0) {                          /* samples of the dip left */
        sw_t = 0.25f;
        sw_k = 1.0f / (0.04f * EN_SR);
        bass.dip -= (int32_t)n;
    } else {
        sw_t = 1.0f;
        sw_k = 1.0f / (0.68f * EN_SR);           /* 10..90 % in 2.2 tau: 1.5 s */
    }
    bass.note += (bass.target - bass.note) * fm_minf((float)n * glide_k, 1.0f);   /* Glide */
    inc = mtof(bass.note) * (1.0f / EN_SR);
    if (par[P_BDRIVE] || par[P_BCUT] < 100 || par[P_BSUB] || par[P_BGRAIN]) {   /* the bass texture */
        static float blp;
        const float sub = 0.38f * (1.0f + (float)par[P_BSUB] * 0.02f), gr = (float)par[P_BGRAIN] * 0.01f,
                    gd = 1.0f + (float)par[P_BDRIVE] * 0.07f, mk = 1.0f / softclip(gd),
                    lc = par[P_BCUT] < 100 ? 1.0f - fm_expf(-FM_TWO_PI * 60.0f * fm_exp2f((float)par[P_BCUT] * 0.084f) *
                                                          (1.0f / EN_SR))
                                           : 1.0f;
        for (j = 0; j < n; j++) {
            const float s1 = sine(ph);
            float x = s1 * 0.70f + sine(ph * 0.5f + 0.25f) * sub + sine(ph * 2.0f) * 0.30f +
                      sine(ph * 3.0f) * (0.08f + 0.2f * gr);
            if (gr > 0.0f && guard < 4) {        /* Grain: the 4th and 5th (Chebyshev, from the fundamental: no table) */
                const float q2 = s1 * s1;
                x += gr * (0.22f * (8.0f * q2 * q2 - 8.0f * q2 + 1.0f) + 0.15f * s1 * (16.0f * q2 * q2 - 20.0f * q2 + 5.0f));
            }
            if (par[P_BDRIVE] && guard < 4)      /* Drive: a soft clip, its peak kept */
                x = softclip(x * gd) * mk;
            blp += lc * (x - blp);               /* Cutoff: one pole, 60 Hz .. open */
            x = blp;
            ph += inc;
            if (ph >= 2.0f)
                ph -= 2.0f;
            amp += (tgt - amp) * rate;
            sw += (sw_t - sw) * sw_k;
            x *= amp * sw * g;
            mixl[j] += x;
            mixr[j] += x;
            rsend[j] += x * 0.08f;
        }
        blp = fm_flush(blp);
        bass.ph = ph;
        bass.amp = amp;
        bass.sw = sw;
        en_bass_level = amp * sw;
        return;
    }
    for (j = 0; j < n; j++) {
        float x = sine(ph) * 0.70f + sine(ph * 0.5f + 0.25f) * 0.38f + sine(ph * 2.0f) * 0.30f + sine(ph * 3.0f) * 0.08f;
        ph += inc;
        if (ph >= 2.0f)                          /* two turns: the sub-octave's period */
            ph -= 2.0f;
        amp += (tgt - amp) * rate;
        sw += (sw_t - sw) * sw_k;
        x *= amp * sw * g;
        mixl[j] += x;
        mixr[j] += x;
        rsend[j] += x * 0.08f;
    }
    bass.ph = ph;
    bass.amp = amp;
    bass.sw = sw;
    en_bass_level = amp * sw;
}

static void render_bells(uint32_t n)
{
    int i;
    const float g = bell_vol * 0.62f, arate = 0.0004f + 0.0056f * fm_minf(btone * 2.0f, 1.0f);
    for (i = 0; i < NBELL; i++) {
        bell_t *v = &bell[i];
        float cph = v->cph, mph = v->mph, amp = v->amp, idx = v->idx, att = v->att, rs = v->rs;
        uint32_t j = 0;
        if (!v->on)
            continue;
        if (v->wait > 0) {
            if ((uint32_t)v->wait >= n) {
                v->wait -= (int32_t)n;
                continue;
            }
            j = (uint32_t)v->wait;
            v->wait = 0;
        }
        if (v->voice != EN_BV_BELLS) {           /* (v2.3) a piano's strings and hammer */
            /* each partial's level drawn as a line across the chunk (its two stages worked out at the chunk's ends: at
             * most 5.8 ms, against a fast stage of 0.1 s and more), a partial faded out skipped, the hammer only while
             * it sounds; the guard (its 2nd step on) keeps two partials and no second string */
            pn_t *q = &pn[i];
            const float gp = g * PN_GAIN * (v->voice == EN_BV_FELT ? 0.92f : 1.0f);
            const uint32_t nn = n - j;
            const int maxk = guard >= 2 ? 2 : PN_N, two = guard < 2;
            float e[PN_N], de[PN_N], ph[PN_N], inc[PN_N], e2 = q->af[0] + q->as[0], de2, e0;
            int ka[PN_N], na = 0, k, ham = q->hn > 1e-5f;
            for (k = 0; k < PN_N; k++) {
                const float es = q->af[k] + q->as[k];
                q->af[k] *= fm_exp2f((float)nn * q->df[k]);
                q->as[k] *= fm_exp2f((float)nn * q->ds[k]);
                if (k >= maxk || (k && es < 2e-5f))
                    continue;                    /* (faded out, or the guard's: its phase need not move) */
                e[na] = es;
                de[na] = (q->af[k] + q->as[k] - es) / (float)nn;
                ph[na] = q->ph[k];
                inc[na] = q->inc[k];
                ka[na++] = k;
            }
            e0 = q->af[0] + q->as[0];
            de2 = (e0 - e2) / (float)nn;
            if (!ham)
                q->hn = 0.0f;
            for (; j < n; j++) {
                float x = 0.0f, h = 0.0f;
                int a;
                for (a = 0; a < na; a++) {
                    x += sine(ph[a]) * e[a];
                    ph[a] += inc[a];
                    if (ph[a] >= 1.0f)
                        ph[a] -= 1.0f;
                    e[a] += de[a];
                }
                if (two) {
                    x += 0.35f * sine(q->ph2) * e2;
                    q->ph2 += q->inc2;
                    if (q->ph2 >= 1.0f)
                        q->ph2 -= 1.0f;
                }
                e2 += de2;
                if (ham) {
                    noise = noise * 1664525u + 1013904223u;
                    q->hz += q->hk * ((float)(int32_t)noise * (1.0f / 2147483648.0f) - q->hz);
                    h = q->hz * q->hn;
                    q->hn *= q->hd;
                }
                x = (x * att + h) * gp;
                mixl[j] += x * v->gl;
                mixr[j] += x * v->gr;
                rsend[j] += x * rs;
                esend[j] += x * 0.85f;
                att += (1.0f - att) * q->ar;
            }
            for (k = 0; k < na; k++)
                q->ph[ka[k]] = ph[k];
            v->att = att;
            v->amp = e0 + q->hn;                 /* (the meters, and the quietest voice taken first) */
            q->hz = fm_flush(q->hz);
            for (k = 0; k < PN_N; k++)
                q->af[k] = fm_flush(q->af[k]), q->as[k] = fm_flush(q->as[k]);
            if (e0 + q->as[1] + q->as[2] < 0.0006f && q->hn < 0.0006f) {   /* -64 dB: the voice is free again */
                v->on = 0;
                midi(0x81, v->note, 0);
            }
            continue;
        }
        for (; j < n; j++) {
            float m = sine(mph) * idx, x;
            float p = cph + m + 4.0f;            /* + 4 turns: positive for the table */
            x = sine(p) * amp * att * g;
            mixl[j] += x * v->gl;
            mixr[j] += x * v->gr;
            rsend[j] += x * rs;
            esend[j] += x * 0.85f;
            cph += v->cinc;
            mph += v->minc;
            if (cph >= 1.0f)
                cph -= 1.0f;
            if (mph >= 1.0f)
                mph -= 1.0f;
            amp *= v->adec;
            idx *= v->idec;
            att += (1.0f - att) * arate;         /* the strike: ~4 ms, or soft as a slowed piano (~50 ms) */
        }
        v->cph = cph;
        v->mph = mph;
        v->amp = amp;
        v->idx = idx;
        v->att = att;
        if (amp < 0.002f) {                      /* -54 dB: the voice is free again */
            v->on = 0;
            midi(0x81, v->note, 0);
        }
    }
}

/* the drums' bus: the mix itself, or, with Crush, padl / padr (free once the pad's bus is done) to be crushed */
static float *dbl = mixl, *dbr = mixr;

/* a hat: the metal and noise, high-passed (Chamberlin SVF, ~4 to 10 kHz by Hats); no pitch, little echo */
static void render_hat(drum_t *v, uint32_t n, float g, float pl, float pr)
{
    uint32_t j;
    int k;
    float x1, x2, amp, att;
    if (!v->on)
        return;
    x1 = v->x1, x2 = v->x2, amp = v->amp, att = v->att;
    for (j = 0; j < n; j++) {
        float in = 0.0f, hp, x;
        for (k = 0; k < 4; k++) {
            v->mph[k] += HAT_INC[k];
            in += (int32_t)v->mph[k] >= 0 ? 0.25f : -0.25f;
        }
        noise = noise * 1664525u + 1013904223u;
        in = 0.5f * in + 0.6f * (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - 0.8f * x1;
        x1 += hat_f * hp;
        x2 += hat_f * x1;
        x = hp * amp * att * g;
        dbl[j] += x * pl;
        dbr[j] += x * pr;
        rsend[j] += x * 0.2f;
        esend[j] += x * 0.08f;
        amp *= v->adec;
        att += (1.0f - att) * 0.3f;
    }
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->amp = amp;
    v->att = att;
    v->on = amp > 0.0005f;
}

/* (v2.3 made the drums deeper, the kick's fundamental and the snare's body up; v2.4 puts them back as v2.2's, the
 * player's choice: the drum EQ is the way to deepen them, docs/V24_DECISIONS.md)
 * v2.4.2, the kick heard (the player, on headphones: "the kick barely sounds in any pattern"): not deeper, more attack.
 * A click at its start (noise, its low part taken away, ~3 ms), its second harmonic twice v2.2's (80..130 Hz: what the
 * ear and a small speaker take as the kick), and the whole kick 3 dB up. HL_V22: v2.2's, sample for sample */
static void render_snare(drum_t *v, uint32_t n, float g, float pl, float pr)
{
    uint32_t j;
    float x1, x2, amp, att, ph, sn_f = 0.35f, sn_t = 190.0f * vsp * (1.0f / EN_SR);   /* (its body slowed too) */
    if (par[P_SNARE]) {                          /* Snare: its band and its body, darker (-) or brighter (+) */
        sn_f = fm_clampf(0.35f * fm_exp2f((float)par[P_SNARE] * 0.02f), 0.12f, 0.75f);
        sn_t = 190.0f * vsp * fm_exp2f((float)par[P_SNARE] * 0.01f) * (1.0f / EN_SR);
    }
    if (!v->on)
        return;
    x1 = v->x1, x2 = v->x2, amp = v->amp, att = v->att, ph = v->ph;
    for (j = 0; j < n; j++) {
        float in, hp, x;
        noise = noise * 1664525u + 1013904223u;
        in = (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - 0.9f * x1;                /* noise through a wide, middle band */
        x1 += sn_f * hp;
        x2 += sn_f * x1;
        x = (1.6f * x1 + 0.5f * sine(ph) * amp) * amp * att * g;   /* the tone dies faster than the noise */
        ph += sn_t;
        if (ph >= 1.0f)
            ph -= 1.0f;
        dbl[j] += x * pl;
        dbr[j] += x * pr;
        gsend[j] += x;                           /* the gated room (ROOM) */
        rsend[j] += x * 0.3f;                    /* room around it */
        esend[j] += x * 0.04f;
        amp *= v->adec;
        att += (1.0f - att) * 0.5f;
    }
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->ph = ph;
    v->amp = amp;
    v->att = att;
    v->on = amp > 0.0005f;
}

/* the snare's gated room (the '80s trick): the snare into a small bright room (three combs, two all-passes), and
 * the room through a gate that opens with each snare, holds 220 ms and shuts in 12 ms: a big burst of space that
 * stops dead. ROOM sets how much */
#define RC_TOTAL (1031 + 1327 + 1523 + 347 + 113)
static float rc_buf[RC_TOTAL];
static dl_t rc[5];
static const int RC_LEN[5] = {1031, 1327, 1523, 347, 113};
static float rc_lp[3], gate_env;

static void room_init(void)
{
    float *p = rc_buf;
    int k;
    for (k = 0; k < 5; k++) {
        rc[k].b = p;
        rc[k].n = RC_LEN[k];
        rc[k].i = 0;
        p += RC_LEN[k];
    }
    for (k = 0; k < RC_TOTAL; k++)
        rc_buf[k] = 0.0f;
    rc_lp[0] = rc_lp[1] = rc_lp[2] = gate_env = 0.0f;
    gate_hold = 0;
}

static void render_room(uint32_t n)
{
    uint32_t j;
    int k;
    if (room <= 0.0f || !groove_snr || (gate_hold <= 0 && gate_env < 1e-4f))
        return;                                  /* off, or the gate shut: nothing of it is heard */
    for (j = 0; j < n; j++) {
        float in = gsend[j], o[3], y, gt;
        for (k = 0; k < 3; k++) {                /* a comb: its output darkened, fed back */
            float z = tap(&rc[k], RC_LEN[k]);
            rc_lp[k] += 0.6f * (z - rc_lp[k]);
            push(&rc[k], fm_flush(in + 0.8f * rc_lp[k]));
            o[k] = z;
        }
        y = allpass(&rc[3], 347, o[0] + o[1] + o[2], 0.6f);
        y = allpass(&rc[4], 113, y, 0.6f);
        if (gate_hold > 0) {
            gate_hold--;
            gt = 1.0f;
        } else {
            gt = 0.0f;
        }
        gate_env += (gt - gate_env) * (gt > gate_env ? 0.25f : 1.0f / (0.012f * EN_SR));
        y *= gate_env * room * 0.55f;
        mixl[j] += y + 0.25f * (o[0] - o[2]) * gate_env * room;
        mixr[j] += y - 0.25f * (o[0] - o[2]) * gate_env * room;
    }
    gate_env = fm_flush(gate_env);
}

static void drums_repeat(uint32_t n);
static int drums_rep_on(void);
static void deq_bus(uint32_t n);
static uint8_t deq_on;
static void render_drums(uint32_t n)
{
    uint32_t j;
    const float g = pulse_vol * 1.1f;
    drum_t *v;
    const int crush = par[P_CRUSH] > 0 && (drum[0].on || drum[1].on || drum[2].on),
              drep = drums_rep_on(),               /* the drums-alone repeat (a key's) */
              dq = deq_on;                         /* (v2.3) the drum EQ */
    dbl = mixl, dbr = mixr;
    if (crush || drep || dq) {
        for (j = 0; j < n; j++)
            padl[j] = padr[j] = 0.0f;
        dbl = padl, dbr = padr;
    }
    v = &drum[0];                                /* thump: a sine falling to its note */
    if (v->on) {
        float ph = v->ph, inc = v->inc, amp = v->amp, att = v->att;
#if !HL_V22
        float ck = v->idx, cl = v->x1, ca = v->x2;   /* v2.4.2: the click's level, its noise's low part, its rise */
        uint32_t cn = v->mph[0];
#endif
        for (j = 0; j < n; j++) {
#if HL_V22
            float x = (sine(ph) + 0.4f * sine(ph * 2.0f)) * amp * att * g * 1.25f;   /* the second harmonic carries it on small
                                                  * speakers */
#else
            float x = softclip(KICK_SAT * (sine(ph) + KICK_H2 * sine(ph * 2.0f))) * (1.0f / KICK_SAT) * amp * att * g *
                      KICK_GAIN;                 /* (its peaks rounded: odd harmonics, 150..250 Hz, what is heard) */
            if (ck > 1e-4f) {                    /* the click: noise, its low part taken away, gone in ~3 ms */
                float z;
                cn = cn * 1664525u + 1013904223u;
                z = (float)(int32_t)cn * (1.0f / 2147483648.0f);
                cl += 0.3f * (z - cl);
                ca += (1.0f - ca) * 0.1f;        /* (rising in ~0.5 ms: an attack, not a step) */
                x += (z - cl) * ck * ca * g;
                ck *= KICK_CLICK_DEC;
            }
#endif
            dbl[j] += x;
            dbr[j] += x;
            rsend[j] += x * 0.1f;
            ph += inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            inc += (v->inc_end - inc) * 0.0012f;
            amp *= v->adec;
            att += (1.0f - att) * 0.02f;
        }
        v->ph = ph;
        v->inc = inc;
        v->amp = amp;
        v->att = att;
#if !HL_V22
        v->idx = ck;
        v->x1 = fm_flush(cl);
        v->x2 = ca;
        v->mph[0] = cn;
#endif
        v->on = amp > 0.0005f;
    }
    render_hat(&drum[1], n, g * 0.2f * HAT_UP, 0.6f, 1.0f);    /* closed: a little right */
    if (drum[2].snare)
        render_snare(&drum[2], n, g * 0.9f * SNARE_UP, 0.8f, 0.8f);   /* snare: in the middle */
    else
        render_hat(&drum[2], n, g * 0.14f * HAT_UP, 1.0f, 0.7f);   /* open: a little left */
    if (drep)
        drums_repeat(n);                         /* the drums' bus recorded, or replaced by its loop */
    if (dq)
        deq_bus(n);                              /* the drum EQ, before Crush */
    if (crush) {                                 /* Crush: fewer bits, then a lower rate */
        static float hl, hr, sl, sr;
        static int hc;
        const float c = (float)par[P_CRUSH] * 0.01f;
#if HL_V22                                       /* (v2.2..v2.4.2: 16 bits down to 4, the rate held down to an 8th) */
        const float q = fm_exp2f(15.0f - 11.0f * c), iq = 1.0f / q, sk = 1.0f;
        const int hold = HL_CRUSH_SR && guard < 2 ? 1 + (int)(c * 7.0f) : 1;
#else                                            /* v2.4.3, cleaner: down to 7 bits and a quarter of the rate (11 kHz),
                                                  * the hold's steps rounded off above ~9 kHz */
        const float q = fm_exp2f(15.0f - 8.0f * c), iq = 1.0f / q, sk = 0.72f;
        const int hold = HL_CRUSH_SR && guard < 2 ? 1 + (int)(c * 3.0f) : 1;
#endif
        for (j = 0; j < n; j++) {
            if (++hc >= hold) {
                hc = 0;
                hl = fm_floorf(padl[j] * q + 0.5f) * iq;
                hr = fm_floorf(padr[j] * q + 0.5f) * iq;
            }
            sl += (hl - sl) * sk;
            sr += (hr - sr) * sk;
            mixl[j] += sl;
            mixr[j] += sr;
        }
        sl = fm_flush(sl), sr = fm_flush(sr);
    } else if (drep || dq) {
        for (j = 0; j < n; j++) {
            mixl[j] += padl[j];
            mixr[j] += padr[j];
        }
    }
    dbl = mixl, dbr = mixr;
}

/* ------------------------------------------------------ v2: the master and LIVE --- */
/* The master (FX's second layer): a high-pass and a low-pass (TPT state-variable filters, Zavalishin), their
 * resonance (the level brought down as it rises), and a drive (a soft clip, its makeup gain^-0.9: its output
 * never reaches the limiter's knee). LIVE (FX's third): a repeat on the grid, a tape stop, a wash into the plate and
 * a DJ filter (it moves the master's two). Each is skipped while it is at rest: the render is then today's, sample
 * for sample. */
uint32_t (*en_ticks)(void);
volatile uint32_t en_prof_last[EN_NPROF], en_prof_max[EN_NPROF];
volatile float en_meter[4];
volatile uint8_t en_rep_slice, en_rep_n;
volatile float en_tape_speed = 1.0f;
volatile uint8_t en_cut_n;                       /* the era's cuts begun (counting, wrapping) */
volatile uint32_t en_cut_total;                  /* (v2.4, the diagnostics) the era's cuts begun since the start */
volatile uint8_t en_cut_why;                     /* (v2.4) why the grid's last 32nd had none: 1 cuts 0 or style 1, 2 Slow,
                                                  * 4 a repeat on the cut buffer, 8 the guard */
void en_prof_reset(void)
{
    int i;
    for (i = 0; i < EN_NPROF; i++)
        en_prof_max[i] = 0;
}


typedef struct { float a1, a2, a3, k; } svfc_t;
static void svfc_set(svfc_t *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 15.0f, 19000.0f) * (1.0f / EN_SR));
    c->a1 = 1.0f / (1.0f + g * (g + k));
    c->a2 = g * c->a1;
    c->a3 = g * c->a2;
    c->k = k;
}
static svfc_t m_hpc, m_lpc;
static float m_hz[2][2], m_lz[2][2];             /* the filters' states, a side */
static float m_hx, m_lx, m_dr = 1.0f, m_mk = 1.0f, m_comp = 1.0f, wash_s, m_hp1c;
static uint8_t m_hon, m_lon, m_don, m_hp1;       /* m_hp1: the high-pass as one pole (the fallback, or the guard) */

static void master_chunk(uint32_t n)             /* once a chunk: the targets glide (20 ms), the coefficients */
{
    const float k = fm_minf((float)n * (1.0f / (0.02f * EN_SR)), 1.0f);
    float ht = (float)par[P_HPF] * 0.01f, lt = (float)(100 - par[P_LPF]) * 0.01f, q, dt;
    const int dj = par[P_DJF];
    if (dj > 0)
        ht = fm_maxf(ht, (float)dj * 0.017f);    /* the DJ's right: the high-pass up to ~1.1 kHz */
    if (dj < 0)
        lt = fm_maxf(lt, (float)-dj * 0.018f);   /* its left: the low-pass down to ~250 Hz */
    m_hx += (ht - m_hx) * k;
    m_lx += (lt - m_lx) * k;
    if (ht <= 0.0f && m_hx < 0.002f) {           /* at rest: off, and clean for next time */
        m_hon = 0;
        m_hx = 0.0f;
        m_hz[0][0] = m_hz[0][1] = m_hz[1][0] = m_hz[1][1] = 0.0f;
    } else {
        m_hon = 1;
    }
    if (lt <= 0.0f && m_lx < 0.002f) {
        m_lon = 0;
        m_lx = 0.0f;
        m_lz[0][0] = m_lz[0][1] = m_lz[1][0] = m_lz[1][1] = 0.0f;
    } else {
        m_lon = 1;
    }
    q = 0.7071f + (float)par[P_RES] * 0.053f;    /* Q 0.7 .. 6 */
    {
        const uint8_t one = !HL_HP_RES;
        if (one != m_hp1)                        /* changing kind: the states start clean */
            m_hz[0][0] = m_hz[0][1] = m_hz[1][0] = m_hz[1][1] = 0.0f;
        m_hp1 = one;
    }
    if (m_hon && !m_hp1)
        svfc_set(&m_hpc, hp_hz(m_hx), 1.0f / q);
    else if (m_hon)                              /* the one pole's coefficient */
        m_hp1c = 1.0f - fm_expf(-FM_TWO_PI * hp_hz(m_hx) * (1.0f / EN_SR));
    if (m_lon)
        svfc_set(&m_lpc, lp_hz(m_lx), 1.0f / q);
    m_comp = 1.0f / (1.0f + 0.3f * (q - 0.7071f));   /* the resonance's peak, paid for in level */
    dt = par[P_DRIVE] > 0 ? fm_db2lin((float)par[P_DRIVE] * 0.18f) : 1.0f;   /* to +18 dB */
    m_dr += (dt - m_dr) * k;
    if (par[P_DRIVE] == 0 && m_dr < 1.001f) {
        m_dr = 1.0f;
        m_don = 0;
    } else {
        m_don = 1;
        m_mk = fm_powf(m_dr, -0.9f);            /* level near the piece's own, the clip's ceiling 0.15 */
    }
    wash_s += ((float)par[P_WASH] * 0.01f - wash_s) * fm_minf((float)n * (1.0f / (0.08f * EN_SR)), 1.0f);
    if (par[P_WASH] == 0 && wash_s < 0.001f)
        wash_s = 0.0f;
}

void en_master_state(float *hp, float *lp, float *q)
{
    *hp = m_hon ? hp_hz(m_hx) : 0.0f;
    *lp = m_lon ? lp_hz(m_lx) : 0.0f;
    *q = 0.7071f + (float)par[P_RES] * 0.053f;
}

/* ------------------------------------------------------------------ EQ --- */
/* v2.2, the general EQ: four bands at the very end (after the master's filters and drive, before the output's soft
 * limiter), stereo, RBJ biquads (a low shelf, two peaks of Q 0.9, a high shelf). Each band's gain (dB) and frequency
 * glide to their targets (~20 ms) and its coefficients are worked out once a chunk while they move. A band at 0 dB is
 * skipped, and with all four at 0 the render keeps the eras' own pass: bit for bit as before. While bands are up, the
 * level is brought down by their weighted average boost (never up), so a boost reshapes the sound without jumping out.
 * The global (the player's room), never the piece's: the UI keeps it in the project. */
#define EQ_N 4
#define EQ_Q 0.7f                                /* the peaks' Q (v2.4) */
typedef struct {
    float b0, b1, b2, a1, a2;
} bqc_t;
typedef struct {
    float g, f, gt, ft;                          /* dB and Hz, now and the targets */
    uint8_t on;
    bqc_t c;
    float z[2][2];                               /* transposed direct form II, a side */
} eqb_t;
static eqb_t eq[EQ_N] = {{0, 80, 0, 80, 0, {1, 0, 0, 0, 0}, {{0}}}, {0, 350, 0, 350, 0, {1, 0, 0, 0, 0}, {{0}}},
                         {0, 3000, 0, 3000, 0, {1, 0, 0, 0, 0}, {{0}}}, {0, 10000, 0, 10000, 0, {1, 0, 0, 0, 0}, {{0}}}};
/* v2.3, the drum EQ: the same four bands (a low shelf, two peaks of Q 0.9, a high shelf) on the drums' bus, by piece:
 * 63 Hz the kick's thump, 250 Hz the snare's body, 3.5 kHz the attack, 10 kHz the hats and the air. Flat, the drums
 * never go through it */
static eqb_t deq[EQ_N] = {{0, 63, 0, 63, 0, {1, 0, 0, 0, 0}, {{0}}}, {0, 250, 0, 250, 0, {1, 0, 0, 0, 0}, {{0}}},
                          {0, 3500, 0, 3500, 0, {1, 0, 0, 0, 0}, {{0}}}, {0, 10000, 0, 10000, 0, {1, 0, 0, 0, 0}, {{0}}}};
static uint8_t deq_on;
volatile uint8_t en_deq_scope;
volatile float en_deq_band[EQ_N];
static float deqs_lp[3], deqs_acc[EQ_N];
static uint8_t eq_on;                            /* any band not flat (or still gliding) */
static uint8_t eq_boost;                         /* (v2.4) a band of either EQ above 0 dB: the protection listens */
static float pr_env, pr_g = 1.0f;                /* (v2.4) the protection: the output's peak, and its gain */
static float dsz[3][EQ_N][2];
#define PR_CEIL 0.85f
#define PR_REL (1.0f - 1.0f / (0.3f * EN_SR))                    /* (v2.4) the drum EQ on the drums' sends: plate, echo, room */
volatile uint8_t en_eq_scope;                    /* the EQ page is up: measure the output by band */
volatile float en_eq_band[EQ_N];                 /* the output's level by band (its own crossovers), 0..~1 */
static float eqs_lp[3], eqs_acc[EQ_N];

static void eq_coef(int b, float g, float f, bqc_t *c)
{
    /* the cosine from the half angle's sine: at 40 Hz 1 - cos w is 4e-5, which a fast cosine's error would swamp */
    const float A = fm_db2lin(g * 0.5f), w = FM_TWO_PI * f * (1.0f / EN_SR), sh = fm_sinf(0.5f * w),
                cw = 1.0f - 2.0f * sh * sh, sw = 2.0f * sh * fm_sqrtf(fm_maxf(1.0f - sh * sh, 0.0f));
    float b0, b1, b2, a0, a1, a2;
    if (b == 0 || b == 3) {                      /* the shelves (slope 1) */
        const float al = sw * 0.70710678f, sa = 2.0f * fm_sqrtf(A) * al, s = b == 0 ? 1.0f : -1.0f;
        b0 = A * ((A + 1.0f) - s * (A - 1.0f) * cw + sa);
        b1 = s * 2.0f * A * ((A - 1.0f) - s * (A + 1.0f) * cw);
        b2 = A * ((A + 1.0f) - s * (A - 1.0f) * cw - sa);
        a0 = (A + 1.0f) + s * (A - 1.0f) * cw + sa;
        a1 = -s * 2.0f * ((A - 1.0f) + s * (A + 1.0f) * cw);
        a2 = (A + 1.0f) + s * (A - 1.0f) * cw - sa;
    } else {                                     /* the peaks, Q 0.7 (v2.4: v2.2's 0.9, a little wider) */
        const float al = sw * (1.0f / (2.0f * EQ_Q));
        b0 = 1.0f + al * A;
        b1 = -2.0f * cw;
        b2 = 1.0f - al * A;
        a0 = 1.0f + al / A;
        a1 = -2.0f * cw;
        a2 = 1.0f - al / A;
    }
    a0 = 1.0f / a0;
    c->b0 = b0 * a0, c->b1 = b1 * a0, c->b2 = b2 * a0, c->a1 = a1 * a0, c->a2 = a2 * a0;
}
static float bq_pow(const bqc_t *c, float ph)   /* |H|^2 where ph = sin^2(w/2) (RBJ's form: no cancellation near 0 Hz) */
{
    const float sb = c->b0 + c->b1 + c->b2, sa = 1.0f + c->a1 + c->a2,
                n = sb * sb - 4.0f * ph * (c->b0 * c->b1 + 4.0f * c->b0 * c->b2 + c->b1 * c->b2) +
                    16.0f * ph * ph * c->b0 * c->b2,
                d = sa * sa - 4.0f * ph * (c->a1 + 4.0f * c->a2 + c->a1 * c->a2) + 16.0f * ph * ph * c->a2;
    return fm_maxf(n, 1e-20f) / fm_maxf(d, 1e-20f);
}
static float bands_resp(const eqb_t *e, float hz)
{
    const float sh = fm_sinf(FM_PI * hz * (1.0f / EN_SR)), ph = sh * sh;
    float p = 1.0f;
    int b;
    for (b = 0; b < EQ_N; b++)
        if (e[b].on)
            p *= bq_pow(&e[b].c, ph);
    return 10.0f * fm_log2f(fm_maxf(p, 1e-12f)) * 0.30103f;
}
float en_eq_resp(float hz) { return bands_resp(eq, hz); }    /* the EQ's response now at hz, dB (for the screen) */
float en_deq_resp(float hz) { return bands_resp(deq, hz); }
void en_eq_state(int band, float *db, float *hz)
{
    *db = eq[band & 3].g;
    *hz = eq[band & 3].f;
}
void en_deq_state(int band, float *db, float *hz)
{
    *db = deq[band & 3].g;
    *hz = deq[band & 3].f;
}

static void bands_chunk(eqb_t *eq, uint8_t *on, uint32_t n)   /* once a chunk: the glides, the coefficients (v2.4: no
                                                  * compensation in level any more, the output's protection instead) */
{
    const float k = fm_minf((float)n * (1.0f / (0.02f * EN_SR)), 1.0f);
    int b, any = 0;
    for (b = 0; b < EQ_N; b++) {
        float dg = eq[b].gt - eq[b].g, lf = fm_log2f(eq[b].ft / eq[b].f);
        if (dg != 0.0f || lf != 0.0f) {
            if (fm_fabsf(dg) < 0.01f && fm_fabsf(lf) < 0.0015f)
                eq[b].g = eq[b].gt, eq[b].f = eq[b].ft;   /* there: exact */
            else
                eq[b].g += dg * k, eq[b].f *= fm_exp2f(lf * k);
            if (eq[b].g == 0.0f) {               /* flat: out of the path, its state clean for next time */
                eq[b].on = 0;
                eq[b].z[0][0] = eq[b].z[0][1] = eq[b].z[1][0] = eq[b].z[1][1] = 0.0f;
            } else {
                eq[b].on = 1;
                eq_coef(b, eq[b].g, eq[b].f, &eq[b].c);
            }
        }
        any |= eq[b].on;
    }
    *on = (uint8_t)any;
}
static void eq_chunk(uint32_t n)
{
    int b, up = 0, dq0 = deq_on;
    /* v2.4: neither EQ pays for its boosts in level any more (v2.2's compensation took half of each, so +12 dB was
     * heard as +6): a boost is heard as itself. The output's protection (render_chunk) only steps in near the
     * limiter's knee */
    bands_chunk(eq, &eq_on, n);
    bands_chunk(deq, &deq_on, n);
    for (b = 0; b < EQ_N; b++)
        up |= (eq[b].on && eq[b].g > 0.0f) || (deq[b].on && deq[b].g > 0.0f);
    eq_boost = (uint8_t)up;
    if (!up && pr_g > 0.9999f)
        pr_env = 0.0f, pr_g = 1.0f;
    if (deq_on && !dq0) {                        /* the drum EQ on: its sends' state clean */
        int k;
        for (k = 0; k < 3; k++)
            for (b = 0; b < EQ_N; b++)
                dsz[k][b][0] = dsz[k][b][1] = 0.0f;
    }
}
static inline void bands_sample(eqb_t *eq, float *l, float *r)
{
    float x[2] = {*l, *r};
    int b, s;
    for (b = 0; b < EQ_N; b++) {
        if (!eq[b].on)
            continue;
        for (s = 0; s < 2; s++) {
            const bqc_t *c = &eq[b].c;
            float *z = eq[b].z[s], y = c->b0 * x[s] + z[0];
            z[0] = c->b1 * x[s] - c->a1 * y + z[1];
            z[1] = c->b2 * x[s] - c->a2 * y;
            x[s] = y;
        }
    }
    *l = x[0];
    *r = x[1];
}
static inline void eq_sample(float *l, float *r) { bands_sample(eq, l, r); }
static void bands_flush(eqb_t *eq)
{
    int b, s;
    for (b = 0; b < EQ_N; b++)
        for (s = 0; s < 2; s++)
            eq[b].z[s][0] = fm_flush(eq[b].z[s][0]), eq[b].z[s][1] = fm_flush(eq[b].z[s][1]);
}
static void eq_flush(void) { bands_flush(eq); }
static void deq_bus(uint32_t n)                  /* the drum EQ on the drums' bus (padl, padr); its analyser */
{
    static const float K[3] = {0.0281f, 0.1327f, 0.5098f};   /* as the EQ page's: ~200 Hz, ~1 kHz, ~5 kHz */
    uint32_t j;
    int b;
    /* (in mid and side: the kick and the snare sit in the middle, only the hats lean, so the side gets the high mid
     * and the high shelf alone, the hats' part: six biquads a sample instead of eight, from the FM-1's own load; a side
     * holds nothing of the kick or the snare for the low bands to move) */
    for (j = 0; j < n; j++) {
        float m = 0.5f * (padl[j] + padr[j]), sd = 0.5f * (padl[j] - padr[j]);
        int b;
        for (b = 0; b < EQ_N; b++) {
            const bqc_t *c = &deq[b].c;
            float *z = deq[b].z[0], y;
            if (!deq[b].on)
                continue;
            y = c->b0 * m + z[0];
            z[0] = c->b1 * m - c->a1 * y + z[1];
            z[1] = c->b2 * m - c->a2 * y;
            m = y;
        }
        for (b = 2; b < EQ_N; b++) {
            const bqc_t *c = &deq[b].c;
            float *z = deq[b].z[1], y;
            if (!deq[b].on)
                continue;
            y = c->b0 * sd + z[0];
            z[0] = c->b1 * sd - c->a1 * y + z[1];
            z[1] = c->b2 * sd - c->a2 * y;
            sd = y;
        }
        padl[j] = m + sd;
        padr[j] = m - sd;
    }
    {   /* v2.4: the drums' sends too (the plate, the echo, the snare's room: render_chunk renders the drums first while
         * the drum EQ is on, so these hold the drums' alone), so their tails follow the EQ as the dry does */
        float *sb[3] = {rsend, esend, gsend};
        int k;
        for (k = 0; k < 3 && guard >= 3; k++)    /* (the guard's 3rd step sets them aside: their state clean) */
            for (b = 0; b < EQ_N; b++)
                dsz[k][b][0] = dsz[k][b][1] = 0.0f;
        for (k = 0; k < 3 && guard < 3; k++) {
            float *x = sb[k];
            for (b = 0; b < EQ_N; b++) {
                const bqc_t *c = &deq[b].c;
                float *z = dsz[k][b], z0 = z[0], z1 = z[1];
                if (!deq[b].on)
                    continue;
                for (j = 0; j < n; j++) {
                    float y = c->b0 * x[j] + z0;
                    z0 = c->b1 * x[j] - c->a1 * y + z1;
                    z1 = c->b2 * x[j] - c->a2 * y;
                    x[j] = y;
                }
                z[0] = fm_flush(z0), z[1] = fm_flush(z1);
            }
        }
    }
    bands_flush(deq);
    if (!en_deq_scope)
        return;
    for (j = 0; j < n; j++) {
        float x = 0.5f * (padl[j] + padr[j]) * 0.36f, lo, prev = 0.0f;
        for (b = 0; b < 3; b++) {
            deqs_lp[b] += K[b] * (x - deqs_lp[b]);
            lo = deqs_lp[b] - prev;
            deqs_acc[b] += lo * lo;
            prev = deqs_lp[b];
        }
        lo = x - deqs_lp[2];
        deqs_acc[3] += lo * lo;
    }
    for (b = 0; b < EQ_N; b++) {
        float v = fm_sqrtf(deqs_acc[b] / (float)(n ? n : 1)) * 3.0f;
        en_deq_band[b] = en_deq_band[b] * 0.8f + fm_minf(v, 1.5f) * 0.2f;
        deqs_acc[b] = 0.0f;
    }
    for (b = 0; b < 3; b++)
        deqs_lp[b] = fm_flush(deqs_lp[b]);
}
static void eq_scope(const int32_t *out, uint32_t n)   /* the EQ page's analyser: three one-pole crossovers, mono */
{
    static const float K[3] = {0.0281f, 0.1327f, 0.5098f};   /* ~200 Hz, ~1 kHz, ~5 kHz */
    uint32_t j;
    int b;
    for (j = 0; j < n; j++) {
        float x = (float)(out[2 * j] + out[2 * j + 1]) * (0.5f / 8388608.0f), lo = x, prev = 0.0f;
        for (b = 0; b < 3; b++) {
            eqs_lp[b] += K[b] * (x - eqs_lp[b]);
            lo = eqs_lp[b] - prev;
            eqs_acc[b] += lo * lo;
            prev = eqs_lp[b];
        }
        lo = x - eqs_lp[2];
        eqs_acc[3] += lo * lo;
    }
    for (b = 0; b < EQ_N; b++) {
        float v = fm_sqrtf(eqs_acc[b] / (float)(n ? n : 1)) * 3.0f;
        en_eq_band[b] = en_eq_band[b] * 0.8f + fm_minf(v, 1.5f) * 0.2f;
        eqs_acc[b] = 0.0f;
    }
    for (b = 0; b < 3; b++)
        eqs_lp[b] = fm_flush(eqs_lp[b]);
}
static void deq_target(int b, int which, int v)  /* (apply) the drum EQ's: a band's gain in half dB, or its Hz */
{
    if (which == 0)
        deq[b & 3].gt = (float)v * 0.5f;
    else
        deq[b & 3].ft = (float)v;
}
static void eq_target(int b, int which, int v)   /* (drain) a band's gain in half dB, or its frequency in Hz */
{
    if (which == 0)
        eq[b & 3].gt = (float)v * 0.5f;
    else
        eq[b & 3].ft = (float)v;
}

#if HL_HP_RES
static inline float svf_hp(const svfc_t *c, float *z, float x)
{
    float v3 = x - z[1], v1 = c->a1 * z[0] + c->a2 * v3, v2 = z[1] + c->a2 * z[0] + c->a3 * v3;
    z[0] = 2.0f * v1 - z[0];
    z[1] = 2.0f * v2 - z[1];
    return x - c->k * v1 - v2;
}
#endif
static inline float svf_lp(const svfc_t *c, float *z, float x)
{
    float v3 = x - z[1], v1 = c->a1 * z[0] + c->a2 * v3, v2 = z[1] + c->a2 * z[0] + c->a3 * v3;
    z[0] = 2.0f * v1 - z[0];
    z[1] = 2.0f * v2 - z[1];
    return v2;
}

/* LIVE's buffers: the repeat's 1/16 and 1/32 (and the era's cuts) play from the cut buffer, the 1/4 and 1/8 and Slow
 * from the echo's tape, borrowed. All hold the output before the master, stereo, at half the rate (pairs averaged; read
 * back with a line between frames). v2.3: the tape is cut in two, so Slow plays over the repeats: the repeats' part
 * (0.95 s: a 1/4 down to 63 bpm, every piece's own tempo) and Slow's (0.45 s) */
#define CUT_N 6144                               /* frames: 0.28 s (a 1/16 down to 54 bpm) */
static int16_t cut_buf[2 * CUT_N];
#define TAPE_FR (TAPE_N / 2)                     /* the tape as LIVE's: 31 000 frames, 1.4 s */
#define REP_FR 21000                             /* the repeats' part of it */
#define SLOW_FR (TAPE_FR - REP_FR)               /* Slow's: 10 000 frames */
typedef struct {
    int16_t *b;
    int n, w;                                    /* its frames, the frame written next */
    float al, ar;
    uint8_t odd;
} rbuf_t;
static rbuf_t rb_cut = {cut_buf, CUT_N, 0, 0.0f, 0.0f, 0}, rb_tape = {tape, REP_FR, 0, 0.0f, 0.0f, 0},
              rb_slow = {tape + 2 * REP_FR, SLOW_FR, 0, 0.0f, 0.0f, 0};
static inline void rb_write(rbuf_t *r, float l, float x)
{
    if (!r->odd) {
        r->al = l, r->ar = x, r->odd = 1;
        return;
    }
    r->odd = 0;
    r->b[2 * r->w] = s16((r->al + l) * 0.5f);
    r->b[2 * r->w + 1] = s16((r->ar + x) * 0.5f);
    if (++r->w >= r->n)
        r->w = 0;
}
static inline void rb_read(const rbuf_t *r, float at, float *l, float *x)   /* at: a frame, may be fractional */
{
    int i0, i1;
    float f;
    if (at < 0.0f)
        at += (float)r->n;
    if (at < 0.0f)
        at += (float)r->n;
    i0 = (int)at;
    f = at - (float)i0;
    if (i0 >= r->n)
        i0 -= r->n;
    if (i0 >= r->n || i0 < 0)
        i0 = 0;
    i1 = i0 + 1 < r->n ? i0 + 1 : 0;
    *l = ((float)r->b[2 * i0] + ((float)r->b[2 * i1] - (float)r->b[2 * i0]) * f) * (1.0f / 12000.0f);
    *x = ((float)r->b[2 * i0 + 1] + ((float)r->b[2 * i1 + 1] - (float)r->b[2 * i0 + 1]) * f) * (1.0f / 12000.0f);
}

/* the repeat: armed by Repeat, it waits for the grid (a 1/4 on a beat, a 1/8 on an eighth, ...), records one slice
 * while it plays through, then loops it until let go; each pass's edges faded (3 ms) */
enum { REP_IDLE, REP_ARMED, REP_REC, REP_LOOP };
static const float REP_STEPS[6] = {0.0f, 4.0f, 2.0f, 1.0f, 0.5f, 4.0f / 3.0f};   /* the slice, in sixteenths (5: 1/8T) */
static struct {
    uint8_t st, size;                            /* the state; the size it was armed with (P_REPEAT, or a key) */
    uint8_t rev, bits, drums;                    /* a key's variants: reversed, its bits down, the drums alone */
    float pitch;                                 /* the reading's speed: 1, or gliding down an octave (a key's) */
    rbuf_t *rb;
    float len, pos, mix, gain;                   /* the slice's frames, where in it, live (0) .. repeat (1); Decay's */
    int start, left;                             /* its first frame; frames still to record */
} rep;
/* the key held (v2.1): it plays what P_REPEAT plays from a knob, with its variants. v2.3: Slow is held apart (its two
 * keys), so it plays over whatever else is held */
volatile int8_t en_live_act = EN_LK_NONE;
volatile uint8_t en_slow, en_rep_st;
volatile float en_rep_ph, en_rep_speed = 1.0f, en_gate_g = 1.0f;
static int8_t lk = EN_LK_NONE;
static uint8_t slow_key;                         /* 0 none, 1 Slow, 2 Slow fast (the keys) */
static uint8_t gate_on, gate_shut;              /* the rhythmic gate (a key's): the output cut on every other 32nd */
static float gate_g = 1.0f;
/* Slow (v2.1's tape stop; v2.3: the last of LIVE's stages, over the repeats and the keys): the tape slows on its curve
 * (0.25 s; 0.08 s fast) down to a twentieth of the speed. Let go, it spins up (40 ms) while it crossfades back to the
 * live sound (60 ms), so what was left behind on the tape is never heard again at speed.
 *   Slow in full (the keys; the knob at 95 or more): never a jump. When the reading falls Slow's whole tape behind, the
 *   writing stops and the reading plays on through what the tape holds, ever slower; if it ever reached the end, it
 *   would fall silent there, as a stopped record.
 *   Slow in part (the knob below 95): a slower tape that keeps playing, so when it falls the whole tape behind, it is
 *   spliced to the newest sound through a 40 ms crossfade of two readings */
#define SPLICE 1764                              /* 40 ms */
static struct {
    uint8_t on, fast, held, full, frozen;
    int16_t xf;                                  /* samples left of a splice (two readings crossfading) */
    float rd, rd2, spd, mix, g, pl, pr;          /* the reading (and the splice's new one), the speed, live (0) ..
                                                  * tape (1), the reading's own gain (the end of a frozen tape);
                                                  * the last sample read */
} tstop;

static int rep_fits(int size, int *len)          /* the slice for a size, in frames, if its buffer holds it */
{
    float f = REP_STEPS[size] * step_len * 0.5f;
    int cap = (size <= 2 ? REP_FR : CUT_N) - 64;     /* (the triplet, 5: the cut buffer) */
    *len = (int)f;
    return f >= 8.0f && f < (float)cap;
}

static void live_grid(int at)                    /* a sixteenth (at 0) or a 32nd (at 3) */
{
    gate_shut = gate_on ? (uint8_t)(at != 0) : 0u;   /* the gate: open on the sixteenths, shut on the 32nds between */
    int step = (int)((sixteenth + 15u) & 15u), len, size = rep.size;   /* the step just begun */
    if (rep.st != REP_ARMED)
        return;
    if (size == 4 ? 0 : at != 0)                 /* a 1/32 on any 32nd; the others on a sixteenth ... */
        return;
    if ((size == 1 && (step & 3)) || (size == 2 && (step & 1)) || (size == 5 && (step & 3)))   /* ... a 1/4 and the
                                                  * 1/8 triplet on a beat, a 1/8 on an eighth */
        return;
    if (size <= 2 && !tape_hold)
        return;                                  /* the tape not yet free of the echo */
    while (size < 4 && !rep_fits(size, &len))
        size++;                                  /* too slow a tempo for its buffer: the next shorter */
    if (size == 5 && !rep_fits(5, &len))
        size = 4;
    if (!rep_fits(size, &len))
        return;
    rep.rb = size <= 2 ? &rb_tape : &rb_cut;
    rep.rb->odd = 0;
    rep.start = rep.rb->w;
    rep.len = (float)len;
    rep.left = len;
    rep.pos = 0.0f;
    rep.st = REP_REC;
    rep.gain = 1.0f;
#ifdef EN_HOST
    en_host.rep_starts++;
#endif
    en_rep_n = (uint8_t)(size == 5 ? 12 : 4 << (size - 1));   /* slices a bar: 4, 8, 16, 32; the triplet 12 */
}

static const uint8_t LK_SIZE[EN_LK_N] = {1, 2, 3, 4, 5, 0, 0, 2, 2, 3, 3, 0};
static void live_key(int act, int slow)          /* the key held (or EN_LK_NONE), and Slow's (0, 1, 2 fast) */
{
    if (act == EN_LK_STOP || act == EN_LK_STOPF) /* (v2.1's way: Slow as the key held, alone) */
        slow = act == EN_LK_STOPF ? 2 : 1, act = EN_LK_NONE;
    lk = (int8_t)(act >= 0 && act < EN_LK_N ? act : EN_LK_NONE);
    slow_key = (uint8_t)(slow >= 0 && slow <= 2 ? slow : 0);
    en_live_act = lk;
    en_slow = slow_key;
    gate_on = lk == EN_LK_GATE;
}
static void live_chunk(uint32_t n)               /* once a chunk: who has the tape, the states */
{
    /* the tape's Slow: the keys, or the knob at 95 or more (a crawl); the knob part way slows the garden itself (vsp) */
    const int want = lk >= 0 ? LK_SIZE[lk] : par[P_REPEAT], knob = par[P_TSTOP],
              stop = slow_key ? 100 : knob >= 95 ? knob : 0;
    {   /* the garden's speed: 2^(-knob/94), an octave at 94; at 95 and over the tape's crawl alone, as the keys (the
         * garden back to 1 on the tape's own curve: as both glide 0.25 s, what is heard only ever slows); 0.25 s */
        const float vt = knob > 0 && knob < 95 ? fm_exp2f(-(float)knob * (1.0f / 94.0f)) : 1.0f;
        if (vsp != vt) {
            vsp += (vt - vsp) * fm_minf((float)n / (0.25f * EN_SR), 1.0f);
            if (fm_fabsf(vsp - vt) < 1e-4f)
                vsp = vt;
            tempo_set();
        }
    }
    tstop.fast = slow_key == 2;
    tstop.held = stop > 0;
    const int need_tape = stop > 0 || want == 1 || want == 2;
    if (need_tape || tape_hold) {
        if (need_tape) {                         /* the echo fades out (50 ms), then the tape is LIVE's */
            tape_wipe = 0;
            echo_g -= (float)n * (1.0f / (0.05f * EN_SR));
            if (echo_g <= 0.0f) {
                echo_g = 0.0f;
                if (!tape_hold) {
                    tape_hold = 1;
                    rb_tape.w = 0;
                    rb_tape.odd = 0;
                }
            }
        } else if (rep.st == REP_IDLE && !tstop.on) {   /* given back: wiped, then the echo again */
            if (!tape_wipe)
                tape_wipe = TAPE_N;
            {
                int32_t k = tape_wipe > 4096 ? 4096 : tape_wipe, i;
                for (i = 0; i < k; i++)
                    tape[TAPE_N - tape_wipe + i] = 0;
                tape_wipe -= k;
            }
            if (!tape_wipe) {
                tape_hold = 0;
                tape_acc = tape_lp = tape_hp = tape_p1 = tape_p2 = tape_c1 = tape_c2 = 0.0f;
            }
        }
    } else if (echo_g < 1.0f) {
        echo_g += (float)n * (1.0f / (0.3f * EN_SR));
        if (echo_g >= 1.0f)
            echo_g = 1.0f;
    }
    /* the repeat (v2.3: Slow no longer lets it go) */
    if (rep.st == REP_IDLE && want > 0) {
        rep.st = REP_ARMED;
        rep.size = (uint8_t)want;
        rep.rev = lk == EN_LK_REV;
        rep.bits = lk == EN_LK_CRUSH ? (HL_V22 ? 6 : 8) : 0;   /* (v2.4.3: 8 bits, cleaner than v2.3's 6) */
        rep.drums = lk == EN_LK_DRUMS;
        rep.pitch = 1.0f;
    } else if (rep.st != REP_IDLE && (want != rep.size || rep.rev != (lk == EN_LK_REV) ||
                                      rep.drums != (lk == EN_LK_DRUMS) || (rep.bits != 0) != (lk == EN_LK_CRUSH))) {
        if (rep.st == REP_LOOP || rep.st == REP_REC)
            rep.st = REP_LOOP, rep.size = 0;     /* let go: it fades back to live, then idles */
        else
            rep.st = REP_IDLE;
    }
    if (rep.st == REP_LOOP && rep.size == 0 && rep.mix <= 0.0f) {
        rep.st = REP_IDLE;
        en_rep_n = 0;
    }
    /* Slow: its speed glides (0.25 s) to 1 - Stop */
    if (stop > 0 && tape_hold && !tstop.on) {
        int i;
        tstop.on = 1;
        tstop.frozen = 0;
        tstop.xf = 0;
        rb_slow.w = 0;
        rb_slow.odd = 0;
        for (i = 2 * (SLOW_FR - 16); i < 2 * SLOW_FR; i++)
            rb_slow.b[i] = 0;                    /* the frames just behind the writing: never an old sound */
        tstop.rd = (float)(SLOW_FR - 4);
        tstop.spd = 1.0f;
        tstop.mix = 0.0f;
        tstop.g = 1.0f;
        tstop.pl = tstop.pr = 0.0f;
    }
    tstop.full = stop >= 95;
    if (tstop.on) {
        float tgt = stop > 0 ? 0.05f + 0.95f * (1.0f - (float)stop * 0.01f) : 1.0f,
              tau = stop > 0 ? (tstop.fast ? 0.08f : 0.25f) : 0.04f;
        tstop.spd += (tgt - tstop.spd) * fm_minf((float)n / (tau * EN_SR), 1.0f);
        if (stop == 0 && tstop.mix <= 0.0f)
            tstop.on = 0, tstop.spd = 1.0f;
    }
    en_tape_speed = vsp * (tstop.on ? tstop.spd + (1.0f - tstop.spd) * (1.0f - tstop.mix) : 1.0f);   /* as heard */
    if (lk == EN_LK_PITCH && rep.st == REP_LOOP)    /* the pitch key: the repeat glides down an octave (0.6 s) */
        rep.pitch += (0.5f - rep.pitch) * fm_minf((float)n * (1.0f / (0.6f * EN_SR)), 1.0f);
    en_rep_ph = rep.st == REP_LOOP && rep.len > 0.0f ? rep.pos / rep.len : 0.0f;
    en_rep_st = rep.st;
    en_rep_speed = rep.st == REP_LOOP ? (rep.rev ? -rep.pitch : rep.pitch) : 1.0f;
    en_gate_g = gate_g;
}

#define XF (1.0f / (0.003f * EN_SR))             /* a crossfade's step: 3 ms */
static inline void slow_sample(float *l, float *r)   /* Slow, the last of LIVE */
{
    const float il = *l, ir = *r;
    float tl, tr, lag;
    if (!tstop.frozen)
        rb_write(&rb_slow, il, ir);
    lag = (float)rb_slow.w - tstop.rd;
    if (lag < 0.0f)
        lag += (float)rb_slow.n;
    if (tstop.frozen) {
        if (!tstop.full && !tstop.xf) {          /* eased out of a full Slow: writing again, spliced to the newest */
            tstop.frozen = 0;
            tstop.rd2 = (float)(rb_slow.w >= 8 ? rb_slow.w - 8 : rb_slow.w - 8 + rb_slow.n);
            tstop.xf = SPLICE;
        } else if (lag < 16.0f) {
            tstop.g = fm_maxf(tstop.g - XF * 0.1f, 0.0f);   /* the end of the tape: silent, as a stopped record */
        }
    } else if (lag > (float)(rb_slow.n - 256) && !tstop.xf) {
        if (tstop.full) {
            tstop.frozen = 1;                    /* the writing stops: what the tape holds plays on */
        } else {
            tstop.rd2 = (float)(rb_slow.w >= 8 ? rb_slow.w - 8 : rb_slow.w - 8 + rb_slow.n);
            tstop.xf = SPLICE;                   /* a slower tape that keeps playing: spliced, crossfaded */
#ifdef EN_HOST
            en_host.tstop_jumps++;
#endif
        }
    }
    rb_read(&rb_slow, tstop.rd, &tl, &tr);
    tstop.rd += 0.5f * tstop.spd;
    if (tstop.rd >= (float)rb_slow.n)
        tstop.rd -= (float)rb_slow.n;
    if (tstop.xf) {                              /* the splice: equal power, the old reading out, the new in */
        float nl, nr, a = (float)tstop.xf * (1.0f / (float)SPLICE), go = sine(0.25f * a), gn = sine(0.25f * (1.0f - a));
        rb_read(&rb_slow, tstop.rd2, &nl, &nr);
        tstop.rd2 += 0.5f * tstop.spd;
        if (tstop.rd2 >= (float)rb_slow.n)
            tstop.rd2 -= (float)rb_slow.n;
        tl = tl * go + nl * gn;
        tr = tr * go + nr * gn;
        if (--tstop.xf == 0)
            tstop.rd = tstop.rd2;
    }
    {   /* the half rate's image at the top (its frames alternating with the lines between them): two samples
         * averaged, a zero at 22 kHz, -3 dB at 11 kHz (the tape is darker anyway) */
        float al = tl, ar = tr;
        tl = 0.5f * (tl + tstop.pl) * tstop.g;
        tr = 0.5f * (tr + tstop.pr) * tstop.g;
        tstop.pl = al, tstop.pr = ar;
    }
    if (tstop.held)                              /* in: 10 ms; let go: out in 60 ms, while it spins up */
        tstop.mix = fm_minf(tstop.mix + XF * 0.3f, 1.0f);
    else
        tstop.mix = fm_maxf(tstop.mix - XF * 0.05f, 0.0f);
    *l = il + (tl - il) * tstop.mix;
    *r = ir + (tr - ir) * tstop.mix;
}
static inline void live_sample(float *l, float *r)   /* one sample of LIVE: the repeat, the gate, then Slow */
{
    const float il = *l, ir = *r;
    if (rep.st == REP_REC && !rep.drums) {       /* recording, heard live (the drums alone: on their bus) */
        rb_write(rep.rb, il, ir);
        if (!rep.rb->odd && --rep.left <= 0)
            rep.st = REP_LOOP;
    }
    if (rep.st == REP_LOOP && !rep.drums) {
        float pl, pr, e = fm_clampf(fm_minf(rep.pos, rep.len - rep.pos) * (1.0f / 64.0f), 0.0f, 1.0f), m;
        rb_read(rep.rb, (float)rep.start + (rep.rev ? rep.len - rep.pos : rep.pos), &pl, &pr);
        rep.pos += 0.5f * rep.pitch;
        if (rep.pos >= rep.len) {
            rep.pos -= rep.len;
            rep.gain *= 1.0f - (float)live_amt[EN_LA_DECAY] * 0.006f;   /* Decay: each pass quieter (to 40 %) */
        }
        if (rep.bits) {                          /* the crush key: its bits down */
            float q = (float)(1 << (rep.bits - 1)), iq = 1.0f / q;
            pl = fm_floorf(pl * q + 0.5f) * iq;
            pr = fm_floorf(pr * q + 0.5f) * iq;
        }
        en_rep_slice = (uint8_t)((float)en_rep_n * rep.pos / rep.len);
        rep.mix = rep.size ? fm_minf(rep.mix + XF, 1.0f) : fm_maxf(rep.mix - XF, 0.0f);
        m = rep.mix * (float)live_amt[EN_LA_MIX] * 0.01f;   /* Mix: under the live sound .. alone */
        *l = il + (pl * e * rep.gain - il) * m;
        *r = ir + (pr * e * rep.gain - ir) * m;
    }
    if (gate_on || gate_g < 1.0f) {              /* the gate key: the sound cut on the 32nds (2 ms edges) */
        gate_g += ((gate_on && gate_shut ? 0.0f : 1.0f) - gate_g) * 0.012f;
        if (!gate_on && gate_g > 0.999f)
            gate_g = 1.0f;
        *l *= gate_g;
        *r *= gate_g;
    }
    if (tstop.on)
        slow_sample(l, r);
}


/* ------------------------------------------------------------ v2: the era's cuts --- */
/* Cuts (Colour's third knob): each era's own glitch, always on the pulse's grid (a sixteenth or a 32nd) and drawn
 * from a pattern that holds for eight bars (a hash of the bar's 32nd and a seed drawn every eighth bar), so the
 * cuts land on the same steps bar after bar and only change with the phrase. LIVE wins: while its repeat holds the
 * cut buffer, or the tape stop plays, there are none. At 0 nothing of this runs.
 *   After Dark (style 0)    a tape dropout (-12..-24 dB, darker, for a 16th); the pad flickering (dipped for a 16th,
 *                           a streetlight passing); a slow wow in the pad's chorus
 *   Long Glow (1)           on a bell's strike, its repeats an octave up and more, on the next 16ths, sent harder to
 *                           the plate: a shimmer made of the bells
 *   Clean Signal (2)        the last 32nd repeated for a 16th or an 8th, its bits down (12 to 8); a dry cut: the pad
 *                           silent for a 16th
 *   Cut & Paste (3)         a 32nd from one or two before played in its place (reordered); the last 16th repeated
 *                           (a beat repeat, crushed); the pad gated on the 32nds for an 8th */
static uint32_t crng = 0x2545F491u, cut_seed = 0x6C8E9CF5u, cut_bar;
static uint32_t cut_rnd(void)
{
    crng ^= crng << 13;
    crng ^= crng >> 17;
    crng ^= crng << 5;
    return crng;
}
static uint32_t cut_hash(uint32_t a, uint32_t b)
{
    uint32_t h = (a ^ (b * 0x9E3779B9u)) * 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    return h ^ (h >> 16);
}
enum { CUT_NONE, CUT_DROP, CUT_FLICK, CUT_REP, CUT_DRY, CUT_SLICE, CUT_GATE };
static struct {
    uint8_t type, bits;                          /* bits: the repeat's (0 whole) */
    int32_t left, valid;                         /* samples left of it; frames recorded without a break */
    float len, pos, mix, start;                  /* a repeat or slice: its frames, where in it, live (0) .. cut (1) */
    float g, gt, dk, lpl, lpr;                   /* the dropout's gain (gliding to gt) and darkening */
    int32_t gate_n;                              /* the gate: samples to its next 32nd */
    uint8_t gate_on;
} cut = {CUT_NONE, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0};

static int cuts_buffered(void)                   /* this era's cuts play from the cut buffer, and it is theirs */
{
    return par[P_CUTS] > 0 && par[P_CUTSTYLE] >= 2 && !tstop.on && !(rep.st != REP_IDLE && rep.rb == &rb_cut);
}

static void cut_mark(int32_t delay)              /* the host's grid check: a cut starts delay samples from now */
{
#ifdef EN_HOST
    float g = step_len * 0.5f, t = (float)en_host.frames + (float)delay, k = t / g, d;
    uint32_t bar = sixteenth > 0 ? (sixteenth - 1u) / 16u : 0u;
    d = (k - fm_floorf(k + 0.5f)) * g;
    en_host.cuts++;
    if (fm_fabsf(d) > 0.001f * EN_SR)
        en_host.cuts_off_grid++;
    if (bar < 1024u) {
        float bl = 16.0f * step_len, tb = t - fm_floorf(t / bl) * bl;
        en_host.bar_cuts[bar] |= 1u << ((uint32_t)fm_floorf(tb / g + 0.5f) & 31u);
        if (bar + 1u > en_host.nbars)
            en_host.nbars = bar + 1u;
    }
#else
    (void)delay;
#endif
}

static void cuts_bell(int l, int n, float vel, int32_t wait)   /* Long Glow: the strike's shimmer */
{
    const float c = (float)par[P_CUTS] * 0.01f;
    int r, reps;
    (void)wait;
    if ((float)(cut_rnd() & 0xFFFFu) >= c * 0.45f * 65536.0f)
        return;
    reps = 1 + (c > 0.5f) + (c > 0.85f);
    en_cut_total++;
    bell_rs = 1.6f;
    for (r = 1; r <= reps && n + 12 * r <= 103; r++) {   /* on the grid: the strike's own sixteenth, then the next */
        bell_voice(l, n + 12 * r, vel * 0.42f / (float)r, (int32_t)(step_len * (float)r));
        cut_mark((int32_t)(step_len * (float)r));
    }
    bell_rs = 0.7f;
}

static void cuts_grid(int at)
{
    const float c = (float)par[P_CUTS] * 0.01f;
    const int style = par[P_CUTSTYLE], step = (int)((sixteenth + 15u) & 15u), s32 = step * 2 + (at != 0);
    float prob, len32;
    uint32_t h;
    if (at == 0 && step == 0 && (cut_bar++ & 7u) == 0u)
        cut_seed = cut_rnd();                    /* a new phrase: a new pattern of cuts */
    en_cut_why = (uint8_t)((c <= 0.0f || style == 1) | (tstop.on ? 2 : 0) |
                           (rep.st != REP_IDLE && rep.rb == &rb_cut ? 4 : 0));   /* (v2.4: never the guard's) */
    if (en_cut_why)
        return;
    if (cut.type != CUT_NONE || (style == 0 && at != 0))
        return;
    h = cut_hash(cut_seed, (uint32_t)s32 | (uint32_t)style << 8);
    prob = style == 0 ? 0.22f * c : style == 2 ? 0.14f * c : 0.2f * c;
    if ((float)(h & 0xFFFFu) >= prob * 65536.0f)
        return;
    h >>= 16;
    len32 = step_len * 0.25f;                    /* a 32nd, in frames at half the rate */
    {
        /* a repeat or a slice needs enough of the past, recorded without a break: judged before anything of the cut
         * now fading out is touched (its slice, its place) */
        float need = 0.0f;
        if (style == 2 && (h % 3u))
            need = len32;
        else if (style == 3 && h % 3u == 0u)
            need = len32 * (float)(2 + (int)(h >> 2 & 1u));
        else if (style == 3 && h % 3u == 1u)
            need = len32 * 2.0f;
        if (need > 0.0f && ((float)cut.valid < need + 8.0f || need >= (float)(CUT_N - 64)))
            return;                              /* not enough of the past in the buffer: no cut this time */
        if (need > 0.0f && cut.mix > 0.0f)
            return;                              /* the last repeat still fading: its slice is still read */
    }
    cut.bits = 0;
    if (style == 0) {
        if (h & 1u) {                            /* the dropout */
            cut.type = CUT_DROP;
            cut.gt = fm_db2lin(-12.0f - 12.0f * (float)(h >> 1 & 15u) * (1.0f / 15.0f));
        } else {                                 /* the flicker */
            cut.type = CUT_FLICK;
            pad_cut_t = 0.25f;
        }
        cut.left = (int32_t)step_len;
    } else if (style == 2) {
        if (h % 3u) {                            /* the last 32nd, repeated, its bits down */
            cut.type = CUT_REP;
            cut.len = len32;
            cut.start = (float)rb_cut.w - len32;
            cut.left = (int32_t)(step_len * (float)(1 + (h >> 2 & 1u)));
            cut.bits = (uint8_t)(12.0f - 4.0f * c + 0.5f);
        } else {                                 /* a dry cut: the pad out for a 16th */
            cut.type = CUT_DRY;
            pad_cut_t = 0.0f;
            cut.left = (int32_t)step_len;
        }
    } else {
        uint32_t k = h % 3u;
        if (k == 0u) {                           /* a 32nd from before, in this one's place */
            int back = 1 + (int)(h >> 2 & 1u);
            cut.type = CUT_SLICE;
            cut.len = len32;
            cut.start = (float)rb_cut.w - len32 * (float)(back + 1);
            cut.left = (int32_t)step_len;
            cut.bits = 9;
        } else if (k == 1u) {                    /* the last 16th, again: a beat repeat */
            cut.type = CUT_REP;
            cut.len = len32 * 2.0f;
            cut.start = (float)rb_cut.w - len32 * 2.0f;
            cut.left = (int32_t)(step_len * 2.0f);
            cut.bits = 8;
        } else {                                 /* the pad gated on the 32nds, for an 8th */
            cut.type = CUT_GATE;
            cut.left = (int32_t)(step_len * 2.0f);
            cut.gate_n = (int32_t)(step_len * 0.5f);
            cut.gate_on = 0;
            pad_cut_t = 0.0f;
        }
    }
    cut.pos = 0.0f;
    en_cut_n++;                                  /* (the Visuals page: a glitch with it) */
    en_cut_total++;
    cut_mark(0);
}

static void cuts_chunk(uint32_t n)               /* once a chunk: the cut's time, the gate, the wow */
{
    if (par[P_CUTS] > 0 && par[P_CUTSTYLE] == 0)
        cut_wow += (float)n * (0.33f / EN_SR);   /* After Dark's wow: a third of a hertz */
    if (cut_wow >= 1.0f)
        cut_wow -= 1.0f;
    if (cut.type == CUT_NONE)
        return;
    if (cut.type == CUT_GATE) {
        cut.gate_n -= (int32_t)n;
        if (cut.gate_n <= 0) {
            cut.gate_n += (int32_t)(step_len * 0.5f);
            cut.gate_on ^= 1u;
            pad_cut_t = cut.gate_on ? 1.0f : 0.0f;
        }
    }
    cut.left -= (int32_t)n;
    if (cut.left <= 0) {
        if (cut.type == CUT_DROP)
            cut.gt = 1.0f;
        if (cut.type == CUT_FLICK || cut.type == CUT_DRY || cut.type == CUT_GATE)
            pad_cut_t = 1.0f;
        cut.type = CUT_NONE;                     /* (the dropout and the repeat's mix glide out below) */
    }
}

static inline void cuts_sample(float *l, float *r)   /* one sample: record, play the repeat or slice, the dropout */
{
    const float il = *l, ir = *r;
    const int play = cut.type == CUT_REP || cut.type == CUT_SLICE;
    if (!play && cuts_buffered()) {               /* the buffer follows the output, but not while it is read */
        rb_write(&rb_cut, il, ir);
        if (!rb_cut.odd && cut.valid < CUT_N)
            cut.valid++;
    } else if (play) {
        cut.valid = 0;
    }
    cut.mix = play ? fm_minf(cut.mix + XF, 1.0f) : fm_maxf(cut.mix - XF, 0.0f);
    if (cut.mix > 0.0f) {
        float pl, pr, e;
        if (play) {
            cut.pos += 0.5f;
            if (cut.pos >= cut.len)
                cut.pos -= cut.len;
        }
        e = fm_clampf(fm_minf(cut.pos, cut.len - cut.pos) * (1.0f / 32.0f), 0.0f, 1.0f);
        rb_read(&rb_cut, cut.start + cut.pos, &pl, &pr);
        if (cut.bits) {                          /* its bits down */
            float q = (float)(1 << (cut.bits - 1)), iq = 1.0f / q;
            pl = fm_floorf(pl * q + 0.5f) * iq;
            pr = fm_floorf(pr * q + 0.5f) * iq;
        }
        *l = il + (pl * e - il) * cut.mix;
        *r = ir + (pr * e - ir) * cut.mix;
    }
    if (cut.g != 1.0f || cut.gt != 1.0f) {        /* the dropout: down in 5 ms, darker as it goes */
        cut.g += (cut.gt - cut.g) * 0.005f;
        if (cut.gt == 1.0f && cut.g > 0.9995f)
            cut.g = 1.0f;
        cut.dk = 1.0f - cut.g;
        cut.lpl += 0.25f * (*l - cut.lpl);
        cut.lpr += 0.25f * (*r - cut.lpr);
        *l = (*l + (cut.lpl - *l) * cut.dk) * cut.g;
        *r = (*r + (cut.lpr - *r) * cut.dk) * cut.g;
    }
}

static int drums_rep_on(void) { return rep.drums && (rep.st == REP_REC || rep.st == REP_LOOP); }
static void drums_repeat(uint32_t n)             /* the drums-alone repeat: on the drums' bus (padl, padr) */
{
    uint32_t j;
    for (j = 0; j < n; j++) {
        float il = padl[j], ir = padr[j];
        if (rep.st == REP_REC) {
            rb_write(rep.rb, il, ir);
            if (!rep.rb->odd && --rep.left <= 0)
                rep.st = REP_LOOP;
        } else {
            float pl, pr, e = fm_clampf(fm_minf(rep.pos, rep.len - rep.pos) * (1.0f / 64.0f), 0.0f, 1.0f), m;
            rb_read(rep.rb, (float)rep.start + rep.pos, &pl, &pr);
            rep.pos += 0.5f;
            if (rep.pos >= rep.len) {
                rep.pos -= rep.len;
                rep.gain *= 1.0f - (float)live_amt[EN_LA_DECAY] * 0.006f;
            }
            en_rep_slice = (uint8_t)((float)en_rep_n * rep.pos / rep.len);
            rep.mix = rep.size ? fm_minf(rep.mix + XF, 1.0f) : fm_maxf(rep.mix - XF, 0.0f);
            m = rep.mix * (float)live_amt[EN_LA_MIX] * 0.01f;
            padl[j] = il + (pl * e * rep.gain - il) * m;
            padr[j] = ir + (pr * e * rep.gain - ir) * m;
        }
    }
}

static void control(uint32_t n);
static uint32_t prof_acc[EN_NPROF];
#define PROF(k)                                                                                                        \
    do {                                                                                                               \
        if (en_ticks) {                                                                                                \
            uint32_t t1_ = en_ticks();                                                                                 \
            prof_acc[k] += t1_ - t0_;                                                                                  \
            t0_ = t1_;                                                                                                 \
        }                                                                                                              \
    } while (0)

#define DUCK_STEP()                                                                                                    \
    do {                                                                                                               \
        dk_g = dk_t > dk_g ? fm_minf(dk_g + 1.0f / (0.03f * EN_SR), 1.0f) : fm_maxf(dk_g - 1.0f / (0.015f * EN_SR), 0.0f); \
    } while (0)
static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j, t0_ = en_ticks ? en_ticks() : 0u;
    const int duck = dk_g != 1.0f || dk_t != 1.0f;
    const float rg = rev_send * rev_in_gain * (1.0f - 0.25f * arcm), eg = echo_send;
    int live, mst, cuts;
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = rsend[j] = esend[j] = gsend[j] = 0.0f;
    const int dfirst = deq_on;                   /* v2.4: the drum EQ on, the drums first: their sends alone, to EQ */
    if (dfirst) {
        render_drums(n);
        render_room(n);
    }
    render_pad(n);
    PROF(0);
    render_bass(n);
    PROF(1);
    render_bells(n);
    PROF(2);
    if (!dfirst) {
        render_drums(n);
        render_room(n);
    }
    PROF(3);
    live = tstop.on || rep.st == REP_REC || rep.st == REP_LOOP || gate_on || gate_g < 1.0f;
    cuts = cut.type != CUT_NONE || cut.mix > 0.0f || cut.g != 1.0f || cuts_buffered();
    mst = m_hon || m_lon || m_don;
    if (!live && !cuts && !mst && !eq_on && !eq_boost && wash_s <= 0.0f) {   /* nothing of v2 playing: the eras' one pass, as it was */
        for (j = 0; j < n; j++) {
            float wl, wr, l, r, el, er, xl, xr;
            echoes(esend[j] * eg, &el, &er, &xl, &xr);
            reverb((rsend[j] * rg + (el + er + xl + xr) * 0.35f * rev_send) * 0.8f, &wl, &wr);
            l = (mixl[j] + 0.75f * el + 0.3f * xl + 1.3f * wl) * 0.36f * gain * trim;
            r = (mixr[j] + 0.75f * er + 0.3f * xr + 1.3f * wr) * 0.36f * gain * trim;
            if (duck) {
                DUCK_STEP();
                l *= dk_g;
                r *= dk_g;
            }
#ifdef EN_HOST
            {
                float al = fm_fabsf(l), ar = fm_fabsf(r);
                en_host.pre_max = fm_maxf(en_host.pre_max, fm_maxf(al, ar));
                en_host.sat += (al > 1.0f) + (ar > 1.0f);
                en_host.nonfinite += !(al <= 1e30f) + !(ar <= 1e30f);
                en_host.denorm += (al > 0.0f && al < 1.1754944e-38f) + (ar > 0.0f && ar < 1.1754944e-38f);
            }
#endif
            out[2 * j] = (int32_t)(fm_tanhf(l) * 8300000.0f);
            out[2 * j + 1] = (int32_t)(fm_tanhf(r) * 8300000.0f);
        }
#ifdef EN_HOST
        en_host.frames += n;
#endif
        PROF(4);
        return;
    }
    if (wash_s > 0.0f) {                         /* Wash: the whole mix into the plate, the dry giving way */
        const float wi = wash_s * 0.07f, wd = 1.0f - 0.55f * wash_s, wo = 0.36f * (1.0f - 0.4f * wash_s);   /* wo: the
                                                  * level kept as the plate builds */
        for (j = 0; j < n; j++) {
            float wl, wr, el, er, xl, xr;
            echoes(esend[j] * eg, &el, &er, &xl, &xr);
            reverb((rsend[j] * rg + (el + er + xl + xr) * 0.35f * rev_send) * 0.8f + wi * (mixl[j] + mixr[j]), &wl, &wr);
            mixl[j] = (mixl[j] * wd + 0.75f * el + 0.3f * xl + 1.3f * wl) * wo;
            mixr[j] = (mixr[j] * wd + 0.75f * er + 0.3f * xr + 1.3f * wr) * wo;
        }
    } else {
        for (j = 0; j < n; j++) {
            float wl, wr, el, er, xl, xr;
            echoes(esend[j] * eg, &el, &er, &xl, &xr);
            reverb((rsend[j] * rg + (el + er + xl + xr) * 0.35f * rev_send) * 0.8f, &wl, &wr);
            mixl[j] = (mixl[j] + 0.75f * el + 0.3f * xl + 1.3f * wl) * 0.36f;
            mixr[j] = (mixr[j] + 0.75f * er + 0.3f * xr + 1.3f * wr) * 0.36f;
        }
    }
    PROF(4);
    for (j = 0; j < n; j++) {
        float l = mixl[j], r = mixr[j];
        if (live)
            live_sample(&l, &r);
        if (cuts)
            cuts_sample(&l, &r);
        if (mst) {
            if (m_hon) {
#if HL_HP_RES
                if (!m_hp1) {
                    l = svf_hp(&m_hpc, m_hz[0], l);
                    r = svf_hp(&m_hpc, m_hz[1], r);
                } else
#endif
                {                                /* one pole: the low part, taken away */
                    m_hz[0][0] += m_hp1c * (l - m_hz[0][0]);
                    m_hz[1][0] += m_hp1c * (r - m_hz[1][0]);
                    l -= m_hz[0][0];
                    r -= m_hz[1][0];
                }
            }
            if (m_lon) {
                l = svf_lp(&m_lpc, m_lz[0], l);
                r = svf_lp(&m_lpc, m_lz[1], r);
            }
            if (m_hon || m_lon) {
                l *= m_comp;
                r *= m_comp;
            }
            if (m_don) {
                l = softclip(l * m_dr) * m_mk;
                r = softclip(r * m_dr) * m_mk;
            }
        }
        if (eq_on)
            eq_sample(&l, &r);
        l = l * gain * trim;
        r = r * gain * trim;
        if (eq_boost) {   /* v2.4, the EQs' protection: only near the limiter's knee (a peak over 0.85 before it, -3 dB
                           * out of it): down at once, on the sample, back in about a second; a boost stays whole until
                           * the output nears the top */
            const float a = fm_maxf(fm_fabsf(l), fm_fabsf(r));
            float tg;
            pr_env = a > pr_env ? a : pr_env * PR_REL;
            tg = pr_env > PR_CEIL ? PR_CEIL / pr_env : 1.0f;
            pr_g = tg < pr_g ? tg : pr_g + (tg - pr_g) * 0.0001f;
            l *= pr_g;
            r *= pr_g;
        }
        if (duck) {
            DUCK_STEP();
            l *= dk_g;
            r *= dk_g;
        }
#ifdef EN_HOST
        {
            float al = fm_fabsf(l), ar = fm_fabsf(r);
            en_host.pre_max = fm_maxf(en_host.pre_max, fm_maxf(al, ar));
            en_host.sat += (al > 1.0f) + (ar > 1.0f);
            en_host.nonfinite += !(al <= 1e30f) + !(ar <= 1e30f);
            en_host.denorm += (al > 0.0f && al < 1.1754944e-38f) + (ar > 0.0f && ar < 1.1754944e-38f);
        }
#endif
        out[2 * j] = (int32_t)(fm_tanhf(l) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(fm_tanhf(r) * 8300000.0f);
    }
    if (mst) {
        for (j = 0; j < 2; j++) {
            m_hz[j][0] = fm_flush(m_hz[j][0]), m_hz[j][1] = fm_flush(m_hz[j][1]);
            m_lz[j][0] = fm_flush(m_lz[j][0]), m_lz[j][1] = fm_flush(m_lz[j][1]);
        }
    }
    if (cuts)
        cut.lpl = fm_flush(cut.lpl), cut.lpr = fm_flush(cut.lpr);
    if (eq_on)
        eq_flush();
#ifdef EN_HOST
    en_host.frames += n;
#endif
    PROF(5);
}

/* the arc: a slow tide, minutes long, between sparse (-1) and full (+1); Motion sets how far it goes */
static float arc, arc_tgt;
static uint32_t arc_left;

static void control(uint32_t n)                 /* once a chunk: the slow things */
{
    int i;
    mods_step(n);
    heads_step(n);
    if (arc_left <= n) {
        float r = frand() * 2.0f - 1.0f;
        arc_tgt = r * (0.6f + 0.4f * frand()) + (r > 0.0f ? 0.25f : -0.25f);   /* away from the middle */
        arc_left = (uint32_t)((50.0f + 100.0f * frand()) * EN_SR);
    } else {
        arc_left -= n;
    }
    if (en_playing)
        arc += (fm_clampf(arc_tgt, -1.0f, 1.0f) - arc) * (float)n * (1.0f / (35.0f * EN_SR));
    arcm = arc * motion;
    en_arc = arcm;
    if (wash_s > 0.0f && !en_frozen)              /* Wash: the plate held longer, to ~0.985 */
        pl_decay += ((pl_decay_t + (0.985f - pl_decay_t) * wash_s) - pl_decay) * 0.002f;
    else
        pl_decay += ((en_frozen ? 0.9995f : pl_decay_t) - pl_decay) * 0.002f;
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
    rev_in_gain += ((en_frozen ? 0.0f : 1.0f) - rev_in_gain) * 0.01f;
    if (en_playing && !en_frozen && !change_pending) {
        drift_left -= (float)n;
        if (!fifth_done && drift_left < 0.5f * drift_total) {
            fifth_done = 1;                      /* halfway: the bass may lean on the fifth */
            if (frand() < (float)par[P_FIFTH] * 0.01f && chord_nt >= 3)
                bass_to(chord_pcs[2]);
        }
        if (drift_left <= 0.0f)
            change_pending = 1;
    }
    en_drift = drift_total > 0.0f ? 1.0f - fm_clampf(drift_left / drift_total, 0.0f, 1.0f) : 0.0f;
    for (i = 0; i < EN_NLOOP; i++)
        en_loop_glow[i] *= 0.985f;
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_glow[i] *= 0.95f;
    en_snare_glow *= 0.95f;
    {   /* the mixer's meters: each layer's loudest voice, as it will be heard (its level squared, as the mix) */
        float b = 0.0f, d = 0.0f;
        for (i = 0; i < NBELL; i++)
            if (bell[i].on && bell[i].wait <= 0)
                b = fm_maxf(b, bell[i].amp * bell[i].att);
        for (i = 0; i < EN_NDRUM; i++)
            if (drum[i].on)
                d = fm_maxf(d, drum[i].amp);
        en_meter[0] = en_pad_level * pad_vol * 1.6f;
        en_meter[1] = b * bell_vol;
        en_meter[2] = en_bass_level * bass_vol * 1.4f;
        en_meter[3] = d * pulse_vol * 1.4f;
    }
}

volatile float en_out_level;
static float out_pk;
void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    const uint32_t frames0 = n;
    int i;
    for (i = 0; i < EN_NPROF; i++)
        prof_acc[i] = 0;
    drain();
    if (en_ext && ++ext_age > 100u)
        en_ext = 0;
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        int timed = en_playing && !en_ext;
        if (timed) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
        }
        if (k > n)
            k = n;
        {
            int32_t w = drums_wait();            /* a swung hit lands on its sample */
            if (w > 0 && (uint32_t)w < k)
                k = (uint32_t)w;
        }
        if (timed)
            pulse_left -= (float)k;
        control(k);
        master_chunk(k);
        eq_chunk(k);
        live_chunk(k);
        cuts_chunk(k);
        render_chunk(out, k, gain);
        en_held = (uint8_t)(dk_hold && dk_g <= 0.0f);   /* (v2.4.1: the UI saves once it is) */
        if (en_eq_scope)
            eq_scope(out, k);
        {   /* the output's level (v2.3: the autosave waits for silence, not the pad's alone): a peak every 4th
             * frame, held and falling 60 dB in 2 s */
            uint32_t j;
            int32_t m = 0;
            for (j = 0; j < 2u * k; j += 8u) {
                int32_t v = out[j] < 0 ? -out[j] : out[j], u = out[j + 1] < 0 ? -out[j + 1] : out[j + 1];
                m = v > m ? v : m;
                m = u > m ? u : m;
            }
            out_pk *= 1.0f - (float)k * (3.45f / EN_SR);
            if ((float)m > out_pk)
                out_pk = (float)m;
            en_out_level = out_pk * (1.0f / 8388608.0f);
        }
        drums_wait_step((int32_t)k);
        out += 2 * k;
        n -= k;
    }
    {
        uint32_t tot = 0;
        for (i = 0; i < EN_NPROF; i++) {
            en_prof_last[i] = prof_acc[i];
            if (prof_acc[i] > en_prof_max[i])
                en_prof_max[i] = prof_acc[i];
            tot += prof_acc[i];
        }
#if HL_GUARD
#ifdef EN_HOST
        if (en_host.fake_load > 0.0f)            /* the host's tests: a load the guard believes */
            tot = (uint32_t)(en_host.fake_load * (float)frames0 * (24000000.0f / EN_SR));
        if ((en_ticks || en_host.fake_load > 0.0f) && frames0) {
#else
        if (en_ticks && frames0) {               /* the guard: the render's load, as the platform smooths its own */
#endif
            static float gl;
            static uint32_t since;
            const float now = (float)tot / ((float)frames0 * (24000000.0f / EN_SR));   /* this block's: its real time */
            gl += (now - gl) * 0.0625f;
            since += frames0;
            if ((gl > GUARD_AVG || now > GUARD_ONE) && guard < 4 && since >= BLK) {
                guard++;
                since = 0;
            } else if (gl < 0.70f && guard > 0 && since > (uint32_t)(2.0f * EN_SR)) {
                guard--;
                since = 0;
            }
            en_guard = guard;
#ifdef EN_HOST
            if (guard > en_host.guard_max)
                en_host.guard_max = guard;
#endif
        }
#else
        (void)tot, (void)frames0;
#endif
    }
}
