/* The bottom screen: the fighters and their gauges, and the port's extras as touch buttons. Drawn with the game's own
   pictures, read from the disc (art.c); without the disc, with plain boxes. */
#include "panel.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "art.h"

/* runtime/cheats.c */
int cheats_count(void);
const char *cheats_name(int i);
int cheats_values(int i);
const char *cheats_label(int i, int v);
int *cheats_var(int i);
uint32_t kernel_main_gp(void);   /* runtime/kernel.c */
/* runtime/ux.c */
void ux_settings_save(void);

#define RGB(r, g, b) ((uint32_t)(0xFF000000u | (uint32_t)(b) << 16 | (uint32_t)(g) << 8 | (uint32_t)(r)))
#define C_NIGHT RGB(14, 20, 48)
#define C_WHITE RGB(255, 255, 255)
#define C_BLACK RGB(0, 0, 0)
#define C_GOLD RGB(255, 214, 40)
#define C_RED RGB(226, 30, 40)

static pthread_mutex_t s_mx = PTHREAD_MUTEX_INITIALIZER;
static PanelState s_state;
static char s_title[48] = "DRAGON BALL Z", s_text[160] = "Infinite World";
enum { T_FIGHT, T_SKILLS, T_COMBOS, T_EXTRAS };
static int s_tab, s_group, s_who, s_page, s_dirty, s_art;
static volatile uint32_t s_press;   /* until when, in ms, the pause button is held */

void panel_set(const PanelState *s) { pthread_mutex_lock(&s_mx); s_state = *s; pthread_mutex_unlock(&s_mx); }
void panel_message(const char *title, const char *text) {
    pthread_mutex_lock(&s_mx);
    snprintf(s_title, sizeof s_title, "%s", title);
    snprintf(s_text, sizeof s_text, "%s", text);
    pthread_mutex_unlock(&s_mx);
}
void panel_select_tab(int t) { s_who = t / 10; t %= 10; s_tab = t > 3 ? 3 : t; s_group = t > 3 ? t - 3 : 0; }
static uint32_t now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
uint32_t panel_buttons(void) { return s_press && (int32_t)(s_press - now_ms()) > 0 ? 0x0800u : 0; }

/* ------------------------------------------------------------------ the fighters in the game's memory (cheats.c) */
enum { RAM = 32 << 20 };
static float rdf(const uint8_t *m, uint32_t a) { float f; memcpy(&f, m + a, 4); return isfinite(f) ? f : 0.0f; }
static uint32_t rdw(const uint8_t *m, uint32_t a) { uint32_t v = 0; if (a <= RAM - 4) memcpy(&v, m + a, 4); return v; }
static int rdh(const uint8_t *m, uint32_t a) { int16_t v = 0; if (a <= RAM - 2) memcpy(&v, m + a, 2); return v; }

/* The capsules. The game's table at 0x473b40: 793 of 16 bytes, +0 its number in the shop, +2 its own, +4 its kind, +5 its
   level (a capsule's levels follow each other). Its name and help are pictures, a file of DATA_USA each. */
static uint32_t capsule(const uint8_t *m, int id) {
    for (uint32_t a = 0x473b40u; id > 0 && a < 0x473b40u + 793u * 16u; a += 16)
        if ((rdh(m, a + 2) & 0xFFFF) == id) return a;
    return 0;
}
static void add_skill(const uint8_t *m, PanelFighter *f, int id) {
    uint32_t a = capsule(m, id);
    if (!a || f->skills >= PANEL_SKILLS) return;
    int n = rdh(m, a), t = n + (n < 600 ? 380 : 275);
    for (int i = 0; i < f->skills; i++)
        if (f->skill[i].text == t) return;
    f->skill[f->skills].text = (short)t;
    f->skill[f->skills].type = m[a + 4];
    f->skill[f->skills++].level = m[a + 5];
}
static int has_item(const uint8_t *m, uint32_t w, int id) {   /* that capsule in the tray, at any level */
    uint32_t a = capsule(m, id);
    if (!a) return 0;
    int lo = id - (m[a + 5] - 1), hi = lo + 4;
    for (uint32_t i = 0; i < 6; i++) { int v = rdh(m, w + 0xb9cu + 2 * i); if (v >= lo && v <= hi) return 1; }
    return 0;
}

/* The combos: what the game's own list in its pause menu shows (0x27e870). A tree of steps: +0 the direction and +2 the
   buttons, +8 what it needs, +0xc where it may begin, +0xe how many steps may follow, +0x40 these. */
static int icon(int dir, int btn) {   /* (0x27ec30) the number of its picture, plus 1; 0: none */
    static const int8_t k[5][11] = {{-1, 2, 3, 4, 5, 6, 7, 8, 15, 16, 17}, {1, 11, 12, 4, 19, 6, 7, 8, 14, 16, 17}, {0, 9, 10, 4, 18, 6, 7, 8, 13, 16, 17},
                                    {-1, 2, 3, 4, 20, 6, 7, 8, 15, 16, 17}, {-1, 2, 3, 4, 21, 6, 7, 8, 15, 16, 17}};
    static const uint8_t b[11] = {0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 3, 5, 0xc};
    int d = dir == 0x20 ? 4 : dir == 0x10 ? 3 : dir >= 0 && dir <= 2 ? dir : -1;
    for (int i = 0; d >= 0 && i < 11; i++)
        if (b[i] == btn) return k[d][i] + 1;
    return 0;
}
static int step_fits(const uint8_t *m, uint32_t w, uint32_t n) {   /* (0x228420) with the fighter's form and capsules */
    uint32_t f = rdw(m, n + 8);
    if (f & 0x800u) return 0;
    if ((f & 0x10u) && rdh(m, n + 0x14) != (int)rdw(m, w + 0xb8cu)) return 0;
    if ((f & 0x1000u) && !(rdh(m, n + 0x14) >> (rdw(m, w + 0xb94u) & 15) & 1)) return 0;
    if ((f & 2u) && !has_item(m, w, rdh(m, n + 0x16))) return 0;
    return 1;
}
static void walk(const uint8_t *m, uint32_t w, uint32_t n, PanelFighter *f, uint8_t *path, int len, int depth) {
    if (n < 0x100000u || n > RAM - 0x440 || depth > 16 || f->combos >= PANEL_COMBOS) return;
    int d = rdh(m, n), b = rdh(m, n + 2), kids = rdh(m, n + 0xe);
    uint8_t at[10];
    memcpy(at, path, 10);
    if (d || b) {
        int from = rdh(m, n + 0xc) & 0xFFFF;
        uint32_t need = rdw(m, n + 8);
        if (from == 0x2000 || (need & 0x38004u)) return;   /* (the capsules' moves: on the other page) */
        if (!step_fits(m, w, n)) { if (!len) return; goto end; }
        if (len < 7) {
            if (from & 0x40) { at[len++] = 2; at[len++] = 2; }   /* dashing: forward, forward */
            if (from & 0x100) at[len++] = 9;                      /* "D" */
            int k = icon(d, b);
            if (k) at[len++] = (uint8_t)k;
        }
    }
    if (kids > 0 && kids <= 256) {
        for (int i = 0; i < kids; i++) walk(m, w, rdw(m, n + 0x40 + 4 * (uint32_t)i), f, at, len, depth + 1);
        return;
    }
end:
    if (!len) return;
    memset(at + len, 0, (size_t)(10 - len));
    for (int i = 0; i < f->combos; i++)
        if (!memcmp(f->combo[i], at, 10)) return;
    memcpy(f->combo[f->combos++], at, 10);
}
static void moves(const uint8_t *m, uint32_t battle, int i, PanelFighter *f) {
    uint32_t w = battle + 0x800u + 0x20d0u * (uint32_t)i;
    f->skills = f->combos = 0;
    memset(f->skill, 0, sizeof f->skill);
    memset(f->combo, 0, sizeof f->combo);
    for (uint32_t k = 0; k < 3; k++) add_skill(m, f, rdh(m, w + (k == 0 ? 0xbaau : k == 1 ? 0xbacu : 0xba8u)));   /* forward, back, up + energy */
    add_skill(m, f, rdh(m, w + 0x2050u));   /* the transformation */
    for (uint32_t k = 0; k < 6; k++) add_skill(m, f, rdh(m, w + 0xb9cu + 2 * k));
    uint8_t path[10] = {0};
    uint32_t list = rdw(m, w + 0x1584u);
    if (list >= 0x100000u && list < RAM - 16) walk(m, w, rdw(m, list + 8), f, path, 0, 0);
}
void panel_step(const uint8_t *m, int fight) {
    static PanelState s;   /* (the moves stay: read twice a second) */
    static unsigned count;
    s.running = 1;
    fight = fight && rdf(m, 0x5306e4u) > 0.0f;   /* (not while it loads) */
    s.fight = fight;
    s.time = fight ? rdf(m, 0x538420u) : -1.0f;
    uint32_t battle = rdw(m, kernel_main_gp() - 0x7380u);
    if (battle < 0x100000u || battle > RAM - 0x20000u) battle = 0;
    s.paused = fight && battle && m[battle + 0x8c15u] && rdw(m, battle + 0x8b7cu) == 1;
    int again = fight && battle && count++ % 30 == 0;
    if (!fight) count = 0;
    for (int i = 0; i < 2; i++) {
        uint32_t h = 0x5306e0u + 0x20d0u * (uint32_t)i;
        PanelFighter *f = &s.p[i];
        f->id = m[0x5d7f84u + 2u * (uint32_t)i] | m[0x5d7f85u + 2u * (uint32_t)i] << 8;   /* who they are */
        if (!fight) continue;
        f->health = rdf(m, h);          f->health_max = rdf(m, h + 4);
        f->ki = rdf(m, h + 0xc);        f->ki_max = rdf(m, h + 0x10);
        f->fatigue = rdf(m, h + 0x18);  f->fatigue_max = rdf(m, h + 0x1c);
        f->fusion = rdf(m, h + 0x268);
        if (again) moves(m, battle, i, f);
    }
    panel_set(&s);
}
void panel_settings_flush(void) {
    if (__atomic_exchange_n(&s_dirty, 0, __ATOMIC_ACQ_REL)) ux_settings_save();
}

/* ------------------------------------------------------------------ drawing */
static uint32_t *s_px;
static uint32_t mix(uint32_t d, uint32_t s, uint32_t a) {   /* a: 0 to 255 */
    uint32_t rb = ((s & 0xFF00FFu) * a + (d & 0xFF00FFu) * (255 - a) + 0x800080u) >> 8 & 0xFF00FFu;
    uint32_t g = ((s & 0xFF00u) * a + (d & 0xFF00u) * (255 - a) + 0x8000u) >> 8 & 0xFF00u;
    return 0xFF000000u | rb | g;
}
static void fill(int x, int y, int w, int h, uint32_t c, uint32_t a) {
    int x1 = x + w > PANEL_W ? PANEL_W : x + w, y1 = y + h > PANEL_H ? PANEL_H : y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (int j = y; j < y1; j++)
        for (int i = x; i < x1; i++) s_px[j * PANEL_W + i] = mix(s_px[j * PANEL_W + i], c, a);
}
static void blit_part(const Img *m, int x, int y, int x0, int x1, int slant) {   /* only its columns x0 to x1; slant: how much further right at its top */
    if (!m) return;
    for (int j = 0; j < m->h; j++) {
        if (y + j < 0 || y + j >= PANEL_H) continue;
        int k = slant * (m->h - 1 - j) / (m->h > 1 ? m->h - 1 : 1);
        for (int i = x0 + k < 0 ? 0 : x0 + k; i < m->w && i < x1 + k; i++) {
            if (x + i < 0 || x + i >= PANEL_W) continue;
            uint32_t s = m->px[j * m->w + i], *d = &s_px[(y + j) * PANEL_W + x + i];
            if (s >> 24) *d = mix(*d, s, s >> 24);
        }
    }
}
static void blit(const Img *m, int x, int y) { if (m) blit_part(m, x, y, 0, m->w, 0); }

/* a leaning box, its edges soft: xl to xr at its top, slid by `lean` at its bottom */
static void lean_box(float xl, float xr, int y0, int y1, float lean, uint32_t c, float from) {   /* from: the part of its height left empty, at its top */
    for (int y = y0 + (int)((float)(y1 - y0) * from); y < y1; y++) {
        float k = lean * (float)(y - y0) / (float)(y1 - y0), a = xl + k, b = xr + k;
        for (int x = (int)a; x <= (int)b; x++) {
            float l = (float)x > a ? (float)x : a, r = (float)(x + 1) < b ? (float)(x + 1) : b;
            if (r > l && x >= 0 && x < PANEL_W && y >= 0 && y < PANEL_H) s_px[y * PANEL_W + x] = mix(s_px[y * PANEL_W + x], c, (uint32_t)((r - l) * 255));
        }
    }
}

/* ---- letters (font.bin, make_font.py) */
extern const uint8_t k_thor_font[];
enum { FW = 48, FH = 60 };
static float text_w(const char *s, float k) {
    float w = 0;
    for (; *s; s++) w += *s > 31 && *s < 127 ? (float)k_thor_font[*s - 32] * k : 0;
    return w;
}
static float texel(const uint8_t *g, float x, float y, int sh) {
    int i = (int)floorf(x), j = (int)floorf(y);
    float v = 0;
    for (int q = 0; q < 4; q++) {
        int a = i + (q & 1), b = j + (q >> 1);
        if (a < 0 || b < 0 || a >= FW || b >= FH) continue;
        v += (float)(g[b * FW + a] >> sh & 15) / 15.0f * (q & 1 ? x - (float)i : 1 - x + (float)i) * (q & 2 ? y - (float)j : 1 - y + (float)j);
    }
    return v;
}
static void text(float x, float y, const char *s, float k, uint32_t c, uint32_t edge) {   /* y: the top of the capitals' line */
    for (int under = 1; under >= 0; under--) {
        float cx = x;
        for (const char *p = s; *p; p++) {
            if (*p < 32 || *p > 126) continue;
            const uint8_t *g = k_thor_font + 95 + (*p - 32) * FW * FH;
            float ox = cx - 5 * k, oy = y - 16 * k;
            for (int j = (int)oy; j < (int)(oy + FH * k) + 1; j++)
                for (int i = (int)ox; i < (int)(ox + FW * k) + 1; i++) {
                    if (i < 0 || j < 0 || i >= PANEL_W || j >= PANEL_H) continue;
                    float v = texel(g, ((float)i + 0.5f - ox) / k - 0.5f, ((float)j + 0.5f - oy) / k - 0.5f, under ? 0 : 4);
                    if (v > 0.01f) s_px[j * PANEL_W + i] = mix(s_px[j * PANEL_W + i], under ? edge : c, (uint32_t)(v * 255));
                }
            cx += (float)k_thor_font[*p - 32] * k;
        }
    }
}
static void text_c(int x, int w, float y, const char *s, float k, uint32_t c, uint32_t edge) {
    float tw = text_w(s, k);
    if (tw > (float)w) { k *= (float)w / tw; tw = (float)w; }
    text((float)x + ((float)w - tw) / 2, y, s, k, c, edge);
}

/* ---- the game's pictures */
static Img *s_frame;          /* the menus' metal frame */
static Img *s_hud[2], *s_bar[2], *s_bar_bg[2], *s_arc[2], *s_arc_bg[2], *s_pip[2], *s_danger;
enum { HS = 20 };             /* the fight's gauges, 2.0 times the game's size */
static int hs(float v) { return (int)(v * HS / 10.0f + 0.5f); }
static Img *load_scaled(int afs, int file, int sub, int k, float s, int flip) {
    Img *a = art_load(afs, file, sub, k), *b = a ? art_scale(a, (int)((float)a->w * s), (int)((float)a->h * s), flip) : NULL;
    art_free(a);
    return b;
}
static Img *tint(const Img *m, uint32_t c) {
    Img *o = m ? art_crop(m, 0, 0, m->w, m->h) : NULL;
    for (int i = 0; o && i < o->w * o->h; i++) {
        uint32_t p = o->px[i], r = p & 0xFF000000u;
        for (int q = 0; q < 24; q += 8) {
            uint32_t v = (p >> q & 255) * (c >> q & 255) / 160;   /* (the game's greys are dark) */
            r |= (v > 255 ? 255 : v) << q;
        }
        o->px[i] = r;
    }
    return o;
}
static const uint32_t k_layer[4] = {RGB(235, 120, 10), RGB(225, 215, 10), RGB(0, 215, 0), RGB(60, 190, 255)};   /* the health's 1st, 2nd, 3rd bar, and the others */
static Img *s_health[2][4], *s_tired[2][3], *s_lost[2];
static void clock_open(void);
static Img *s_button[22], *s_capsule[4];
static const uint8_t k_button[22][3] = {   /* where each is on the game's picture: x, y, width (0x472420) */
    {0, 0, 24}, {0, 24, 24}, {0, 48, 24}, {0, 72, 24}, {0, 96, 24}, {0, 120, 24}, {24, 144, 24}, {0, 144, 24}, {48, 144, 24}, {24, 0, 40}, {24, 24, 40},
    {24, 72, 40}, {24, 96, 40}, {64, 0, 64}, {64, 72, 64}, {128, 0, 48}, {128, 48, 48}, {128, 24, 48}, {175, 0, 40}, {175, 24, 40}, {24, 48, 40}, {24, 120, 40}};
void panel_open_disc(const char *iso) {
    if (s_art || art_open(iso)) return;
    s_frame = art_load(ART_USA, 360, -1, 7);
    for (int i = 0; i < 2; i++) {
        const float k = HS / 10.0f;
        Img *h = load_scaled(ART_USA, 0, 3, 11, k, i);
        s_hud[i] = tint(h, RGB(200, 200, 200));
        art_free(h);
        s_bar[i] = load_scaled(ART_USA, 0, 3, 15, k, i);
        s_bar_bg[i] = load_scaled(ART_USA, 0, 3, 13, k, i);
        s_arc[i] = load_scaled(ART_USA, 0, 3, 17, k, i);
        s_arc_bg[i] = load_scaled(ART_USA, 0, 3, 14, k, i);
        s_pip[0] = s_pip[0] ? s_pip[0] : load_scaled(ART_USA, 0, 3, 12, k, 0);
        s_pip[1] = s_pip[1] ? s_pip[1] : load_scaled(ART_USA, 0, 3, 16, k, 0);
        for (int c = 0; c < 4; c++) s_health[i][c] = tint(s_bar[i], k_layer[c]);
        s_lost[i] = tint(s_bar[i], RGB(235, 10, 10));
        s_tired[i][0] = tint(s_arc[i], RGB(225, 215, 10));
        s_tired[i][1] = tint(s_arc[i], RGB(235, 130, 10));
        s_tired[i][2] = tint(s_arc[i], RGB(235, 20, 20));
    }
    clock_open();
    s_danger = load_scaled(ART_USA, 0, 3, 18, HS / 10.0f, 0);
    Img *b = art_load(ART_USA, 0, 8, 64);
    for (int i = 0; b && i < 22; i++) {   /* the buttons */
        const uint8_t *r = k_button[i];
        Img *c = art_crop(b, r[0], r[1], r[2], 24);
        s_button[i] = c ? art_scale(c, c->w * 9 / 4, c->h * 9 / 4, 0) : NULL;
        art_free(c);
    }
    art_free(b);
    b = art_load(ART_USA, 0, 3, 22);
    for (int i = 0; b && i < 4; i++) {   /* the capsules: red, green, yellow, grey */
        Img *c = art_crop(b, i == 3 ? 46 : 0, i == 3 ? 96 : i * 48, 44, 48);
        s_capsule[i] = c ? art_scale(c, 88, 96, 0) : NULL;
        art_free(c);
    }
    art_free(b);
    s_art = s_frame && s_hud[0] && s_hud[1];
}

/* the fight's clock, as the game's: a light runs round it once a second. Drawn rather than read from the disc, so that it
   is smooth at this size */
static void clock_open(void) {}
static float edge(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static void fight_clock(float t, int cx, int cy) {
    const float R = 74;
    int limit = t >= 0 && t < 60000;
    float turn = limit ? 1 - fmodf(t, 60) / 60 : 0;   /* how far into this second */
    int hurry = limit && t < 600;
    uint32_t c_lit = hurry ? RGB(255, 70, 50) : RGB(70, 215, 255), c_dim = hurry ? RGB(90, 16, 24) : RGB(16, 44, 120);
    for (int y = -90; y <= 90; y++)
        for (int x = -90; x <= 90; x++) {
            if (cy + y < 0 || cy + y >= PANEL_H) continue;
            float d = sqrtf((float)(x * x + y * y));
            if (d > R + 12) continue;
            uint32_t *p = &s_px[(cy + y) * PANEL_W + cx + x];
            if (d > R) *p = mix(*p, C_BLACK, (uint32_t)(130 * (1 - edge((d - R) / 12))));   /* its shadow */
            float k = edge(R + 0.5f - d);
            if (k <= 0) continue;
            /* the metal ring, lit from above */
            float v = 0.62f - 0.34f * (float)y / R;
            uint32_t col = RGB(150 * v + 70, 165 * v + 70, 185 * v + 70);
            col = mix(col, RGB(8, 14, 44), (uint32_t)(255 * edge(R - 6.5f - d)));
            /* the light */
            float in = edge(R - 8.5f - d) * edge(d - (R - 21.5f));
            if (in > 0) {
                float g = atan2f((float)x, (float)-y) / 6.2831853f;
                if (g < 0) g += 1;
                float behind = turn - g;
                if (behind < 0) behind += 1;
                float tail = limit ? edge(1 - behind / 0.8f) : 0.25f, head = limit ? edge((1 - behind) * 6.28f * (R - 15)) : 1;
                uint32_t l = mix(c_dim, c_lit, (uint32_t)(255 * tail * tail * head));
                if (limit && behind < 0.02f) l = mix(l, C_WHITE, 170);
                col = mix(col, l, (uint32_t)(255 * in));
            }
            float f = edge(R - 23.5f - d);   /* the face */
            if (f > 0) col = mix(col, mix(RGB(16, 34, 92), RGB(8, 16, 52), (uint32_t)(255 * edge(((float)y + R) / (2 * R)))), (uint32_t)(255 * f));
            *p = mix(*p, col, (uint32_t)(255 * k));
        }
    if (limit) {
        char n[8];
        snprintf(n, sizeof n, "%d", (int)ceilf(t / 60));
        float beat = hurry ? 1 + 0.12f * edge(1 - turn * 3) : 1, k = (n[2] ? 1.35f : 1.85f) * beat;
        text((float)cx - text_w(n, k) / 2, (float)cy - 15.0f * k, n, k, c_lit, RGB(6, 12, 40));
    } else {   /* no limit: the sign for ever */
        for (int y = -20; y <= 20; y++)
            for (int x = -36; x <= 36; x++) {
                float a = sqrtf((fabsf((float)x) - 15.5f) * (fabsf((float)x) - 15.5f) + (float)(y * y));
                float v = edge(4.2f - fabsf(a - 12.5f) + 0.5f);
                if (v > 0) { uint32_t *p = &s_px[(cy + y) * PANEL_W + cx + x]; *p = mix(*p, c_lit, (uint32_t)(255 * v)); }
            }
    }
}

/* the frame stretched to any size: its corners as they are, its inside filled */
static void frame(int x, int y, int w, int h, uint32_t c, uint32_t a) {
    if (!s_frame) { fill(x, y, w, h, c, a); return; }
    fill(x + 14, y + 14, w - 28, h - 28, c, a);
    const int c0 = 46, fw = s_frame->w, fh = s_frame->h, k = h < 2 * c0 ? h / 2 : c0;
    for (int j = 0; j < h; j++) {
        int v = j < k ? j : j >= h - k ? fh - (h - j) : fh / 2;
        for (int i = 0; i < w; i++) {
            int u = i < c0 ? i : i >= w - c0 ? fw - (w - i) : 70;
            uint32_t s = s_frame->px[v * fw + u], *d = &s_px[(y + j) * PANEL_W + x + i];
            if (s >> 24) *d = mix(*d, s, s >> 24);
        }
    }
}

/* ---- what stays the same from one picture to the next: drawn once, kept */
static uint32_t s_back[PANEL_W * PANEL_H];
static uint64_t s_back_key;
/* the big portraits are in the order of the studio's names: DATA_CMN's file of player 1's (player 2's follows), by the
   fighter's number (the order of the faces, DATA_CMN 1088); the names are in DATA_USA 125 */
static const struct { short portrait, name; } k_who[42] = {
    {1039, 26}, {1035, 66}, {1033, 29}, {1031, 28}, {1029, 39}, {1043, 30}, {1045, 31}, {1083, 41}, {1081, 65}, {1073, 38}, {1071, 37},
    {1049, 32}, {1057, 34}, {1075, 27}, {1085, 42}, {1069, 36}, {1077, 40}, {1041, 67}, {1055, 62}, {1061, 35}, {1051, 33}, {1037, 43},
    {1063, 58}, {1027, 57}, {1001, 56}, {1003, 55}, {1005, 54}, {1009, 53}, {1021, 60}, {1015, 52}, {1017, 51}, {1019, 50}, {1025, 49},
    {1023, 47}, {1011, 48}, {1013, 45}, {1007, 46}, {1067, 44}, {1079, 64}, {1065, 63}, {1047, 68}, {1059, 69}};
enum { TAB_Y = 944, TAB_H = 120, HUD_Y = 10, PORTRAIT_W = 720, PORTRAIT_H = 880 };

static void cover(Img *m, int x, int w, int h) {   /* fills a box at the top of the screen, cut to its shape */
    if (!m) return;
    int cw = m->w, ch = m->w * h / w;
    if (ch > m->h) { ch = m->h; cw = m->h * w / h; }
    Img *a = art_crop(m, (m->w - cw) / 2, (m->h - ch) / 2, cw, ch), *b = a ? art_scale(a, w, h, 0) : NULL;
    blit(b, x, 0);
    art_free(a); art_free(b); art_free(m);
}
static void shade(int y0, int y1, uint32_t a1) {
    for (int y = y0; y < y1; y++) fill(0, y, PANEL_W, 1, C_NIGHT, (uint32_t)(y - y0) * a1 / (uint32_t)(y1 - y0));
}
static void put(int file, int k, float s, int cx, int cy) {   /* a picture of the title's, by its middle */
    Img *m = load_scaled(ART_USA, file, -1, k, s, 0);
    if (m) blit(m, cx - m->w / 2, cy - m->h / 2);
    art_free(m);
}
/* The big portraits (player 1's: player 2's own are the same drawings, more cut). Each ends at its right edge, some at
   their left one too; they fade there, into a background of the same colour. Player 2's blue one is made red.
   The background is what is reached from the edges through bluish pixels no darker than it (the glow is one). */
static uint32_t s_blue = RGB(56, 104, 128);
static Img *portrait(int id, int red, int *both) {   /* both: cut on its left too */
    Img *f = art_load(ART_CMN, id < 42 ? k_who[id].portrait : 1053, -1, 0);
    Img *m = f ? art_crop(f, 1, 1, f->w - 2, f->h - 2) : NULL;   /* (a white line at its edge) */
    art_free(f);
    if (!m) return NULL;
    int n = m->w * m->h, top = 0;
    int *st = malloc((size_t)n * sizeof *st);
    uint8_t *seen = calloc((size_t)n, 1), *bgd = calloc((size_t)n, 1);
    const int br = (int)(m->px[0] & 255), bg = (int)(m->px[0] >> 8 & 255), bb = (int)(m->px[0] >> 16 & 255);
    s_blue = m->px[0] | 0xFF000000u;
#define PUSH(i) do { int q_ = (i); if (!seen[q_]) { seen[q_] = 1; st[top++] = q_; } } while (0)
    for (int x = 0; x < m->w; x++) PUSH(x);
    for (int y = 0; y < m->h; y++) { PUSH(y * m->w); PUSH(y * m->w + m->w - 1); }
    while (top) {
        int i = st[--top], x = i % m->w, y = i / m->w;
        uint32_t c = m->px[i];
        int cr = (int)(c & 255), cg = (int)(c >> 8 & 255), cb = (int)(c >> 16 & 255), k = cg - bg;
        /* the glow runs from the background to a pale blue */
        if (k < -14 || cb < cg + 2 || cg < cr + 8 || abs(cr - br - k * 8 / 10) > 34 || abs(cb - bb - k) > 30) continue;
        bgd[i] = 1;
        if (red) {
            int v[3] = {130 + k, 50 + k * 8 / 10, 65 + k * 8 / 10};
            uint32_t o = 0xFF000000u;
            for (int q = 0; q < 3; q++) o |= (uint32_t)(v[q] < 0 ? 0 : v[q] > 255 ? 255 : v[q]) << (8 * q);
            m->px[i] = o;
        }
        int al = k * 5;   /* see-through, but for the glow */
        m->px[i] = (m->px[i] & 0xFFFFFFu) | (uint32_t)(al < 0 ? 0 : al > 255 ? 255 : al) << 24;
        if (x) PUSH(i - 1);
        if (x < m->w - 1) PUSH(i + 1);
        if (y) PUSH(i - m->w);
        if (y < m->h - 1) PUSH(i + m->w);
    }
#undef PUSH
    /* a cut: a column with a lot of the drawing, right after one with none */
    int cut = 0, y0 = m->h, first = -1;
    for (int x = 0; x < m->w; x++) {
        int c = 0;
        for (int y = 0; y < m->h; y++)
            if (!bgd[y * m->w + x]) { c++; if (y < y0) y0 = y; }
        if (c > 6 && first < 0) first = x;
        if (first >= 0 && x == first + 4 && c > 50) cut = first + 4;
    }
    *both = cut > 0;
    free(st); free(seen); free(bgd);
    int w = m->w - cut, h = w * PORTRAIT_H / PORTRAIT_W, y = y0 - h / 7;
    if (h > m->h) h = m->h;
    if (y > m->h - h) y = m->h - h;
    if (y < 0) y = 0;
    Img *c = art_crop(m, cut, y, w, h), *o = c ? art_scale(c, PORTRAIT_W, PORTRAIT_H, 0) : NULL;
    art_free(m); art_free(c);
    return o;
}
static float soft(float v) { v = v < 0 ? 0 : v > 1 ? 1 : v; return v * v * (3 - 2 * v); }
static void back_fight(int a, int b) {
    const int h = TAB_Y - 16;
    const uint32_t c_red = RGB(130, 50, 65);
    int cut[2];
    Img *m[2] = {portrait(a, 0, &cut[0]), portrait(b, 1, &cut[1])};
    for (int y = 0; y < h; y++)
        for (int x = 0; x < PANEL_W; x++) {
            float side = soft(((float)x - 620 - 0.18f * (float)(h / 2 - y)) / 200 + 0.5f);   /* blue to red, leaning */
            uint32_t c = mix(s_blue, c_red, (uint32_t)(side * 255));
            for (int i = 0; i < 2; i++) {
                int u = i ? x - (PANEL_W - PORTRAIT_W) : x, v = y - (h - PORTRAIT_H);
                if (!m[i] || u < 0 || u >= PORTRAIT_W || v < 0 || v >= PORTRAIT_H) continue;
                float k = soft((float)v / 40) * soft((float)(PORTRAIT_W - 1 - u - (i ? -60 : 0)) / 130) * soft((float)(u + (cut[i] ? (i ? -8 : 60) : 200)) / 150);
                uint32_t q = m[i]->px[v * PORTRAIT_W + u];
                c = mix(c, q, (uint32_t)(k * (float)(q >> 24)));
            }
            /* darker all round, most at the bottom and behind the gauges */
            float dx = ((float)x - 620) / 620, dy = ((float)y - 470) / 470, e = dx * dx * dx * dx * 0.5f + dy * dy * dy * dy * 0.35f;
            float low = soft(((float)y - 640) / 288), top = 0.75f * soft((240 - (float)y) / 240);
            float k = 1 - (1 - (e > 0.85f ? 0.85f : e)) * (1 - low) * (1 - top);
            s_px[y * PANEL_W + x] = mix(c, C_NIGHT, (uint32_t)(k * 255));
        }
    for (int i = 0; i < 2; i++) {
        int id = i ? b : a;
        Img *n = id < 42 ? load_scaled(ART_USA, 125, -1, k_who[id].name, 2.3f, 0) : NULL;
        if (n) blit(n, i ? PANEL_W - 50 - n->w : 50, h - 14 - n->h);
        art_free(n);
        art_free(m[i]);
    }
}
static void back_title(void) {
    cover(art_load(ART_USA, 358, -1, 8), 0, PANEL_W, PANEL_H);
    put(358, 2, 1.75f, 620, 690);      /* Buu */
    Img *c = load_scaled(ART_USA, 358, -1, 12, 2.15f, 0);   /* Cell, his head at the top of the picture */
    if (c) blit(c, 700, 0);
    art_free(c);
    put(358, 3, 1.95f, 235, 560);      /* Frieza */
    shade(700, TAB_Y - 16, 120);
    put(358, 6, 1.9f, 330, 640);       /* Goku */
    put(358, 0, 2.1f, 890, 680);       /* Vegeta */
    put(358, 33, 2.3f, 620, 220);      /* the title */
}
static void back_extras(void) {
    cover(art_load(ART_USA, 360, -1, 10), 0, PANEL_W, PANEL_H);   /* Kami's Lookout */
    fill(0, 0, PANEL_W, PANEL_H, C_NIGHT, 70);
}
static Img *white(Img *m) {   /* the help's letters are black */
    for (int i = 0; m && i < m->w * m->h; i++) m->px[i] |= 0xFFFFFFu;
    return m;
}
static void put_in(Img *m, int x, int cy, int w, int h, float most) {   /* as big as fits, to the left, by its middle line */
    if (!m || m->w < 9) { art_free(m); return; }
    float k = most;
    if ((float)m->w * k > (float)w) k = (float)w / (float)m->w;
    if ((float)m->h * k > (float)h) k = (float)h / (float)m->h;
    Img *o = art_scale(m, (int)((float)m->w * k), (int)((float)m->h * k), 0);
    if (o) blit(o, x, cy - o->h / 2);
    art_free(o);
    art_free(m);
}
enum { LIST_Y = 306, LIST_H = 610, COMBO_ROWS = 9, COMBO_COLS = 2 };
static void back_sky(int who) {   /* behind the lists */
    cover(art_load(ART_USA, 360, -1, 10), 0, PANEL_W, PANEL_H);
    fill(0, 0, PANEL_W, PANEL_H, who ? RGB(70, 16, 34) : RGB(10, 28, 80), 190);
    for (int y = 0; y < 220; y++) fill(0, y, PANEL_W, 1, C_NIGHT, (uint32_t)(150 * (220 - y) / 220));
}
static void back_skills(const PanelFighter *f) {
    back_sky(s_who);
    if (!f->skills) text_c(60, 1120, 560, "No capsules in this fight", 1.4f, C_WHITE, C_BLACK);
    int n = f->skills, h = n ? LIST_H / n : 0;
    if (h > 150) h = 150;
    for (int i = 0; i < n; i++) {
        int y = LIST_Y + i * h, cy = y + (h - 8) / 2, t = f->skill[i].text, kind = f->skill[i].type;
        uint32_t c = kind == 0 ? RGB(20, 92, 44) : kind == 1 ? RGB(112, 88, 10) : RGB(120, 22, 30);
        fill(24, y, 1192, h - 8, C_BLACK, 150);
        fill(24, y, 104, h - 8, c, 220);
        fill(24, y, 6, h - 8, kind == 0 ? RGB(60, 230, 100) : kind == 1 ? RGB(255, 210, 40) : RGB(255, 70, 70), 255);
        Img *k = s_capsule[kind == 0 ? 1 : kind == 1 ? 2 : 0];
        if (k) { Img *z = art_crop(k, 0, 0, k->w, k->h); put_in(z, 34, cy, 88, h - 14, 1); }
        char lv[16];
        snprintf(lv, sizeof lv, "LV %d", f->skill[i].level);
        int two = h >= 100;
        put_in(art_load(ART_USA, t, -1, 0), 146, two ? y + (h - 8) * 36 / 100 : cy, 290, two ? (h - 8) * 55 / 100 : h - 16, 2.0f);
        if (two) text(152, (float)y + (float)(h - 8) * 0.68f, lv, 0.75f, C_GOLD, C_BLACK);
        put_in(white(art_load(ART_USA, t, -1, 2)), 456, cy, 320, h - 18, 1.55f);
        put_in(white(art_load(ART_USA, t, -1, 3)), 796, cy, 404, h - 18, 1.55f);
    }
}
static int combo_pages(const PanelFighter *f) { int n = (f->combos + COMBO_ROWS * COMBO_COLS - 1) / (COMBO_ROWS * COMBO_COLS); return n ? n : 1; }
static void back_combos(const PanelFighter *f) {
    back_sky(s_who);
    const int h = LIST_H / COMBO_ROWS;
    for (int i = 0; i < COMBO_ROWS * COMBO_COLS; i++) {
        int k = s_page * COMBO_ROWS * COMBO_COLS + i, x = 24 + i / COMBO_ROWS * 602, y = LIST_Y + i % COMBO_ROWS * h;
        if (k >= f->combos) break;
        fill(x, y, 590, h - 6, C_BLACK, 150);
        x += 14;
        for (int j = 0; j < 10 && f->combo[k][j]; j++) {
            Img *b = f->combo[k][j] <= 22 ? s_button[f->combo[k][j] - 1] : NULL;
            if (!b) continue;
            blit(b, x, y + (h - 6 - b->h) / 2);
            x += b->w + 6;
        }
    }
}
static uint64_t hash(const void *p, size_t n, uint64_t h) {
    for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 1099511628211ull;
    return h;
}
static void back(int page, const PanelState *s, int a, int b) {   /* 0 nothing, 1 extras, 2 the title, 3 the fight, 4 skills, 5 combos */
    const PanelFighter *f = &s->p[s_who];
    int k[5] = {page, page == 3 ? a * 64 + b : 0, page > 3 ? s_who : 0, page == 5 ? s_page : 0, 0};
    uint64_t key = hash(k, sizeof k, 14695981039346656037ull);
    if (page == 4) key = hash(f->skill, sizeof f->skill, key);
    if (page == 5) key = hash(f->combo, sizeof f->combo, key);
    if (key != s_back_key) {
        s_back_key = key;
        uint32_t *px = s_px;
        s_px = s_back;
        fill(0, 0, PANEL_W, PANEL_H, C_NIGHT, 255);
        if (s_art) switch (page) {
            case 1: back_extras(); break;
            case 2: back_title(); break;
            case 3: back_fight(a, b); break;
            case 4: back_skills(f); break;
            case 5: back_combos(f); break;
        }
        fill(0, TAB_Y - 16, PANEL_W, PANEL_H - TAB_Y + 16, C_NIGHT, 255);
        s_px = px;
    }
    memcpy(s_px, s_back, sizeof s_back);
}

/* ---- the screen */
static int s_pages = 1, s_fight;
static float frac(float v, float max) { float f = max > 0 ? v / max : 0; return f < 0 ? 0 : f > 1 ? 1 : f; }
typedef struct { int x, y, w, h; } Box;
static Box tab_box(int i) { return (Box){16 + i * 242, TAB_Y, 240, TAB_H}; }   /* four pages, and pause */
static const Box k_who_box[2] = {{24, 180, 430, 112}, {466, 180, 430, 112}}, k_next = {908, 180, 308, 112};
static const Box k_grp[3] = {{40, 30, 373, 116}, {433, 30, 374, 116}, {827, 30, 373, 116}};
static const struct { const char *name; int first, n; } k_groups[3] = {{"GAME", 0, 4}, {"PLAYER 1", 4, 6}, {"PLAYER 2", 10, 6}};
static Box row_box(int i) { return (Box){40, 168 + i * 126, 1160, 116}; }
static int in(Box b, int x, int y) { return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }

static void button(Box b, const char *t, int on) {
    frame(b.x, b.y, b.w, b.h, on ? RGB(255, 176, 24) : RGB(28, 66, 140), on ? 255 : 225);
    text_c(b.x + 30, b.w - 60, (float)b.y + (float)b.h / 2 - 19, t, 1.25f, on ? C_RED : C_WHITE, on ? C_WHITE : C_BLACK);
}
/* the game's gauges, where the game puts them on their frame (all in the game's 264 x 72 pixels; player 2's mirrored) */
static void gauges(int i, const PanelFighter *f) {
    if (!s_hud[i]) return;
    int fw = s_hud[i]->w, ox = i ? PANEL_W - 8 - fw : 8, oy = HUD_Y;
#define AT(img, gx) (i ? ox + fw - hs(gx) - (img)->w : ox + hs(gx))
    blit(s_hud[i], ox, oy);
    /* health: 1000 a bar, the one being lost over the next one */
    Img *e = s_bar_bg[i];
    if (e) blit(e, AT(e, 72), oy + hs(10));
    float h = f->health < 0 ? 0 : f->health > 7000 ? 7000 : f->health;
    int bars = h > 0 ? (int)ceilf(h / 1000) : 0;
    for (int b = bars - 1; b <= bars; b++) {
        if (b < 1) continue;
        Img *m = s_health[i][b > 4 ? 3 : b - 1];
        if (!m) continue;
        float v = b == bars ? h / 1000 - (float)(b - 1) : 1.0f;
        int n = hs(2) + (int)(v * (float)hs(172));
        if (b < bars) n = m->w;
        /* player 1's is full to the left, player 2's to the right */
        if (i) blit_part(m, AT(m, 72), oy + hs(10), m->w - n, m->w + m->h, v < 1 ? -hs(3) : 0);
        else blit_part(m, AT(m, 72), oy + hs(10), -m->h, n, v < 1 ? hs(3) : 0);
    }
    /* what was just lost, in red, going away */
    static float shown[2];
    if (h > shown[i] || shown[i] - h > 2000) shown[i] = h;
    if (shown[i] > h) {
        float lo = h - (float)(bars > 0 ? bars - 1 : 0) * 1000, hi = shown[i] - (float)(bars > 0 ? bars - 1 : 0) * 1000;
        Img *m = s_lost[i];
        int x0 = hs(2) + (int)(frac(lo, 1000) * (float)hs(172)), x1 = hs(2) + (int)(frac(hi, 1000) * (float)hs(172));
        if (m && i) blit_part(m, AT(m, 72), oy + hs(10), m->w - x1, m->w - x0, -hs(3));
        else if (m) blit_part(m, AT(m, 72), oy + hs(10), x0, x1, hs(3));
        shown[i] -= 6;   /* (60 times a second) */
        if (shown[i] < h) shown[i] = h;
    }
    for (int k = 0; k < 7; k++) {
        Img *m = s_pip[k < bars];
        if (m) blit(m, AT(m, 196.0f + 7.1f * (float)k), oy + hs(0.3f));
    }
    /* ki: seven, the first three longer */
    float ki = f->ki_max > 0 ? f->ki / f->ki_max * 7 : 0;
    for (int k = 0; k < 7; k++) {
        float g = 75.5f + 11.07f * (float)k, v = frac(ki - (float)k, 1), x0 = (float)ox + g * HS / 10, x1 = x0 + 9.2f * HS / 10;
        int tall = k < 3, y0 = oy + hs(24.6f), y1 = oy + hs(tall ? 46.8f : 39.5f);
        float lean = -(tall ? 5.6f : 3.7f) * HS / 10;
        if (i) { float t = x0; x0 = (float)(2 * ox + fw) - x1; x1 = (float)(2 * ox + fw) - t; lean = -lean; }
        lean_box(x0, x1, y0, y1, lean, RGB(22, 26, 32), 0);
        if (v > 0) lean_box(x0 + 2, x1 - 2, y0 + 2, y1 - 2, lean, f->ki < 1000.0f ? RGB(240, 10, 10) : v < 1 ? RGB(255, 140, 10) : RGB(255, 250, 0), 1 - v);
    }
    /* fatigue */
    float t = frac(f->fatigue, f->fatigue_max > 0 ? f->fatigue_max : 1000.0f);
    e = s_arc_bg[i];
    if (e) blit(e, AT(e, 8.4f), oy + hs(51.7f));
    Img *m = s_tired[i][t >= 0.99f ? 2 : t > 0.5f];
    if (m && t > 0.005f) {
        int n = hs(2) + (int)(t * (float)hs(60));
        if (i) blit_part(m, AT(m, 8.4f), oy + hs(51.7f), m->w - n, m->w, 0);
        else blit_part(m, AT(m, 8.4f), oy + hs(51.7f), 0, n, 0);
    }
}
static void faces(int a, int b) {   /* in the gauges' windows; kept until the fighters change */
    static Img *face[2];
    static int who[2] = {-1, -1};
    for (int i = 0; i < 2; i++) {
        int id = i ? b : a;
        if (who[i] != id) {
            art_free(face[i]);
            face[i] = id < 42 ? load_scaled(ART_CMN, 1088, -1, id, 1.9f, 0) : NULL;
            who[i] = id;
        }
        if (face[i]) blit(face[i], (i ? PANEL_W - 8 - hs(41) : 8 + hs(41)) - face[i]->w / 2, HUD_Y + hs(30) - face[i]->h / 2);
    }
}

static void danger(int i, const PanelFighter *f) {   /* out of ki: the game's warning, over the face */
    if (!s_hud[i] || !s_danger || f->health <= 0 || f->ki >= 300.0f) return;
    int fw = s_hud[i]->w, ox = i ? PANEL_W - 8 - fw : 8;
    blit(s_danger, AT(s_danger, 13), HUD_Y + hs(34));
}

void panel_draw(uint32_t *px) {
    static PanelState s;   /* (big) */
    pthread_mutex_lock(&s_mx);
    s = s_state;
    char ti[48], tx[160];
    memcpy(ti, s_title, sizeof ti);
    memcpy(tx, s_text, sizeof tx);
    pthread_mutex_unlock(&s_mx);
    s_px = px;
    int fight = s.running && s.fight, a = s.p[0].id, b = s.p[1].id, pages = combo_pages(&s.p[s_who]);
    if (a < 0 || a > 42) a = 42;
    if (b < 0 || b > 42) b = 42;
    if (s_page >= pages) s_page = 0;
    s_pages = pages;
    s_fight = fight;
    if (s_tab == T_EXTRAS) back(1, &s, 0, 0);
    else if (!fight) back(s_art ? 2 : 0, &s, 0, 0);
    else back(s_tab == T_SKILLS ? 4 : s_tab == T_COMBOS ? 5 : 3, &s, a, b);
    static const char *const tabs[4] = {"FIGHT", "SKILLS", "COMBOS", "EXTRAS"};
    for (int i = 0; i < 4; i++) button(tab_box(i), tabs[i], s_tab == i);
    Box pb = tab_box(4);
    int held = panel_buttons() != 0;
    frame(pb.x, pb.y, pb.w, pb.h, !fight ? RGB(40, 44, 60) : s.paused || held ? RGB(255, 176, 24) : RGB(150, 24, 34), 255);
    text_c(pb.x + 30, pb.w - 60, (float)pb.y + (float)pb.h / 2 - 19, s.paused ? "RESUME" : "PAUSE", 1.25f, fight ? C_WHITE : RGB(120, 124, 140), C_BLACK);
    if (s_tab != T_EXTRAS) {
        if (fight) {
            gauges(0, &s.p[0]);
            gauges(1, &s.p[1]);
            faces(a, b);
            danger(0, &s.p[0]);
            danger(1, &s.p[1]);
            fight_clock(s.time, 620, 88);
        }
        if (fight && s_tab != T_FIGHT) {
            static Img *name[2];
            static int who[2] = {-1, -1};
            for (int i = 0; i < 2; i++) {
                int id = i ? b : a;
                if (who[i] != id) { art_free(name[i]); name[i] = id < 42 ? load_scaled(ART_USA, 125, -1, k_who[id].name, 1.9f, 0) : NULL; who[i] = id; }
                Box w = k_who_box[i];
                frame(w.x, w.y, w.w, w.h, s_who != i ? RGB(24, 28, 50) : i ? RGB(178, 34, 46) : RGB(30, 96, 190), 240);
                if (name[i]) blit(name[i], w.x + (w.w - name[i]->w) / 2, w.y + (w.h - name[i]->h) / 2);
            }
            if (s_tab == T_COMBOS && pages > 1) {
                char n[24];
                snprintf(n, sizeof n, "PAGE %d/%d", s_page + 1, pages);
                button(k_next, n, 0);
            }
        }
        if (!fight && s_tab != T_FIGHT && s.running) {
            fill(140, 440, 960, 150, C_BLACK, 190);
            text_c(160, 920, 496, s_tab == T_SKILLS ? "Start a fight to see the skills" : "Start a fight to see the combos", 1.4f, C_WHITE, C_BLACK);
        }
        if (!fight && (!s_art || !s.running)) {
            text_c(60, 1120, 420, ti, 2.0f, C_GOLD, C_BLACK);
            text_c(60, 1120, 540, tx, 1.2f, C_WHITE, C_BLACK);
        }
        return;
    }
    for (int i = 0; i < 3; i++) button(k_grp[i], k_groups[i].name, s_group == i);
    for (int i = 0; i < k_groups[s_group].n; i++) {
        int ch = k_groups[s_group].first + i;
        if (ch >= cheats_count()) break;
        Box r = row_box(i);
        int v = *cheats_var(ch);
        frame(r.x, r.y, r.w, r.h, v ? RGB(150, 40, 30) : RGB(20, 36, 84), 235);
        text((float)r.x + 56, (float)r.y + 39, cheats_name(ch), 1.15f, C_WHITE, C_BLACK);
        const char *l = cheats_label(ch, v);
        text((float)(r.x + r.w - 56) - text_w(l, 1.15f), (float)r.y + 39, l, 1.15f, v ? C_GOLD : RGB(150, 225, 255), C_BLACK);
    }
}

void panel_touch(int x, int y) {
    for (int i = 0; i < 4; i++)
        if (in(tab_box(i), x, y)) { s_tab = i; return; }
    if (in(tab_box(4), x, y)) {
        if (s_fight) s_press = (now_ms() + 130) | 1;
        return;
    }
    if (s_fight && (s_tab == T_SKILLS || s_tab == T_COMBOS)) {
        for (int i = 0; i < 2; i++)
            if (in(k_who_box[i], x, y)) { s_who = i; s_page = 0; return; }
        if (s_tab == T_COMBOS && y >= k_next.y && y < TAB_Y - 16) s_page = (s_page + 1) % s_pages;   /* (the list itself too) */
    }
    if (s_tab != T_EXTRAS) return;
    for (int i = 0; i < 3; i++)
        if (in(k_grp[i], x, y)) { s_group = i; return; }
    for (int i = 0; i < k_groups[s_group].n; i++) {
        int ch = k_groups[s_group].first + i;
        if (ch < cheats_count() && in(row_box(i), x, y)) {
            int *v = cheats_var(ch);
            *v = (*v + 1) % cheats_values(ch);
            __atomic_store_n(&s_dirty, 1, __ATOMIC_RELEASE);
            return;
        }
    }
}
int panel_dead_zone_check(void) {
    int bad = 0;
    bad += TAB_H < 110 || k_next.h < 110 || tab_box(4).x + tab_box(4).w > PANEL_W;
    for (int i = 0; i < 3; i++) bad += k_grp[i].h < 110;
    Box b = row_box(5);
    return bad + (b.h < 110) + (b.y + b.h > PANEL_H);
}
