/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 David (davidaparicio2205-dotcom) */
/* The layers' pages (v2: docs/VISUAL_SYSTEM.md, the module pages): the Mixer, the Master, Live and the four
 * textures draw in the main band in place of the era's scene, in the era's palette, as a module's panel: a hairline
 * grid, small capital labels, exact readings, and each knob's own colour (KNOB 1..4, the same in the knob strip).
 * Rects and lines only: cheaper than the scenes. Part of the unity build, after visuals.c. */

/* each knob's colour, from the era's palette: the four layers' own */
static uint16_t knob_col(int i)
{
    static const uint8_t T[4] = {T_PAD, T_BELL, T_BASS, T_PULSE};
    return th[T[i & 3]];
}

/* the panel: a dotted hairline grid every 12 px and the page's label at the top left */
static void mod_ground(const char *label, const char *sub)
{
    int32_t x, y;
    for (y = 12; y < MAIN_H; y += 12)
        for (x = 6; x < 240; x += 6)
            px_mix(x, y, K_LINE, 110);
    for (x = 12; x < 240; x += 12)
        for (y = 3; y < MAIN_H; y += 6)
            px_mix(x, y, K_LINE, 70);
    x = cv_text(6, 1, &FONT_XS, label, K_TEXT);
    if (sub)
        cv_text(x + 6, 1, &FONT_XS, sub, K_DIM);
}

/* an instrument's mark: pad a circle, bells a triangle, bass a square, pulse a bar */
static void mod_icon(int k, int32_t cx, int32_t cy, uint16_t c)
{
    int32_t j;
    switch (k) {
    case 0: cv_disc(cx, cy, 4, c); break;
    case 1:
        for (j = 0; j < 8; j++)
            cv_rect(cx - j / 2, cy - 4 + j, j + 1, 1, c);
        break;
    case 2: cv_rect(cx - 4, cy - 4, 8, 8, c); break;
    default: cv_rect(cx - 5, cy - 2, 10, 4, c); break;
    }
}

/* the mixer: four channel strips, a fader each (the layer's level) and its meter, with a peak held for a second */
static struct {
    float pk[4];
    uint32_t pk_t[4];
    float spin;                                  /* the tape stop's reel */
} md;
static void page_mixer(void)
{
    static const char *const N[4] = {"PAD", "BELLS", "BASS", "PULSE"};
    static const uint8_t P[4] = {P_PAD, P_BELLS, P_BASS, P_PULSE};
    uint32_t now = plat_ms();
    int i;
    mod_ground("MIXER", "4 CH");
    for (i = 0; i < 4; i++) {
        int32_t x = 15 + i * 60, top = 30, h = 84, fy, m;
        float lv = fm_clampf(en_meter[i], 0.0f, 1.0f), db;
        uint16_t c = knob_col(i);
        char t[8];
        mod_icon(i, x + 2, 20, c);
        cv_text(x + 10, 14, &FONT_XS, N[i], K_DIM);
        /* the meter: segments, lit to the level (in dB, -48..0), the held peak a line */
        db = lv > 0.0f ? 20.0f * fm_log2f(lv) * 0.30103f : -99.0f;
        m = (int32_t)(fm_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * 21.0f + 0.5f);
        if (lv > md.pk[i] || now - md.pk_t[i] > 1000u) {
            md.pk[i] = lv;
            md.pk_t[i] = now;
        }
        {
            int s;
            for (s = 0; s < 21; s++)
                cv_rect(x + 26, top + h - 4 - s * 4, 8, 3, s < m ? (s >= 18 ? K_ACC : c) : K_PANEL);
            db = md.pk[i] > 0.0f ? 20.0f * fm_log2f(md.pk[i]) * 0.30103f : -99.0f;
            s = (int)(fm_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * 21.0f + 0.5f);
            if (s > 0)
                cv_rect(x + 25, top + h - 4 - (s - 1) * 4 - 1, 10, 1, K_TEXT);
        }
        /* the fader: its slot, its cap at the level */
        cv_rect(x + 9, top, 2, h, K_LINE);
        fy = top + h - 6 - (int32_t)((float)proj.par[P[i]] * 0.01f * (float)(h - 8));
        cv_round(x + 2, fy, 16, 8, 2, c);
        cv_rect(x + 4, fy + 3, 12, 1, K_BG);
        itoa_u((uint32_t)proj.par[P[i]], t);
        text_c(x + 10, top + h + 2, &FONT_XS, t, K_TEXT);
    }
}

/* the response of the master's two filters, live (their Hz as they glide, the DJ filter in them), on a log grid of
 * 20 Hz .. 20 kHz and -24 .. +12 dB (the Master page's, and v2.4's DJ filter page) */
static void filt_curve(int32_t x0, int32_t y0, int32_t w, int32_t h, uint16_t fill)
{
    float hp, lp, q;
    int32_t i, py = -1;
    en_master_state(&hp, &lp, &q);
    cv_rect(x0, y0, w, h, K_BG);
    for (i = 0; i < 3; i++) {                    /* 100 Hz, 1 kHz, 10 kHz */
        int32_t gx = x0 + (int32_t)((float)w * (0.3333f * (float)i + 0.2330f));
        cv_rect(gx, y0, 1, h, K_LINE);
    }
    cv_rect(x0, y0 + h / 3, w, 1, K_LINE);       /* 0 dB */
    cv_rect(x0, y0, w, 1, K_LINE);
    cv_rect(x0, y0 + h - 1, w, 1, K_LINE);
    for (i = 0; i <= 60; i++) {                  /* the curve: 61 points, |H| of each 12 dB filter */
        float f = 20.0f * fm_exp2f((float)i * (9.9658f / 60.0f)), g = 1.0f, db, u, d;
        int32_t px = x0 + i * w / 60, yy;
        if (hp > 0.0f) {
            u = f / hp;
            d = (1.0f - u * u) * (1.0f - u * u) + u * u / (q * q);
            g *= u * u * fm_rsqrtf(fm_maxf(d, 1e-9f));
        }
        if (lp > 0.0f) {
            u = f / lp;
            d = (1.0f - u * u) * (1.0f - u * u) + u * u / (q * q);
            g *= fm_rsqrtf(fm_maxf(d, 1e-9f));
        }
        if (hp > 0.0f || lp > 0.0f)
            g *= 1.0f / (1.0f + 0.3f * (q - 0.7071f));
        db = g > 1e-6f ? 20.0f * fm_log2f(g) * 0.30103f : -60.0f;
        yy = y0 + h / 3 - (int32_t)(fm_clampf(db, -24.0f, 12.0f) * (float)h / 36.0f);
        if (yy > y0 + h - 2)
            yy = y0 + h - 2;
        cv_rect(px, yy, w / 60 + 1, y0 + h - 1 - yy, fill);
        if (py >= 0)
            cv_line(px - w / 60, py, px, yy, K_ACC);
        py = yy;
    }
}

/* v2.4: what the main band drew last, for the scenarios (tests/scenarios/fxlayers.amb): which scene, and whether the
 * DJ filter's bar was in it. Only the Master draws the record (v2.4: where Slow and Repeat are turned), only Live the
 * filters' curve and the DJ bar */
enum { SCN_NONE, SCN_PAGE, SCN_CURVE, SCN_RECORD, SCN_EQ, SCN_MIXER, SCN_TEXTURE };
static uint8_t drawn_scene, drawn_dj;

/* v2.4, the DJ filter's bar on Live, larger than v2.3's curve in its knob's cell (which it replaces; the filters' curve
 * is drawn large above it): LP at the left, HP at the right, lit on the side it cuts, its value between them, and a
 * bar from the middle in the knob's colour, as far as it is turned */
static void dj_live(int32_t x0, int32_t y0, int32_t w)
{
    const int v = proj.par[P_DJF];
    const uint16_t c = knob_col(3);
    const int32_t cm = x0 + w / 2, d = v * (w / 2) / 50, yb = y0 + 16;
    char t[12], u[12];
    drawn_dj = 1;
    cv_text(x0, y0, &FONT_XS, "LP", v < 0 ? c : K_DIM);
    cv_text(x0 + w - 12, y0, &FONT_XS, "HP", v > 0 ? c : K_DIM);
    en_param_text(P_DJF, v, t);
    caps(u, t, sizeof u);
    text_c(cm, y0, &FONT_XS, u, v ? K_TEXT : K_DIM);
    cv_rect(x0, yb, w, 5, K_PANEL);
    if (d < 0)
        cv_rect(cm + d, yb, -d, 5, c);
    else if (d > 0)
        cv_rect(cm + 1, yb, d, 5, c);
    cv_rect(cm, yb - 3, 1, 11, K_TEXT);
}

/* LIVE (v2.3): a record, turning as the sound does (OP-1 in spirit only: flat, thin lines, the era's colours; nothing
 * of a real deck). It turns at 33 1/3 a minute times the speed heard: Slow brakes it and lets it spin up again. A repeat
 * lights the stretch of groove it plays, and the record jumps back to the start of it at every pass, as long as the
 * slice really is (1/4 .. 1/32, the triplet); Reverse turns it backwards, Pitch down slows it with the pitch. Gate
 * blinks it on the grid, Crush draws it in blocks, Wash lays a haze over it. At the right, the keyboard's map, small,
 * the keys held lit, and what plays */
#define LV_CX 64
#define LV_CY 72
#define LV_RPS 0.5556f                           /* 33 1/3 rpm, in turns a second */
#define LV_NEEDLE (-0.07f)                       /* where the needle sits, in turns from +x (clockwise, y down) */
static struct {
    float th, th0, seg;                          /* the record's turn now; at a repeat's start; its slice, in turns */
    uint32_t t;
    uint8_t st;
} lvd;
static void lv_dot(int32_t x, int32_t y, uint16_t c, int a, int blk)
{
    if (blk) {                                   /* Crush: in blocks (on a coarser grid, every other one) */
        x -= x & 3, y -= y & 3;
        if (((x ^ y) & 4) == 0)
            cv_rect(x, y, 3, 3, c);
    } else {
        px_mix(x, y, c, a);
    }
}
static void lv_ring(int32_t r, uint16_t c, int a, int blk)   /* a circle (the midpoint way: integers only) */
{
    int32_t x = r, y = 0, e = 1 - r;
    while (x >= y) {
        lv_dot(LV_CX + x, LV_CY + y, c, a, blk), lv_dot(LV_CX - x, LV_CY + y, c, a, blk);
        lv_dot(LV_CX + x, LV_CY - y, c, a, blk), lv_dot(LV_CX - x, LV_CY - y, c, a, blk);
        lv_dot(LV_CX + y, LV_CY + x, c, a, blk), lv_dot(LV_CX - y, LV_CY + x, c, a, blk);
        lv_dot(LV_CX + y, LV_CY - x, c, a, blk), lv_dot(LV_CX - y, LV_CY - x, c, a, blk);
        y++;
        if (e < 0) {
            e += 2 * y + 1;
        } else {
            x--;
            e += 2 * (y - x) + 1;
        }
    }
}
static void lv_arc(int32_t r, float a0, float a1, uint16_t c, int blk)   /* from a0 to a1 turns (either way) */
{
    float lo = a0 < a1 ? a0 : a1, hi = a0 < a1 ? a1 : a0, st = 0.9f / (FM_TWO_PI * (float)r), a;
    if (hi - lo > 1.0f)
        hi = lo + 1.0f;
    for (a = lo; a <= hi; a += st)
        lv_dot(LV_CX + (int32_t)((float)r * fm_cosf(FM_TWO_PI * a)), LV_CY + (int32_t)((float)r * fm_sinf(FM_TWO_PI * a)),
               c, 256, blk);
}
static void page_record(void)
{
    const int act = en_live_act, slow = en_slow, st = en_rep_st, blk = act == EN_LK_CRUSH;
    const uint32_t now = plat_ms();
    const float dt = fm_minf((float)(now - lvd.t) * 0.001f, 0.1f), spd = en_tape_speed, gate = en_gate_g;
    const uint16_t lab = knob_col(0), groove = mix(K_BG, K_TEXT, 5), hot = K_ACC;
    int32_t i, r;
    char t[24];
    lvd.t = now;
    /* the turn: the speed heard; a repeat looping sets it from where its slice plays */
    if (st == 3 && en_rep_n) {
        float bar = 240.0f / (float)(proj.par[P_TEMPO] > 0 ? proj.par[P_TEMPO] : 72);
        if (lvd.st != 3) {
            lvd.th0 = lvd.th;
            lvd.seg = bar / (float)en_rep_n * LV_RPS;
        }
        lvd.th = lvd.th0 + (en_rep_speed < 0.0f ? 1.0f - en_rep_ph : en_rep_ph) * lvd.seg;
    } else {
        lvd.th += spd * LV_RPS * dt;
    }
    if (lvd.st == 3 && st != 3)
        lvd.th = lvd.th0 + lvd.seg;              /* let go: on from the slice's end */
    lvd.st = (uint8_t)st;
    lvd.th -= fm_floorf(lvd.th);
    mod_ground("MASTER", proj.par[P_TSTOP] || slow ? "SLOW" : 0);
    {   /* the record: its rim, the grooves, dimmed by the gate */
        const int a = (int)(256.0f * (0.25f + 0.75f * gate));
        lv_ring(58, mix(K_BG, K_TEXT, 10), a, blk);
        for (r = 22; r <= 54; r += blk ? 8 : 4)
            lv_ring(r, groove, a, blk);
    }
    if (st == 3) {                               /* the slice: its stretch of groove, lit; where the needle is in it */
        const float d0 = LV_NEEDLE - lvd.th0, sg = en_rep_speed < 0.0f ? lvd.seg : -lvd.seg;
        for (r = 40; r <= 54; r += 2)
            lv_arc(r, d0 + lvd.th, d0 + sg + lvd.th, gate > 0.5f ? hot : mix(K_BG, hot, 8), blk);
    }
    {   /* the label, turning: a mark on it and a line across the grooves; the spindle */
        const float c = fm_cosf(FM_TWO_PI * lvd.th), sn = fm_sinf(FM_TWO_PI * lvd.th);
        disc((float)LV_CX + 0.5f, (float)LV_CY + 0.5f, 17.0f, gate > 0.5f ? lab : mix(K_BG, lab, 8));
        cv_line(LV_CX + (int32_t)(20.0f * c), LV_CY + (int32_t)(20.0f * sn), LV_CX + (int32_t)(56.0f * c),
                LV_CY + (int32_t)(56.0f * sn), K_TEXT);
        disc((float)LV_CX + 11.0f * c + 0.5f, (float)LV_CY + 11.0f * sn + 0.5f, 2.5f, K_BG);
        disc((float)LV_CX + 0.5f, (float)LV_CY + 0.5f, 2.0f, K_BG);
    }
    {   /* the arm, from its pivot to the needle on the groove */
        const float c = fm_cosf(FM_TWO_PI * LV_NEEDLE), sn = fm_sinf(FM_TWO_PI * LV_NEEDLE);
        const int32_t nx = LV_CX + (int32_t)(47.0f * c), ny = LV_CY + (int32_t)(47.0f * sn);
        cv_disc(128, 18, 4, K_PANEL);
        cv_line(128, 18, nx + 4, ny - 6, K_TEXT);
        cv_line(129, 18, nx + 5, ny - 6, K_TEXT);
        cv_rect(nx, ny - 6, 6, 4, st == 3 ? hot : K_TEXT);
    }
    if (proj.par[P_WASH] > 0) {                  /* Wash: a haze over it, as much as it is turned */
        const int w = proj.par[P_WASH];
        uint32_t q = now / 80u * 2654435761u;
        for (i = 0; i < w * 14; i++) {
            int32_t x, y;
            q = q * 1664525u + 1013904223u;
            x = LV_CX - 58 + (int32_t)(q >> 25);
            y = LV_CY - 58 + (int32_t)((q >> 18) & 127u);
            if ((x - LV_CX) * (x - LV_CX) + (y - LV_CY) * (y - LV_CY) < 58 * 58)
                px_mix(x, y, K_TEXT, 40 + w);
        }
    }
    {   /* the Master's four, each in its knob's colour (v2.4: here, by the record, where Slow and Repeat are turned) */
        static const uint8_t P[4] = {P_TSTOP, P_REPEAT, P_RES, P_DRIVE};
        static const char *const N[4] = {"SLOW", "REP", "RES", "DRV"};
        for (i = 0; i < 4; i++) {
            const int32_t y = 12 + i * 11;
            int32_t e;
            cv_rect(142, y + 3, 3, 8, knob_col((int)i));
            e = cv_text(148, y, &FONT_XS, N[i], K_DIM);
            en_param_text(P[i], proj.par[P[i]], t);
            cv_text(e + 3, y, &FONT_XS, t, proj.par[P[i]] ? K_TEXT : K_DIM);
        }
    }
    /* what plays: a repeat, Slow (the knobs here, or LIVE's keys), and the speed heard */
    if (act >= 0)
        cv_text(142, 58, &FONT_B, LIVE_NAME[act], hot);
    else if (st == 3) {
        char *e = t;
        const char *a = "REPEAT ";
        while (*a)
            *e++ = *a++;
        en_param_text(P_REPEAT, proj.par[P_REPEAT], e);
        cv_text(142, 58, &FONT_B, t, hot);
    } else if (!slow && !proj.par[P_TSTOP])
        cv_text(142, 58, &FONT_B, "LIVE SOUND", K_DIM);
    if (slow || proj.par[P_TSTOP])
        cv_text(142, act >= 0 || st == 3 ? 74 : 58, &FONT_B, slow == 2 ? "+ SLOW FAST" : act >= 0 || st == 3 ? "+ SLOW" : "SLOW", hot);
    t[0] = 0;
    {
        int sp = (int)(100.0f * fm_fabsf(st == 3 ? en_rep_speed * spd : spd) + 0.5f);
        char *e = t;
        const char *a = "SPEED ";
        while (*a)
            *e++ = *a++;
        itoa_u((uint32_t)sp, e);
        while (*e)
            e++;
        *e++ = '%';
        *e = 0;
    }
    cv_text(142, 92, &FONT_XS, t, K_DIM);
    if (st == 3 && en_rep_n) {                   /* the slice's place in the bar */
        const int32_t n = en_rep_n, sw = 92 / n > 1 ? 92 / n : 1;
        for (i = 0; i < n; i++)
            cv_rect(142 + i * sw, 106, sw > 1 ? sw - 1 : 1, i == en_rep_slice ? 6 : 3, i == en_rep_slice ? hot : knob_col(0));
    }
    cv_rect(142, 124, 92, 3, K_PANEL);           /* the drive, as a bar */
    if (proj.par[P_DRIVE] > 0)
        cv_rect(142, 124, 92 * proj.par[P_DRIVE] / 100, 3, knob_col(3));
}

/* LIVE (v2.4): the filters' curve large (the DJ filter moves them), under it the keys' map (the keys held lit), what
 * plays and the speed heard, and the DJ filter's bar. The record is the Master's (where Slow and Repeat are turned) */
static void page_live(void)
{
    static const int8_t WK[7] = {0, 2, 4, 6, 7, 9, 11};           /* the white keys' indexes (0 = F3) */
    static const int8_t BK[5] = {1, 3, 5, 8, 10};
    static const int8_t BX[5] = {0, 1, 2, 4, 5};                  /* after which white key each black sits */
    const int act = en_live_act, slow = en_slow, st = en_rep_st;
    const uint16_t hot = K_ACC;
    int32_t i;
    char t[24];
    mod_ground("LIVE", slow ? (slow == 2 ? "SLOW FAST" : "SLOW") : "KEYS HELD, NOT SAVED");
    filt_curve(10, 14, 220, 62, mix(K_BG, knob_col(3), proj.par[P_DJF] ? 6 : 3));
    {   /* the keyboard's map, small: F3..E4, the keys held lit */
        const int32_t x0 = 6, y0 = 94, kw = 13, wh = 28, bw = 9, bh = 16;
        for (i = 0; i < 7; i++) {
            const int a = LIVE_KEY[WK[i]], on = (act >= 0 && a == act) || (slow && lk_slow(a) &&
                                                                           (a == EN_LK_STOPF) == (slow == 2));
            cv_rect(x0 + i * kw, y0, kw - 1, wh, on ? hot : K_PANEL);
            cv_rect(x0 + i * kw, y0 + wh - 2, kw - 1, 2, i >= 5 ? knob_col(1) : knob_col(0));
        }
        for (i = 0; i < 5; i++) {
            const int on = act >= 0 && LIVE_KEY[BK[i]] == act;
            const int32_t x = x0 + (BX[i] + 1) * kw - bw / 2 - 1;
            cv_rect(x - 1, y0, bw + 2, bh + 1, K_BG);
            cv_rect(x, y0, bw, bh, on ? hot : mix(K_BG, knob_col(2), 6));
        }
        cv_text(x0, 81, &FONT_XS, "F3 .. E4", K_DIM);
    }
    /* what plays, and the speed heard */
    cv_text(104, 80, &FONT_B, act >= 0 ? LIVE_NAME[act] : slow ? (slow == 2 ? "SLOW FAST" : "SLOW") : "LIVE SOUND",
            act >= 0 || slow ? hot : K_DIM);
    if (act >= 0 && slow)
        cv_text(104, 95, &FONT_XS, slow == 2 ? "+ SLOW FAST" : "+ SLOW", hot);
    else {
        int sp = (int)(100.0f * fm_fabsf(st == 3 ? en_rep_speed * en_tape_speed : en_tape_speed) + 0.5f);
        char *e = t;
        const char *a = "SPEED ";
        while (*a)
            *e++ = *a++;
        itoa_u((uint32_t)sp, e);
        while (*e)
            e++;
        *e++ = '%';
        *e = 0;
        cv_text(104, 95, &FONT_XS, t, K_DIM);
    }
    dj_live(104, 108, 130);
}

/* a texture's shape, at the right (x0..x0+w, y0..y0+h), drawn from its four values: the pad's breath (its rise from
 * Attack, its spread from Width, Air as specks), the bells' ring (its decay, Metal's sidebands), one cycle of the bass
 * (Sub and Grain in it, clipped by Drive, rounded by Cutoff), the kick's fall and Crush's steps */
static void tex_shape(int32_t x0, int32_t y0, int32_t w, int32_t h)
{
    int32_t i, py = -1, yb = y0 + h;
    uint16_t c0 = knob_col(0), c1 = knob_col(1), c2 = knob_col(2), c3 = knob_col(3);
    cv_rect(x0, y0, 1, h, K_LINE);
    cv_rect(x0, yb, w, 1, K_LINE);
    for (i = 0; i <= w; i++) {
        float t = (float)i / (float)w, v = 0.0f;
        int32_t yy;
        switch (ui.view) {
        case V_PADTX: {                          /* the breath: rise (Attack), hang, fall */
            float r = fm_clampf(0.4f * fm_exp2f((float)proj.par[P_PATK] * 0.024f), 0.15f, 0.6f);
            v = t < r ? 0.5f - 0.5f * fm_cosf(FM_PI * t / r) : t < r + 0.15f ? 1.0f
              : t < 0.9f ? 0.5f + 0.5f * fm_cosf(FM_PI * (t - r - 0.15f) / (0.75f - r)) : 0.0f;
            break;
        }
        case V_BELLTX:                           /* the ring: an exponential, longer with Decay */
            v = fm_expf(-t * 5.0f * fm_exp2f(-(float)proj.par[P_BDECAY] * 0.02f));
            break;
        case V_BASSTX: {                         /* one cycle: sine and sub, Grain, clipped by Drive */
            float ph = t * 2.0f, s1 = fm_sin_turns(ph), gr = (float)proj.par[P_BGRAIN] * 0.01f, q2 = s1 * s1;
            v = s1 * 0.7f + fm_sin_turns(ph * 0.5f + 0.25f) * 0.38f * (1.0f + (float)proj.par[P_BSUB] * 0.02f) +
                gr * (0.22f * (8.0f * q2 * q2 - 8.0f * q2 + 1.0f));
            if (proj.par[P_BDRIVE]) {
                float x = fm_clampf(v * (1.0f + (float)proj.par[P_BDRIVE] * 0.07f), -1.5f, 1.5f);
                v = x * (1.0f - 0.148148f * x * x);
            }
            v = 0.5f + 0.4f * v;
            break;
        }
        default: {                               /* the kick's fall, Crush's steps */
            float st = proj.par[P_CRUSH] ? (float)(2 + (100 - proj.par[P_CRUSH]) / 8) : 0.0f;
            float tt = st > 0.0f ? fm_floorf(t * st) / st : t;
            v = fm_expf(-tt * 4.0f * fm_exp2f(-(float)proj.par[P_KICK] * 0.02f));
            break;
        }
        }
        yy = yb - 1 - (int32_t)(fm_clampf(v, 0.0f, 1.0f) * (float)(h - 4));
        cv_rect(x0 + i, yy, 1, yb - yy, mix(K_BG, c0, 3));
        if (py >= 0)
            cv_line(x0 + i - 1, py, x0 + i, yy, c0);
        py = yy;
    }
    switch (ui.view) {                           /* the second value of each, as marks */
    case V_PADTX: {                              /* Width: the field's span; Air: specks over the breath */
        int32_t sw = w * proj.par[P_PWIDTH] / 100;
        cv_rect(x0 + (w - sw) / 2, y0 - 4, sw, 2, c1);
        for (i = 0; i < proj.par[P_AIR] / 4; i++) {
            uint32_t r = vrand();
            cv_rect(x0 + (int32_t)(r % (uint32_t)w), y0 + (int32_t)((r >> 8) % (uint32_t)h), 1, 1, c2);
        }
        cv_rect(x0 + w * (int32_t)fm_clampf(0.4f * fm_exp2f((float)proj.par[P_PATK] * 0.024f), 0.15f, 0.6f) - 1, yb + 2, 3, 3, c3);
        break;
    }
    case V_BELLTX: {                             /* Metal: sidebands, more and less even */
        int k;
        for (k = 1; k <= 5; k++) {
            int32_t x = x0 + w * k / 6 + (int32_t)((float)proj.par[P_METAL] * 0.12f * (float)(k & 1 ? 1 : -1));
            cv_rect(x, y0 + 4 + k * 3, 1, h / 3 - k * 3, c1);
        }
        cv_rect(x0 + (w - w * proj.par[P_SPREAD] / 100) / 2, y0 - 4, w * proj.par[P_SPREAD] / 100, 2, c3);
        break;
    }
    case V_BASSTX:                               /* Cutoff: the line where the top is rounded off */
        if (proj.par[P_BCUT] < 100)
            cv_rect(x0, y0 + h - h * proj.par[P_BCUT] / 100, w, 1, c1);
        break;
    default:
        break;
    }
    (void)c2;
}

/* a texture: its four values, each a labelled bar from its centre (bipolar) or its start, with the reading; its
 * shape at the right */
static void page_texture(void)
{
    int i;
    char t[12], cap[16];
    caps(cap, VIEW_NAME[ui.view], sizeof cap);
    mod_ground(cap, 0);
    mod_icon(ui.view - V_PADTX, 226, 7, knob_col(ui.view - V_PADTX));
    for (i = 0; i < 4; i++) {
        int k = VIEW_KNOB[ui.view][i], lo, hi, v;
        int32_t y = 22 + i * 30, x0 = 64, w = 86;
        uint16_t c = knob_col(i);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        cv_rect(6, y + 1, 3, 9, c);
        caps(cap, KNOB_LABEL[ui.view][i], sizeof cap);
        cv_text(13, y - 2, &FONT_XS, cap, K_DIM);
        knob_text(k, t);
        cv_text(13, y + 10, &FONT_XS, t, K_TEXT);
        cv_rect(x0, y + 5, w, 1, K_LINE);
        if (lo < 0) {                            /* bipolar: from the middle */
            int32_t c0 = x0 + w / 2, d = v * (w / 2) / (hi ? hi : 1);
            cv_rect(c0, y, 1, 11, K_TEXT);
            if (d < 0)
                cv_rect(c0 + d, y + 2, -d, 7, c);
            else if (d > 0)
                cv_rect(c0 + 1, y + 2, d, 7, c);
        } else {
            int32_t d = (v - lo) * w / (hi - lo ? hi - lo : 1);
            if (d > 0)
                cv_rect(x0, y + 2, d, 7, c);
        }
    }
    tex_shape(162, 26, 70, 92);
}

/* v2.2, the EQ: its response, live (the bands as they glide), on a log grid of 20 Hz .. 20 kHz and -15 .. +15 dB; behind
 * it the output's level in four bands (its own crossovers: a meter, not an analyser of the curve); each band a point in
 * its knob's colour at its frequency and gain; under it the exact readings */
/* v2.3: the drum EQ's page is the same, smaller, the drums' bus measured behind it (dq) */
static void page_eq(int dq)
{
    static const float SPLIT[5] = {20.0f, 200.0f, 1000.0f, 5000.0f, 20000.0f};   /* the meter's four bands */
    int32_t x0 = dq ? 40 : 10, y0 = 16, w = dq ? 160 : 220, h = dq ? 70 : 84, i, py = -1;
    char t[12], u[12];
    if (dq)
        mod_ground("DRUM EQ", eq_freq_shown() ? "HOME: FREQUENCY" : "THE PULSE'S OWN");
    else
        mod_ground("EQ", eq_freq_shown() ? "HOME: FREQUENCY" : "FOR THE ROOM");
    cv_rect(x0, y0, w, h, K_BG);
    for (i = 0; i < 4; i++) {                    /* the output, by band: a column each, from the floor */
        float lv = dq ? en_deq_band[i] : en_eq_band[i], db = lv > 1e-5f ? 20.0f * fm_log2f(lv) * 0.30103f : -99.0f;
        int32_t xa = x0 + (int32_t)((float)w * fm_log2f(SPLIT[i] * 0.05f) * (1.0f / 9.9658f)),
                xb = x0 + (int32_t)((float)w * fm_log2f(SPLIT[i + 1] * 0.05f) * (1.0f / 9.9658f)),
                hh = (int32_t)(fm_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * (float)(h - 2));
        if (hh > 0)
            cv_rect(xa + 1, y0 + h - 1 - hh, xb - xa - 2, hh, mix(K_BG, knob_col((int)i), 4));
    }
    for (i = 0; i < 3; i++) {                    /* 100 Hz, 1 kHz, 10 kHz */
        int32_t gx = x0 + (int32_t)((float)w * (0.3333f * (float)i + 0.2330f));
        cv_rect(gx, y0, 1, h, K_LINE);
    }
    cv_rect(x0, y0 + h / 2, w, 1, K_LINE);       /* 0 dB */
    cv_rect(x0, y0 + h / 4, w, 1, mix(K_BG, K_LINE, 8));   /* +7.5, -7.5 */
    cv_rect(x0, y0 + 3 * h / 4, w, 1, mix(K_BG, K_LINE, 8));
    cv_rect(x0, y0, w, 1, K_LINE);
    cv_rect(x0, y0 + h - 1, w, 1, K_LINE);
    for (i = 0; i <= 60; i++) {                  /* the curve: 61 points of the four biquads' |H| */
        float f = 20.0f * fm_exp2f((float)i * (9.9658f / 60.0f)), db = dq ? en_deq_resp(f) : en_eq_resp(f);
        int32_t px = x0 + i * w / 60, yy = y0 + h / 2 - (int32_t)(fm_clampf(db, -15.0f, 15.0f) * (float)h / 30.0f);
        if (yy > y0 + h - 2)
            yy = y0 + h - 2;
        if (yy < y0 + 1)
            yy = y0 + 1;
        if (py >= 0)
            cv_line(px - w / 60, py, px, yy, K_TEXT);
        py = yy;
    }
    for (i = 0; i < 4; i++) {                    /* the bands' points, where they are now */
        float db, hz;
        int32_t px, yy;
        if (dq)
            en_deq_state((int)i, &db, &hz);
        else
            en_eq_state((int)i, &db, &hz);
        px = x0 + (int32_t)((float)w * fm_log2f(hz * 0.05f) * (1.0f / 9.9658f));
        yy = y0 + h / 2 - (int32_t)(fm_clampf(db, -15.0f, 15.0f) * (float)h / 30.0f);
        cv_disc(px, yy, 3, knob_col((int)i));
    }
    for (i = 0; i < 4; i++) {                    /* the readings: "LOW +3.0dB 80Hz", two a row, in the band's colour */
        int32_t x = 6 + (i & 1) * 118, y = (dq ? 92 : 104) + (i >> 1) * 15, e;
        cv_rect(x, y + 3, 3, 9, knob_col((int)i));
        caps(u, KNOB_LABEL[V_EQ][i], sizeof u);
        e = cv_text(x + 6, y, &FONT_XS, u, K_DIM);
        db_text(dq ? proj.par[P_DEQ0 + i] : proj.eq_gain[i], t);
        e = cv_text(e + 4, y, &FONT_XS, t, K_TEXT);
        e = cv_text(e, y, &FONT_XS, "dB", K_DIM);
        hz_text(EQ_HZ[dq ? proj.par[P_DEQF0 + i] : proj.eq_freq[i]], t);
        cv_text(e + 4, y, &FONT_XS, t, K_TEXT);
    }
}

static void draw_module(void)                   /* (v2.4: what it drew, for the scenarios: drawn_scene) */
{
    if (ui.view == V_EQ || ui.view == V_DEQ)
        page_eq(ui.view == V_DEQ), drawn_scene = SCN_EQ;
    else if (ui.view == V_MIXER)
        page_mixer(), drawn_scene = SCN_MIXER;
    else if (ui.view == V_MASTER)
        page_record(), drawn_scene = SCN_RECORD;   /* (v2.4: the record here, where Slow and Repeat are turned) */
    else if (ui.view == V_LIVE)
        page_live(), drawn_scene = SCN_CURVE;   /* (v2.4: the filters' curve, the keys, the DJ filter's bar) */
    else
        page_texture(), drawn_scene = SCN_TEXTURE;
}
