/* The game's own pictures, read from the player's disc (see art.h).
 * The disc's .AFS archives hold numbered files: #AMT is a list of pictures, #AMB a list of files. A picture is 4-bit or
 * 8-bit with a palette, or 32-bit; its pixels and its palette each come after 32 bytes of the PS2's own header. */
#include "art.h"
#include "thor.h"
#include <fcntl.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int s_fd = -1;
static uint64_t s_afs[2];
static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint32_t u16(const uint8_t *p) { return (uint32_t)(p[0] | p[1] << 8); }
static int rd(void *d, size_t n, uint64_t o) { return pread(s_fd, d, n, (off_t)o) == (ssize_t)n; }

/* a name in an ISO 9660 folder: where it is and its size */
static int lookup(uint32_t lsn, uint32_t size, const char *name, uint32_t *l, uint32_t *n) {
    if (size > 1u << 20) return 0;
    uint8_t *d = malloc(size);
    int ok = 0;
    size_t nl = strlen(name);
    if (d && rd(d, size, (uint64_t)lsn * 2048))
        for (uint32_t o = 0; o + 34 < size && !ok;) {
            uint32_t len = d[o];
            if (!len) { o = (o / 2048 + 1) * 2048; continue; }
            if (o + len > size) break;
            uint32_t k = d[o + 32];
            if (k >= nl && o + 33 + k <= size && !memcmp(d + o + 33, name, nl) && (k == nl || d[o + 33 + nl] == ';')) {
                *l = u32(d + o + 2);
                *n = u32(d + o + 10);
                ok = 1;
            }
            o += len;
        }
    free(d);
    return ok;
}
int art_open(const char *iso) {
    uint8_t pv[2048];
    uint32_t l, n, ul, un;
    s_fd = thor_open(iso);
    if (s_fd < 0) return -1;
    if (rd(pv, 2048, 16 * 2048) && lookup(u32(pv + 158), u32(pv + 166), "USR", &ul, &un)) {
        static const char *const nm[2] = {"DATA_CMN.AFS", "DATA_USA.AFS"};
        for (int i = 0; i < 2; i++) s_afs[i] = lookup(ul, un, nm[i], &l, &n) ? (uint64_t)l * 2048 : 0;
        if (s_afs[0] && s_afs[1]) return 0;
    }
    close(s_fd);
    s_fd = -1;
    return -1;
}

static Img *img(int w, int h) {
    Img *i = malloc(sizeof *i);
    if (!i) return NULL;
    i->w = w;
    i->h = h;
    i->px = calloc((size_t)w * (size_t)h, 4);
    if (!i->px) { free(i); return NULL; }
    return i;
}
void art_free(Img *i) { if (i) { free(i->px); free(i); } }

static uint32_t color(const uint8_t *p) {   /* the PS2's alpha: 128 is solid */
    uint32_t a = p[3] >= 128 ? 255 : (uint32_t)p[3] * 255 / 128;
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | a << 24;
}
static Img *decode(const uint8_t *b, uint32_t n, uint32_t index) {
    if (n < 0x20 || memcmp(b, "#AMT", 4)) return NULL;
    uint32_t cnt = u32(b + 16), tab = u32(b + 20);
    if (index >= cnt || tab > n || (uint64_t)tab + 4ull * cnt > n) return NULL;
    uint32_t p = u32(b + tab + 4 * index);
    if (p > n - 0x30) return NULL;
    uint32_t psm = u32(b + p + 8), w = u16(b + p + 16), h = u16(b + p + 18);
    uint64_t d = (uint64_t)u32(b + p + 20) + 32, c = (uint64_t)u32(b + p + 36) + 32;
    uint64_t bytes = psm == 0x14 ? (uint64_t)w * h / 2 : psm == 0x13 ? (uint64_t)w * h : psm == 0 ? (uint64_t)w * h * 4 : 0;
    uint32_t colors = psm == 0x14 ? 16 : psm == 0x13 ? 256 : 0;
    if (!bytes || w > 1024 || h > 1024 || d + bytes > n || (colors && c + 4ull * colors > n)) return NULL;
    uint32_t pal[256];
    for (uint32_t i = 0; i < colors; i++) {
        uint32_t k = colors == 256 ? (i & ~0x18u) | (i & 8) << 1 | (i & 16) >> 1 : i;   /* (the PS2 keeps 256 colours in 8 x 2 blocks) */
        pal[i] = color(b + c + 4 * k);
    }
    Img *o = img((int)w, (int)h);
    if (!o) return NULL;
    for (uint32_t i = 0; i < w * h; i++)
        o->px[i] = !colors ? color(b + d + 4 * i) : colors == 256 ? pal[b[d + i]] : pal[(b[d + i / 2] >> (i % 2 * 4)) & 15];
    return o;
}
Img *art_load(int afs, int file, int sub, int index) {
    uint8_t e[8];
    if (s_fd < 0 || !rd(e, 8, s_afs[afs]) || memcmp(e, "AFS", 4) || (uint32_t)file >= u32(e + 4) || !rd(e, 8, s_afs[afs] + 8 + 8 * (uint64_t)file)) return NULL;
    uint64_t at = s_afs[afs] + u32(e);
    uint32_t n = u32(e + 4);
    if (n < 32) return NULL;
    if (sub >= 0) {   /* a part of an #AMB */
        uint8_t h[32];
        if (!rd(h, 32, at) || memcmp(h, "#AMB", 4) || (uint32_t)sub >= u32(h + 16) || !rd(e, 8, at + u32(h + 20) + 16 * (uint64_t)sub)) return NULL;
        at += u32(e);
        n = u32(e + 4);
    }
    if (n < 0x60 || n > 8u << 20) return NULL;
    uint8_t *b = malloc(n);
    Img *o = b && rd(b, n, at) ? decode(b, n, (uint32_t)index) : NULL;
    free(b);
    return o;
}

Img *art_crop(const Img *s, int x, int y, int w, int h) {
    if (!s || x < 0 || y < 0 || w < 1 || h < 1 || x + w > s->w || y + h > s->h) return NULL;
    Img *o = img(w, h);
    for (int j = 0; o && j < h; j++) memcpy(o->px + j * w, s->px + (y + j) * s->w + x, (size_t)w * 4);
    return o;
}
/* Catmull-Rom going up, an average going down; colours weighted by their alpha, so that edges keep no halo */
static float kernel(float x) {
    x = fabsf(x);
    return x < 1 ? (1.5f * x - 2.5f) * x * x + 1 : x < 2 ? ((-0.5f * x + 2.5f) * x - 4) * x + 2 : 0;
}
static void pass(const float *src, int sn, float *dst, int dn, int lines, int ss, int ls, int ds, int dls) {
    float r = (float)sn / (float)dn, f = r > 1 ? r : 1;
    for (int i = 0; i < dn; i++) {
        float c = ((float)i + 0.5f) * r - 0.5f;
        int a = (int)ceilf(c - 2 * f), z = (int)floorf(c + 2 * f);
        float sum = 0;
        for (int k = a; k <= z; k++) sum += kernel(((float)k - c) / f);
        for (int l = 0; l < lines; l++)
            for (int q = 0; q < 4; q++) {
                float v = 0;
                for (int k = a; k <= z; k++) v += src[(l * ls + (k < 0 ? 0 : k >= sn ? sn - 1 : k) * ss) * 4 + q] * kernel(((float)k - c) / f);
                dst[(l * dls + i * ds) * 4 + q] = v / sum;
            }
    }
}
Img *art_scale(const Img *s, int w, int h, int flip) {
    if (!s || w < 1 || h < 1) return NULL;
    Img *o = img(w, h);
    float *a = malloc((size_t)s->w * (size_t)s->h * 16), *b = malloc((size_t)w * (size_t)s->h * 16), *c = malloc((size_t)w * (size_t)h * 16);
    if (o && a && b && c) {
        for (int i = 0; i < s->w * s->h; i++) {
            uint32_t p = s->px[i];
            float al = (float)(p >> 24) / 255.0f;
            for (int q = 0; q < 3; q++) a[i * 4 + q] = (float)(p >> (8 * q) & 255) * al;
            a[i * 4 + 3] = al;
        }
        pass(a, s->w, b, w, s->h, 1, s->w, 1, w);
        pass(b, s->h, c, h, w, w, 1, w, 1);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                const float *v = c + (y * w + x) * 4;
                float al = v[3] < 0 ? 0 : v[3] > 1 ? 1 : v[3];
                uint32_t p = (uint32_t)(al * 255 + 0.5f) << 24;
                for (int q = 0; q < 3 && al > 0.002f; q++) {
                    float k = v[q] / al;
                    p |= (uint32_t)(k < 0 ? 0 : k > 255 ? 255 : k + 0.5f) << (8 * q);
                }
                o->px[y * w + (flip ? w - 1 - x : x)] = p;
            }
    }
    free(a); free(b); free(c);
    return o;
}
