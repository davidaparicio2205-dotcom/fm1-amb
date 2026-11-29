/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 David (davidaparicio2205-dotcom) */
/* v2.2, the Visuals page (GLO's second layer): the whole screen, 240 x 240, nothing but a figure. Recursive geometry,
 * generative and never the same twice, in the era's palette and moved by the music. Part of the unity build, after
 * modules.c (ui.c includes it).
 *
 * The figures (the families), one at a time, drawn as lines (cheap, and the style itself):
 *   TUNNEL    nested polygons (3, 4 or 6 sides) falling toward the centre: an endless zoom, each ring turned a little
 *   SIERP     Sierpinski's triangle, the camera falling into a corner (it is itself at twice the size: seamless)
 *   CARPET    Sierpinski's carpet, the camera falling into a corner (itself at three times)
 *   KOCH      Koch's snowflake, turning, drawn and undrawn
 *   TREE      Pythagoras' tree, its angle swaying
 *   KALEIDO   a few lines and polygons in one wedge, mirrored round 6, 8 or 12 axes
 *   SPIRO     a hypotrochoid drawn and undrawn as by a spirograph, or the flower of life
 *   DIALS     flat toy instruments: solid discs, thick rings with hands turned by the layers, a dot bounced by the kick
 * And over all of them a flat, playful drawing (a pocket synth's screen, in spirit only: nothing copied): bold
 * strokes two pixels wide, round dots on the corners, solid shapes, plenty of empty ground.
 * Each era its character on them:
 *   After Dark    white hairlines on black, slow, film grain
 *   Long Glow     neon lines with a glow, breathing, a haze of rings
 *   Clean Signal  dark ink on white, every figure also mirrored (perfect symmetry), clean hard changes
 *   Cut & Paste   ink on paper, the screen cut into blocks shifted and swapped on the pulse's grid
 * How the music moves it (the engine's state for the screen: no cost to the audio):
 *   a chord change      a new seed (the figure mutates); every few chords, another family
 *   the kick            a small push of zoom and a step of turn
 *   the layers' levels  the pad the lines' brightness, the bass their weight, the bells sparks on the vertices
 *   the cuts, Live      glitches (rows shifted, blocks swapped) with them; strongest in Cut & Paste
 * The four knobs (kept in the project, global): Speed, Complexity (recursion, axes), Zoom (how far and how fast the
 * camera drifts), Reactivity (how much the music moves it).
 *
 * v2.3: now and then, pseudo-3D wireframes among them (a third of the changes): nested cubes, a torus, an icosahedron
 * and its dual, a terrain flown over, a tunnel in perspective; turning in three axes, in thin lines, the era's colours.
 * The whole music moves it, each source its own way (Reactivity scales all):
 *   the kick            a push of zoom, a step of turn (and of the 3D's tumble)
 *   the snare           a flash: the lines brighter for a moment
 *   the hats            a shimmer: the camera trembles a pixel
 *   a bell's (or the piano's) note   sparks, a burst for each new note
 *   the bass            the lines' weight (the figure again a pixel over) and one more level of recursion; its chord
 *                       changes mutate the figure, as every chord
 *   the pad's swells    the figure breathes (its scale), in every era
 *   the cuts, Live      glitches; Slow slows the whole page with the tape, and Pitch down with it
 *   the DJ filter       its low-pass dims the lines, its high-pass thins them (no weight)
 * ALGORITHM on this page changes the scene (the family), and the mode is left alone. PLAY to rest: the figure fades
 * with the sound to near black, and only small sparks in the era's colours come now and then; PLAY again, it grows
 * back in.
 *
 * The screen is drawn in two strips (the canvas holds 240 x 144: rows 0..143, then 144..239), the same figure
 * generated twice, each line clipped to the strip first. No buffer of its own: a few dozen bytes of state. The audio
 * comes first as everywhere: this is the main loop's time, at 30 frames a second at most. */

enum { G_TUNNEL, G_SIERP, G_CARPET, G_KOCH, G_TREE, G_KALEIDO, G_SPIRO, G_DIALS, G_N2D,
       G_CUBES = G_N2D, G_TORUS, G_ICOSA, G_TERRAIN, G_PTUNNEL, G_NFAM };   /* (v2.3: the 3D ones) */
static const char *const G_NAME[G_NFAM] = {"TUNNEL", "SIERPINSKI", "CARPET", "SNOWFLAKE", "TREE", "KALEIDOSCOPE",
                                           "SPIROGRAPH", "DIALS", "CUBES", "TORUS", "ICOSAHEDRON", "TERRAIN",
                                           "DEEP TUNNEL"};
static struct {
    uint32_t seed, chord, last_ms, born_ms, spark_ms, lod_ms;
    float t, zoom, rot, kick, glitch, kick_prev, cost;
    float flash, snare_prev, hat_prev, shake, bell_prev[EN_NLOOP], burst, breath, fade, a3[3];   /* (v2.3) */
    uint8_t fam, chords, cut_n, era;
    int8_t lod;                                  /* the detail given up to keep the frame rate (0 .. -6) */
} gv = {.fade = 1.0f};
static int32_t gs_y0, gs_y1;                     /* the strip being drawn: global rows y0 .. y1 - 1 */
static float gx_c, gx_s, gx_k;                   /* the camera: cos, sin (with the scale), and the kick's zoom */
static uint8_t g_glow;                           /* Long Glow: the main colour's lines with a halo */
static uint8_t g_halo;                           /* this line has it (g_stroke sets it) */

static uint32_t grand(uint32_t *r)               /* the figure's own generator: the same lines in both strips */
{
    *r = *r * 1664525u + 1013904223u;
    return *r >> 8;
}
static float gfrand(uint32_t *r) { return (float)(grand(r) & 0xFFFFu) * (1.0f / 65536.0f); }

/* a line in screen coordinates, clipped to the strip (Liang-Barsky), then drawn (Bresenham) straight into the canvas */
static void g_line(float ax, float ay, float bx, float by, uint16_t c)
{
    float t0 = 0.0f, t1 = 1.0f, dx = bx - ax, dy = by - ay;
    const float p[4] = {-dx, dx, -dy, dy},
                q[4] = {ax, 239.0f - ax, ay - (float)gs_y0, (float)(gs_y1 - 1) - ay};
    int32_t x0, y0, x1, y1, ex, ey, sx, sy, err, n;
    uint16_t sc = swap16(c);
    int i;
    for (i = 0; i < 4; i++) {
        if (p[i] == 0.0f) {
            if (q[i] < 0.0f)
                return;
        } else {
            float r = q[i] / p[i];
            if (p[i] < 0.0f) {
                if (r > t1)
                    return;
                if (r > t0)
                    t0 = r;
            } else {
                if (r < t0)
                    return;
                if (r < t1)
                    t1 = r;
            }
        }
    }
    x0 = (int32_t)(ax + t0 * dx + 0.5f), y0 = (int32_t)(ay + t0 * dy + 0.5f);
    x1 = (int32_t)(ax + t1 * dx + 0.5f), y1 = (int32_t)(ay + t1 * dy + 0.5f);
    ex = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    ey = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    err = ex + ey;
    for (n = 0; n < 512; n++) {
        if ((uint32_t)x0 < 240u && y0 >= gs_y0 && y0 < gs_y1) {
            cv_px[(uint32_t)(y0 - gs_y0) * 240u + (uint32_t)x0] = sc;
            if (g_halo)                          /* the halo: light added above, below, in turn (half the cost) */
                px_add(x0, y0 + ((n & 1) ? 1 : -1), (int)(c >> 11) << 3, (int)((c >> 5) & 63u) << 2,
                       (int)(c & 31u) << 3);
        }
        if (x0 == x1 && y0 == y1)
            break;
        {
            int32_t e2 = 2 * err;
            if (e2 >= ey) {
                err += ey;
                x0 += sx;
            }
            if (e2 <= ex) {
                err += ex;
                y0 += sy;
            }
        }
    }
}

/* the camera: figure coordinates (px from the centre) to the screen, turned and scaled */
static float gx_ox, gx_oy;                       /* (v2.3) the hats' shimmer: the camera a pixel off */
static void g_to(float x, float y, float *X, float *Y)
{
    *X = 120.0f + gx_ox + (x * gx_c - y * gx_s) * gx_k;
    *Y = 120.0f + gx_oy + (x * gx_s + y * gx_c) * gx_k;
}
static uint8_t g_mirror;                         /* Clean Signal: every line mirrored too (left to right) */
static uint8_t g_bold;                           /* the flat style: the main colour's strokes two pixels wide */
static uint16_t gcol[3];                         /* the lines' colours: the main, a second, the faint */
static void g_stroke(float x0, float y0, float x1, float y1, uint16_t c)
{
    g_halo = (uint8_t)(g_glow && c == gcol[0]);
    g_line(x0, y0, x1, y1, c);
    g_halo = 0;
    if (g_bold && c == gcol[0]) {                /* the second pixel across the line's run */
        if (fm_fabsf(x1 - x0) > fm_fabsf(y1 - y0))
            g_line(x0, y0 + 1.0f, x1, y1 + 1.0f, c);
        else
            g_line(x0 + 1.0f, y0, x1 + 1.0f, y1, c);
    }
}
static void g_seg(float ax, float ay, float bx, float by, uint16_t c)
{
    float X0, Y0, X1, Y1;
    g_to(ax, ay, &X0, &Y0);
    g_to(bx, by, &X1, &Y1);
    g_stroke(X0, Y0, X1, Y1, c);
    if (g_mirror)
        g_stroke(240.0f - X0, Y0, 240.0f - X1, Y1, c);
}
/* a solid disc on the screen (spans of cv_rect: the strip's clipping is its own) */
static void g_disc(float cx, float cy, float r, uint16_t c)
{
    int32_t y, ir = (int32_t)(r + 0.5f), icy = (int32_t)cy;
    if (ir < 1 || cy + r < (float)gs_y0 || cy - r >= (float)gs_y1)
        return;
    for (y = -ir; y <= ir; y++) {
        int32_t w = (int32_t)fm_sqrtf(fm_maxf(r * r - (float)(y * y), 0.0f));
        if (icy + y >= gs_y0 && icy + y < gs_y1)
            cv_rect((int32_t)cx - w, icy + y, 2 * w + 1, 1, c);
    }
}
static void g_dot(float x, float y, uint16_t c)  /* a corner's round dot, in figure coordinates */
{
    float X, Y;
    g_to(x, y, &X, &Y);
    g_disc(X, Y, 2.5f, c);
    if (g_mirror)
        g_disc(240.0f - X, Y, 2.5f, c);
}
static void g_poly(float cx, float cy, float r, int n, float a, uint16_t c)   /* a regular n-gon */
{
    float px = cx + r * fm_cosf(a), py = cy + r * fm_sinf(a);
    int i;
    for (i = 1; i <= n; i++) {
        float b = a + (float)i * (FM_TWO_PI / (float)n), qx = cx + r * fm_cosf(b), qy = cy + r * fm_sinf(b);
        g_seg(px, py, qx, qy, c);
        if (g_bold && n <= 8 && c == gcol[0])    /* the flat style's corner dots (not on a circle's many) */
            g_dot(qx, qy, gcol[1]);
        px = qx, py = qy;
    }
}

/* is the figure's box (centre, half size, figure coordinates) on the strip at all: whole branches skipped */
static int g_seen(float cx, float cy, float h)
{
    float X, Y, r = h * 1.415f * gx_k;
    g_to(cx, cy, &X, &Y);
    return X + r >= 0.0f && X - r <= 239.0f && Y + r >= (float)gs_y0 && Y - r < (float)gs_y1;
}

/* ------------------------------------------------------------ families --- */

static void fam_tunnel(int depth, float lvl)
{
    uint32_t r = gv.seed;
    const int n = (int)"\3\4\6\4"[grand(&r) & 3u], rings = 6 + depth * 2, spokes = (int)(grand(&r) & 1u);
    const float twist = (gfrand(&r) - 0.5f) * 0.5f;
    int i;
    float pr = 0.0f, pa = 0.0f;
    for (i = 0; i < rings; i++) {
        float u = ((float)i + gv.zoom) / (float)rings, rad = 2.0f * fm_exp2f(u * 6.5f), a = gv.t * 0.05f + twist * (float)i;
        uint16_t c = u < 0.25f ? gcol[2] : u < 0.6f + 0.3f * lvl ? gcol[1] : gcol[0];
        g_poly(0.0f, 0.0f, rad, n, a, c);
        if (spokes && i) {                       /* a web: each corner to the ring before */
            int k;
            for (k = 0; k < n; k++) {
                float b = (float)k * (FM_TWO_PI / (float)n);
                g_seg(pr * fm_cosf(pa + b), pr * fm_sinf(pa + b), rad * fm_cosf(a + b), rad * fm_sinf(a + b), gcol[2]);
            }
        }
        pr = rad, pa = a;
    }
}

static void sierp(float ax, float ay, float bx, float by, float cx, float cy, int d)
{
    float mx = (ax + bx + cx) * (1.0f / 3.0f), my = (ay + by + cy) * (1.0f / 3.0f),
          h = fm_maxf(fm_maxf(fm_fabsf(ax - mx), fm_fabsf(bx - mx)), fm_maxf(fm_fabsf(cx - mx),
                      fm_maxf(fm_fabsf(ay - my), fm_fabsf(cy - my))));
    if (!g_seen(mx, my, h))
        return;
    if (d == 0) {
        g_seg(ax, ay, bx, by, gcol[0]);
        g_seg(bx, by, cx, cy, gcol[0]);
        g_seg(cx, cy, ax, ay, gcol[1]);
        return;
    }
    {
        float abx = 0.5f * (ax + bx), aby = 0.5f * (ay + by), bcx = 0.5f * (bx + cx), bcy = 0.5f * (by + cy),
              cax = 0.5f * (cx + ax), cay = 0.5f * (cy + ay);
        sierp(ax, ay, abx, aby, cax, cay, d - 1);
        sierp(abx, aby, bx, by, bcx, bcy, d - 1);
        sierp(cax, cay, bcx, bcy, cx, cy, d - 1);
    }
}
static void fam_sierp(int depth)
{
    /* the triangle (side 220) with its top corner held, scaled 1 -> 2 as the zoom runs: at 2 it is itself again */
    const float z = fm_exp2f(gv.zoom), tx = 0.0f, ty = -110.0f;
    float ax = tx, ay = ty, bx = tx - 127.0f * z, by = ty + 220.0f * z, cx = tx + 127.0f * z, cy = by;
    sierp(ax, ay, bx, by, cx, cy, 3 + depth / 4 + (gv.zoom > 0.5f));   /* (at most 6: 729 triangles, most culled) */
}

static void carpet(float cx, float cy, float s, int d)   /* the square at cx, cy of side s: its hole, and 8 more */
{
    float h = s * (1.0f / 6.0f);
    int i, j;
    if (!g_seen(cx, cy, s * 0.5f) || s * gx_k < 9.0f)   /* (holes under 3 px: noise, not a figure) */
        return;
    g_seg(cx - h, cy - h, cx + h, cy - h, gcol[0]);
    g_seg(cx + h, cy - h, cx + h, cy + h, gcol[0]);
    g_seg(cx + h, cy + h, cx - h, cy + h, gcol[1]);
    g_seg(cx - h, cy + h, cx - h, cy - h, gcol[1]);
    if (d == 0)
        return;
    for (i = -1; i <= 1; i++)
        for (j = -1; j <= 1; j++)
            if (i || j)
                carpet(cx + (float)i * s * (1.0f / 3.0f), cy + (float)j * s * (1.0f / 3.0f), s * (1.0f / 3.0f), d - 1);
}
static void fam_carpet(int depth)
{
    /* the carpet (side 230) with its top left corner held, scaled 1 -> 3: at 3 its corner ninth is the whole */
    const float z = fm_exp2f(gv.zoom * 1.585f), s = 230.0f * z, ox = -115.0f, oy = -115.0f;
    float h = s * 0.5f;
    g_seg(ox, oy, ox + s, oy, gcol[1]);
    g_seg(ox, oy, ox, oy + s, gcol[1]);
    carpet(ox + h, oy + h, s, 2 + depth / 3);
}

static void koch(float ax, float ay, float bx, float by, int d, uint16_t c)
{
    float dx = (bx - ax) * (1.0f / 3.0f), dy = (by - ay) * (1.0f / 3.0f);
    if (d == 0 || (fm_fabsf(dx) + fm_fabsf(dy)) * gx_k < 1.5f) {
        g_seg(ax, ay, bx, by, c);
        return;
    }
    {
        float px = ax + dx, py = ay + dy, qx = ax + 2.0f * dx, qy = ay + 2.0f * dy,
              tx = px + 0.5f * dx - 0.8660254f * dy, ty = py + 0.5f * dy + 0.8660254f * dx;
        koch(ax, ay, px, py, d - 1, c);
        koch(px, py, tx, ty, d - 1, c);
        koch(tx, ty, qx, qy, d - 1, c);
        koch(qx, qy, bx, by, d - 1, c);
    }
}
static void fam_koch(int depth)
{
    const int d = 2 + depth / 2;
    int k, ring;
    for (ring = 0; ring < 2; ring++) {           /* the snowflake, and a smaller one turned inside it */
        float r = ring ? 46.0f : 100.0f, a0 = ring ? FM_PI / 6.0f : 0.0f;
        for (k = 0; k < 3; k++) {
            float a = a0 - FM_PI * 0.5f + (float)k * (FM_TWO_PI / 3.0f), b = a + FM_TWO_PI / 3.0f;
            koch(r * fm_cosf(b), r * fm_sinf(b), r * fm_cosf(a), r * fm_sinf(a), d - ring, ring ? gcol[1] : gcol[0]);
        }
    }
}

static void tree(float x, float y, float ux, float uy, float ang, int d)   /* the square on (x,y) with side vector u */
{
    float vx = uy, vy = -ux;                     /* the side up (the screen's y runs down) */
    float ca = fm_cosf(ang), sa = fm_sinf(ang);
    if (!g_seen(x + 0.5f * (ux + vx), y + 0.5f * (uy + vy), fm_fabsf(ux) + fm_fabsf(uy)))
        return;
    g_seg(x, y, x + ux, y + uy, gcol[d > 3 ? 0 : 1]);
    g_seg(x + ux, y + uy, x + ux + vx, y + uy + vy, gcol[d > 3 ? 0 : 1]);
    g_seg(x + ux + vx, y + uy + vy, x + vx, y + vy, gcol[d > 3 ? 0 : 1]);
    g_seg(x + vx, y + vy, x, y, gcol[d > 3 ? 0 : 1]);
    if (d == 0)
        return;
    {   /* the left child on the top side's left end, turned by ang and scaled by cos ang; the right on the rest of
         * the top side (its base u - w) */
        float lx = x + vx, ly = y + vy, wx = (ux * ca - uy * sa) * ca, wy = (ux * sa + uy * ca) * ca;
        tree(lx, ly, wx, wy, ang, d - 1);
        tree(lx + wx, ly + wy, ux - wx, uy - wy, ang, d - 1);
    }
}
static void fam_tree(int depth, float bass)
{
    const float ang = 0.62f + 0.22f * fm_sinf(gv.t * 0.03f) + 0.08f * bass, side = 38.0f;
    tree(-side * 0.5f, 104.0f, side, 0.0f, -ang, 5 + depth / 2);
}

static void fam_kaleido(int depth)
{
    uint32_t r = gv.seed;
    const int axes = depth < 3 ? 6 : depth < 6 ? 8 : 12, m = 4 + depth / 2;
    const float wedge = FM_PI / (float)axes;
    int i, k;
    for (i = 0; i < m; i++) {                    /* each primitive: a segment from (r1, a1) to (r2, a2) in half a wedge */
        float r1 = 12.0f + 100.0f * gfrand(&r), r2 = 12.0f + 100.0f * gfrand(&r), a1 = wedge * gfrand(&r),
              a2 = wedge * gfrand(&r), sw = 1.0f + 0.25f * fm_sinf(gv.t * (0.02f + 0.02f * gfrand(&r)) + (float)i);
        uint16_t c = gcol[i % 3 == 2 ? 2 : i & 1];
        r1 *= sw, r2 *= 2.0f - sw;
        for (k = 0; k < axes; k++) {
            float b = (float)k * 2.0f * wedge;
            g_seg(r1 * fm_cosf(b + a1), r1 * fm_sinf(b + a1), r2 * fm_cosf(b + a2), r2 * fm_sinf(b + a2), c);
            g_seg(r1 * fm_cosf(b - a1), r1 * fm_sinf(b - a1), r2 * fm_cosf(b - a2), r2 * fm_sinf(b - a2), c);
        }
    }
    g_poly(0.0f, 0.0f, 10.0f + 4.0f * gx_k, axes, 0.0f, gcol[0]);
}

static void fam_spiro(int depth)
{
    uint32_t r = gv.seed;
    if (grand(&r) & 3u) {                        /* a hypotrochoid: R 1, r p/q, the pen at d; drawn, then undrawn */
        static const uint8_t PQ[6][2] = {{3, 7}, {2, 5}, {3, 8}, {4, 9}, {5, 12}, {3, 10}};
        const uint8_t *pq = PQ[grand(&r) % 6u];
        const float rr = (float)pq[0] / (float)pq[1], dd = 0.4f + 0.5f * gfrand(&r), sc = 100.0f / (1.0f - rr + dd);
        const int n = 120 + depth * 30;
        float ph = fm_fabsf(fm_sinf(gv.t * 0.01f)), px = 0.0f, py = 0.0f;
        int i, upto = (int)(ph * (float)n) + 2;
        for (i = 0; i <= upto && i <= n; i++) {
            float th = (float)i * (FM_TWO_PI * (float)pq[0] / (float)n), x, y;
            x = ((1.0f - rr) * fm_cosf(th) + dd * fm_cosf((1.0f - rr) / rr * th)) * sc;
            y = ((1.0f - rr) * fm_sinf(th) - dd * fm_sinf((1.0f - rr) / rr * th)) * sc;
            if (i)
                g_seg(px, py, x, y, i > upto - 12 ? gcol[0] : gcol[1]);
            px = x, py = y;
        }
    } else {                                     /* the flower of life: seven circles, then the next ring */
        const float R = 34.0f;
        int k, ring = depth > 4 ? 2 : 1;
        g_poly(0.0f, 0.0f, R, 24, 0.0f, gcol[0]);
        for (k = 0; k < 6; k++) {
            float a = (float)k * (FM_TWO_PI / 6.0f);
            g_poly(R * fm_cosf(a), R * fm_sinf(a), R, 24, 0.0f, gcol[0]);
            if (ring > 1)
                g_poly(2.0f * R * fm_cosf(a), 2.0f * R * fm_sinf(a), R, 24, 0.0f, gcol[1]);
        }
        g_poly(0.0f, 0.0f, 3.0f * R, 36, 0.0f, gcol[1]);
    }
}

/* flat toy instruments: three to five dials (a solid disc, a thick ring, a hand turned by one layer's level and the
 * music's time, a dot at its tip), one big; a ball bounced across by the kick; a row of level bars at the foot */
static void fam_dials(int depth, float kick)
{
    uint32_t r = gv.seed;
    const int n = 3 + depth / 4;
    int i;
    for (i = 0; i < n; i++) {
        float R = i ? 18.0f + 16.0f * gfrand(&r) : 44.0f, a0 = gfrand(&r) * FM_TWO_PI,
              cx = i ? -80.0f + 160.0f * gfrand(&r) : -20.0f + 40.0f * gfrand(&r),
              cy = i ? -80.0f + 120.0f * gfrand(&r) : -30.0f + 30.0f * gfrand(&r),
              lv = fm_clampf(en_meter[i & 3], 0.0f, 1.0f), a = a0 + gv.t * (0.01f + 0.02f * (float)(i & 1)) + 3.0f * lv,
              X, Y;
        uint16_t fill = i == 0 ? gcol[2] : (i & 1) ? K_BG : gcol[2];
        g_to(cx, cy, &X, &Y);
        g_disc(X, Y, R * gx_k, fill);
        g_poly(cx, cy, R, 28, 0.0f, gcol[0]);
        g_poly(cx, cy, R - 3.0f, 28, 0.0f, gcol[0]);
        g_seg(cx, cy, cx + (R - 6.0f) * fm_cosf(a), cy + (R - 6.0f) * fm_sinf(a), gcol[0]);
        g_dot(cx + (R - 6.0f) * fm_cosf(a), cy + (R - 6.0f) * fm_sinf(a), gcol[1]);
        g_dot(cx, cy, gcol[0]);
        {   /* the scale: ticks round the ring */
            int k;
            for (k = 0; k < 8; k++) {
                float b = (float)k * (FM_TWO_PI / 8.0f);
                g_seg(cx + (R + 3.0f) * fm_cosf(b), cy + (R + 3.0f) * fm_sinf(b), cx + (R + 7.0f) * fm_cosf(b),
                      cy + (R + 7.0f) * fm_sinf(b), gcol[1]);
            }
        }
    }
    {   /* the ball: across and back on the bar, up with the kick */
        float ph = (float)(en_bars & 15u) * (1.0f / 16.0f), x = -100.0f + 200.0f * (ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph),
              X, Y;
        g_to(x, 70.0f - 30.0f * kick, &X, &Y);
        g_disc(X, Y, 6.0f * gx_k, gcol[1]);
    }
    for (i = 0; i < 4; i++) {                    /* the four layers' bars, flat, at the foot */
        float lv = fm_clampf(en_meter[i], 0.0f, 1.0f), x = -60.0f + (float)i * 36.0f, X, Y, X1, Y1;
        g_to(x, 100.0f, &X, &Y);
        g_to(x + 24.0f, 100.0f - 4.0f - 20.0f * lv, &X1, &Y1);
        if (Y1 < Y && Y >= (float)gs_y0 && Y1 < (float)gs_y1)
            cv_rect((int32_t)X, (int32_t)Y1, (int32_t)(X1 - X), (int32_t)(Y - Y1), i & 1 ? gcol[1] : gcol[0]);
    }
}

/* --------------------------------------------------------- the 3D ones --- */
/* a point turned about x, y and z (gv.a3, turns) and seen in perspective (a camera 340 back, the figure's size
 * about 100); then the 2D camera (its turn, scale, kick) on top. Behind the eye: not drawn */
static float g3_m[9];
static void g3_frame(void)
{
    const float cx = fm_cosf(FM_TWO_PI * gv.a3[0]), sx = fm_sinf(FM_TWO_PI * gv.a3[0]), cy = fm_cosf(FM_TWO_PI * gv.a3[1]),
                sy = fm_sinf(FM_TWO_PI * gv.a3[1]), cz = fm_cosf(FM_TWO_PI * gv.a3[2]), sz = fm_sinf(FM_TWO_PI * gv.a3[2]);
    g3_m[0] = cy * cz, g3_m[1] = -cy * sz, g3_m[2] = sy;
    g3_m[3] = sx * sy * cz + cx * sz, g3_m[4] = -sx * sy * sz + cx * cz, g3_m[5] = -sx * cy;
    g3_m[6] = -cx * sy * cz + sx * sz, g3_m[7] = cx * sy * sz + sx * cz, g3_m[8] = cx * cy;
}
static int g3_pt(float x, float y, float z, int turn, float *X, float *Y)
{
    float u = x, v = y, w = z, d;
    if (turn) {
        u = g3_m[0] * x + g3_m[1] * y + g3_m[2] * z;
        v = g3_m[3] * x + g3_m[4] * y + g3_m[5] * z;
        w = g3_m[6] * x + g3_m[7] * y + g3_m[8] * z;
    }
    d = w + 340.0f;
    if (d < 20.0f)
        return 0;
    g_to(u * (340.0f / d), v * (340.0f / d), X, Y);
    return 1;
}
static void g3_seg(const float *a, const float *b, int turn, uint16_t c)
{
    float X0, Y0, X1, Y1;
    if (!g3_pt(a[0], a[1], a[2], turn, &X0, &Y0) || !g3_pt(b[0], b[1], b[2], turn, &X1, &Y1))
        return;
    g_stroke(X0, Y0, X1, Y1, c);
    if (g_mirror)
        g_stroke(240.0f - X0, Y0, 240.0f - X1, Y1, c);
}

static void fam_cubes(int depth)                 /* nested cubes, each turned a little more */
{
    static const int8_t V[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                   {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}};
    static const uint8_t E[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4},
                                     {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    const int n = 2 + depth / 3;
    int i, k;
    float a0 = gv.a3[0], a1 = gv.a3[1];
    for (i = 0; i < n; i++) {
        float s = 64.0f * fm_exp2f(-0.65f * (float)i), p[8][3];
        gv.a3[0] = a0 + 0.07f * (float)i, gv.a3[1] = a1 - 0.05f * (float)i;
        g3_frame();
        for (k = 0; k < 8; k++)
            p[k][0] = s * (float)V[k][0], p[k][1] = s * (float)V[k][1], p[k][2] = s * (float)V[k][2];
        for (k = 0; k < 12; k++)
            g3_seg(p[E[k][0]], p[E[k][1]], 1, i == 0 ? gcol[0] : i == 1 ? gcol[1] : gcol[2]);
    }
    gv.a3[0] = a0, gv.a3[1] = a1;
    g3_frame();
}

static void fam_torus(int depth)                 /* a torus: its rings round the tube, and a few lines along it */
{
    const int M = 12 + depth * 2, N = 6 + depth / 2;
    const float R = 78.0f, r = 30.0f;
    int i, j;
    float prev[3], cur[3], first[3];
    for (i = 0; i < M; i++) {
        const float u = (float)i * (FM_TWO_PI / (float)M), cu = fm_cosf(u), su = fm_sinf(u);
        for (j = 0; j <= N; j++) {
            const float v = (float)j * (FM_TWO_PI / (float)N);
            cur[0] = (R + r * fm_cosf(v)) * cu, cur[1] = r * fm_sinf(v), cur[2] = (R + r * fm_cosf(v)) * su;
            if (j)
                g3_seg(prev, cur, 1, i & 1 ? gcol[1] : gcol[0]);
            else
                first[0] = cur[0], first[1] = cur[1], first[2] = cur[2];
            prev[0] = cur[0], prev[1] = cur[1], prev[2] = cur[2];
        }
        (void)first;
    }
    for (j = 0; j < N; j += 2) {                 /* along the tube */
        const float v = (float)j * (FM_TWO_PI / (float)N);
        for (i = 0; i <= M; i++) {
            const float u = (float)i * (FM_TWO_PI / (float)M);
            cur[0] = (R + r * fm_cosf(v)) * fm_cosf(u), cur[1] = r * fm_sinf(v), cur[2] = (R + r * fm_cosf(v)) * fm_sinf(u);
            if (i)
                g3_seg(prev, cur, 1, gcol[2]);
            prev[0] = cur[0], prev[1] = cur[1], prev[2] = cur[2];
        }
    }
}

static void fam_icosa(int depth)                 /* an icosahedron, its dual (a dodecahedron's points) inside */
{
    static const float P = 1.618034f;
    static const int8_t V[12][3] = {{-1, 1, 0}, {1, 1, 0}, {-1, -1, 0}, {1, -1, 0}, {0, -1, 1}, {0, 1, 1},
                                    {0, -1, -1}, {0, 1, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, -1}, {-1, 0, 1}};
    float p[12][3];
    int i, k, n = 0;
    for (i = 0; i < 12; i++) {                   /* the points: (+-1, +-phi, 0) and its cycles */
        const float a = (float)V[i][0], b = (float)V[i][1], c = (float)V[i][2];
        if (c == 0.0f)
            p[i][0] = a * 54.0f, p[i][1] = b * P * 54.0f, p[i][2] = 0.0f;
        else if (a == 0.0f)
            p[i][0] = 0.0f, p[i][1] = b * 54.0f, p[i][2] = c * P * 54.0f;
        else
            p[i][0] = a * P * 54.0f, p[i][1] = 0.0f, p[i][2] = c * 54.0f;
    }
    for (i = 0; i < 12; i++)                     /* the edges: the pairs at the shortest distance (2) */
        for (k = i + 1; k < 12; k++) {
            float dx = p[i][0] - p[k][0], dy = p[i][1] - p[k][1], dz = p[i][2] - p[k][2];
            if (dx * dx + dy * dy + dz * dz < 4.1f * 54.0f * 54.0f) {
                g3_seg(p[i], p[k], 1, gcol[0]);
                n++;
            }
        }
    if (depth >= 3) {                            /* the dual, smaller: each face's centre joined to its neighbours'
                                                  * as a star from the middle (cheap: the vertices' midpoints, inward) */
        for (i = 0; i < 12; i++) {
            float q[3] = {p[i][0] * 0.45f, p[i][1] * 0.45f, p[i][2] * 0.45f}, o[3] = {0.0f, 0.0f, 0.0f};
            g3_seg(o, q, 1, gcol[2]);
        }
    }
    (void)n;
}

static void fam_terrain(int depth, float bass)  /* a terrain flown over: a grid in perspective, its hills moving */
{
    const int rows = 10 + depth, cols = 10 + depth;
    const float z0 = fm_floorf(gv.t * 0.08f), zf = gv.t * 0.08f - z0;
    int i, j;
    float prev[3], cur[3];
    for (i = 0; i < rows; i++) {
        const float zz = ((float)i - zf) * 40.0f - 120.0f, zw = z0 + (float)i;
        for (j = 0; j <= cols; j++) {
            const float xx = ((float)j / (float)cols - 0.5f) * 520.0f,
                        h = 22.0f * fm_sinf(0.9f * zw + 0.02f * xx) * fm_cosf(0.013f * xx - 0.4f * zw) * (1.0f + 1.2f * bass);
            cur[0] = xx, cur[1] = 70.0f - h, cur[2] = zz;
            if (j)
                g3_seg(prev, cur, 0, i < rows / 3 ? gcol[0] : i < 2 * rows / 3 ? gcol[1] : gcol[2]);
            prev[0] = cur[0], prev[1] = cur[1], prev[2] = cur[2];
        }
    }
    for (j = 0; j <= cols; j += 2) {             /* the long lines, into the distance */
        const float xx = ((float)j / (float)cols - 0.5f) * 520.0f;
        for (i = 0; i < rows; i++) {
            const float zz = ((float)i - zf) * 40.0f - 120.0f, zw = z0 + (float)i,
                        h = 22.0f * fm_sinf(0.9f * zw + 0.02f * xx) * fm_cosf(0.013f * xx - 0.4f * zw) * (1.0f + 1.2f * bass);
            cur[0] = xx, cur[1] = 70.0f - h, cur[2] = zz;
            if (i)
                g3_seg(prev, cur, 0, gcol[2]);
            prev[0] = cur[0], prev[1] = cur[1], prev[2] = cur[2];
        }
    }
}

static void fam_ptunnel(int depth)              /* a tunnel in perspective: squares (or hexagons) coming at you */
{
    uint32_t r = gv.seed;
    const int sides = (grand(&r) & 1u) ? 4 : 6, n = 8 + depth;
    const float zf = gv.t * 0.05f - fm_floorf(gv.t * 0.05f);
    int i, k;
    float prev[8][3];
    for (i = n - 1; i >= 0; i--) {
        const float z = ((float)i + 1.0f - zf) * 90.0f - 200.0f, a0 = 0.02f * gv.t + 0.15f * (float)i;
        float cur[8][3];
        for (k = 0; k < sides; k++) {
            const float a = a0 + (float)k * (FM_TWO_PI / (float)sides);
            cur[k][0] = 110.0f * fm_cosf(a), cur[k][1] = 110.0f * fm_sinf(a), cur[k][2] = z;
        }
        for (k = 0; k < sides; k++) {
            g3_seg(cur[k], cur[(k + 1) % sides], 0, i < n / 3 ? gcol[0] : gcol[1]);
            if (i < n - 1)
                g3_seg(cur[k], prev[k], 0, gcol[2]);
        }
        for (k = 0; k < sides; k++)
            prev[k][0] = cur[k][0], prev[k][1] = cur[k][1], prev[k][2] = cur[k][2];
    }
}

/* ------------------------------------------------------------- glitches --- */
static void row_rot(uint16_t *row, int32_t n, int32_t k)   /* a row turned k pixels, in place (three reversals) */
{
    int32_t i, j;
    k = ((k % n) + n) % n;
    if (!k)
        return;
#define REV(a, b) for (i = (a), j = (b); i < j; i++, j--) { uint16_t t_ = row[i]; row[i] = row[j]; row[j] = t_; }
    REV(0, n - 1);
    REV(0, k - 1);
    REV(k, n - 1);
#undef REV
}
/* the cuts, Live and Cut & Paste's grid: bands of rows shifted and square blocks swapped, placed by the sixteenth
 * playing (the same in both strips, and still between two sixteenths) */
static void g_glitch(float amt, int grid)
{
    uint32_t r = 0x9E3779B9u ^ (grid ? en_bars : en_bars / 2u) * 2654435761u ^ gv.seed;
    int n = (int)(amt * 6.0f + 0.5f), i;
    for (i = 0; i < n; i++) {
        int32_t y = (int32_t)(grand(&r) % 232u), h = 4 + (int32_t)(grand(&r) % 20u), dx = (int32_t)(grand(&r) % 61u) - 30,
                yy;
        for (yy = y; yy < y + h && yy < 240; yy++)
            if (yy >= gs_y0 && yy < gs_y1)
                row_rot(&cv_px[(uint32_t)(yy - gs_y0) * 240u], 240, dx);
    }
    n = grid ? 2 + (int)(amt * 3.0f) : (int)(amt * 3.0f);
    for (i = 0; i < n; i++) {                    /* two blocks of 24 x 24 swapped, when both lie in this strip */
        int32_t ax = (int32_t)(grand(&r) % 9u) * 24, ay = (int32_t)(grand(&r) % 10u) * 24,
                bx = (int32_t)(grand(&r) % 9u) * 24, by = ay, x, y;
        for (y = 0; y < 24; y++) {
            int32_t yy = ay + y;
            uint16_t *ra, *rb;
            if (yy < gs_y0 || yy >= gs_y1)
                continue;
            ra = &cv_px[(uint32_t)(yy - gs_y0) * 240u + (uint32_t)ax];
            rb = &cv_px[(uint32_t)(by + y - gs_y0) * 240u + (uint32_t)bx];
            for (x = 0; x < 24; x++) {
                uint16_t t = ra[x];
                ra[x] = rb[x];
                rb[x] = t;
            }
        }
    }
}

/* -------------------------------------------------------------- a frame --- */
static void g_figure(int depth, float bass, float pad)
{
    switch (gv.fam) {
    case G_TUNNEL: fam_tunnel(depth, pad); break;
    case G_SIERP: fam_sierp(depth); break;
    case G_CARPET: fam_carpet(depth); break;
    case G_KOCH: fam_koch(depth); break;
    case G_TREE: fam_tree(depth, bass); break;
    case G_KALEIDO: fam_kaleido(depth); break;
    case G_DIALS: fam_dials(depth, gv.kick); break;
    case G_CUBES: fam_cubes(depth); break;
    case G_TORUS: fam_torus(depth); break;
    case G_ICOSA: fam_icosa(depth); break;
    case G_TERRAIN: fam_terrain(depth, bass); break;
    case G_PTUNNEL: fam_ptunnel(depth); break;
    default: fam_spiro(depth); break;
    }
}

static void g_sparks(float bells)                 /* the bells: points of light where the figure's corners fall */
{
    uint32_t r = gv.seed ^ (uint32_t)(gv.t * 0.25f);
    int i, n = (int)(bells * 14.0f);
    for (i = 0; i < n; i++) {
        int32_t x = (int32_t)(grand(&r) % 236u) + 2, y = (int32_t)(grand(&r) % 236u) + 2;
        if (y >= gs_y0 && y < gs_y1) {
            cv_px[(uint32_t)(y - gs_y0) * 240u + (uint32_t)x] = swap16(K_ACC);
            px_mix(x - 1, y, K_ACC, 120), px_mix(x + 1, y, K_ACC, 120);
            px_mix(x, y - 1, K_ACC, 120), px_mix(x, y + 1, K_ACC, 120);
        }
    }
}

static void g_overlay(void)                       /* a knob turning: its name and value, for a moment */
{
    char t[24], v[12];
    int k;
    if (plat_ms() >= ui.touch_until || ui.touched < 0)
        return;
    k = VIEW_KNOB[V_VIS][ui.touched];
    caps(t, KNOB_LABEL[V_VIS][ui.touched], 14);
    knob_text(k, v);
    {
        int32_t w = text_w(&FONT_XS, t) + text_w(&FONT_S, v) + 24, x = 120 - w / 2;
        cv_round(x, 206, w, 22, 6, K_PANEL);
        x = cv_text(x + 8, 210, &FONT_XS, t, K_DIM);
        cv_text(x + 8, 207, &FONT_S, v, K_TEXT);
    }
}

static void g_family(uint8_t f, uint32_t now)    /* a new scene: its own start */
{
    gv.fam = (uint8_t)(f % G_NFAM);
    gv.chords = 0;
    gv.born_ms = now;
    gv.zoom = 0.0f;
}
static uint8_t g_next(void)                       /* every few chords: another family; a 3D one at most every other */
{
    uint8_t f = (uint8_t)((gv.fam + 1u + (gv.seed >> 8) % (G_NFAM - 1u)) % G_NFAM);
    if (gv.fam >= G_N2D && f >= G_N2D)
        f = (uint8_t)((gv.seed >> 12) % G_N2D);
    return f;
}
static void vis_scene(int d)                     /* ALGORITHM on this page: the next scene, or the last */
{
    g_family((uint8_t)((gv.fam + (d > 0 ? 1 : G_NFAM - 1)) % G_NFAM), plat_ms());
    say("SCENE", G_NAME[gv.fam]);
}

static void draw_visuals(void)
{
    uint32_t now = plat_ms(), dtm, t0;
    const float speed = 0.15f + 1.85f * (float)proj.vis[0] * 0.01f, react = (float)proj.vis[3] * 0.01f,
                zk = (float)proj.vis[2] * 0.01f;
    /* Complexity's depth, less what the frame rate needs: a frame that took more than ~30 ms (smoothed) gives up a
     * level, one under ~20 ms takes one back, so the page holds 24 frames a second and more whatever the figure */
    const int depth = proj.vis[1] / 12 + gv.lod < 0 ? 0 : proj.vis[1] / 12 + gv.lod;   /* 0 .. 8 */
    float pad = fm_clampf(en_meter[0], 0.0f, 1.0f), bells = fm_clampf(en_meter[1], 0.0f, 1.0f),
          bass = fm_clampf(en_meter[2], 0.0f, 1.0f), dt, kick;
    const int era = vis.era;
    int s;
    if (now - ui.main_t < 33u)                   /* 30 frames a second at most, as the scenes */
        return;
    dtm = now - gv.last_ms;
    gv.last_ms = now;
    ui.main_t = now;
    vis.frames++;
    t0 = plat_ticks24();
    dt = (float)(dtm > 100u ? 100u : dtm) * (era == 0 ? 0.6f : 1.0f) * speed * fm_clampf(en_tape_speed, 0.05f, 1.0f);
    /* (v2.3: Slow slows the page with the tape) */
    /* the music: a chord change mutates the figure (every few, another family); the kick pushes; the cuts and Live
     * glitch */
    {
        uint32_t c = (uint32_t)en_chord_root | (uint32_t)en_chord[0] << 4 | (uint32_t)en_chord[1] << 12 |
                     (uint32_t)en_chord[2] << 20;
        if (!gv.seed || era != gv.era) {         /* first time here, or another era: a new start */
            gv.seed = 0x2545F491u ^ now ^ (uint32_t)era << 28;
            gv.fam = (uint8_t)(grand(&gv.seed) % G_NFAM);
            gv.era = (uint8_t)era;
            gv.born_ms = now;
            gv.chord = c;
        }
        if (c != gv.chord) {
            gv.chord = c;
            gv.seed = gv.seed * 2654435761u + c;
            if (++gv.chords >= 3u + (gv.seed >> 30))
                g_family(g_next(), now);
        }
    }
    kick = en_drum_glow[0];
    if (kick > gv.kick_prev + 0.2f) {            /* a kick: a push and a step of turn */
        gv.kick = fm_maxf(gv.kick, kick * react);
        gv.rot += 0.04f * react * (era == 3 ? 0.0f : 1.0f);
    }
    gv.kick_prev = kick;
    gv.kick *= 0.85f;
    if (en_cut_n != gv.cut_n) {
        gv.cut_n = en_cut_n;
        gv.glitch = fm_maxf(gv.glitch, react * (era == 3 ? 1.0f : 0.6f));
    }
    if (en_live_act >= 0)
        gv.glitch = fm_maxf(gv.glitch, react * (era == 3 ? 0.8f : 0.45f));
    gv.glitch *= 0.88f;
    {   /* v2.3, the rest of the music: the snare a flash, the hats a shimmer, each bell's note a burst of sparks */
        int l;
        const float sn = en_snare_glow, ht = fm_maxf(en_drum_glow[1], en_snare_glow > 0.5f ? 0.0f : en_drum_glow[2]);
        if (sn > gv.snare_prev + 0.2f)
            gv.flash = fm_maxf(gv.flash, react);
        if (ht > gv.hat_prev + 0.2f)
            gv.shake = react * 1.5f;
        gv.snare_prev = sn, gv.hat_prev = ht;
        for (l = 0; l < EN_NLOOP; l++) {
            if (en_loop_glow[l] > gv.bell_prev[l] + 0.3f)
                gv.burst = fm_minf(gv.burst + react, 2.0f);
            gv.bell_prev[l] = en_loop_glow[l];
        }
        gv.flash *= 0.8f;
        gv.burst *= 0.82f;
        gx_ox = gv.shake > 0.2f ? (float)((int32_t)(now & 2u) - 1) * gv.shake : 0.0f;
        gx_oy = gv.shake > 0.2f ? (float)((int32_t)(now >> 1 & 2u) - 1) * gv.shake * 0.5f : 0.0f;
        gv.shake *= 0.6f;
        gv.breath += (pad - gv.breath) * 0.08f;  /* the pad's swells, smoothed */
        gv.a3[0] += dt * 0.000035f;              /* the 3D's tumble, the kick a step of it */
        gv.a3[1] += dt * 0.00006f;
        gv.a3[2] += dt * 0.00002f;
        if (gv.kick > 0.3f)
            gv.a3[1] += 0.004f * gv.kick;
        gv.fade += ((en_playing ? 1.0f : 0.0f) - gv.fade) *
                   fm_minf((float)(dtm > 100u ? 100u : dtm) * (en_playing ? 1.0f / 500.0f : 1.0f / 1300.0f), 1.0f);
                                                 /* PLAY: the page with the sound (out ~1.3 s, in ~0.5 s) */
    }
    gv.t += dt * 0.06f;
    gv.zoom += dt * 0.00012f * (0.2f + 1.8f * zk);
    if (gv.zoom >= 1.0f)
        gv.zoom -= 1.0f;
    gv.rot += dt * 0.00004f * (era == 2 ? 0.5f : 1.0f);
    {   /* the camera: a slow drift of scale with the Zoom knob, the bass's breath (Long Glow), the kick's push, a new
         * family growing in over half a second */
        float k = 1.0f + 0.08f * react * gv.kick, born = fm_minf((float)(now - gv.born_ms) * (1.0f / 500.0f), 1.0f);
        if (era == 1)
            k *= 1.0f + 0.05f * (vis.breath - 0.5f) + 0.05f * bass * react;
        k *= 1.0f + 0.07f * react * (gv.breath - 0.35f);   /* (v2.3) the pad's swells, in every era */
        k *= 0.85f + 0.3f * zk * (0.5f + 0.5f * fm_sinf(gv.t * 0.004f));
        if (era != 2)                            /* (Clean Signal changes cleanly: no growing in) */
            k *= born * (2.0f - born);
        gx_c = fm_cosf(gv.rot), gx_s = fm_sinf(gv.rot), gx_k = k;
    }
    /* the era's colours: the main line, a second, a faint one; the pad lights the main */
    {
        int b = 10 + (int)(6.0f * (0.4f + 0.6f * pad * react + 0.4f * (1.0f - react)));
        b = b > 16 ? 16 : b;
        if (era == 0)
            gcol[0] = mix(K_DIM, K_TEXT, b), gcol[1] = K_DIM, gcol[2] = K_LINE;
        else if (era == 1)
            gcol[0] = mix(K_BELL_T, K_ACC, b), gcol[1] = K_BELL, gcol[2] = K_PAD_T;
        else if (era == 2)
            gcol[0] = mix(K_DIM, K_TEXT, b), gcol[1] = K_ACC, gcol[2] = K_LINE;
        else
            gcol[0] = mix(K_DIM, K_TEXT, b), gcol[1] = K_ACC, gcol[2] = K_BASS;
        if (gv.flash > 0.05f)                    /* (v2.3) the snare's flash */
            gcol[0] = mix(gcol[0], era == 2 || era == 3 ? K_ACC : K_TEXT, (int)(16.0f * fm_minf(gv.flash, 1.0f)));
        {   /* the DJ filter's low-pass dims them; and the pause's fade */
            const float dim = (proj.par[P_DJF] < 0 ? 1.0f + (float)proj.par[P_DJF] * 0.012f : 1.0f) * gv.fade;
            if (dim < 0.99f) {
                int i, a = (int)(16.0f * dim + 0.5f);
                for (i = 0; i < 3; i++)
                    gcol[i] = mix(K_BG, gcol[i], a < 0 ? 0 : a);
            }
        }
    }
    g_glow = (uint8_t)(era == 1 && gv.lod > -3); /* (deep in the detail given up: the halo and the weight go too) */
    g_bold = (uint8_t)(era >= 2 && gv.lod > -3 && proj.par[P_DJF] <= 10);   /* the flat style's weight (After Dark keeps its hairlines; Long Glow's
                                                  * halo is its weight: both would cost a frame rate under 24 there) */
    g_mirror = (uint8_t)(era == 2 && gv.fam != G_KALEIDO && gv.fam != G_TUNNEL && gv.fam != G_KOCH &&
                         gv.fam != G_DIALS && gv.fam < G_N2D);   /* (those are symmetric already, or would collide;
                                                  * the 3D ones turn in depth) */
    if (gv.fam >= G_N2D)
        g3_frame();
    if (gv.fam == G_TERRAIN)                     /* (the terrain flown level: no roll) */
        gx_c = 1.0f, gx_s = 0.0f;
    for (s = 0; s < 2; s++) {                    /* two strips: rows 0..143, then 144..239 */
        uint32_t h = s ? 96u : 144u;
        cv_begin(240, h, K_BG);
        gs_y0 = s ? 144 : 0;
        gs_y1 = gs_y0 + (int32_t)h;
        cv_oy = -gs_y0;                          /* (px_mix, px_add: global rows, this strip's canvas) */
        cv_y0 = 0;
        cv_y1 = (int32_t)h;
        if (gv.fade > 0.06f) {
            const int dd = depth + (bass * react > 0.5f && depth < 8);   /* (v2.3) the bass: a level more */
            g_figure(dd, bass * react, pad);
            if (bass * react > 0.45f && era != 2 && gv.fam < G_N2D) {   /* the bass's weight: the figure again, a
                                                  * pixel over */
                uint8_t gl = g_glow;
                g_glow = 0;
                gx_k *= 1.006f;
                g_figure(dd > 2 ? dd - 2 : 0, bass * react, pad);
                gx_k *= 1.0f / 1.006f;
                g_glow = gl;
            }
            if (era == 1 && bells * react > 0.05f)
                g_sparks(bells * react + 0.4f * gv.burst);
            else if (bells * react > 0.25f || gv.burst > 0.1f)
                g_sparks(fm_maxf((bells * react - 0.25f) * 0.6f, 0.0f) + 0.4f * gv.burst);
        } else {   /* resting: near black, a few small sparks now and then in the era's colours */
            uint32_t r = gv.spark_ms * 2654435761u;
            int i, n = (int)(grand(&r) % 3u) + 1;
            if (now - gv.spark_ms > 260u + grand(&r) % 900u)
                gv.spark_ms = now;
            if (now - gv.spark_ms < 120u)
                for (i = 0; i < n; i++) {
                    int32_t x = (int32_t)(grand(&r) % 232u) + 4, y = (int32_t)(grand(&r) % 232u) + 4;
                    uint16_t c = i & 1 ? K_ACC : (era == 1 ? K_BELL : K_TEXT);
                    if (y >= gs_y0 && y < gs_y1) {
                        px_mix(x, y, c, 220);
                        px_mix(x - 1, y, c, 70), px_mix(x + 1, y, c, 70);
                        px_mix(x, y - 1, c, 70), px_mix(x, y + 1, c, 70);
                    }
                }
        }
        if (era == 0 && gv.fade > 0.06f) {       /* After Dark's grain */
            uint32_t r = now * 2654435761u + (uint32_t)s;
            int i;
            for (i = 0; i < 220; i++) {
                uint32_t q = grand(&r);
                px_mix((int32_t)(q % 240u), gs_y0 + (int32_t)((q >> 8) % h), (q & 0x100000u) ? K_TEXT : K_LINE,
                       40 + (int)(q >> 21 & 63u));
            }
        }
        if ((era == 3 || gv.glitch > 0.08f) && gv.fade > 0.06f)
            g_glitch(era == 3 ? fm_maxf(gv.glitch, 0.25f) : gv.glitch, era == 3);
        if (s)
            g_overlay();
#if HL_DIAG
        if (!s) {                                /* the diagnostics build: the page's own frame rate, top left */
            char t[12];
            itoa_u(vis.fps, t);
            cv_round(2, 2, 44, 14, 4, K_PANEL);
            cv_text(6, 2, &FONT_XS, t, K_TEXT);
            cv_text(24, 2, &FONT_XS, "fps", K_DIM);
        }
#endif
        cv_blit(0, (uint32_t)gs_y0);
    }
    cv_oy = cv_y0 = 0;
    {
        uint32_t d = plat_ticks24() - t0;        /* the drawing's cost (the emulator gate reads it) */
        hl_diag.draw_avg = (hl_diag.draw_avg * 15u + d) / 16u;
        if (d > hl_diag.draw_max && now > 5000u)
            hl_diag.draw_max = d;
        gv.cost += ((float)d * (1.0f / 24000.0f) - gv.cost) * 0.25f;   /* ms, smoothed over a few frames */
        /* (v2.3) and the frame rate itself: under 25 a second (the audio's load takes the main loop's time too, which
         * the drawing's own cost does not see), a level given up; back only at 28 and a cheap frame, 2 s apart */
        if ((gv.cost > 28.0f || (vis.fps && vis.fps < 25u && now - gv.lod_ms > 1200u)) && gv.lod > -6)
            gv.lod--, gv.cost = 25.0f, gv.lod_ms = now;   /* (then wait for the new cost to show) */
        else if (gv.cost < 18.0f && vis.fps >= 28u && gv.lod < 0 && now - gv.lod_ms > 2000u)
            gv.lod++, gv.cost = 25.0f, gv.lod_ms = now;
    }
}
