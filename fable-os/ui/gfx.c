/* Fable OS — software graphics primitives */
#include "fui.h"
#include <stdlib.h>

double mono_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

uint32_t col_lerp(uint32_t a, uint32_t b, float t) {
    t = clampf(t, 0, 1);
    int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255, aa = (a >> 24) & 255;
    int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255, ba = (b >> 24) & 255;
    return CA((int)(ar + (br - ar) * t), (int)(ag + (bg - ag) * t), (int)(ab + (bb - ab) * t),
              (int)(aa + (ba - aa) * t));
}
uint32_t col_alpha(uint32_t c, int a) {
    int aa = (int)(((c >> 24) & 255) * a / 255);
    return (c & 0x00FFFFFFu) | ((uint32_t)(aa & 255) << 24);
}

void cv_init(Canvas *c, int w, int h) {
    c->w = w; c->h = h;
    c->px = (uint32_t *)calloc((size_t)w * h, sizeof(uint32_t));
}
void cv_free(Canvas *c) { free(c->px); c->px = NULL; c->w = c->h = 0; }
void cv_clear(Canvas *c, uint32_t col) {
    size_t n = (size_t)c->w * c->h;
    if ((col & 0x00FFFFFFu) == 0 && (col >> 24) == 0) { memset(c->px, 0, n * 4); return; }
    uint32_t *p = c->px;
    for (size_t i = 0; i < n; i++) p[i] = col;
}
void cv_clear_transparent(Canvas *c) { memset(c->px, 0, (size_t)c->w * c->h * 4); }
void cv_copy(Canvas *dst, const Canvas *src) {
    if (dst->w == src->w && dst->h == src->h) {
        memcpy(dst->px, src->px, (size_t)dst->w * dst->h * 4);
    } else {
        int w = dst->w < src->w ? dst->w : src->w, h = dst->h < src->h ? dst->h : src->h;
        for (int y = 0; y < h; y++) memcpy(dst->px + (size_t)y * dst->w, src->px + (size_t)y * src->w, (size_t)w * 4);
    }
}

void g_blend(Canvas *c, int x, int y, uint32_t col, int a) {
    if (a <= 0 || x < 0 || y < 0 || x >= c->w || y >= c->h) return;
    a = a * (int)(col >> 24) / 255;
    if (a <= 0) return;
    uint32_t *p = &c->px[(size_t)y * c->w + x];
    if (a >= 255) { *p = 0xFF000000u | (col & 0x00FFFFFFu); return; }
    uint32_t d = *p;
    int ia = 256 - a;
    int r = (((col >> 16) & 255) * a + ((d >> 16) & 255) * ia) >> 8;
    int g = (((col >> 8) & 255) * a + ((d >> 8) & 255) * ia) >> 8;
    int b = ((col & 255) * a + (d & 255) * ia) >> 8;
    *p = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static void fill_rect_raw(Canvas *c, int x0, int y0, int x1, int y1, uint32_t col, int a) {
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    if (x0 >= x1 || y0 >= y1) return;
    if (a <= 0) return;
    a = a * (int)(col >> 24) / 255;
    if (a <= 0) return;
    uint32_t rgb = col & 0x00FFFFFFu;
    if (a >= 255) {
        for (int y = y0; y < y1; y++) {
            uint32_t *p = c->px + (size_t)y * c->w + x0;
            int n = x1 - x0;
            while (n--) *p++ = 0xFF000000u | rgb;
        }
        return;
    }
    int ia = 256 - a, sr = (rgb >> 16) & 255, sg = (rgb >> 8) & 255, sb = rgb & 255;
    for (int y = y0; y < y1; y++) {
        uint32_t *p = c->px + (size_t)y * c->w + x0;
        for (int x = x0; x < x1; x++, p++) {
            uint32_t d = *p;
            int r = (sr * a + ((d >> 16) & 255) * ia) >> 8;
            int g = (sg * a + ((d >> 8) & 255) * ia) >> 8;
            int b = (sb * a + (d & 255) * ia) >> 8;
            *p = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        }
    }
}

void g_fill_rect(Canvas *c, float x, float y, float w, float h, uint32_t col, int alpha) {
    fill_rect_raw(c, (int)lroundf(x), (int)lroundf(y), (int)lroundf(x + w), (int)lroundf(y + h), col, alpha);
}

void g_fill_rect_grad(Canvas *c, float fx, float fy, float fw, float fh, uint32_t top, uint32_t bot, int alpha) {
    int x0 = (int)lroundf(fx), y0 = (int)lroundf(fy), x1 = (int)lroundf(fx + fw), y1 = (int)lroundf(fy + fh);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    if (x0 >= x1 || y0 >= y1) return;
    for (int y = y0; y < y1; y++) {
        float t = (y1 - y0 > 1) ? (float)(y - (int)lroundf(fy)) / fmaxf(1.0f, fh - 1) : 0;
        uint32_t col = col_lerp(top, bot, clampf(t, 0, 1));
        fill_rect_raw(c, x0, y, x1, y + 1, col, alpha);
    }
}

static inline float rr_cov(float px, float py, float x, float y, float w, float h, float r) {
    float x0 = x, y0 = y, x1 = x + w, y1 = y + h;
    float dx = 0, dy = 0;
    if (px < x0 + r) dx = x0 + r - px; else if (px > x1 - r) dx = px - (x1 - r);
    if (py < y0 + r) dy = y0 + r - py; else if (py > y1 - r) dy = py - (y1 - r);
    if (dx == 0 && dy == 0) return 1.0f;
    float d = sqrtf(dx * dx + dy * dy);
    return clampf(r - d + 0.5f, 0, 1);
}

static void rrect_impl(Canvas *c, float x, float y, float w, float h, float r, uint32_t top, uint32_t bot, int alpha, int grad) {
    if (w <= 0 || h <= 0 || alpha <= 0) return;
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;
    int x0 = (int)floorf(x), y0 = (int)floorf(y), x1 = (int)ceilf(x + w), y1 = (int)ceilf(y + h);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    for (int py = y0; py < y1; py++) {
        uint32_t col = grad ? col_lerp(top, bot, clampf((py + 0.5f - y) / h, 0, 1)) : top;
        uint32_t *row = c->px + (size_t)py * c->w;
        for (int px = x0; px < x1; px++) {
            float cov = rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, r);
            if (cov <= 0) continue;
            int a = (int)(alpha * cov + 0.5f);
            if (a <= 0) continue;
            int A = a * (int)(col >> 24) / 255;
            if (A <= 0) continue;
            uint32_t *p = &row[px];
            if (A >= 255) { *p = 0xFF000000u | (col & 0x00FFFFFFu); continue; }
            uint32_t d = *p; int ia = 256 - A;
            int R = (((col >> 16) & 255) * A + ((d >> 16) & 255) * ia) >> 8;
            int G = (((col >> 8) & 255) * A + ((d >> 8) & 255) * ia) >> 8;
            int B = ((col & 255) * A + (d & 255) * ia) >> 8;
            *p = 0xFF000000u | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
        }
    }
}

void g_fill_rrect(Canvas *c, float x, float y, float w, float h, float r, uint32_t col, int alpha) {
    rrect_impl(c, x, y, w, h, r, col, col, alpha, 0);
}
void g_fill_rrect_grad(Canvas *c, float x, float y, float w, float h, float r, uint32_t top, uint32_t bot, int alpha) {
    rrect_impl(c, x, y, w, h, r, top, bot, alpha, 1);
}

void g_stroke_rrect(Canvas *c, float x, float y, float w, float h, float r, float t, uint32_t col, int alpha) {
    if (t <= 0 || w <= 0 || h <= 0 || alpha <= 0) return;
    if (r > w * 0.5f) r = w * 0.5f; if (r > h * 0.5f) r = h * 0.5f;
    int x0 = (int)floorf(x - 1), y0 = (int)floorf(y - 1), x1 = (int)ceilf(x + w + 1), y1 = (int)ceilf(y + h + 1);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    float ir = r - t; if (ir < 0) ir = 0;
    for (int py = y0; py < y1; py++) {
        for (int px = x0; px < x1; px++) {
            float co = rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, r);
            if (co <= 0) continue;
            float ci = rr_cov(px + 0.5f, py + 0.5f, x + t, y + t, w - 2 * t, h - 2 * t, ir);
            float cov = co - ci;
            if (cov <= 0) continue;
            g_blend(c, px, py, col, (int)(alpha * cov + 0.5f));
        }
    }
}

void g_shadow_rrect(Canvas *c, float x, float y, float w, float h, float r, float spread, int alpha, uint32_t col) {
    int layers = 6;
    for (int i = layers; i >= 1; i--) {
        float f = (float)i / layers;
        float e = spread * f;
        int a = (int)(alpha * (1 - f * 0.75f) / layers * 1.6f);
        if (a < 1) a = 1;
        g_fill_rrect(c, x - e, y - e + spread * 0.35f, w + 2 * e, h + 2 * e, r + e, col, a);
    }
}

void g_fill_circle(Canvas *c, float cx, float cy, float r, uint32_t col, int alpha) {
    if (r <= 0 || alpha <= 0) return;
    int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1);
    int y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    float rin2 = (r - 0.7f) * (r - 0.7f), rout2 = (r + 0.7f) * (r + 0.7f);
    for (int py = y0; py < y1; py++) {
        float dy = py + 0.5f - cy;
        for (int px = x0; px < x1; px++) {
            float dx = px + 0.5f - cx;
            float d2 = dx * dx + dy * dy;
            if (d2 > rout2) continue;
            float cov = 1.0f;
            if (d2 > rin2) cov = clampf(r - sqrtf(d2) + 0.5f, 0, 1);
            g_blend(c, px, py, col, (int)(alpha * cov + 0.5f));
        }
    }
}

void g_stroke_circle(Canvas *c, float cx, float cy, float r, float t, uint32_t col, int alpha) {
    if (r <= 0 || t <= 0 || alpha <= 0) return;
    float ro = r + t * 0.5f, ri = r - t * 0.5f;
    int x0 = (int)floorf(cx - ro - 1), x1 = (int)ceilf(cx + ro + 1);
    int y0 = (int)floorf(cy - ro - 1), y1 = (int)ceilf(cy + ro + 1);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    for (int py = y0; py < y1; py++) {
        float dy = py + 0.5f - cy;
        for (int px = x0; px < x1; px++) {
            float dx = px + 0.5f - cx;
            float d = sqrtf(dx * dx + dy * dy);
            float cov = clampf(fminf(ro - d, d - ri) + 0.5f, 0, 1);
            if (cov > 0) g_blend(c, px, py, col, (int)(alpha * cov + 0.5f));
        }
    }
}

void g_arc(Canvas *c, float cx, float cy, float r, float t, float a0, float a1, uint32_t col, int alpha) {
    if (r <= 0 || t <= 0 || alpha <= 0 || a1 <= a0) return;
    float ro = r + t * 0.5f, ri = r - t * 0.5f;
    int x0 = (int)floorf(cx - ro - 1), x1 = (int)ceilf(cx + ro + 1);
    int y0 = (int)floorf(cy - ro - 1), y1 = (int)ceilf(cy + ro + 1);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w; if (y1 > c->h) y1 = c->h;
    for (int py = y0; py < y1; py++) {
        float dy = py + 0.5f - cy;
        for (int px = x0; px < x1; px++) {
            float dx = px + 0.5f - cx;
            float d = sqrtf(dx * dx + dy * dy);
            if (d < ri - 0.5f || d > ro + 0.5f) continue;
            float ang = atan2f(dx, -dy);
            while (ang < 0) ang += 2 * (float)M_PI;
            while (ang >= 2 * (float)M_PI) ang -= 2 * (float)M_PI;
            float c0 = a0, c1 = a1;
            while (c0 < 0) { c0 += 2 * (float)M_PI; c1 += 2 * (float)M_PI; }
            float cov = 0;
            float rad = clampf(fminf(ro - d, d - ri) + 0.5f, 0, 1);
            if (ang >= c0 && ang <= c1) cov = rad;
            else if (ang + 2 * (float)M_PI >= c0 && ang + 2 * (float)M_PI <= c1) cov = rad;
            else {
                float da = fminf(fabsf(ang - c0), fabsf(ang - c1));
                if (da < 0.012f) cov = rad * (1 - da / 0.012f);
            }
            if (cov > 0) g_blend(c, px, py, col, (int)(alpha * cov + 0.5f));
        }
    }
}

void g_line(Canvas *c, float x0, float y0, float x1, float y1, float t, uint32_t col, int alpha) {
    if (t <= 0 || alpha <= 0) return;
    float rad = t * 0.5f;
    int bx0 = (int)floorf(fminf(x0, x1) - rad - 1), bx1 = (int)ceilf(fmaxf(x0, x1) + rad + 1);
    int by0 = (int)floorf(fminf(y0, y1) - rad - 1), by1 = (int)ceilf(fmaxf(y0, y1) + rad + 1);
    if (bx0 < 0) bx0 = 0; if (by0 < 0) by0 = 0;
    if (bx1 > c->w) bx1 = c->w; if (by1 > c->h) by1 = c->h;
    float vx = x1 - x0, vy = y1 - y0, len2 = vx * vx + vy * vy;
    for (int py = by0; py < by1; py++) {
        for (int px = bx0; px < bx1; px++) {
            float wx = px + 0.5f - x0, wy = py + 0.5f - y0;
            float h = len2 > 1e-6f ? clampf((wx * vx + wy * vy) / len2, 0, 1) : 0;
            float dx = wx - vx * h, dy = wy - vy * h;
            float d = sqrtf(dx * dx + dy * dy);
            float cov = clampf(rad - d + 0.5f, 0, 1);
            if (cov > 0) g_blend(c, px, py, col, (int)(alpha * cov + 0.5f));
        }
    }
}

static inline void blend_into(Canvas *dst, int x, int y, uint32_t sc, int ga) {
    int sa = (int)(sc >> 24);
    if (sa == 0 || ga <= 0) return;
    int a = sa * ga / 255;
    if (a <= 0) return;
    uint32_t *p = &dst->px[(size_t)y * dst->w + x];
    if (a >= 255) { *p = 0xFF000000u | (sc & 0x00FFFFFFu); return; }
    uint32_t d = *p; int ia = 256 - a;
    int R = (((sc >> 16) & 255) * a + ((d >> 16) & 255) * ia) >> 8;
    int G = (((sc >> 8) & 255) * a + ((d >> 8) & 255) * ia) >> 8;
    int B = ((sc & 255) * a + (d & 255) * ia) >> 8;
    *p = 0xFF000000u | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
}

void g_blit(Canvas *dst, float fx, float fy, float fw, float fh, const Canvas *src, int alpha) {
    if (alpha <= 0 || fw <= 0 || fh <= 0) return;
    int dx0 = (int)lroundf(fx), dy0 = (int)lroundf(fy);
    int dw = (int)lroundf(fw), dh = (int)lroundf(fh);
    int sx0 = 0, sy0 = 0;
    if (dx0 < 0) { sx0 = -dx0; dx0 = 0; }
    if (dy0 < 0) { sy0 = -dy0; dy0 = 0; }
    int ex = (int)lroundf(fx) + dw, ey = (int)lroundf(fy) + dh;
    if (ex > dst->w) ex = dst->w; if (ey > dst->h) ey = dst->h;
    int cw = ex - ((int)lroundf(fx) + sx0 > 0 ? (int)lroundf(fx) + sx0 : 0);
    int ch = ey - ((int)lroundf(fy) + sy0 > 0 ? (int)lroundf(fy) + sy0 : 0);
    if (cw <= 0 || ch <= 0) return;
    // 1:1 fast path
    if (dw == src->w && dh == src->h) {
        int start_x = (int)lroundf(fx) + sx0, start_y = (int)lroundf(fy) + sy0;
        for (int y = 0; y < ch; y++) {
            int sy = start_y + y;
            if (sy < 0 || sy >= src->h || start_y + y >= dst->h) continue;
            uint32_t *drow = dst->px + (size_t)(start_y + y) * dst->w;
            const uint32_t *srow = src->px + (size_t)sy * src->w;
            for (int x = 0; x < cw; x++) {
                int sx = start_x + x;
                if (sx < 0 || sx >= src->w) continue;
                uint32_t sc = srow[sx];
                if (!(sc >> 24)) continue;
                if ((sc >> 24) == 255 && alpha == 255) drow[sx] = 0xFF000000u | (sc & 0x00FFFFFFu);
                else blend_into(dst, sx, start_y + y, sc, alpha);
            }
        }
        return;
    }
    for (int y = dy0; y < ey; y++) {
        float v = ((float)(y - (int)lroundf(fy)) + 0.5f) / (float)dh;
        int sy = clampi((int)(v * src->h), 0, src->h - 1);
        const uint32_t *srow = src->px + (size_t)sy * src->w;
        for (int x = dx0; x < ex; x++) {
            float u = ((float)(x - (int)lroundf(fx)) + 0.5f) / (float)dw;
            int sx = clampi((int)(u * src->w), 0, src->w - 1);
            uint32_t sc = srow[sx];
            if (!(sc >> 24)) continue;
            blend_into(dst, x, y, sc, alpha);
        }
    }
}

void g_blit_rrect_region(Canvas *dst, float fx, float fy, float fw, float fh, float r,
                         const Canvas *src, float sx, float sy, float sw, float sh, int alpha) {
    if (alpha <= 0 || fw <= 0 || fh <= 0) return;
    if (r > fw * 0.5f) r = fw * 0.5f;
    if (r > fh * 0.5f) r = fh * 0.5f;
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy), x1 = (int)ceilf(fx + fw), y1 = (int)ceilf(fy + fh);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
    if (x1 > dst->w) x1 = dst->w; if (y1 > dst->h) y1 = dst->h;
    for (int y = y0; y < y1; y++) {
        float v = (y + 0.5f - fy) / fh;
        int isy = clampi((int)(v * sh + sy), 0, src->h - 1);
        const uint32_t *srow = src->px + (size_t)isy * src->w;
        for (int x = x0; x < x1; x++) {
            float cov = rr_cov(x + 0.5f, y + 0.5f, fx, fy, fw, fh, r);
            if (cov <= 0) continue;
            float u = (x + 0.5f - fx) / fw;
            int isx = clampi((int)(u * sw + sx), 0, src->w - 1);
            uint32_t sc = srow[isx];
            int a = (int)(alpha * cov + 0.5f);
            uint32_t *p = &dst->px[(size_t)y * dst->w + x];
            if (a >= 255) { *p = 0xFF000000u | (sc & 0x00FFFFFFu); continue; }
            uint32_t d = *p; int ia = 256 - a;
            int R = (((sc >> 16) & 255) * a + ((d >> 16) & 255) * ia) >> 8;
            int G = (((sc >> 8) & 255) * a + ((d >> 8) & 255) * ia) >> 8;
            int B = ((sc & 255) * a + (d & 255) * ia) >> 8;
            *p = 0xFF000000u | ((uint32_t)R << 16) | ((uint32_t)G << 8) | (uint32_t)B;
        }
    }
}

void g_blit_rrect(Canvas *dst, float x, float y, float w, float h, float r, const Canvas *src, int alpha) {
    g_blit_rrect_region(dst, x, y, w, h, r, src, 0, 0, (float)src->w, (float)src->h, alpha);
}

void g_tex_rrect_region(Canvas *dst, float x, float y, float w, float h, float r,
                        const Canvas *src, float sx, float sy, float sw, float sh, int alpha) {
    (void)src; (void)sx; (void)sy; (void)sw; (void)sh;
    g_blit_rrect_region(dst, x, y, w, h, r, src, sx, sy, sw, sh, alpha);
}

void g_upscale(Canvas *dst, const Canvas *src) {
    if (dst->w == src->w && dst->h == src->h) { cv_copy(dst, src); return; }
    for (int y = 0; y < dst->h; y++) {
        float fy = ((y + 0.5f) * src->h / dst->h) - 0.5f;
        int y0 = clampi((int)floorf(fy), 0, src->h - 1);
        int y1 = clampi(y0 + 1, 0, src->h - 1);
        float wy = clampf(fy - y0, 0, 1);
        const uint32_t *r0 = src->px + (size_t)y0 * src->w;
        const uint32_t *r1 = src->px + (size_t)y1 * src->w;
        uint32_t *out = dst->px + (size_t)y * dst->w;
        for (int x = 0; x < dst->w; x++) {
            float fx = ((x + 0.5f) * src->w / dst->w) - 0.5f;
            int x0 = clampi((int)floorf(fx), 0, src->w - 1);
            int x1 = clampi(x0 + 1, 0, src->w - 1);
            float wx = clampf(fx - x0, 0, 1);
            uint32_t a = r0[x0], b = r0[x1], c = r1[x0], d = r1[x1];
            int r = (int)((((a >> 16) & 255) * (1 - wx) + ((b >> 16) & 255) * wx) * (1 - wy) +
                          (((c >> 16) & 255) * (1 - wx) + ((d >> 16) & 255) * wx) * wy);
            int g = (int)((((a >> 8) & 255) * (1 - wx) + ((b >> 8) & 255) * wx) * (1 - wy) +
                          (((c >> 8) & 255) * (1 - wx) + ((d >> 8) & 255) * wx) * wy);
            int bl = (int)(((a & 255) * (1 - wx) + (b & 255) * wx) * (1 - wy) +
                           ((c & 255) * (1 - wx) + (d & 255) * wx) * wy);
            out[x] = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
        }
    }
}

void g_blur_canvas(Canvas *dst, const Canvas *src, int radius) {
    int sw = src->w / 8, sh = src->h / 8;
    if (sw < 8) sw = 8; if (sh < 8) sh = 8;
    uint32_t *small = (uint32_t *)calloc((size_t)sw * sh, 4);
    uint32_t *tmp = (uint32_t *)calloc((size_t)sw * sh, 4);
    // downsample (box avg)
    for (int y = 0; y < sh; y++) {
        int sy0 = y * src->h / sh, sy1 = (y + 1) * src->h / sh; if (sy1 <= sy0) sy1 = sy0 + 1;
        for (int x = 0; x < sw; x++) {
            int sx0 = x * src->w / sw, sx1 = (x + 1) * src->w / sw; if (sx1 <= sx0) sx1 = sx0 + 1;
            long r = 0, g = 0, b = 0, n = 0;
            for (int yy = sy0; yy < sy1 && yy < src->h; yy++)
                for (int xx = sx0; xx < sx1 && xx < src->w; xx++) {
                    uint32_t p = src->px[(size_t)yy * src->w + xx];
                    r += (p >> 16) & 255; g += (p >> 8) & 255; b += p & 255; n++;
                }
            if (!n) n = 1;
            small[(size_t)y * sw + x] = 0xFF000000u | ((uint32_t)(r / n) << 16) | ((uint32_t)(g / n) << 8) | (uint32_t)(b / n);
        }
    }
    int rad = radius / 8; if (rad < 1) rad = 1; if (rad > 12) rad = 12;
    for (int pass = 0; pass < 3; pass++) {
        // horizontal
        for (int y = 0; y < sh; y++) {
            for (int x = 0; x < sw; x++) {
                int r = 0, g = 0, b = 0, n = 0;
                for (int k = -rad; k <= rad; k++) {
                    int xx = x + k; if (xx < 0) xx = 0; if (xx >= sw) xx = sw - 1;
                    uint32_t p = small[(size_t)y * sw + xx];
                    r += (p >> 16) & 255; g += (p >> 8) & 255; b += p & 255; n++;
                }
                tmp[(size_t)y * sw + x] = 0xFF000000u | ((uint32_t)(r / n) << 16) | ((uint32_t)(g / n) << 8) | (uint32_t)(b / n);
            }
        }
        // vertical
        for (int y = 0; y < sh; y++) {
            for (int x = 0; x < sw; x++) {
                int r = 0, g = 0, b = 0, n = 0;
                for (int k = -rad; k <= rad; k++) {
                    int yy = y + k; if (yy < 0) yy = 0; if (yy >= sh) yy = sh - 1;
                    uint32_t p = tmp[(size_t)yy * sw + x];
                    r += (p >> 16) & 255; g += (p >> 8) & 255; b += p & 255; n++;
                }
                small[(size_t)y * sw + x] = 0xFF000000u | ((uint32_t)(r / n) << 16) | ((uint32_t)(g / n) << 8) | (uint32_t)(b / n);
            }
        }
    }
    Canvas sc = { small, sw, sh };
    g_upscale(dst, &sc);
    free(small); free(tmp);
}
