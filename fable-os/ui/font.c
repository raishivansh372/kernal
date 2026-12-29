/* Fable OS — TrueType text rendering via stb_truetype with glyph cache */
#include "fui.h"
#include <stdlib.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

static stbtt_fontinfo g_font[2];
static int g_font_ok[2];
static unsigned char *g_font_data[2];

typedef struct {
    int used;
    int cp, size2, bold;
    unsigned char *bmp;
    int w, h, xoff, yoff;
    float adv;
    int has_bmp;
} Glyph;

#define GCACHE 8192
static Glyph g_glyphs[GCACHE];

static int load_file(const char *path, unsigned char **out) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return 0; }
    unsigned char *buf = (unsigned char *)malloc((size_t)n);
    if (!buf) { fclose(f); return 0; }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return 0; }
    fclose(f);
    *out = buf;
    return 1;
}

int font_init(const char *regular, const char *bold) {
    const char *try_reg[] = {
        regular,
        "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/system/fonts/Roboto-Regular.ttf",
        NULL
    };
    const char *try_bold[] = {
        bold,
        "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/system/fonts/Roboto-Bold.ttf",
        NULL
    };
    g_font_ok[0] = g_font_ok[1] = 0;
    for (int i = 0; try_reg[i]; i++) {
        if (!try_reg[i][0]) continue;
        if (load_file(try_reg[i], &g_font_data[0])) {
            if (stbtt_InitFont(&g_font[0], g_font_data[0], stbtt_GetFontOffsetForIndex(g_font_data[0], 0))) {
                g_font_ok[0] = 1;
                break;
            }
            free(g_font_data[0]); g_font_data[0] = NULL;
        }
    }
    if (!g_font_ok[0]) return 0;
    for (int i = 0; try_bold[i]; i++) {
        if (!try_bold[i][0]) continue;
        if (load_file(try_bold[i], &g_font_data[1])) {
            if (stbtt_InitFont(&g_font[1], g_font_data[1], stbtt_GetFontOffsetForIndex(g_font_data[1], 0))) {
                g_font_ok[1] = 1;
                break;
            }
            free(g_font_data[1]); g_font_data[1] = NULL;
        }
    }
    if (!g_font_ok[1]) { // fall back to regular
        g_font_data[1] = g_font_data[0];
        g_font[1] = g_font[0];
        g_font_ok[1] = 1;
    }
    return 1;
}

static float font_scale(int bold, float size) {
    return stbtt_ScaleForPixelHeight(&g_font[bold ? 1 : 0], size);
}

int text_h(float size) { return (int)ceilf(size * 1.28f); }

static Glyph *get_glyph(int cp, float size, int bold) {
    if (!g_font_ok[0]) return NULL;
    int size2 = (int)lroundf(size * 2.0f);
    if (size2 < 4) size2 = 4;
    int bi = bold && g_font_ok[1] ? 1 : 0;
    uint32_t h = (uint32_t)(cp * 2654435761u) ^ (uint32_t)(size2 * 40503u) ^ (uint32_t)(bi * 9781u);
    int idx = (int)(h & (GCACHE - 1));
    for (int probe = 0; probe < 32; probe++) {
        Glyph *g = &g_glyphs[idx];
        if (!g->used) {
            g->used = 1; g->cp = cp; g->size2 = size2; g->bold = bi;
            float sz = size2 * 0.5f;
            float sc = font_scale(bi, sz);
            stbtt_fontinfo *fi = &g_font[bi];
            int adv = 0, lsb = 0;
            stbtt_GetCodepointHMetrics(fi, cp, &adv, &lsb);
            g->adv = adv * sc;
            if (stbtt_FindGlyphIndex(fi, cp)) {
                int w = 0, hh = 0, xo = 0, yo = 0;
                unsigned char *bmp = stbtt_GetCodepointBitmap(fi, sc, sc, cp, &w, &hh, &xo, &yo);
                g->bmp = bmp; g->w = w; g->h = hh; g->xoff = xo; g->yoff = yo;
                g->has_bmp = bmp != NULL;
            }
            return g;
        }
        if (g->cp == cp && g->size2 == size2 && g->bold == bi) return g;
        idx = (idx + 1) & (GCACHE - 1);
    }
    return NULL;
}

// decode one utf8 codepoint, advance pointer
static int utf8_next(const char **ps) {
    const unsigned char *s = (const unsigned char *)*ps;
    int cp = s[0];
    if (cp < 0x80) { (*ps)++; return cp; }
    if ((cp & 0xE0) == 0xC0 && s[1]) { cp = ((cp & 31) << 6) | (s[1] & 63); *ps += 2; return cp; }
    if ((cp & 0xF0) == 0xE0 && s[1] && s[2]) {
        cp = ((cp & 15) << 12) | ((s[1] & 63) << 6) | (s[2] & 63); *ps += 3; return cp;
    }
    if ((cp & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) {
        cp = ((cp & 7) << 18) | ((s[1] & 63) << 12) | ((s[2] & 63) << 6) | (s[3] & 63); *ps += 4; return cp;
    }
    (*ps)++; return '?';
}

int text_w(const char *s, float size, int bold) {
    if (!s || !*s) return 0;
    if (!g_font_ok[0]) return (int)strlen(s) * (int)(size * 0.6f);
    int bi = bold && g_font_ok[1] ? 1 : 0;
    float sc = font_scale(bi, size);
    float w = 0;
    int prev = 0;
    const char *p = s;
    while (*p) {
        int cp = utf8_next(&p);
        Glyph *g = get_glyph(cp, size, bi);
        if (!g) continue;
        w += g->adv;
        if (prev) w += stbtt_GetCodepointKernAdvance(&g_font[bi], prev, cp) * sc;
        prev = cp;
    }
    return (int)lroundf(w);
}

int text_draw(Canvas *c, float x, float y, const char *s, float size, int bold, uint32_t col, int alpha, int align) {
    if (!s || !*s || alpha <= 0) return 0;
    if (!c) return text_w(s, size, bold);
    int total_w = text_w(s, size, bold);
    if (align == 1) x -= total_w * 0.5f;
    else if (align == 2) x -= total_w;
    if (!g_font_ok[0]) return total_w;
    int bi = bold && g_font_ok[1] ? 1 : 0;
    float sc = font_scale(bi, size);
    int ascent = 0, descent = 0, lineGap = 0;
    stbtt_GetFontVMetrics(&g_font[bi], &ascent, &descent, &lineGap);
    float baseline = y + ascent * sc;
    int base_i = (int)lroundf(baseline);
    int sr = (int)(col >> 16) & 255, sg = (int)(col >> 8) & 255, sb = col & 255;
    int ga = alpha * (int)(col >> 24) / 255;
    float pen = x;
    int prev = 0;
    const char *p = s;
    while (*p) {
        int cp = utf8_next(&p);
        Glyph *g = get_glyph(cp, size, bi);
        if (!g) continue;
        if (prev) pen += stbtt_GetCodepointKernAdvance(&g_font[bi], prev, cp) * sc;
        if (g->has_bmp && g->w > 0 && g->h > 0) {
            int gx = (int)lroundf(pen) + g->xoff;
            int gy = base_i + g->yoff;
            for (int yy = 0; yy < g->h; yy++) {
                int dy = gy + yy;
                if (dy < 0 || dy >= c->h) continue;
                const unsigned char *row = g->bmp + (size_t)yy * g->w;
                uint32_t *drow = c->px + (size_t)dy * c->w;
                for (int xx = 0; xx < g->w; xx++) {
                    int a = row[xx];
                    if (!a) continue;
                    int dx = gx + xx;
                    if (dx < 0 || dx >= c->w) continue;
                    int A = a * ga / 255;
                    if (A <= 0) continue;
                    uint32_t *dp = &drow[dx];
                    if (A >= 255) { *dp = 0xFF000000u | ((uint32_t)sr << 16) | ((uint32_t)sg << 8) | (uint32_t)sb; continue; }
                    uint32_t d = *dp; int ia = 256 - A;
                    int R = (sr * A + ((d >> 16) & 255) * ia) >> 8;
                    int G = (sg * A + ((d >> 8) & 255) * ia) >> 8;
                    int B = (sb * A + (d & 255) * ia) >> 8;
                    *dp = 0xFF000000u | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
                }
            }
        }
        pen += g->adv;
        prev = cp;
    }
    return total_w;
}

int text_wrap(Canvas *c, float x, float y, float maxw, float size, int bold, uint32_t col, int alpha,
              const char *s, int maxlines) {
    if (!s || !*s || maxlines <= 0) return 0;
    int line = 0;
    float cy = y;
    const char *p = s;
    char buf[512];
    while (*p && line < maxlines) {
        // grab one line up to newline
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (len >= sizeof(buf)) len = sizeof(buf) - 1;
        memcpy(buf, p, len); buf[len] = 0;
        if (nl) p = nl + 1; else p += strlen(p);
        // wrap words
        const char *q = buf;
        while (*q && line < maxlines) {
            while (*q == ' ') q++;
            if (!*q) break;
            const char *end = q;
            float w = 0;
            char word[256];
            const char *last_fit = NULL;
            while (*end) {
                const char *ws = end;
                while (*end && *end != ' ') end++;
                size_t wl = (size_t)(end - ws);
                if (wl > sizeof(word) - 1) wl = sizeof(word) - 1;
                memcpy(word, ws, wl); word[wl] = 0;
                float ww = (float)text_w(word, size, bold);
                float space = (end != q) ? (float)text_w(" ", size, bold) : 0;
                if (w + space + ww > maxw && end != q) break;
                w += space + ww;
                last_fit = end;
                if (*end == ' ') { end++; }
            }
            if (!last_fit) last_fit = end;
            // measure substring q..last_fit
            size_t l = (size_t)(last_fit - q);
            if (l >= sizeof(buf)) l = sizeof(buf) - 1;
            char linebuf[512];
            memcpy(linebuf, q, l); linebuf[l] = 0;
            if (c) text_draw(c, x, cy, linebuf, size, bold, col, alpha, 0);
            cy += size * 1.32f;
            line++;
            q = last_fit;
            while (*q == ' ') q++;
        }
        if (nl == NULL) break;
    }
    return line;
}
