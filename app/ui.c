/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 David (davidaparicio2205-dotcom): the eras' screens (visuals.c), the Colour page */
/* AMB-1 UI: the panel and the screen. Part of the unity build (after gfx.c and project.c); the host
 * simulator includes it too.
 *
 *   keys           the scale: each key adds or removes its note from the pool (the root stays)
 *   PLAY           the garden grows / rests        ARP   the next chord, now
 *   REC            FREEZE: the chord holds, the reverb rings on    OCT- / OCT+   the bells' octave
 *   SELECT the pages; with HOME held, the tempo   ALGORITHM mode (loads a pool)   PRESETS the piece (two an era;
 *                  Root is on the Setup page)
 *   HOME ENV ARP LFO SEQ FX GLO SEL   the pages: GARDEN, PAD, BELLS, BASS, PULSE, SPACE, SETUP, COLOUR
 *   EDIT           the next chord
 *   KNOB 1-4       the page's four values
 *   SAVE           saves (it also saves by itself a few seconds after a change, while resting);
 *                  held 1.5 s: the piece back to its recipe */
#include "fastmath.h"

/* the pages, one a layer (a button each); SELECT steps through them in this order */
/* the pages: eight a button's (its first layer, A), then the layers behind them (v2): pressing the button of the page
 * you are on goes to its next layer, and back round; another page's button, or SELECT, always lands on layer A */
/* v2.2: HOME's third layer, the EQ; GLO's second, Visuals. v2.3: SEQ's third, the drum EQ */
enum { V_GARDEN, V_PAD, V_BELLS, V_BASS, V_PULSE, V_SPACE, V_SETUP, V_COLOUR, NVIEWS,
       V_MIXER = NVIEWS, V_PADTX, V_BELLTX, V_BASSTX, V_DRUMTX, V_MASTER, V_LIVE, V_EQ, V_VIS, V_DEQ, NPAGES };
static const char *const VIEW_NAME[NPAGES] = {"Garden", "Pad", "Bells", "Bass", "Pulse", "Space", "Setup", "Colour",
                                              "Mixer", "Pad texture", "Bell texture", "Bass texture", "Drum texture",
                                              "Master", "Live", "EQ", "Visuals", "Drum EQ"};
static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_GLO, B_SEL};
static const uint8_t PAGE_BASE[NPAGES] = {V_GARDEN, V_PAD, V_BELLS, V_BASS, V_PULSE, V_SPACE, V_SETUP, V_COLOUR,
                                          V_GARDEN, V_PAD, V_BELLS, V_BASS, V_PULSE, V_SPACE, V_SPACE, V_GARDEN, V_SETUP,
                                          V_PULSE};
static const uint8_t PAGE_LAYER[NPAGES] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 1, 2};
static const uint8_t PAGE_NEXT[NPAGES] = {V_MIXER, V_PADTX, V_BELLTX, V_BASSTX, V_DRUMTX, V_MASTER, V_VIS, V_COLOUR,
                                          V_EQ, V_PAD, V_BELLS, V_BASS, V_DEQ, V_LIVE, V_SPACE, V_GARDEN, V_SETUP,
                                          V_PULSE};
static int page_layers(int base)
{
    return base == V_SPACE || base == V_GARDEN || base == V_PULSE ? 3 : base == V_COLOUR ? 1 : 2;
}
/* the four knobs of each page: a parameter, or one of these; and what the knob is called there */
enum { K_LEDS = 100, K_CPU, K_NONE, K_RMIX, K_RDEC,     /* K_RMIX, K_RDEC: LIVE's repeat mix and decay (never kept) */
       K_EQ0, K_EQ1, K_EQ2, K_EQ3, K_VIS0, K_VIS1, K_VIS2, K_VIS3 };   /* v2.2: the EQ's gains, the Visuals' knobs */
static const uint8_t VIEW_KNOB[NPAGES][4] = {
    {P_TEMPO, P_EVOLVE, P_MOTION, P_DRIFT},
    {P_PAD, P_SWELL, P_BRIGHT, P_PADTONE},
    {P_BELLS, P_DENSITY, P_BTONE, P_BVOICE},         /* v2.3: Voice where Octave was (OCT- and OCT+ are the octave) */
    {P_BASS, P_BASSOCT, P_GLIDE, P_FIFTH},
    {P_PULSE, P_PATTERN, P_SWING, P_HATS},
    {P_ECHO, P_ETIME, P_REVERB, P_SIZE},
    {P_ROOT, P_TUNE, P_MIDI, K_LEDS},
    {P_CHORUS, P_PHASER, P_CUTS, P_ROOM},
    {P_PAD, P_BELLS, P_BASS, P_PULSE},
    {P_PCUT, P_PWIDTH, P_AIR, P_PATK},
    {P_BDECAY, P_METAL, P_GLITCH, P_SPREAD},
    {P_BDRIVE, P_BCUT, P_BSUB, P_BGRAIN},
    {P_KICK, P_SNARE, P_HATDEC, P_CRUSH},
    {P_TSTOP, P_REPEAT, P_RES, P_DRIVE},             /* v2.2: Slow and Repeat held from a knob; HP/LP: the DJ's */
    {K_RMIX, K_RDEC, P_WASH, P_DJF},
    {K_EQ0, K_EQ1, K_EQ2, K_EQ3},
    {K_VIS0, K_VIS1, K_VIS2, K_VIS3},
    {P_DEQ0, P_DEQ1, P_DEQ2, P_DEQ3},
};
static const char *const KNOB_LABEL[NPAGES][4] = {
    {"Tempo", "Evolve", "Motion", "Drift"},
    {"Level", "Swell", "Bright", "Voice"},
    {"Level", "Density", "Tone", "Voice"},
    {"Level", "Octave", "Glide", "Fifth"},
    {"Level", "Pattern", "Swing", "Hats"},
    {"Echo", "Echo time", "Reverb", "Size"},
    {"Root", "Tune", "MIDI out", "Lights"},
    {"Chorus", "Phaser", "Cuts", "Room"},
    {"Pad", "Bells", "Bass", "Pulse"},
    {"Cutoff", "Width", "Air", "Attack"},
    {"Decay", "Metal", "Stutter", "Spread"},
    {"Drive", "Cutoff", "Sub", "Grain"},
    {"Kick", "Snare", "Hat decay", "Crush"},
    {"Slow", "Repeat", "Res", "Drive"},
    {"Mix", "Decay", "Wash", "DJ filter"},
    {"Low", "Low mid", "High mid", "High"},
    {"Speed", "Complexity", "Zoom", "Reactivity"},
    {"Low", "Low mid", "High mid", "High"},
};

#include "era_palette.h"                 /* the screen's colours: the four eras' (and the morph between them) */
static void vis_scene(int d);            /* (geom.c) v2.3: ALGORITHM on the Visuals page, the next or the last scene */

static struct {
    uint8_t view;
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    uint8_t enc_run[NE];               /* detents in the current quick run, per knob (accel) */
    uint32_t down_t[NB];               /* when each button went down */
    uint32_t turn_t;                   /* the last knob turn */
    uint8_t help;                      /* a button's card is up: the button + 1 */
    uint8_t reset_done;                /* SAVE held: the piece went back to its recipe this hold */
    uint8_t dirty;                     /* the project changed since the last save */
    uint32_t act_t, saved_t;
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame, main_t;              /* main_t: when the main band was last drawn */
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
} ui;

/* the screen reader (announce.c; speak() below): a message went to it this frame, so speak() leaves what it
 * changed be; and the transport as last said (PLAY says its own: the engine takes it a block later) */
static uint8_t sp_said;
static struct {
    uint8_t playing;
    uint32_t play_t;                   /* when PLAY (or the start) set it: the engine catches up within ms */
} sp_tp;
static void sp_piece(void);
static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader gets it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
/* a message for a moment in the header; flags: how a screen reader gets it (0: the caller tells it) */
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (flags && ann_on()) {
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void mark_dirty(void) { ui.dirty = 1; }
static void caps(char *d, const char *s, int n);
int ui_dirty(void) { return ui.dirty != 0; }

static int pool_count(uint32_t p)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return n;
}
static uint32_t pool_abs(void)                 /* the pool as absolute pitch classes */
{
    uint32_t p = proj.pool, r = (uint32_t)proj.par[P_ROOT];
    return ((p << r) | (p >> (12u - r))) & 0xFFFu;
}
static const char *mode_name(void)
{
    return proj.pool == EN_MODE_POOL[proj.par[P_MODE]] ? EN_MODE_NAME[proj.par[P_MODE]] : "Custom";
}

/* ----------------------------------------------------- LIVE on the keys --- */
/* v2.1: on the Live layer the keys stop editing the scale and play LIVE, momentarily: a key sounds while it is held;
 * let go, the live sound comes back on the grid. Of several held, the last pressed plays; let go, the one before it
 * (if still held) plays again. The same notes by MIDI, on this layer only. The scale is never touched from here.
 * v2.3: Slow's two keys are held apart, over the rest: Slow with a repeat (or any other key) plays both, Slow last */
static const int8_t LIVE_KEY[NKEYS] = {     /* key (0 = F3) -> its action (amb.h EN_LK_*), -1 none */
    EN_LK_REP4, EN_LK_REV, EN_LK_REP8, EN_LK_PITCH, EN_LK_REP16, EN_LK_DRUMS, EN_LK_REP32,    /* F3 .. B3 */
    EN_LK_REP8T, EN_LK_CRUSH, EN_LK_STOP, EN_LK_GATE, EN_LK_STOPF,                           /* C4 .. E4 */
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
static const char *const LIVE_NAME[EN_LK_N] = {"REPEAT 1/4", "REPEAT 1/8", "REPEAT 1/16", "REPEAT 1/32",
                                               "REPEAT 1/8T", "SLOW", "SLOW FAST", "REVERSE", "PITCH DOWN",
                                               "DRUMS ONLY", "CRUSH", "GATE"};
static struct {
    int8_t held[8];                              /* the keys held, in the order pressed */
    uint8_t n;
    int16_t amt[2];                              /* Mix, Decay */
} lv = {{0}, 0, {100, 0}};
static int lk_slow(int a) { return a == EN_LK_STOP || a == EN_LK_STOPF; }
static void live_send(void)                      /* the last pressed of the others, and the last of Slow's */
{
    int i, a = EN_LK_NONE, sl = 0;
    for (i = 0; i < lv.n; i++) {
        int x = LIVE_KEY[lv.held[i]];
        if (lk_slow(x))
            sl = x == EN_LK_STOPF ? 2 : 1;
        else
            a = x;
    }
    en_live_keys(a, sl);
}
static void live_press(int k)
{
    int i;
    if (k < 0 || k >= NKEYS || LIVE_KEY[k] < 0)
        return;
    for (i = 0; i < lv.n; i++)
        if (lv.held[i] == k)
            return;
    if (lv.n == 8)
        return;
    lv.held[lv.n++] = (int8_t)k;
    live_send();
}
static void live_release(int k)
{
    int i, j;
    for (i = 0; i < lv.n; i++)
        if (lv.held[i] == k) {
            for (j = i; j < lv.n - 1; j++)
                lv.held[j] = lv.held[j + 1];
            lv.n--;
            live_send();
            return;
        }
}
static void live_neutral(void)                   /* everything of LIVE's keys and amounts back to neutral */
{
    lv.n = 0;
    en_live_keys(EN_LK_NONE, 0);
    lv.amt[0] = 100, lv.amt[1] = 0;
    en_live_amt(EN_LA_MIX, 100);
    en_live_amt(EN_LA_DECAY, 0);
}

/* ------------------------------------------------------------ values --- */
static int knob_get(int k)
{
    if (k < P_NPARAMS)
        return proj.par[k];
    if (k == K_RMIX || k == K_RDEC)
        return lv.amt[k - K_RMIX];
    if (k >= K_EQ0 && k <= K_EQ3)
        return proj.eq_gain[k - K_EQ0];
    if (k >= K_VIS0 && k <= K_VIS3)
        return proj.vis[k - K_VIS0];
    if (k == K_LEDS)
        return proj.leds;
    if (k == K_CPU)
        return (int)plat_cpu_pct();
    return 0;
}
static void knob_range(int k, int *lo, int *hi)
{
    if (k < P_NPARAMS) {
        *lo = en_param_info(k)->lo;
        *hi = en_param_info(k)->hi;
    } else {
        *lo = k >= K_EQ0 && k <= K_EQ3 ? -EN_EQ_MAX : 0;
        *hi = k == K_LEDS ? 2 : k == K_CPU || k == K_RMIX || k == K_RDEC || (k >= K_VIS0 && k <= K_VIS3) ? 100 :
              k >= K_EQ0 && k <= K_EQ3 ? EN_EQ_MAX : 0;
    }
}
static const char *knob_name(int k)
{
    if (k < P_NPARAMS)
        return en_param_info(k)->name;
    if (k >= K_EQ0 && k <= K_EQ3)
        return KNOB_LABEL[V_EQ][k - K_EQ0];
    if (k >= K_VIS0 && k <= K_VIS3)
        return KNOB_LABEL[V_VIS][k - K_VIS0];
    return k == K_LEDS ? "Lights" : k == K_CPU ? "CPU" : k == K_RMIX ? "Mix" : k == K_RDEC ? "Decay" : "";
}
static void hz_text(int hz, char *b)            /* "80HZ", "350HZ", "1.2K", "16K" (the cells' capitals) */
{
    if (hz < 1000) {
        itoa_u((uint32_t)hz, b);
        while (*b)
            b++;
        *b++ = 'H', *b++ = 'Z';
    } else {
        int t = (hz + 50) / 100;                 /* tenths of a kHz */
        itoa_u((uint32_t)(t / 10), b);
        while (*b)
            b++;
        if (t < 100 && t % 10) {
            *b++ = '.';
            *b++ = (char)('0' + t % 10);
        }
        *b++ = 'K';
    }
    *b = 0;
}
static int eq_freq_shown(void)                   /* HOME held on either EQ: the Hz */
{
    return (ui.view == V_EQ || ui.view == V_DEQ) && (ui.btn >> B_HOME & 1u);
}
static void db_text(int hdb, char *b)            /* half dB: "+3.0", "-12.0", "0.0" */
{
    int a = hdb < 0 ? -hdb : hdb;
    if (hdb)
        *b++ = hdb < 0 ? '-' : '+';
    itoa_u((uint32_t)(a / 2), b);
    while (*b)
        b++;
    *b++ = '.';
    *b++ = a & 1 ? '5' : '0';
    *b = 0;
}
static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    if (k >= P_DEQ0 && k <= P_DEQ3 && eq_freq_shown()) {
        hz_text(EQ_HZ[proj.par[P_DEQF0 + k - P_DEQ0]], b);
    } else if (k >= P_DEQ0 && k <= P_DEQ3) {
        db_text(v, b);
    } else if (k < P_NPARAMS) {
        en_param_text(k, v, b);
    } else if (k >= K_EQ0 && k <= K_EQ3) {
        if (eq_freq_shown())
            hz_text(EQ_HZ[proj.eq_freq[k - K_EQ0]], b);
        else
            db_text(v, b);
    } else if (k >= K_VIS0 && k <= K_VIS3) {
        itoa_u((uint32_t)v, b);
    } else if (k == K_LEDS) {                    /* On: the keys, and the unlit buttons glow; Keys: no glow */
        const char *n = v == 2 ? "Keys" : v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CPU || k == K_RMIX || k == K_RDEC) {
        itoa_u((uint32_t)v, b);
        if (k != K_CPU)
            return;
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else {
        b[0] = 0;
    }
}

static void knob_set(int k, int v)
{
    int lo, hi;
    if (k == K_CPU || k == K_NONE)
        return;
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k))
        return;
    if (k < P_NPARAMS) {
        proj.par[k] = (int16_t)v;
        en_set(k, v);
        if (en_param_live(k))
            return;                              /* LIVE is played, never kept: nothing to save */
    } else if (k == K_LEDS) {
        proj.leds = (uint8_t)v;
    } else if (k == K_RMIX || k == K_RDEC) {     /* LIVE's: played, never kept */
        lv.amt[k - K_RMIX] = (int16_t)v;
        en_live_amt(k == K_RMIX ? EN_LA_MIX : EN_LA_DECAY, v);
        return;
    } else if (k >= K_EQ0 && k <= K_EQ3) {      /* the EQ: global, kept */
        int b = k - K_EQ0;
        proj.eq_gain[b] = (int8_t)v;
        en_eq(b, v, EQ_HZ[proj.eq_freq[b]]);
    } else if (k >= K_VIS0 && k <= K_VIS3) {
        proj.vis[k - K_VIS0] = (uint8_t)v;
    }
    mark_dirty();
}

/* v2.2, the EQ's frequency: HOME held on the EQ page, a band's knob moves its frequency, a sixth of an octave a
 * detent, within its range (project.c's EQ_LO .. EQ_HI) */
static void deq_freq_turn(int b, int32_t e)      /* v2.3: the drum EQ's, the same gesture (its own ranges, by piece) */
{
    const en_param_t *pi = en_param_info(P_DEQF0 + b);
    int f = (int)proj.par[P_DEQF0 + b] + (int)e;
    char t[12], n[12];
    f = f < pi->lo ? pi->lo : f > pi->hi ? pi->hi : f;
    if (f == proj.par[P_DEQF0 + b])
        return;
    proj.par[P_DEQF0 + b] = (int16_t)f;
    en_set(P_DEQF0 + b, f);
    caps(n, KNOB_LABEL[V_DEQ][b], sizeof n);
    hz_text(EQ_HZ[f], t);
    say(n, t);
    mark_dirty();
}
static void eq_freq_turn(int b, int32_t e)
{
    int f = (int)proj.eq_freq[b] + (e > 0 ? 1 : -1) * (int)(e < 0 ? -e : e);
    char t[12], n[12];
    f = f < EQ_LO[b] ? EQ_LO[b] : f > EQ_HI[b] ? EQ_HI[b] : f;
    if (f == proj.eq_freq[b])
        return;
    proj.eq_freq[b] = (uint8_t)f;
    en_eq(b, proj.eq_gain[b], EQ_HZ[f]);
    caps(n, KNOB_LABEL[V_EQ][b], sizeof n);
    hz_text(EQ_HZ[f], t);
    say(n, t);
    mark_dirty();
}

/* knob acceleration by speed (X0X's): a few clicks are one step each however quick, so small
 * corrections stay exact; a longer quick turn speeds up to 8 a detent, so half a turn sweeps 0-100.
 * Small ranges never accelerate. */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a)
        return s;
    if (a > 1)
        dt /= a;                                      /* per detent */
    ui.enc_run[role] = (uint8_t)(dt < 60u ? (ui.enc_run[role] + a > 255u ? 255u : ui.enc_run[role] + a) : a);
#ifdef PLAT_HOST
    accel_off = plat_host_exact;                      /* the simulator's "spin": exact, however quick */
#endif
    if (range <= 24 || accel_off || ui.enc_run[role] < 4u)
        return s;
    m = dt < 12u ? 8u : dt < 25u ? 5u : dt < 45u ? 3u : 1u;
    if (range < 100 && m > 3u)
        m = 3u;
    return s * (int32_t)m;
}

/* v2.4, both EQs' gains: progressive, half a dB a detent within 6 dB of flat, a whole dB beyond (to 15 dB), so a
 * small correction stays fine and a big move is quick; never accelerated past that */
static int eq_gain_knob(int k) { return (k >= K_EQ0 && k <= K_EQ3) || (k >= P_DEQ0 && k <= P_DEQ3); }
static int eq_gain_step(int v, int32_t e)
{
    int32_t i, a = e < 0 ? -e : e;
    for (i = 0; i < a; i++) {
        const int out = e > 0 ? v >= 0 : v <= 0;   /* (moving away from flat) */
        const int d = (out ? (v < 0 ? -v : v) >= 12 : (v < 0 ? -v : v) > 12) ? 2 : 1;
        v += e > 0 ? d : -d;
    }
    return v;
}
static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE || k == K_CPU)
        return;
    knob_range(k, &lo, &hi);
    if (eq_gain_knob(k)) {
        knob_set(k, eq_gain_step(knob_get(k), accel(role, e, 24)));
        return;
    }
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- the pool --- */
static void toggle_note(int pc)                 /* a key: its note in or out of the scale */
{
    int rel = (pc - proj.par[P_ROOT] + 12) % 12;
    uint32_t p = proj.pool ^ (1u << rel);
    if (rel == 0) {
        warn("THE ROOT STAYS", "(SETUP)");
        return;
    }
    if (pool_count(p) < 3) {
        warn("3 NOTES", "AT LEAST");
        return;
    }
    proj.pool = (uint16_t)p;
    en_pool(p);
    say(p >> rel & 1u ? "ADDED" : "REMOVED", EN_NOTE_NAME[pc]);
    mark_dirty();
}

static void set_mode(int m)
{
    m = (m % EN_NMODES + EN_NMODES) % EN_NMODES;
    proj.par[P_MODE] = (int16_t)m;
    proj.pool = EN_MODE_POOL[m];
    en_set(P_MODE, m);
    en_pool(proj.pool);
    say("MODE", EN_MODE_NAME[m]);
    mark_dirty();
}

static void set_piece(int i)                    /* the piece playing kept as it is; piece i as it was left */
{
    en_duck();                                   /* (v2.3: all its settings at once, without a click) */
    live_neutral();
    project_piece(i);
    project_apply();
    en_seed(plat_ms());
    en_regrow();
    vis_era(era_of(proj.piece));                 /* the screen moves to the piece's era */
    say_as("PIECE", piece_name(proj.piece), 0);
    sp_piece();                                  /* a screen reader: the piece with its key and tempo */
    mark_dirty();
}

/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    if (ui.view == V_LIVE && v != V_LIVE && lv.n) {   /* leaving Live: the keys let go (the scale is theirs again) */
        lv.n = 0;
        en_live_keys(EN_LK_NONE, 0);
    }
    ui.view = (uint8_t)v;
    ui.touched = -1;
}

static void save_quietly(void);                 /* v2.4.1 (below the autosave) */
static void button(int b)
{
    int v;
    for (v = 0; v < NVIEWS; v++)                 /* a page's button: its page; again: its next layer */
        if (VIEW_BTN[v] == b) {
            if (PAGE_BASE[ui.view] == v && page_layers(v) > 1) {
                set_view(PAGE_NEXT[ui.view]);
            } else {
                set_view(v);
            }
            return;
        }
    switch (b) {
    case B_EDIT:
        en_next();
        say("NEXT CHORD", en_playing ? "ON THE BAR" : 0);
        break;
    case B_PLAY:
        sp_tp.playing = !en_playing;
        sp_tp.play_t = plat_ms();
        if (en_playing) {
            en_play(0);
            say("RESTING", 0);
        } else {
            en_seed(plat_ms());
            en_play(1);
            say("GROWING", 0);
        }
        break;
    case B_REC:
        say("FREEZE", en_frozen ? "OFF" : "ON");
        en_freeze(!en_frozen);                   /* the engine takes it at its next block */
        break;
    case B_OCTDN: case B_OCTUP:
        knob_set(P_BOCT, proj.par[P_BOCT] + (b == B_OCTUP ? 1 : -1));
        {
            char t[8];
            en_param_text(P_BOCT, proj.par[P_BOCT], t);
            say("BELL OCTAVE", t);
        }
        break;
    case B_SAVE:
        save_quietly();                          /* (v2.4.1: the output held at silence first while it sounds) */
        break;
    default: break;
    }
}

/* MIDI in (USB and the TRS jack): channel 1 notes add or remove their note from the scale; clock and
 * start / stop drive the grid */
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt, 0)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
            en_clock(st == 0xF8u ? EN_CLK_TICK : st == 0xFAu ? EN_CLK_START : st == 0xFBu ? EN_CLK_CONTINUE : EN_CLK_STOP);
        else if (ui.view == V_LIVE && (st == 0x90u || st == 0x80u)) {   /* Live: the same notes as its keys */
            if (st == 0x90u && v)
                live_press((int)n - 53);
            else
                live_release((int)n - 53);
        } else if (st == 0x90u && v)
            toggle_note((int)(n % 12u));
    }
}

/* HELP CARDS (X0X's): hold one button alone for HELP_HOLD and a card says what it does. A key, a
 * turn or another button puts it away; letting go after its card does nothing else. PLAY acts on
 * its press: it has no card. */
#define HELP_HOLD 900u
#define RESET_HOLD 1500u
static void help_tick(uint32_t btn, uint32_t keys)
{
    uint32_t now = plat_ms();
    int i;
    if (ui.help) {
        uint32_t m = 1u << (ui.help - 1);
        if (btn != m || keys || (int32_t)(ui.turn_t - ui.down_t[ui.help - 1]) > 0)
            ui.help = 0;
        return;
    }
    if (!btn || (btn & (btn - 1u)) || keys)
        return;
    for (i = 0; i < NB; i++)
        if (btn == 1u << i && i != B_PLAY && !(ui.btn_used & btn) && now - ui.down_t[i] >= HELP_HOLD &&
            (int32_t)(ui.turn_t - ui.down_t[i]) <= 0) {
            ui.help = (uint8_t)(i + 1);
            ui.btn_used |= btn;                  /* its release now does nothing */
        }
}

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            ui.down_t[i] = plat_ms();
            if (i == B_SAVE)
                ui.reset_done = 0;
            if (i == B_EDIT && (btn >> B_HOME & 1u) && (ui.view == V_EQ || ui.view == V_DEQ)) {   /* v2.2: HOME +
                                                  * EDIT on the EQ: flat (v2.3: either EQ, its own) */
                if (ui.view == V_EQ) {
                    project_eq_flat();
                    say("EQ", "FLAT");
                } else {
                    int q;
                    for (q = 0; q < 4; q++) {
                        proj.par[P_DEQ0 + q] = 0;
                        en_set(P_DEQ0 + q, 0);
                    }
                    say("DRUM EQ", "FLAT");
                }
                mark_dirty();
                ui.btn_used |= m | 1u << B_HOME;
            }
            if (i == B_PLAY)                   /* transport on the press */
                button((int)i);
        } else if (!(ui.btn_used & m) && i != B_PLAY) {
            button((int)i);
        }
    }
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++) {
        if (!(ch >> i & 1u))
            continue;
        if (ui.view == V_LIVE) {                 /* Live: the keys play it, held */
            if (keys >> i & 1u)
                live_press((int)i);
            else
                live_release((int)i);
        } else if (keys >> i & 1u) {
            toggle_note((int)((5u + i) % 12u));  /* key 0 is F3 */
        }
    }
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    midi_in();
    if ((e = plat_enc(EN_SELECT)) != 0) {        /* SELECT: the pages; with HOME held, the tempo */
        if (btn >> B_HOME & 1u) {
            turn(EN_SELECT, P_TEMPO, e);
            ui.btn_used |= 1u << B_HOME;
            if (ui.view == V_GARDEN) {           /* Tempo is the Garden's first knob */
                ui.touched = 0;
                ui.touch_until = plat_ms() + 1200u;
            } else {
                char t[8];
                itoa_u((uint32_t)proj.par[P_TEMPO], t);
                say("TEMPO", t);
            }
        } else {
            int v = (int)PAGE_BASE[ui.view] + (e > 0 ? 1 : -1);   /* the pages' first layers */
            if (v >= 0 && v < NVIEWS)
                set_view(v);
        }
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (ui.view == V_VIS)                    /* v2.3: on Visuals, ALGORITHM changes the scene; the mode stays */
            vis_scene(e > 0 ? 1 : -1);
        else
            set_mode(proj.par[P_MODE] + (e > 0 ? 1 : -1));
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        set_piece(proj.piece + (e > 0 ? 1 : -1));
        ui.turn_t = plat_ms();
    }
    if ((btn >> B_SAVE & 1u) && !ui.reset_done && plat_ms() - ui.down_t[B_SAVE] > RESET_HOLD) {
        ui.reset_done = 1;                     /* held: the piece back to its recipe (not saved) */
        ui.btn_used |= 1u << B_SAVE;
        ui.help = 0;
        en_duck();
        project_piece_reset();
        live_neutral();
        project_apply();
        en_regrow();
        say("RESET", piece_name(proj.piece));
        mark_dirty();
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            if (ui.view == V_EQ && (btn >> B_HOME & 1u)) {   /* v2.2: HOME held on the EQ, the band's frequency */
                eq_freq_turn((int)i, e);
                ui.btn_used |= 1u << B_HOME;
            } else if (ui.view == V_DEQ && (btn >> B_HOME & 1u)) {   /* v2.3: and on the drum EQ */
                deq_freq_turn((int)i, e);
                ui.btn_used |= 1u << B_HOME;
            } else {
                turn(EN_K1 + (int)i, VIEW_KNOB[ui.view][i], e);
            }
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
            ui.act_t = ui.turn_t = plat_ms();
        }
    help_tick(btn, keys);
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the garden (144), the knobs (68) */
/* v2.1, the "Rack" layout (docs/visuals/layouts): the knobs on top as four cells, the scene in the middle, a status strip
 * at the bottom (the piece, the key, the tempo; under them the page and its layers as tabs) */
#define KNB_Y 0
#define KNB_H 56
#define MAIN_Y 56
#define MAIN_H 144
#define HDR_Y 200
#define HDR_H 40

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    static const uint8_t HW[7][7] = {{0}, {1, 0}, {2, 1, 0}, {3, 2, 2, 0}, {4, 4, 3, 2, 0}, {5, 5, 4, 4, 3, 0},
                                     {6, 6, 5, 5, 4, 3, 0}};
    int32_t j;
    if (r <= 0) {
        cv_rect(cx, cy, 1, 1, c);
        return;
    }
    if (r > 6)
        r = 6;
    for (j = -r + 1; j < r; j++) {
        int32_t w = HW[r][j < 0 ? -j : j];
        cv_rect(cx - w, cy + j, 2 * w + 1, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

/* anti-aliased drawing (X0X's): a pixel blended over the canvas, a disc, and a knob's ring */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}

static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}

/* atan2 in turns, 0..1 from +x going clockwise on screen (y down) */
static float turns(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), s = a * a, r;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;   /* atan on [0, 1] */
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}


static void caps(char *d, const char *s, int n)  /* s in capitals, at most n - 1 characters */
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++)
        d[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    d[i] = 0;
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r, g, bl;
    if (t <= 0)
        return a;
    if (t >= 16)
        return b;
    r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16;
    g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16;
    bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int q16(float x) { return x <= 0.0f ? 0 : x >= 1.0f ? 16 : (int)(x * 16.0f + 0.5f); }

static void tag(int32_t *x, const char *s, uint16_t bg, uint16_t fg)
{
    int32_t w = text_w(&FONT_XS, s) + 10;
    cv_round(*x, 6, w, 16, 6, bg);
    cv_text(*x + 5, 7, &FONT_XS, s, fg);
    *x += w + 4;
}

/* the battery (plat_battery): 0 (low) .. 3 bars, 4 a USB host powers the FM-1, -1 not read yet. The
 * simulator's "battery N" (host.c) stands in for it */
#ifdef PLAT_HOST
static int8_t batt_host = -2;                  /* -2: plat_battery's */
static int batt(void) { return batt_host > -2 ? batt_host : plat_battery(); }
#else
#define batt() plat_battery()
#endif
#define K_LOW RGB(196, 84, 52)                 /* the battery at one bar or none */
#define BATT_W 20                              /* the body 18 wide and its nub */
/* lying down at the header's right, its middle on the beat light's: three bars, rust at one or none; a
 * bolt instead on USB power; nothing until it is read */
static void draw_batt(int32_t x, int b)
{
    static const int8_t BOLT[7][2] = {{10, 2}, {9, 2}, {8, 2}, {7, 5}, {9, 2}, {8, 2}, {7, 2}};
    uint16_t c = b <= 1 ? K_LOW : K_DIM;
    int i;
    cv_round(x, 9, 18, 10, 2, c);
    cv_rect(x + 1, 10, 16, 8, K_BG);
    cv_rect(x + 18, 12, 2, 4, c);
    if (b == 4) {
        for (i = 0; i < 7; i++)
            cv_rect(x + BOLT[i][0], 10 + i, BOLT[i][1], 1, K_TEXT);
        return;
    }
    for (i = 0; i < b && i < 3; i++)
        cv_rect(x + 2 + i * 5, 11, 4, 6, b <= 1 ? K_LOW : K_PAD);
}
static const char *batt_words(int b)
{
    static const char *const W[5] = {"Battery low", "Battery one third", "Battery two thirds", "Battery full",
                                     "On USB power"};
    return b >= 0 && b <= 4 ? W[b] : 0;
}

/* the header: the piece in a tag, its root and mode; on the right, the battery, the tempo with a slow
 * beat light (a play triangle while resting) and a dot while there is something unsaved. Messages take
 * its place for a moment. */
static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until;
    uint32_t h = hash(hash(hash(2166136261u, proj.piece | (uint32_t)proj.par[P_ROOT] << 8 | (uint32_t)proj.pool << 12),
                           en_playing | ui.dirty << 4 | (uint32_t)msg << 5 | (uint32_t)en_ext << 6 | (uint32_t)proj.par[P_MODE] << 8),
                      (uint32_t)proj.par[P_TEMPO] | (ui.view == V_SETUP ? plat_cpu_pct() << 8 : 0u) |
                      (uint32_t)(batt() + 1) << 24);
    h = hash(h, vis.sig ^ (ui.view == V_SETUP ? vis.fps << 16 : 0u));
    h = hash(h, en_guard | (uint32_t)ui.view << 8);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (en_playing)
        h = hash(h, (en_bars / 4u) & 1u);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    if (msg) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], K_TEXT);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], K_ACC);
    } else {
        int32_t x = 232, w;
        if (batt() >= 0) {
            x -= BATT_W;
            draw_batt(x, batt());
            x -= 6;
        }
        if (en_guard) {                            /* the CPU guard has set something aside: said, not hidden */
            x -= text_w(&FONT_XS, "LOAD") + 4;
            cv_text(x, 8, &FONT_XS, "LOAD", K_ACC);
            x -= 6;
        }
        if (ui.dirty) {                            /* unsaved */
            cv_round(x - 5, 12, 5, 5, 2, K_DIM);
            x -= 11;
        }
        if (en_ext) {
            t[0] = 'E';
            t[1] = 'X';
            t[2] = 'T';
            t[3] = 0;
        } else {
            itoa_u((uint32_t)proj.par[P_TEMPO], t);
        }
        if (ui.view == V_SETUP) {                 /* Setup: the audio load and the screen's frame rate too */
            char c[20] = "CPU ";
            itoa_u(plat_cpu_pct(), c + 4);
            {
                char *e = c;
                while (*e)
                    e++;
                *e++ = ' ';
                itoa_u(vis.fps, e);
                while (*e)
                    e++;
                *e++ = 'f';
                *e++ = 'p';
                *e++ = 's';
                *e = 0;
            }
            x -= text_w(&FONT_XS, c);
            cv_text(x, 8, &FONT_XS, c, K_DIM);
            x -= 10;
        }
        x -= text_w(&FONT_S, t);
        cv_text(x, 6, &FONT_S, t, en_playing ? K_TEXT : K_DIM);
        x -= 16;
        if (en_playing) {                         /* a slow beat light */
            int on = ((en_bars / 4u) & 1u) == 0u;
            cv_round(x, 9, 10, 10, 5, on ? K_PAD : K_PAD_T);
        } else {
            int32_t j;                            /* resting: a play triangle */
            for (j = 0; j < 5; j++)
                cv_rect(x + 2 + j, 9 + j, 1, 11 - 2 * j, K_DIM);
        }
        w = text_w(&FONT_B, piece_name(proj.piece)) + 12;   /* the piece, in a coral tag */
        cv_round(4, 4, w, 20, 6, K_TEXT);
        cv_text(10, 6, &FONT_B, piece_name(proj.piece), K_BG);
        w += 10;                                  /* the root, then the mode, where they clear the right side */
        if (w + text_w(&FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]]) + 4 <= x) {
            w = cv_text(w, 8, &FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]], K_TEXT);
            if (w + 3 + text_w(&FONT_XS, mode_name()) + 4 <= x)
                cv_text(w + 3, 8, &FONT_XS, mode_name(), K_DIM);
        }
    }
    {   /* under it, where you are: the page, its layers as tabs (A, B, C: the one shown filled), the eight pages' dots */
        char pn[16];
        int k;
        int32_t xt, nl = page_layers(PAGE_BASE[ui.view]), xd = 237 - NVIEWS * 6;
        cv_rect(4, 26, 232, 1, K_LINE);
        caps(pn, VIEW_NAME[ui.view], sizeof pn);
        xt = cv_text(6, 25, &FONT_XS, pn, K_ACC);
        if (nl > 1) {
            int32_t l;
            xt += 6;
            for (l = 0; l < nl; l++) {
                char c[2] = {(char)('A' + l), 0};
                int on = l == PAGE_LAYER[ui.view];
                if (on)
                    cv_round(xt + l * 10 - 1, 28, 9, 11, 2, K_ACC);
                text_c(xt + l * 10 + 3, 25, &FONT_XS, c, on ? K_BG : K_DIM);
            }
        }
        for (k = 0; k < NVIEWS; k++)
            cv_round(xd + k * 6, 31, 4, 4, 2, k == PAGE_BASE[ui.view] ? K_ACC : K_LINE);
    }
    cv_blit(0, HDR_Y);
}

/* the garden: the scale as a ring of twelve, the chord lit in it; the four bell loops around it, each
 * a ring of its steps with its notes on it and its playhead going round; the three pulses on the
 * right, the four layers' levels on the left */
#define CX 120
#define CY 84
static const int32_t LOOP_R[EN_NLOOP] = {36, 43, 50, 57};

static void polar(int32_t cx, int32_t cy, float r, int i, int n, int32_t *x, int32_t *y)
{
    float a = (float)i * (FM_TWO_PI / (float)n);  /* step i of n, clockwise from the top */
    float sx = fm_sinf(a) * r, sy = fm_cosf(a) * r;
    *x = cx + (int32_t)(sx + (sx < 0.0f ? -0.5f : 0.5f));
    *y = cy - (int32_t)(sy + (sy < 0.0f ? -0.5f : 0.5f));
}

static const char *chord_now(char *nm)          /* the chord's name, as the garden shows it ("Em7") */
{
    int pcs[EN_NPAD + 1], k;
    pcs[0] = en_chord_root;
    for (k = 0; k < EN_NPAD; k++)
        pcs[k + 1] = en_chord[k] % 12;
    return en_chord_name(pcs, EN_NPAD + 1, nm);
}

#include "visuals.c"                     /* the eras' scenes: the main band */
#include "modules.c"                     /* the layers' pages (the Mixer, the Master, Live, the textures) */
#include "geom.c"                        /* v2.2, the Visuals page: geometry, the whole screen */

/* a button's card (help_tick): its name, then what it does, in the garden's place. A line starting with a
 * space goes on from the one before (a screen reader joins them: sp_line) */
#define HELP_LINES 4
static const char *const BTN_LABEL[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                          "PLAY", "REC", "OCT-", "OCT+"};
static int help_lines(int b, const char *l[HELP_LINES])
{
    int n = 0, layer = (b >= 0 && b < NB && VIEW_BTN[PAGE_BASE[ui.view]] == b) ? PAGE_LAYER[ui.view] : 0;
#define L(t) (l[n++] = (t))
    if (layer) {                                 /* the button of the page you are on, at a layer: that layer */
        switch (ui.view) {
        case V_MIXER: L("THE MIXER"); L("PAD, BELLS, BASS, PULSE"); L("AGAIN: THE EQ"); break;
        case V_PADTX: L("PAD TEXTURE"); L("CUTOFF, WIDTH, AIR,"); L(" ATTACK"); L("AGAIN: THE PAD"); break;
        case V_BELLTX: L("BELL TEXTURE"); L("DECAY, METAL, STUTTER,"); L(" SPREAD"); L("AGAIN: THE BELLS"); break;
        case V_BASSTX: L("BASS TEXTURE"); L("DRIVE, CUTOFF, SUB,"); L(" GRAIN"); L("AGAIN: THE BASS"); break;
        case V_DRUMTX: L("DRUM TEXTURE"); L("KICK, SNARE, HAT DECAY,"); L(" CRUSH"); L("AGAIN: THE DRUM EQ"); break;
        case V_MASTER: L("THE MASTER"); L("SLOW, REPEAT,"); L(" RESONANCE, DRIVE"); L("AGAIN: LIVE"); break;
        case V_LIVE: L("LIVE: THE KEYS PLAY IT, HELD"); L("WHITE: REPEAT; SLOW + ANY KEY"); L("BLACK: VARIATIONS"); L("AGAIN: THE SPACE"); break;
        case V_EQ: L("THE EQ, FOR THE ROOM"); L("HOME + KNOB: FREQUENCY"); L("HOME + EDIT: FLAT"); L("AGAIN: THE GARDEN"); break;
        case V_DEQ: L("DRUM EQ, THE PULSE'S OWN"); L("HOME + KNOB: FREQUENCY"); L("HOME + EDIT: FLAT"); L("AGAIN: THE PULSE"); break;
        case V_VIS: L("VISUALS: SPEED, COMPLEXITY,"); L(" ZOOM, REACTIVITY"); L("ALGORITHM: THE SCENE"); L("AGAIN: SETUP"); break;
        default: break;
        }
        return n;
    }
    switch (b) {
    case B_HOME: L("THE GARDEN"); L("TEMPO, EVOLVE, MOTION, DRIFT"); L("+ SELECT: TEMPO"); L("AGAIN: MIXER, EQ"); break;
    case B_ENV: L("THE PAD"); L("LEVEL, SWELL, BRIGHT,"); L(" VOICE"); L("AGAIN: PAD TEXTURE"); break;
    case B_ARP: L("THE BELLS"); L("LEVEL, DENSITY, TONE,"); L(" VOICE (OCT-/OCT+: OCTAVE)"); L("AGAIN: BELL TEXTURE"); break;
    case B_LFO: L("THE BASS"); L("LEVEL, OCTAVE, GLIDE, FIFTH"); L("AGAIN: BASS TEXTURE"); break;
    case B_SEQ: L("THE PULSE"); L("LEVEL, PATTERN, SWING, HATS"); L("AGAIN: DRUM TEXTURE,"); L(" DRUM EQ"); break;
    case B_SEL: L("COLOUR"); L("CHORUS, PHASER, CUTS,"); L(" ROOM"); break;
    case B_FX: L("THE SPACE"); L("ECHO, ECHO TIME, REVERB,"); L(" SIZE"); L("AGAIN: MASTER, LIVE"); break;
    case B_GLO: L("SETUP"); L("ROOT, TUNE, MIDI OUT, LIGHTS"); L("AGAIN: VISUALS"); break;
    case B_EDIT: L("THE NEXT CHORD,"); L("ON THE NEXT BAR"); break;
    case B_REC: L("FREEZE: THE CHORD HOLDS"); L(" AND THE REVERB RINGS ON"); L("AGAIN: THAW"); L("AT POWER-ON: UPDATE MODE"); break;
    case B_OCTDN: L("THE BELLS AN OCTAVE DOWN"); break;      /* (v2.2: no update gesture here; REC at power-on) */
    case B_OCTUP: L("THE BELLS AN OCTAVE UP"); break;
    case B_SAVE: L("SAVES ALL EIGHT PIECES"); L("KEEP HOLDING: THE PIECE"); L(" BACK TO ITS RECIPE"); break;
    default: break;
    }
#undef L
    return n;
}

static void draw_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    cv_round(16, 14, 208, 116, 6, K_PANEL);
    cv_round(16, 14, 208, 26, 6, K_TEXT);
    cv_rect(16, 34, 208, 6, K_TEXT);
    text_c(120, 18, &FONT_B, BTN_LABEL[ui.help - 1], K_BG);
    for (k = 0; k < n; k++)
        text_c(120, 56 + k * 20, &FONT_S, l[k] + (l[k][0] == ' '), K_TEXT);
}

/* Setup: the instrument's own measures, over the scene's foot: the audio load now and at its worst since the start
 * (the highest of the platform's smoothed load, read every frame), the audio blocks missed, the screen's frames a
 * second */
static void draw_diag(void)
{
    char t[64], *e = t;
    uint32_t peak = vis.cpu_max;
#define CAT(s) do { const char *c_ = (s); while (*c_) *e++ = *c_++; } while (0)
#define NUM(v) do { itoa_u((v), e); while (*e) e++; } while (0)
    CAT("audio ");
    NUM(plat_cpu_pct());
    CAT("%  peak ");
    NUM(peak);
    CAT("%  xruns ");
    NUM(plat_xruns());
    CAT("  ");
    NUM(vis.fps);
    CAT(" fps");
    *e = 0;
#if HL_DIAG
    {   /* the diagnostics build: the average, the RAM and the stacks left, on a second line */
        char u[64];
        e = u;
        CAT("avg ");
        NUM(hl_diag.cpu_n ? hl_diag.cpu_sum / hl_diag.cpu_n : 0u);
        CAT("%  RAM ");
#ifdef PLAT_HOST
        NUM(0u);
#else
        {
            extern uint32_t _bss_end[];         /* (main_fm1.c declares it so) */
            NUM((uint32_t)(0x01C08000u + 96u * 1024u - (uint32_t)_bss_end));
        }
#endif
        CAT(" B  stk ");
        NUM((uint32_t)(plat_stack_left(PLAT_STK_MAIN) < 0 ? 0 : plat_stack_left(PLAT_STK_MAIN)));
        CAT("/");
        NUM((uint32_t)(plat_stack_left(PLAT_STK_IRQ) < 0 ? 0 : plat_stack_left(PLAT_STK_IRQ)));
        *e = 0;
        cv_round(4, MAIN_H - 38, 232, 17, 4, K_PANEL);
        text_c(120, MAIN_H - 38, &FONT_XS, u, K_TEXT);
        e = t;
        while (*e)
            e++;
    }
#endif
#undef CAT
#undef NUM
    cv_round(4, MAIN_H - 19, 232, 17, 4, K_PANEL);
    text_c(120, MAIN_H - 19, &FONT_XS, t, K_TEXT);
}

static void draw_main(void)
{
    uint32_t now = plat_ms();
    if (now - ui.main_t < 30u)                   /* 30 frames a second at most: the scenes move all the time. By the
                                                  * clock, not every second frame: a slow frame does not cost the next */
        return;
    ui.main_t = now;
    vis.frames++;
    if (ui.help) {
        uint32_t h = hash(0x48454C50u, ui.help | (uint32_t)ui.view << 8) ^ vis.sig;
        if (h != ui.sig[1]) {
            ui.sig[1] = h;
            cv_begin(240, MAIN_H, K_BG);
            draw_help();
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    ui.sig[1] = 0;
    cv_begin(240, MAIN_H, K_BG);
    if (vis.intro && now - vis.intro_t < INTRO_MS)
        draw_intro(now - vis.intro_t);
    else {
        uint32_t t0 = plat_ticks24(), dt;
        vis.intro = 0;
        drawn_dj = 0;
        if (ui.view >= NVIEWS)
            draw_module();
        else
            draw_scene(), drawn_scene = SCN_PAGE;
        dt = plat_ticks24() - t0;                /* the drawing's cost (the emulator gate reads it) */
        hl_diag.draw_avg = (hl_diag.draw_avg * 15u + dt) / 16u;
        if (dt > hl_diag.draw_max && now > 5000u)
            hl_diag.draw_max = dt;
        if (ui.view == V_SETUP)
            draw_diag();
    }
    cv_blit(0, MAIN_Y);
}

/* the knob strip (X0X's): a rule with the page's name and five page dots at its right end; under
 * it a cell a knob: its name, a ring (or pips, for a switch of a few positions), the value. The
 * knob being turned is drawn on a tint. Only redrawn when what it shows changes (the rings cost a
 * square root and an arctangent per pixel). */
static void draw_knobs(void)
{
    uint32_t h = hash(hash(2166136261u, ui.view | (uint32_t)ui.touched << 8), vis.sig), i;
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)knob_get(VIEW_KNOB[ui.view][i]));
    h = hash(h, (uint32_t)now_touch);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_begin(240, KNB_H, K_BG);
    /* four cells, as the four knobs under them: the name in small capitals, the value large, under it a bar in the
     * knob's colour (from the middle for a value either side of 0; a switch's positions as steps). The knob being
     * turned is drawn on a tint */
    for (i = 0; i < 4; i++) {
        int k = VIEW_KNOB[ui.view][i], lo, hi, v, hot = now_touch && ui.touched == (int)i;
        int32_t x = (int32_t)i * 60, bx = x + 5, bw = 50, by = 46;
        char t[16], u[16];
        uint16_t c = knob_col((int)i);
        if (k == K_NONE)
            continue;
        if (i)
            cv_rect(x, 4, 1, 46, K_LINE);
        if (hot)
            cv_round(x + 2, 1, 56, 53, 4, K_PANEL);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        caps(t, KNOB_LABEL[ui.view][i], sizeof t);
        cv_text(x + 5, 0, &FONT_XS, t, hot ? K_TEXT : K_DIM);
        knob_text(k, t);
        caps(u, t, sizeof u);
        if (text_w(&FONT_M, u) <= 52)
            cv_text(x + 5, 15, &FONT_M, u, hot ? K_ACC : K_TEXT);
        else
            cv_text(x + 5, 20, &FONT_B, u, hot ? K_ACC : K_TEXT);
        cv_rect(bx, by, bw, 4, mix(K_BG, c, 4));
        if (k == K_CPU || hi <= lo)
            continue;
        if (hi - lo < 6) {                       /* a switch: its positions as steps */
            int n = hi - lo + 1, j, sw = (bw + 2) / n;
            for (j = 0; j < n; j++)
                cv_rect(bx + j * sw, by, sw - 2, 4, j == v - lo ? c : mix(K_BG, c, 4));
        } else if (lo < 0) {                     /* either side of 0: from the middle */
            int32_t cm = bx + bw / 2, d = v * (bw / 2) / (hi > -lo ? hi : -lo);
            cv_rect(cm, by - 2, 1, 8, K_TEXT);
            if (d < 0)
                cv_rect(cm + d, by, -d, 4, c);
            else if (d > 0)
                cv_rect(cm + 1, by, d, 4, c);
        } else {
            int32_t d = (v - lo) * bw / (hi - lo);
            if (d > 0)
                cv_rect(bx, by, d, 4, c);
        }
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0, i, ap = pool_abs();
    b |= 1u << VIEW_BTN[PAGE_BASE[ui.view]];
    if (en_playing)
        b |= 1u << B_PLAY;
    if (en_frozen)
        b |= 1u << B_REC;
    if (proj.leds)
        for (i = 0; i < NKEYS; i++)
            if (ap >> ((5u + i) % 12u) & 1u)
                k |= 1u << i;
    plat_glow(proj.leds == 1);
    plat_leds(b, k);
}

/* AUTOSAVE: a few seconds after a change, while resting and quiet, nothing touched (a flash erase
 * silences the audio for a moment: never while the garden grows; SAVE saves then). v2.3: quiet is the whole output
 * under -66 dBFS, not the pad alone: the plate's and the bells' tails rang on, and the erase cut them with a pop */
#define AUTOSAVE_QUIET 4000u
/* v2.4.1, SAVE unheard: a save erases a sector of the flash, and the audio stops while it does (fm1-base's storage:
 * the buffer zeroed, the interrupts off). While the music sounds, SAVE first brings the output down to silence
 * (en_hold: 15 ms), saves once it is there (or 80 ms on, whatever), and lets it back (30 ms) a moment after: a short
 * dip instead of a cut. The xruns the erase itself costs (the platform counts the render it held up) are counted apart
 * for the diagnostics (hl_diag.save_xruns): the music's own stay the rest */
static struct {
    uint8_t st;                                  /* 0 none, 1 going down, 2 saved: letting the platform catch up */
    uint32_t t, x0;
} qs;
static void save_done(int rc)
{
    if (rc == 0) {
        ui.dirty = 0;
        say("SAVED", 0);
    } else {
        warn("NOT SAVED", "FLASH ERROR");
    }
}
static void save_quietly(void)
{
    if (qs.st)
        return;                                  /* (one at a time) */
    if (!en_playing && en_out_level <= 0.0005f) {   /* at rest and quiet: as before */
        save_done(project_save());
        return;
    }
    qs.st = 1;
    qs.t = plat_ms();
    en_hold(1);
}
static void save_tick(void)
{
    const uint32_t now = plat_ms();
    if (qs.st == 1 && (en_held || now - qs.t > 80u)) {
        qs.x0 = plat_xruns();
        save_done(project_save());
        qs.st = 2;
        qs.t = plat_ms();
    } else if (qs.st == 2 && now - qs.t >= 20u) {
        hl_diag.save_xruns += plat_xruns() - qs.x0;
        en_hold(0);
        qs.st = 0;
    }
}
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (qs.st || !ui.dirty || en_playing || ui.btn || ui.keys || now - ui.act_t < AUTOSAVE_QUIET || en_pad_level > 0.01f ||
        en_out_level > 0.0005f)
        return;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = now;
    }
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns; a help card as it comes up; the chord as it moves (queued: the
 * garden moves it by itself, every 20 s at the quickest); growing and resting from MIDI, and a MIDI clock
 * arriving or going; what a button did (say). WHERE (the reader asks, or it has just started listening) is
 * the whole screen in two: the page, its knobs and the header, then the garden (the chord, the scale).
 * Nothing is built while no reader listens. */
static struct {
    uint8_t view, help, ext, started;
    int16_t val[4];
    uint32_t chord;                            /* the chord's name, hashed */
} sp;
static char sp_buf[ANN_MAX + 1];
static uint32_t sp_n;
/* the chord names (en_chord_name's, after the root) in words: "m" and "M7" differ only in capitals, which
 * the words file ignores */
static const char *const CHORD_Q[][2] = {
    {"", "major"}, {"m", "minor"}, {"7", "7"}, {"M7", "major 7"}, {"m7", "minor 7"}, {"6", "6"},
    {"m6", "minor 6"}, {"add9", "add 9"}, {"madd9", "minor add 9"}, {"aug", "augmented"}, {"dim", "diminished"},
    {"dim7", "diminished 7"}, {"m7b5", "half diminished"}, {"mM7", "minor major 7"}, {"sus2", "suspended 2"},
    {"sus4", "suspended 4"}, {"7sus4", "7 suspended 4"}, {"5", "5"},
};
#define NCHORD_Q (sizeof CHORD_Q / sizeof CHORD_Q[0])

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_int(uint32_t v)
{
    char t[12];
    itoa_u(v, t);
    sp_cat(t);
}
static int sp_same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* a value as it is said: Drift in minutes and seconds (the screen's "1:05", "45s"), the rest as shown */
static void sp_value(int k)
{
    char t[16];
    knob_text(k, t);
    if (k == P_DRIFT) {
        uint32_t m = 0, s = 0, i;
        for (i = 0; t[i] >= '0' && t[i] <= '9'; i++)
            s = s * 10u + (uint32_t)(t[i] - '0');
        if (t[i] == ':') {
            m = s;
            s = 0;
            for (i++; t[i] >= '0' && t[i] <= '9'; i++)
                s = s * 10u + (uint32_t)(t[i] - '0');
        }
        if (m) {
            sp_int(m);
            sp_cat(m == 1u ? " minute" : " minutes");
            if (!s)
                return;
            sp_cat(" ");
        }
        sp_int(s);
        sp_cat(s == 1u ? " second" : " seconds");
        return;
    }
    if (k >= P_DEQ0 && k <= P_DEQ3) {            /* v2.3, the drum EQ: the same words */
        db_text(knob_get(k), t);
        sp_cat(t);
        sp_cat(" dB, ");
        itoa_u(EQ_HZ[proj.par[P_DEQF0 + k - P_DEQ0]], t);
        sp_cat(t);
        sp_cat(" Hz");
        return;
    }
    if (k >= K_EQ0 && k <= K_EQ3) {              /* "plus 3.0 dB at 80 hertz" as the reader words it */
        db_text(knob_get(k), t);
        sp_cat(t);
        sp_cat(" dB, ");
        itoa_u(EQ_HZ[proj.eq_freq[k - K_EQ0]], t);
        sp_cat(t);
        sp_cat(" Hz");
        return;
    }
    sp_cat(t);
}
static void sp_knob(int view, int i)           /* "Swell 60": the name the page gives it, then its value */
{
    sp_cat(KNOB_LABEL[view][i]);
    sp_cat(" ");
    sp_value(VIEW_KNOB[view][i]);
}

static void sp_chord_q(int root, const char *q)   /* "E minor 7" */
{
    uint32_t i;
    sp_cat(EN_NOTE_NAME[root % 12]);
    sp_cat(" ");
    for (i = 0; i < NCHORD_Q; i++)
        if (sp_same(q, CHORD_Q[i][0])) {
            sp_cat(CHORD_Q[i][1]);
            return;
        }
    sp_cat(q);
}
static void sp_chord(void)                     /* the chord in the middle of the garden */
{
    char nm[16];
    const char *q = chord_now(nm), *r = EN_NOTE_NAME[en_chord_root % 12u];
    while (*r && *q == *r)
        q++, r++;
    sp_chord_q(en_chord_root % 12u, q);
}

/* the page: its name and its knobs; all: the header too (the piece, its key, the tempo, growing or resting) */
static void sp_page(int all)
{
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(VIEW_NAME[ui.view]);
    sp_cat(" page");
    for (i = 0; i < 4; i++) {
        sp_cat(i ? ", " : ": ");
        sp_knob(ui.view, i);
    }
    if (!all)
        return;
    sp_cat(". Piece ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    if (en_ext) {
        sp_cat(", tempo EXT");
    } else if (ui.view != V_GARDEN) {          /* (the Garden's first knob says it) */
        sp_cat(", tempo ");
        sp_int((uint32_t)proj.par[P_TEMPO]);
    }
    sp_cat(sp_tp.playing ? ", growing" : ", resting");
    if (ui.dirty)
        sp_cat(", not saved yet");
    if (ui.view == V_SETUP) {
        sp_cat(". CPU ");
        sp_int(plat_cpu_pct());
        sp_cat("%");
    }
#if HL_DIAG
    if (ui.view == V_VIS || ui.view == V_SETUP) {   /* the diagnostics build: the frame rate too */
        sp_cat(". ");
        sp_int(vis.fps);
        sp_cat(" fps");
    }
    if (ui.view == V_SETUP) {                    /* (v2.3) and the rest of Setup's foot, for a reader on a computer */
        sp_cat(". Peak ");
        sp_int(vis.cpu_max);
        sp_cat("%, average ");
        sp_int(hl_diag.cpu_n ? hl_diag.cpu_sum / hl_diag.cpu_n : 0u);
        sp_cat("%, xruns ");
        sp_int(plat_xruns() - hl_diag.save_xruns);   /* (v2.4.1: the music's; a save's apart) */
        sp_cat(" and ");
        sp_int(hl_diag.save_xruns);
        sp_cat(" saving");
        sp_cat(", guard ");
        sp_int(en_guard);
        sp_cat(" at most ");                     /* (v2.4) its highest since the start */
        sp_int(hl_diag.guard_max);
        sp_cat(", cuts ");                       /* (v2.4) the era's cuts begun, the piece's Cuts, why none now */
        sp_int(en_cut_total);
        sp_cat(" at ");
        sp_int((uint32_t)en_get(P_CUTS));
        sp_cat(" why ");
        sp_int(en_cut_why);
#ifndef PLAT_HOST
        {
            extern uint32_t _bss_end[];
            sp_cat(", RAM free ");
            sp_int((uint32_t)(0x01C08000u + 96u * 1024u - (uint32_t)_bss_end));
        }
#endif
        sp_cat(", stack ");
        sp_int((uint32_t)(plat_stack_left(PLAT_STK_MAIN) < 0 ? 0 : plat_stack_left(PLAT_STK_MAIN)));
        sp_cat(" and ");
        sp_int((uint32_t)(plat_stack_left(PLAT_STK_IRQ) < 0 ? 0 : plat_stack_left(PLAT_STK_IRQ)));
    }
#endif
    if (batt_words(batt())) {
        sp_cat(". ");
        sp_cat(batt_words(batt()));
    }
}

/* the garden: the chord and how far to the next, the scale from the root up ("F and F sharp": one letter's
 * two notes joined, so they are heard as two), the pulse sitting out */
static void sp_garden(void)
{
    uint32_t ap = pool_abs();
    int i, last = -1;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("Chord ");
    sp_chord();
    if (en_frozen) {
        sp_cat(", frozen");
    } else {
        sp_cat(", next chord ");
        sp_int((uint32_t)(fm_clampf(en_drift, 0.0f, 1.0f) * 100.0f + 0.5f));
        sp_cat("% of the way");
    }
    sp_cat(". Scale");
    for (i = 0; i < 12; i++) {
        int pc = (proj.par[P_ROOT] + i) % 12;
        if (ap >> pc & 1u) {
            sp_cat(last < 0 ? " " : EN_NOTE_NAME[last][0] == EN_NOTE_NAME[pc][0] ? " and " : ", ");
            sp_cat(EN_NOTE_NAME[pc]);
            last = pc;
        }
    }
    if (en_pulse_rest && proj.par[P_PULSE])
        sp_cat(". Pulse resting");
}

/* a help card: its button, then its lines ("ENV button. THE PAD. LEVEL, SWELL, BRIGHT, COLOUR") */
static void sp_line(const char *s)
{
    char p = sp_n ? sp_buf[sp_n - 1] : 0;
    if (*s == ' ')                             /* it goes on from the line before */
        s++;
    else if (p != ',' && p != ':')
        sp_cat(".");
    sp_cat(" ");
    sp_cat(s);
}
static void sp_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(BTN_LABEL[ui.help - 1]);
    sp_cat(" button");
    for (k = 0; k < n; k++)
        sp_line(l[k]);
}

static void sp_piece_text(void)                /* "PIECE Departures, C# Ionian, tempo 60" */
{
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("PIECE ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    sp_cat(", tempo ");
    sp_int((uint32_t)proj.par[P_TEMPO]);
}
static void sp_piece(void)
{
    if (!ann_on())
        return;
    sp_piece_text();
    ann_say(sp_buf, 0, ANN_NOW);
    sp_said = 1;
}

static uint32_t sp_chord_sig(void)
{
    char nm[16];
    const char *s = chord_now(nm);
    uint32_t h = 2166136261u;
    while (*s)
        h = hash(h, (uint8_t)*s++);
    return h;
}
static void sp_snap(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sp.val[i] = (int16_t)knob_get(VIEW_KNOB[ui.view][i]);
    sp.view = ui.view;
    sp.help = ui.help;
    sp.ext = en_ext;
    sp.chord = sp_chord_sig();
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                       /* everything on the screen, in two */
        sp.started = 1;
        sp_snap();
        if (ui.help) {
            sp_help();
            ann_say(sp_buf, 0, ANN_NOW);
            sp_page(1);
        } else {
            sp_page(1);
            ann_say(sp_buf, 0, ANN_NOW);
            sp_garden();
        }
        ann_say(sp_buf, 0, 0);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (en_playing != sp_tp.playing && now - sp_tp.play_t > 150u) {   /* MIDI start / stop */
        sp_tp.playing = en_playing;
        ann_say(en_playing ? "GROWING" : "RESTING", 0, 0);
    }
    if (en_ext != sp.ext) {                           /* a MIDI clock arrived, or stopped */
        sp.ext = en_ext;
        sp_n = 0;
        sp_cat("Tempo ");
        if (en_ext)
            sp_cat("EXT");
        else
            sp_int((uint32_t)proj.par[P_TEMPO]);
        ann_say(sp_buf, 0, 0);
    }
    if (ui.help != sp.help) {                         /* a help card: at once */
        sp.help = ui.help;
        if (ui.help) {
            sp_help();
            ann_say(sp_buf, 0, ANN_NOW);
            return;
        }
    }
    if (ui.view != sp.view) {                         /* a new page: said when it settles */
        sp_snap();
        sp_page(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    for (i = 0; i < 4; i++) {                         /* a knob turning */
        int v = knob_get(VIEW_KNOB[ui.view][i]);
        if (v != sp.val[i]) {
            sp.val[i] = (int16_t)v;
            if (changed < 0)
                changed = i;
        }
    }
    if (changed >= 0) {
        sp_n = 0;
        sp_knob(ui.view, changed);
        ann_later(sp_buf, ANN_NOW, 120u, now);
    }
    c = sp_chord_sig();
    if (c != sp.chord) {                              /* the chord moved: queued, after what is being said */
        sp.chord = c;
        sp_n = 0;
        sp_cat("Chord ");
        sp_chord();
        ann_say(sp_buf, 0, 0);
    }
}

#ifdef PLAT_HOST
/* every page, knob value, help card, chord and message as a screen reader gets them (the "speakdump"
 * command): KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"UPDATE MODE IN", "3.."}, {"UPDATE MODE", "CANCELLED"},
                                         {"NEXT CHORD", "ON THE BAR"}, {"NEXT CHORD", 0}, {"RESTING", 0},
                                         {"GROWING", 0}, {"FREEZE", "ON"}, {"FREEZE", "OFF"}, {"SAVED", 0}};
    static const char *const WARN[][2] = {{"THE ROOT STAYS", "(SETUP)"}, {"3 NOTES", "AT LEAST"},
                                          {"NOT SAVED", "FLASH ERROR"}};
    project_t keep = proj;
    uint8_t keep_view = ui.view, keep_help = ui.help, keep_dirty = ui.dirty, keep_play = sp_tp.playing;
    uint8_t keep_ext = en_ext, keep_frozen = en_frozen, keep_rest = en_pulse_rest;
    int v, i, x, lo, hi;
    char t[48];
    for (v = 0; v < NPAGES; v++) {
        ui.view = (uint8_t)v;
        sp_page(0);
        sp_print("SCREEN", sp_buf);
        for (i = 0; i < 4; i++) {
            int k = VIEW_KNOB[v][i];
            knob_range(k, &lo, &hi);
            for (x = lo; x <= hi; x++) {
                if (k < P_NPARAMS)
                    proj.par[k] = (int16_t)x;
                else if (k >= K_EQ0 && k <= K_EQ3)
                    proj.eq_gain[k - K_EQ0] = (int8_t)x;
                else if (k >= K_VIS0 && k <= K_VIS3)
                    proj.vis[k - K_VIS0] = (uint8_t)x;
                else if (k == K_RMIX || k == K_RDEC)
                    lv.amt[k - K_RMIX] = (int16_t)x;
                else
                    proj.leds = (uint8_t)x;
                sp_n = 0;
                sp_knob(v, i);
                sp_print("KNOB", sp_buf);
            }
            proj = keep;
        }
    }
    for (x = 0; x < 8; x++) {                         /* WHERE: growing, resting, unsaved, a clock, frozen, custom */
        ui.view = (uint8_t)(x * 3 % NVIEWS);
        sp_tp.playing = (uint8_t)(x & 1);
        ui.dirty = (uint8_t)(x >> 1 & 1);
        en_ext = (uint8_t)(x == 3);
        en_frozen = (uint8_t)(x == 5);
        en_pulse_rest = (uint8_t)(x == 2);
        proj.pool = x == 6 ? 0xFFFu : x == 7 ? 0x91u : keep.pool;
        proj.par[P_ROOT] = (int16_t)(x * 5 % 12);
        sp_page(1);
        sp_print("WHERE", sp_buf);
        sp_garden();
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    ui.dirty = keep_dirty;
    sp_tp.playing = keep_play;
    en_ext = keep_ext;
    en_frozen = keep_frozen;
    en_pulse_rest = keep_rest;
    ui.view = V_GARDEN;
    for (i = 0; i < NB; i++) {
        const char *l[HELP_LINES];
        if (!help_lines(i, l))
            continue;
        ui.help = (uint8_t)(i + 1);
        sp_help();
        sp_print("HELP", sp_buf);
    }
    for (v = NVIEWS; v < NPAGES; v++) {               /* the layers' cards: the page's button, held on that layer */
        ui.view = (uint8_t)v;
        ui.help = (uint8_t)(VIEW_BTN[PAGE_BASE[v]] + 1);
        sp_help();
        sp_print("HELP", sp_buf);
    }
    ui.view = keep_view;
    ui.help = keep_help;
    for (x = 0; x < 12; x++)
        for (i = 0; i < (int)NCHORD_Q; i++) {
            sp_n = 0;
            sp_cat("Chord ");
            sp_chord_q(x, CHORD_Q[i][0]);
            sp_print("CHORD", sp_buf);
        }
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        msg_text(MSG[i][0], MSG[i][1], t);
        sp_print("MSG", t);
    }
    for (i = 0; i < (int)(sizeof WARN / sizeof WARN[0]); i++) {
        msg_text(WARN[i][0], WARN[i][1], t);
        sp_print("WARN", t);
    }
    for (x = 0; x < 12; x++) {
        msg_text("ADDED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
        msg_text("REMOVED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = 0; x < EN_NMODES; x++) {
        msg_text("MODE", EN_MODE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = -2; x <= 2; x++) {
        char o[8];
        en_param_text(P_BOCT, x, o);
        msg_text("BELL OCTAVE", o, t);
        sp_print("MSG", t);
    }
    for (x = 30; x <= 120; x += 45) {
        char o[8];
        itoa_u((uint32_t)x, o);
        msg_text("TEMPO", o, t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NPIECES; x++) {
        project_piece(x);
        sp_piece_text();
        sp_print("MSG", sp_buf);
        msg_text("RESET", piece_name(x), t);
        sp_print("MSG", t);
    }
    proj = keep;
    sp_print("MSG", "Tempo EXT");
    sp_print("MSG", "Tempo 72");
    for (x = 0; x <= 4; x++)                          /* the battery, at the end of WHERE's first part */
        sp_print("WHERE", batt_words(x));
}
#endif

void ui_init(void)
{
    memset(&ui, 0, sizeof ui);
    ui.touched = -1;
    vis_init();
    lcd_fill(0, 0, 240, 240, K_BG);
    if (!en_playing)
        en_play(1);                              /* it grows from the start */
    sp_tp.playing = 1;
    sp_tp.play_t = plat_ms();
}

void ui_frame(void)
{
    input();
    save_tick();
    autosave();
    vis_tick();
    palette_now();
    en_eq_scope = ui.view == V_EQ;               /* the EQ page's meter: measured only while it is up */
    en_deq_scope = ui.view == V_DEQ;
    if (ui.view == V_VIS && !ui.help) {          /* v2.2, Visuals: the whole screen, no header, no knob strip */
        ui.sig[0] = ui.sig[2] = 0;               /* (both drawn again as soon as they are back) */
        draw_visuals();
    } else {
        draw_header();
        draw_main();
        draw_knobs();
    }
    leds();
    speak();
    ann_tick(plat_ms());
    ui.frame++;
}

void ui_input_only(void) { input(); }
