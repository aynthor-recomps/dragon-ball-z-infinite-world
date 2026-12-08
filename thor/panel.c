/* The bottom screen: the fight's gauges, and the port's extras as touch buttons. */
#include "panel.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "../runtime/ux_font.h"

/* runtime/cheats.c */
int cheats_count(void);
const char *cheats_name(int i);
int cheats_values(int i);
const char *cheats_label(int i, int v);
int *cheats_var(int i);
/* runtime/ux.c */
void ux_settings_save(void);

#define RGB(r, g, b) ((uint32_t)(0xFF000000u | (uint32_t)(b) << 16 | (uint32_t)(g) << 8 | (uint32_t)(r)))
#define C_BG RGB(16, 18, 28)
#define C_CARD RGB(30, 34, 50)
#define C_TRACK RGB(52, 58, 80)
#define C_TEXT RGB(240, 242, 250)
#define C_DIM RGB(160, 168, 190)
#define C_GOLD RGB(255, 170, 40)
#define C_GREEN RGB(70, 205, 110)
#define C_RED RGB(235, 75, 70)
#define C_BLUE RGB(70, 160, 255)
#define C_INK RGB(20, 18, 10)

static pthread_mutex_t s_mx = PTHREAD_MUTEX_INITIALIZER;
static PanelState s_state;
static char s_title[48] = "DRAGON BALL Z", s_text[160] = "Infinite World";
static int s_tab, s_group, s_dirty;

void panel_set(const PanelState *s) { pthread_mutex_lock(&s_mx); s_state = *s; pthread_mutex_unlock(&s_mx); }
void panel_message(const char *title, const char *text) {
    pthread_mutex_lock(&s_mx);
    snprintf(s_title, sizeof s_title, "%s", title);
    snprintf(s_text, sizeof s_text, "%s", text);
    pthread_mutex_unlock(&s_mx);
}
void panel_select_tab(int t) { s_tab = t ? 1 : 0; s_group = t > 1 ? t - 1 : 0; }

/* ------------------------------------------------------------------ the fighters in the game's memory (cheats.c) */
static float rdf(const uint8_t *m, uint32_t a) { float f; memcpy(&f, m + a, 4); return isfinite(f) ? f : 0.0f; }
void panel_step(const uint8_t *m, int fight) {
    PanelState s;
    memset(&s, 0, sizeof s);
    s.running = 1;
    s.fight = fight;
    for (int i = 0; fight && i < 2; i++) {
        uint32_t h = 0x5306e0u + 0x20d0u * (uint32_t)i;
        PanelFighter *f = &s.p[i];
        f->health = rdf(m, h);          f->health_max = rdf(m, h + 4);
        f->ki = rdf(m, h + 0xc);        f->ki_max = rdf(m, h + 0x10);
        f->fatigue = rdf(m, h + 0x18);  f->fatigue_max = rdf(m, h + 0x1c);
        f->fusion = rdf(m, h + 0x268);
    }
    panel_set(&s);
}
void panel_settings_flush(void) {
    if (__atomic_exchange_n(&s_dirty, 0, __ATOMIC_ACQ_REL)) ux_settings_save();
}

/* ------------------------------------------------------------------ drawing */
static uint32_t *s_px;
static void rect(int x, int y, int w, int h, uint32_t c) {
    int x1 = x + w > PANEL_W ? PANEL_W : x + w, y1 = y + h > PANEL_H ? PANEL_H : y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (int j = y; j < y1; j++)
        for (int i = x; i < x1; i++) s_px[j * PANEL_W + i] = c;
}
static int text_w(const char *s, int k) { return (int)strlen(s) * 8 * k; }
static void text(int x, int y, const char *s, int k, uint32_t c) {
    for (; *s; s++, x += 8 * k)
        for (int r = 0; r < 8; r++)
            for (int b = 0; b < 8; b++)
                if (k_ux_font[(unsigned char)*s][r] & (0x80 >> b)) rect(x + b * k, y + r * k, k, k, c);
}
static void text_c(int x, int w, int y, const char *s, int k, uint32_t c) {
    while (k > 2 && text_w(s, k) > w) k--;
    text(x + (w - text_w(s, k)) / 2, y, s, k, c);
}
static float frac(float v, float max) { float f = max > 0 ? v / max : 0; return f < 0 ? 0 : f > 1 ? 1 : f; }
static void bar(int x, int y, int w, int h, float f, uint32_t c, int right) {
    rect(x, y, w, h, C_TRACK);
    int n = (int)((float)w * f + 0.5f);
    rect(right ? x + w - n : x, y, n, h, c);
}

typedef struct { int x, y, w, h; } Box;
static const Box k_tab[2] = {{40, 30, 570, 120}, {630, 30, 570, 120}};
static const Box k_grp[3] = {{40, 180, 373, 110}, {433, 180, 374, 110}, {827, 180, 373, 110}};
static const struct { const char *name; int first, n; } k_groups[3] = {{"GAME", 0, 4}, {"PLAYER 1", 4, 6}, {"PLAYER 2", 10, 6}};
static Box row_box(int i) { return (Box){40, 310 + i * 124, 1160, 112}; }
static int in(Box b, int x, int y) { return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }

static void fighter(int i, const PanelFighter *f) {
    int x = i ? 630 : 40, w = 570, in_w = w - 60, r = i;
    char t[32];
    rect(x, 180, w, 860, C_CARD);
    rect(x, 180, w, 12, i ? C_RED : C_BLUE);
    text_c(x, w, 226, i ? "PLAYER 2" : "PLAYER 1", 6, C_TEXT);
    /* health: 1000 a bar */
    float hb = f->health / 1000.0f;
    text(x + 30, 330, "HEALTH", 4, C_DIM);
    float bars = ceilf(f->health_max / 1000.0f);   /* (whatever the memory holds: 1 to 7) */
    int n = bars >= 7.0f ? 7 : bars > 1.0f ? (int)bars : 1;
    int gap = 10, bw = (in_w - gap * (n - 1)) / n;
    for (int k = 0; k < n; k++) {
        int kk = r ? n - 1 - k : k;
        bar(x + 30 + kk * (bw + gap), 380, bw, 110, frac(hb - (float)k, 1.0f), frac(f->health, f->health_max) < 0.25f ? C_RED : C_GREEN, r);
    }
    snprintf(t, sizeof t, "%d%%", (int)(frac(f->health, f->health_max) * 100.0f + 0.5f));
    text_c(x, w, 512, t, 8, C_TEXT);
    text(x + 30, 620, "KI", 4, C_DIM);
    bar(x + 30, 668, in_w, 80, frac(f->ki, f->ki_max), C_GOLD, r);
    text(x + 30, 790, "FATIGUE", 4, C_DIM);
    float ft = frac(f->fatigue, f->fatigue_max > 0 ? f->fatigue_max : 1000.0f);
    bar(x + 30, 838, in_w, 60, ft, ft > 0.75f ? C_RED : C_BLUE, r);
    if (f->fusion > 0) { rect(x + 30, 938, in_w, 72, C_GOLD); text_c(x + 30, in_w, 958, "POWERED UP", 4, C_INK); }
}

void panel_draw(uint32_t *px) {
    static const char *const tabs[2] = {"FIGHT", "EXTRAS"};
    pthread_mutex_lock(&s_mx);
    PanelState s = s_state;
    char ti[48], tx[160];
    memcpy(ti, s_title, sizeof ti);
    memcpy(tx, s_text, sizeof tx);
    pthread_mutex_unlock(&s_mx);
    s_px = px;
    rect(0, 0, PANEL_W, PANEL_H, C_BG);
    for (int i = 0; i < 2; i++) {
        Box b = k_tab[i];
        rect(b.x, b.y, b.w, b.h, s_tab == i ? C_GOLD : C_CARD);
        text_c(b.x, b.w, b.y + 36, tabs[i], 6, s_tab == i ? C_INK : C_TEXT);
    }
    if (s_tab == 0) {
        if (s.running && s.fight) {
            fighter(0, &s.p[0]);
            fighter(1, &s.p[1]);
            return;
        }
        rect(40, 180, 1160, 860, C_CARD);
        text_c(60, 1120, 470, s.running ? "DRAGON BALL Z" : ti, 8, C_GOLD);
        text_c(60, 1120, 580, s.running ? "The gauges appear in a fight" : tx, 5, C_TEXT);
        return;
    }
    for (int i = 0; i < 3; i++) {
        Box b = k_grp[i];
        rect(b.x, b.y, b.w, b.h, s_group == i ? C_BLUE : C_CARD);
        text_c(b.x, b.w, b.y + 35, k_groups[i].name, 5, C_TEXT);
    }
    for (int i = 0; i < k_groups[s_group].n; i++) {
        int ch = k_groups[s_group].first + i;
        if (ch >= cheats_count()) break;
        Box b = row_box(i);
        int v = *cheats_var(ch);
        rect(b.x, b.y, b.w, b.h, C_CARD);
        rect(b.x, b.y, 12, b.h, v ? C_GOLD : C_TRACK);
        text(b.x + 40, b.y + 40, cheats_name(ch), 4, C_TEXT);
        const char *l = cheats_label(ch, v);
        text(b.x + b.w - 30 - text_w(l, 4), b.y + 40, l, 4, v ? C_GOLD : C_DIM);
    }
}

void panel_touch(int x, int y) {
    for (int i = 0; i < 2; i++)
        if (in(k_tab[i], x, y)) { s_tab = i; return; }
    if (s_tab != 1) return;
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
    for (int i = 0; i < 2; i++) bad += k_tab[i].h < 110;
    for (int i = 0; i < 3; i++) bad += k_grp[i].h < 110;
    Box b = row_box(5);
    return bad + (b.h < 110) + (b.y + b.h > PANEL_H);
}
