/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 David (davidaparicio2205-dotcom): formats 5 and 6, the older formats reset to the new recipes */
/* AMB-1 project: one flash object (OBJ_PROJ). A project of another format, or none, gives the
 * defaults. Part of the unity build, after app.h.
 *
 * The pieces (their recipes are the engine's, en_piece): each keeps its own settings as you leave it;
 * Tune and MIDI out are global. */
project_t proj;

const char *piece_name(int i) { return en_piece_name(i); }

static int global_par(int p) { return p == P_TUNE || p == P_MIDI; }
/* not kept in play: LIVE's, and the master's HP and LP (v2.2: no knob of their own any more, the DJ filter plays them;
 * a value saved before would stay stuck, so they start neutral) */
static int neutral_par(int p) { return en_param_live(p) || p == P_HPF || p == P_LPF; }

static void recipe(int i, slot_t *s) { en_piece(i, s->par, &s->pool); }

/* v2.2, the general EQ's frequencies: sixth-octave steps (the preferred numbers), 40 Hz .. 16 kHz; each band moves in
 * its own stretch of them (the ranges asked for, snapped to the nearest step) */
#define EQ_HZ EN_EQ_HZ                            /* (v2.3: the engine's, the drum EQ's too) */
static const uint8_t EQ_LO[4] = {0, 12, 28, 42}, EQ_HI[4] = {16, 28, 44, 52}, EQ_DEF[4] = {6, 19, 38, 48};
static const uint8_t VIS_DEF[4] = {50, 50, 50, 60};
static void eq_defaults(void)                    /* flat, at 80 Hz, 350 Hz, 3 kHz, 10 kHz; the Visuals' knobs */
{
    int b;
    for (b = 0; b < 4; b++) {
        proj.eq_gain[b] = 0;
        proj.eq_freq[b] = EQ_DEF[b];
        proj.vis[b] = VIS_DEF[b];
    }
}
static void eq_check(void)                       /* anything out of its range: its default */
{
    int b;
    for (b = 0; b < 4; b++) {
        if (proj.eq_gain[b] < -EN_EQ_MAX || proj.eq_gain[b] > EN_EQ_MAX)
            proj.eq_gain[b] = 0;
        if (proj.eq_freq[b] < EQ_LO[b] || proj.eq_freq[b] > EQ_HI[b])
            proj.eq_freq[b] = EQ_DEF[b];
        if (proj.vis[b] > 100u)
            proj.vis[b] = VIS_DEF[b];
    }
}
void project_eq_flat(void)
{
    int b;
    for (b = 0; b < 4; b++) {
        proj.eq_gain[b] = 0;
        en_eq(b, 0, EQ_HZ[proj.eq_freq[b]]);
    }
}

static void take(const slot_t *s)                /* a piece's settings into play, the globals kept, LIVE neutral */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (neutral_par(p))
            proj.par[p] = en_param_info(p)->def;
        else if (!global_par(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
}

static void keep(void)                           /* the piece playing, into its slot */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        proj.slot[proj.piece].par[p] = proj.par[p];
    proj.slot[proj.piece].pool = proj.pool;
}

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    for (i = 0; i < NPIECES; i++)
        recipe(i, &proj.slot[i]);
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = en_param_info(i)->def;
    take(&proj.slot[0]);
    proj.leds = 1;
    eq_defaults();
}

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static int pars_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo || par[i] > p->hi)
            return 0;
    }
    return 1;
}

static int project_valid(void)                  /* an older format: the recipes again */
{
    int i;
    if (proj.magic != PROJ_MAGIC || !pool_ok(proj.pool) || !pars_ok(proj.par))
        return 0;
    if (proj.format != PROJ_FORMAT || proj.piece >= NPIECES)
        return 0;
    for (i = 0; i < NPIECES; i++)
        if (!pool_ok(proj.slot[i].pool) || !pars_ok(proj.slot[i].par))
            return 0;
    return 1;
}

/* the older formats: 3 (AMB-1 0.9 before the layer pages, 23 settings a piece) and 4 (AMB-1 1.x and this fork
 * before the eras, 28). Their pieces were other pieces: the eras' recipes take their place, and only what belongs to
 * the player is carried over: Tune, MIDI out, the lights and the piece that was playing. (A tweak saved on an old
 * piece would otherwise mask the new recipe of the piece now in its slot.) */
#define V3_NPARAMS 23
#define V4_NPARAMS 28
#define V5_NPARAMS 33                            /* format 5: the eras before v2 (up to Trim) */
#define V7_NPARAMS 58                            /* formats 6 and 7: v2 to v2.2 (up to the DJ filter) */
typedef struct {
    int16_t par[V3_NPARAMS];
    uint16_t pool;
} slot_v3_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V3_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v3_t slot[NPIECES];
    uint8_t rsv[16];
} project_v3_t;
typedef struct {
    int16_t par[V4_NPARAMS];
    uint16_t pool;
} slot_v4_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V4_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v4_t slot[NPIECES];
    uint8_t rsv[16];
} project_v4_t;
typedef struct {
    int16_t par[V5_NPARAMS];
    uint16_t pool;
} slot_v5_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V5_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v5_t slot[NPIECES];
    uint8_t rsv[16];
} project_v5_t;

typedef struct {
    int16_t par[V7_NPARAMS];
    uint16_t pool;
} slot_v7_t;
typedef struct {                                 /* format 7 (v2.2), and 6 (v2, v2.1) with its last 16 bytes spare */
    uint32_t magic, format;
    int16_t par[V7_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v7_t slot[NPIECES];
    int8_t eq_gain[4];
    uint8_t eq_freq[4], vis[4], rsv[4];
} project_v7_t;

static int16_t clampi(int v, int p)
{
    const en_param_t *pi = en_param_info(p);
    return (int16_t)(v < pi->lo ? pi->def : v > pi->hi ? pi->def : v);
}
static void from_old(const int16_t *par, uint8_t leds, uint8_t piece)
{
    project_defaults();
    proj.par[P_TUNE] = clampi(par[P_TUNE], P_TUNE);
    proj.par[P_MIDI] = clampi(par[P_MIDI], P_MIDI);
    proj.leds = leds <= 2u ? leds : 1u;
    proj.piece = piece < NPIECES ? piece : 0u;
    take(&proj.slot[proj.piece]);
}

/* format 5 (the eras before v2): the same pieces, so everything is kept; v2's settings (the master, the textures,
 * the cuts) take each piece's recipe, which sounds as format 5 did (the cuts aside: the piece's own) */
static int v5_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < V5_NPARAMS; i++)
        if (par[i] < en_param_info(i)->lo || par[i] > en_param_info(i)->hi)
            return 0;
    return 1;
}
static int from_v5(const project_v5_t *o)
{
    int i, p;
    if (!pool_ok(o->pool) || !v5_ok(o->par) || o->piece >= NPIECES)
        return -1;
    for (i = 0; i < NPIECES; i++)
        if (!pool_ok(o->slot[i].pool) || !v5_ok(o->slot[i].par))
            return -1;
    project_defaults();
    for (i = 0; i < NPIECES; i++) {
        for (p = 0; p < V5_NPARAMS; p++)
            proj.slot[i].par[p] = o->slot[i].par[p];
        proj.slot[i].pool = o->slot[i].pool;
    }
    proj.leds = o->leds <= 2u ? o->leds : 1u;
    proj.piece = o->piece;
    take(&proj.slot[proj.piece]);
    for (p = 0; p < V5_NPARAMS; p++)             /* the piece playing as it was left (the globals with it) */
        proj.par[p] = o->par[p];
    proj.pool = o->pool;
    return 0;
}

/* formats 6 and 7 (v2 to v2.2): the same pieces and settings, so everything is kept; v2.3's (the drum EQ, the bells'
 * voice) take each piece's recipe (flat, the bells), which sounds as before. Format 6 had no EQ: flat */
static int v7_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < V7_NPARAMS; i++)
        if (par[i] < en_param_info(i)->lo || par[i] > en_param_info(i)->hi)
            return 0;
    return 1;
}
static int from_v7(const project_v7_t *o)
{
    int i, p;
    if (!pool_ok(o->pool) || !v7_ok(o->par) || o->piece >= NPIECES)
        return -1;
    for (i = 0; i < NPIECES; i++)
        if (!pool_ok(o->slot[i].pool) || !v7_ok(o->slot[i].par))
            return -1;
    project_defaults();
    for (i = 0; i < NPIECES; i++) {
        for (p = 0; p < V7_NPARAMS; p++)
            proj.slot[i].par[p] = o->slot[i].par[p];
        proj.slot[i].pool = o->slot[i].pool;
    }
    for (p = 0; p < V7_NPARAMS; p++)
        proj.par[p] = o->par[p];
    proj.pool = o->pool;
    proj.leds = o->leds <= 2u ? o->leds : 1u;
    proj.piece = o->piece;
    if (o->format == 7u) {
        for (i = 0; i < 4; i++) {
            proj.eq_gain[i] = o->eq_gain[i];
            proj.eq_freq[i] = o->eq_freq[i];
            proj.vis[i] = o->vis[i];
        }
        eq_check();
    }
    return 0;
}

int project_load(void)
{
    static union {
        project_t now;
        project_v3_t v3;
        project_v4_t v4;
        project_v5_t v5;
        project_v7_t v7;
    } buf;
    int n;
    memset(&buf, 0, sizeof buf);
    n = plat_store_load(OBJ_PROJ, &buf, sizeof buf);
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 3u) {
        from_old(buf.v3.par, buf.v3.leds, buf.v3.piece);
        return 0;
    }
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 4u) {
        from_old(buf.v4.par, buf.v4.leds, buf.v4.piece);
        return 0;
    }
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 5u) {
        if (from_v5(&buf.v5) == 0)
            return 0;
        project_defaults();
        return -1;
    }
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && (buf.now.format == 6u || buf.now.format == 7u)) {
        if (from_v7(&buf.v7) == 0) {
            for (n = 0; n < P_NPARAMS; n++)      /* LIVE: neutral at every start */
                if (neutral_par(n))
                    proj.par[n] = en_param_info(n)->def;
            return 0;
        }
        project_defaults();
        return -1;
    }
    proj = buf.now;
    if (n >= 8 && project_valid()) {
        eq_check();
        for (n = 0; n < P_NPARAMS; n++)          /* LIVE: neutral at every start */
            if (neutral_par(n))
                proj.par[n] = en_param_info(n)->def;
        return 0;
    }
    project_defaults();
    return -1;
}

int project_save(void)
{
    keep();
    return plat_store_save(OBJ_PROJ, &proj, sizeof proj);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_piece_reset(void)
{
    slot_t s;
    recipe(proj.piece, &s);
    take(&s);
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
    for (i = 0; i < 4; i++)                      /* the EQ: global, never the piece's */
        en_eq(i, proj.eq_gain[i], EQ_HZ[proj.eq_freq[i]]);
}
