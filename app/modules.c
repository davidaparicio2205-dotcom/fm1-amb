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
    mod_ground("MASTER", "HP LP RES DRV");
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
        static const uint8_t P[4] = {P_HPF, P_LPF, P_RES, P_DRIVE};
        static const char *const N[4] = {"HP", "LP", "RES", "DRV"};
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

/* LIVE: four cells. The repeat: the bar cut in its slices, the one playing lit; the tape stop: a reel that slows;
 * the wash: the plate filling; the DJ filter: a bar from the middle, left the low-pass, right the high-pass */
static void page_live(void)
{
    int32_t i;
    char t[12];
    mod_ground("LIVE", "NOT SAVED");
    {   /* the repeat */
        int n = en_rep_n ? en_rep_n : 16, on = en_rep_n != 0;
        int32_t x0 = 8, y0 = 22, w = 224, sw = w / n;
        cv_rect(x0, y0 - 2, w, 1, K_LINE);
        for (i = 0; i < n; i++) {
            uint16_t c = on && i == en_rep_slice ? K_ACC : (on ? knob_col(0) : K_PANEL);
            cv_rect(x0 + i * sw, y0, sw - 1, on && i == en_rep_slice ? 22 : 14, c);
        }
        en_param_text(P_REPEAT, proj.par[P_REPEAT], t);
        cv_text(x0, y0 + 24, &FONT_XS, "REPEAT", K_DIM);
        cv_text(x0 + 46, y0 + 24, &FONT_XS, t, on ? K_ACC : K_TEXT);
    }
    {   /* the tape stop: a reel, turning at the tape's speed */
        int32_t cx = 40, cy = 96, k;
        float sp = en_tape_speed;
        md.spin += sp * 0.21f;
        if (md.spin > 1.0f)
            md.spin -= 1.0f;
        cv_disc(cx, cy, 6, K_PANEL);
        for (k = 0; k < 3; k++) {
            float a = (md.spin + (float)k / 3.0f) * FM_TWO_PI;
            cv_line(cx, cy, cx + (int32_t)(fm_cosf(a) * 18.0f), cy + (int32_t)(fm_sinf(a) * 18.0f), knob_col(1));
        }
        for (k = 0; k < 32; k++) {
            float a = (float)k * (FM_TWO_PI / 32.0f);
            cv_rect(cx + (int32_t)(fm_cosf(a) * 20.0f), cy + (int32_t)(fm_sinf(a) * 20.0f), 1, 1, K_LINE);
        }
        en_param_text(P_TSTOP, proj.par[P_TSTOP], t);
        cv_text(8, 122, &FONT_XS, "STOP", K_DIM);
        cv_text(36, 122, &FONT_XS, t, proj.par[P_TSTOP] ? K_ACC : K_TEXT);
    }
    {   /* the wash: a vessel filling */
        int32_t x0 = 92, y0 = 66, w = 56, h = 54, f = h * proj.par[P_WASH] / 100;
        cv_rect(x0, y0, 1, h, K_LINE);
        cv_rect(x0 + w, y0, 1, h, K_LINE);
        cv_rect(x0, y0 + h, w + 1, 1, K_LINE);
        for (i = 0; i < f; i += 3)
            cv_rect(x0 + 2, y0 + h - 1 - i, w - 3, 2, mix(K_BG, knob_col(2), 6 + 10 * i / (h ? h : 1)));
        en_param_text(P_WASH, proj.par[P_WASH], t);
        cv_text(x0, 122, &FONT_XS, "WASH", K_DIM);
        cv_text(x0 + 34, 122, &FONT_XS, t, proj.par[P_WASH] ? K_ACC : K_TEXT);
    }
    {   /* the DJ filter */
        int32_t x0 = 160, y0 = 86, w = 72, c = x0 + w / 2, v = proj.par[P_DJF] * (w / 2) / 50;
        cv_rect(x0, y0, w, 6, K_PANEL);
        cv_rect(c, y0 - 4, 1, 14, K_TEXT);
        if (v < 0)
            cv_rect(c + v, y0, -v, 6, knob_col(3));
        else if (v > 0)
            cv_rect(c + 1, y0, v, 6, knob_col(3));
        cv_text(x0, y0 - 16, &FONT_XS, "LP", K_DIM);
        cv_text(x0 + w - text_w(&FONT_XS, "HP"), y0 - 16, &FONT_XS, "HP", K_DIM);
        en_param_text(P_DJF, proj.par[P_DJF], t);
        cv_text(x0, 122, &FONT_XS, "DJ", K_DIM);
        cv_text(x0 + 18, 122, &FONT_XS, t, proj.par[P_DJF] ? K_ACC : K_TEXT);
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

static void draw_module(void)
{
    if (ui.view == V_MIXER)
        page_mixer();
    else if (ui.view == V_MASTER)
        page_master();
    else if (ui.view == V_LIVE)
        page_live();
    else
        page_texture();
}
