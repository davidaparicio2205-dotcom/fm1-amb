/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 David (davidaparicio2205-dotcom): storev4, storev5, storev6, fps, layer, eq; storev7 */
/* AMB-1 in fm1-base's host simulator (host/plat_host.c, which includes app.c and so this): AMB-1's checks for
 * "expect", its command, a reboot and the screen reader's dump.
 *
 * AMB-1's checks: playing frozen view piece pool dirty sixteenths ext pad_level bass_level chordroot chordN loopnotes
 * parN battery fps era (fm1-base's own: store_writes clocks_out midi_out peak_db_max peak_db_min). Its commands: storev3 N,
 * storev4 N (the project as AMB-1 0.9 before the layer pages wrote it, format 3, or AMB-1 1.x, format 4, its Pad at N); battery N (the
 * battery read as N, plat.h's plat_battery: -1..4; "battery off" the simulator's own, full). */

int app_expect(const char *what, int *got)
{
    int g;
    if (!strcmp(what, "playing"))
        g = en_playing;
    else if (!strcmp(what, "frozen"))
        g = en_frozen;
    else if (!strcmp(what, "view"))
        g = ui.view;
    else if (!strcmp(what, "piece"))
        g = proj.piece;
    else if (!strcmp(what, "pool"))               /* the scale, relative to the root (hex ok) */
        g = proj.pool;
    else if (!strcmp(what, "battery"))
        g = batt();
    else if (!strcmp(what, "fps"))                /* the main band's frames a second (the eras' scenes) */
        g = (int)vis.fps;
    else if (!strcmp(what, "liveact"))            /* the LIVE key playing (amb.h EN_LK_*), -1 none */
        g = en_live_act;
    else if (!strcmp(what, "liveslow"))           /* v2.3: Slow's key held: 0 none, 1 Slow, 2 fast */
        g = en_slow;
    else if (!strcmp(what, "liveheld"))           /* LIVE's keys held, as the UI keeps them */
        g = lv.n;
    else if (!strcmp(what, "held"))               /* v2.4.1: the output held at silence (a save under way) */
        g = en_held;
    else if (!strcmp(what, "scene"))              /* v2.4: what the main band drew last (modules.c SCN_*: 1 a page's own,
                                                   * 3 the record (the Master's and Live's), 4 an EQ, 5 the Mixer, 6 a texture) */
        g = drawn_scene;
    else if (!strcmp(what, "djbar"))              /* v2.4: the DJ filter's bar was in it (Live's alone) */
        g = drawn_dj;
    else if (!strcmp(what, "recmotor"))           /* v2.4.3: the record's own speed, 0 stopped at rest .. 100 */
        g = (int)(lvd.motor * 100.0f + 0.5f);
    else if (!strcmp(what, "cuts"))               /* v2.4: the era's cuts begun since the start (the engine's) */
        g = (int)en_cut_total;
    else if (!strcmp(what, "cutwhy"))             /* v2.4: why none now (amb.h en_cut_why: 1 off, 2 Slow, 4, 8) */
        g = en_cut_why;
    else if (!strncmp(what, "enpar", 5))          /* v2.4: enparN, parameter N as the engine holds it */
        g = en_get(atoi(what + 5));
    else if (!strcmp(what, "era"))
        g = vis.era;
    else if (!strcmp(what, "dirty"))
        g = ui.dirty;
    else if (!strcmp(what, "sixteenths"))
        g = (int)en_bars;
    else if (!strcmp(what, "ext"))
        g = en_ext;
    else if (!strcmp(what, "pad_level"))
        g = (int)(en_pad_level * 100.0f);
    else if (!strcmp(what, "bass_level"))
        g = (int)(en_bass_level * 100.0f);
    else if (!strcmp(what, "chordroot"))
        g = en_chord_root;
    else if (!strncmp(what, "chord", 5))          /* chordN: pad voice N's note */
        g = en_chord[atoi(what + 5) & 3];
    else if (!strcmp(what, "loopnotes")) {        /* the notes in all the loops */
        int l, i;
        g = 0;
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                g += en_loop_note[l][i] >= 0;
    } else if (!strncmp(what, "par", 3))          /* parN: parameter N (amb.h P_*) */
        g = proj.par[atoi(what + 3)];
    else if (!strncmp(what, "eqhz", 4))           /* eqhzN: the EQ's band N, its frequency (Hz) as kept */
        g = EQ_HZ[proj.eq_freq[atoi(what + 4) & 3]];
    else if (!strncmp(what, "eqdb", 4)) {         /* eqdbN: the engine's band N now, its gain in half dB */
        float db, hz;
        en_eq_state(atoi(what + 4) & 3, &db, &hz);
        g = (int)(db * 2.0f + (db < 0.0f ? -0.5f : 0.5f));
    } else if (!strncmp(what, "eq", 2))           /* eqN: the EQ's band N, its gain (half dB) as kept */
        g = proj.eq_gain[atoi(what + 2) & 3];
    else if (!strncmp(what, "vis", 3))            /* visN: the Visuals' knob N */
        g = proj.vis[atoi(what + 3) & 3];
    else
        return 0;
    *got = g;
    return 1;
}

int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "battery")) {               /* battery N: plat_battery as N (-1..4), "battery off" its own */
        batt_host = (int8_t)(strcmp(a, "off") ? atoi(a) : -2);
        return 1;
    }
    if (!strcmp(cmd, "storev3") || !strcmp(cmd, "storev4")) {   /* a project as an older format left it */
        static union {
            project_v3_t v3;
            project_v4_t v4;
        } o;
        int k, v4 = cmd[6] == '4', np = v4 ? V4_NPARAMS : V3_NPARAMS;
        int16_t *par = v4 ? o.v4.par : o.v3.par;
        memset(&o, 0, sizeof o);
        o.v3.magic = PROJ_MAGIC;
        o.v3.format = v4 ? 4u : 3u;
        for (k = 0; k < np; k++)
            par[k] = proj.par[k];
        par[P_PAD] = (int16_t)atoi(a);
        if (v4) {
            o.v4.pool = proj.pool, o.v4.leds = proj.leds, o.v4.piece = proj.piece;
        } else {
            o.v3.pool = proj.pool, o.v3.leds = proj.leds, o.v3.piece = proj.piece;
        }
        plat_store_save(OBJ_PROJ, &o, v4 ? sizeof o.v4 : sizeof o.v3);
        return 1;
    }
    if (!strcmp(cmd, "storev5")) {               /* storev5 N: the project as the eras before v2 left it (format 5), its
                                                  * Pad at N and some of v2's settings turned (they are not in it) */
        static project_v5_t o;
        int k, i;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 5u;
        for (k = 0; k < V5_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool, o.leds = proj.leds, o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V5_NPARAMS; k++)
                o.slot[i].par[k] = i == proj.piece ? o.par[k] : proj.slot[i].par[k];
            o.slot[i].pool = i == proj.piece ? proj.pool : proj.slot[i].pool;
        }
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev6") || !strcmp(cmd, "storev7")) {   /* the project as v2 and v2.1 (format 6: its last 16
                                                  * bytes spare and zero) or v2.2 (format 7) left it: 58 settings */
        static project_v7_t o;
        int i, p;
        memset(&o, 0, sizeof o);
        o.magic = proj.magic;
        o.format = cmd[6] == '6' ? 6u : 7u;
        keep();
        for (p = 0; p < V7_NPARAMS; p++)
            o.par[p] = proj.par[p];
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (p = 0; p < V7_NPARAMS; p++)
                o.slot[i].par[p] = proj.slot[i].par[p];
            o.slot[i].pool = proj.slot[i].pool;
        }
        if (o.format == 7u)
            for (i = 0; i < 4; i++)
                o.eq_gain[i] = proj.eq_gain[i], o.eq_freq[i] = proj.eq_freq[i], o.vis[i] = proj.vis[i];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    return 0;
}

void app_host_reboot(void) { memset(&proj, 0, sizeof proj); }

void app_speak_dump(void) { speak_dump(); }
