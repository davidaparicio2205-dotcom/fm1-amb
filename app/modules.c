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

/* the master: the response of the two filters, live (their Hz as they glide, the DJ filter in them), a log grid of
 * 20 Hz .. 20 kHz and -24 .. +12 dB; under it the readings and the drive */
static void page_master(void)
{
    float hp, lp, q;
    int32_t x0 = 10, y0 = 18, w = 220, h = 84, i, py = -1;
    char t[12];
    mod_ground("MASTER", "SLOW REP RES DRV");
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
        cv_rect(px, yy, w / 60 + 1, y0 + h - 1 - yy, mix(K_BG, knob_col(1), 4));
        if (py >= 0)
            cv_line(px - w / 60, py, px, yy, K_ACC);
        py = yy;
    }
    {   /* the readings: each in its knob's colour */
        static const uint8_t P[4] = {P_TSTOP, P_REPEAT, P_RES, P_DRIVE};
        static const char *const N[4] = {"SLOW", "REP", "RES", "DRV"};
        for (i = 0; i < 4; i++) {
            int32_t x = 6 + i * 58, e;
            cv_rect(x, 108, 3, 9, knob_col((int)i));
            e = cv_text(x + 6, 105, &FONT_XS, N[i], K_DIM);
            en_param_text(P[i], proj.par[P[i]], t);
            cv_text(e + 3, 105, &FONT_XS, t, K_TEXT);
        }
        /* the drive: a bar, and the soft clip's knee as a tick */
        cv_rect(6, 126, 228, 4, K_PANEL);
        if (proj.par[P_DRIVE] > 0)
            cv_rect(6, 126, 228 * proj.par[P_DRIVE] / 100, 4, knob_col(3));
        if (proj.par[P_DJF]) {                   /* LIVE's DJ filter moves these: shown */
            cv_text(6, 131, &FONT_XS, "DJ", K_DIM);
            en_param_text(P_DJF, proj.par[P_DJF], t);
            cv_text(24, 131, &FONT_XS, t, K_ACC);
        }
    }
}

/* LIVE (v2.1): the keyboard's map, the keys F3..E4 as they lie (white below, black above), each named, the one
 * playing lit; under it what plays (the repeat's slices, or the tape's speed), then Wash and the DJ filter */
static void page_live(void)
{
    static const char *const WN[7] = {"1/4", "1/8", "1/16", "1/32", "1/8T", "SLOW", "FAST"};
    static const int8_t WK[7] = {0, 2, 4, 6, 7, 9, 11};           /* the white keys' indexes (0 = F3) */
    static const char *const BN[5] = {"REV", "PIT", "DRM", "CRS", "GAT"};
    static const int8_t BK[5] = {1, 3, 5, 8, 10};
    static const int8_t BX[5] = {0, 1, 2, 4, 5};                  /* after which white key each black sits */
    const int act = en_live_act;
    int32_t i, x0 = 6, kw = 32, y0 = 14, wh = 62, bw = 20, bh = 34;
    char t[16];
    mod_ground("LIVE", "KEYS HELD, NOT SAVED");
    for (i = 0; i < 7; i++) {                    /* the white keys */
        int on = act >= 0 && LIVE_KEY[WK[i]] == act;
        uint16_t c = on ? K_ACC : i >= 5 ? knob_col(1) : knob_col(0);
        cv_rect(x0 + i * kw, y0, kw - 2, wh, on ? c : K_PANEL);
        cv_rect(x0 + i * kw, y0 + wh - 3, kw - 2, 3, c);
        text_c(x0 + i * kw + (kw - 2) / 2, y0 + wh - 17, &FONT_XS, WN[i], on ? K_BG : K_TEXT);
    }
    for (i = 0; i < 5; i++) {                    /* the black keys, over them */
        int on = act >= 0 && LIVE_KEY[BK[i]] == act;
        int32_t x = x0 + (BX[i] + 1) * kw - bw / 2 - 1;
        cv_rect(x - 1, y0, bw + 2, bh + 1, K_BG);
        cv_rect(x, y0, bw, bh, on ? K_ACC : mix(K_BG, knob_col(2), 6));
        text_c(x + bw / 2, y0 + 3, &FONT_XS, BN[i], on ? K_BG : K_TEXT);
    }
    /* what plays */
    cv_text(6, 82, &FONT_B, act >= 0 ? LIVE_NAME[act] : "LIVE SOUND", act >= 0 ? K_ACC : K_DIM);
    if (act == EN_LK_STOP || act == EN_LK_STOPF) {   /* the tape's speed */
        cv_rect(6, 104, 228, 5, K_PANEL);
        cv_rect(6, 104, (int32_t)(228.0f * fm_clampf(en_tape_speed, 0.0f, 1.0f)), 5, knob_col(1));
    } else {                                     /* the bar in the repeat's slices */
        int n = en_rep_n ? en_rep_n : 16, on = en_rep_n != 0;
        int32_t sw = 228 / n;
        for (i = 0; i < n; i++)
            cv_rect(6 + i * sw, 104, sw - 1, on && i == en_rep_slice ? 8 : 5,
                    on && i == en_rep_slice ? K_ACC : on ? knob_col(0) : K_PANEL);
    }
    {   /* Wash and the DJ filter, as bars */
        int32_t c = 146 + 44, v = proj.par[P_DJF] * 44 / 50;
        cv_text(6, 116, &FONT_XS, "WASH", K_DIM);
        cv_rect(40, 121, 72, 4, K_PANEL);
        cv_rect(40, 121, 72 * proj.par[P_WASH] / 100, 4, knob_col(2));
        cv_text(124, 116, &FONT_XS, "DJ", K_DIM);
        cv_rect(c - 44, 121, 88, 4, K_PANEL);
        cv_rect(c, 118, 1, 10, K_TEXT);
        if (v < 0)
            cv_rect(c + v, 121, -v, 4, knob_col(3));
        else if (v > 0)
            cv_rect(c + 1, 121, v, 4, knob_col(3));
        en_param_text(P_DJF, proj.par[P_DJF], t);
        (void)t;
    }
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

static void draw_module(void)
{
    if (ui.view == V_EQ || ui.view == V_DEQ)
        page_eq(ui.view == V_DEQ);
    else if (ui.view == V_MIXER)
        page_mixer();
    else if (ui.view == V_MASTER)
        page_master();
    else if (ui.view == V_LIVE)
        page_live();
    else
        page_texture();
}
