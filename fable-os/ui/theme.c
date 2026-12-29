/* Fable OS — wallpapers, frosted glass, palettes */
#include "fable.h"
#include <stdlib.h>
#include <math.h>

Palette g_pal;
static Canvas g_art_base[WALL_COUNT], g_wall[WALL_COUNT], g_blur[WALL_COUNT], g_thumb[WALL_COUNT];
int g_wall_ready[WALL_COUNT];

static const char *g_art_names[WALL_COUNT] = {
    "Aurora", "Sunset", "Ocean", "Rose", "Neon Grid", "Starry Nebula"
};
const char *theme_art_name(int idx) { return (idx >= 0 && idx < WALL_COUNT) ? g_art_names[idx] : "Art"; }

void theme_apply(void) {
    if (g_os.set.dark) {
        g_pal.bg = C(12, 12, 18);
        g_pal.bg2 = C(20, 20, 28);
        g_pal.card = C(32, 32, 42);
        g_pal.card2 = C(44, 44, 56);
        g_pal.text = C(245, 245, 250);
        g_pal.sub = C(152, 154, 168);
        g_pal.sep = CA(255, 255, 255, 30);
        g_pal.accent = C(10, 132, 255);
        g_pal.accent2 = C(94, 92, 230);
        g_pal.fill = CA(255, 255, 255, 24);
        g_pal.key_bg = C(58, 60, 72);
        g_pal.key_text = C(255, 255, 255);
    } else {
        g_pal.bg = C(242, 242, 247);
        g_pal.bg2 = C(255, 255, 255);
        g_pal.card = C(255, 255, 255);
        g_pal.card2 = C(238, 238, 244);
        g_pal.text = C(18, 18, 24);
        g_pal.sub = C(108, 110, 124);
        g_pal.sep = CA(60, 60, 67, 34);
        g_pal.accent = C(0, 122, 255);
        g_pal.accent2 = C(88, 86, 214);
        g_pal.fill = CA(120, 120, 128, 24);
        g_pal.key_bg = C(255, 255, 255);
        g_pal.key_text = C(18, 18, 24);
    }
}

static inline float sat(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

static inline float blob(float u, float v, float cx, float cy, float r) {
    float dx = u - cx, dy = v - cy;
    float t = 1.0f - (dx * dx + dy * dy) / (r * r);
    if (t <= 0) return 0;
    return t * t;
}
static inline void add_glow(float *r, float *g, float *b, float u, float v, float cx, float cy,
                            float rad, float cr, float cg, float cb, float k) {
    float f = blob(u, v, cx, cy, rad) * k;
    *r += cr * f; *g += cg * f; *b += cb * f;
}
static inline float hash2(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}

void theme_art_generate(Canvas *c, int idx) {
    int w = c->w, h = c->h;
    for (int y = 0; y < h; y++) {
        float v = (y + 0.5f) / h;
        for (int x = 0; x < w; x++) {
            float u = (x + 0.5f) / w;
            float R = 0, G = 0, B = 0;
            if (idx == 0) { // Aurora
                R = 8 + 10 * v; G = 10 + 6 * v; B = 30 + 20 * v;
                add_glow(&R, &G, &B, u, v, 0.22f, 0.30f, 0.55f, 120, 60, 235, 0.95f);
                add_glow(&R, &G, &B, u, v, 0.72f, 0.24f, 0.48f, 35, 110, 255, 0.85f);
                add_glow(&R, &G, &B, u, v, 0.84f, 0.78f, 0.42f, 20, 185, 190, 0.6f);
                add_glow(&R, &G, &B, u, v, 0.46f, 0.88f, 0.5f, 225, 55, 145, 0.65f);
                add_glow(&R, &G, &B, u, v, 0.1f, 0.85f, 0.35f, 60, 50, 180, 0.4f);
            } else if (idx == 1) { // Sunset
                uint32_t top = C(28, 12, 62), mid = C(176, 48, 118), bot = C(255, 148, 86);
                uint32_t col;
                if (v < 0.55f) col = col_lerp(top, mid, v / 0.55f);
                else col = col_lerp(mid, bot, sat((v - 0.55f) / 0.45f));
                R = (col >> 16) & 255; G = (col >> 8) & 255; B = col & 255;
                add_glow(&R, &G, &B, u, v, 0.68f, 0.54f, 0.32f, 255, 205, 130, 0.95f);
                float ridge = 0.78f + 0.045f * sinf(u * 13.0f + 1.2f) + 0.02f * sinf(u * 31.0f);
                float k = sat((v - ridge) * 26.0f);
                R = R * (1 - k) + 26 * k; G = G * (1 - k) + 13 * k; B = B * (1 - k) + 38 * k;
            } else if (idx == 2) { // Ocean
                R = 4 + 12 * v; G = 20 + 95 * v; B = 52 + 110 * v;
                add_glow(&R, &G, &B, u, v, 0.25f, 0.25f, 0.5f, 30, 140, 190, 0.55f);
                add_glow(&R, &G, &B, u, v, 0.78f, 0.72f, 0.48f, 20, 200, 210, 0.55f);
                float wave = sinf(u * 11.0f + v * 9.0f) * 0.5f + sinf(u * 23.0f - v * 5.0f) * 0.25f;
                float glint = sat(wave);
                glint = glint * glint * glint * glint;
                R += 150 * glint; G += 210 * glint; B += 220 * glint;
            } else if (idx == 3) { // Rose (pastel pink / lavender, light theme)
                uint32_t top = C(250, 160, 206), bot = C(158, 128, 238);
                uint32_t col = col_lerp(top, bot, v);
                R = (col >> 16) & 255; G = (col >> 8) & 255; B = col & 255;
                add_glow(&R, &G, &B, u, v, 0.24f, 0.28f, 0.50f, 255, 130, 170, 0.20f);
                add_glow(&R, &G, &B, u, v, 0.80f, 0.28f, 0.44f, 110, 150, 255, 0.22f);
                add_glow(&R, &G, &B, u, v, 0.66f, 0.84f, 0.46f, 255, 185, 120, 0.18f);
                add_glow(&R, &G, &B, u, v, 0.08f, 0.86f, 0.40f, 120, 205, 255, 0.18f);
                // soft vignette to keep depth at the edges
                float ex = (u - 0.5f) * 2.0f, ey = (v - 0.5f) * 2.0f;
                float vig = 1.0f - 0.16f * sat(ex * ex + ey * ey - 0.35f);
                R *= vig; G *= vig; B *= vig;
            } else if (idx == 4) { // Neon Grid
                R = 7 + 10 * v; G = 2 + 4 * v; B = 26 + 24 * v;
                add_glow(&R, &G, &B, u, v, 0.5f, 0.52f, 0.45f, 130, 30, 180, 0.7f);
                if (v > 0.52f) {
                    float d = v - 0.52f + 0.045f;
                    float persp = 0.32f / d;
                    float gx = (u - 0.5f) * persp;
                    float fx = fabsf(fmodf(fabsf(gx) * 2.0f, 1.0f) - 0.5f);
                    float fy = fabsf(fmodf(persp * 1.6f, 1.0f) - 0.5f);
                    float lx = sat(1.0f - fx * 14.0f);
                    float ly = sat(1.0f - fy * 12.0f);
                    float fade = sat((v - 0.52f) * 6.0f);
                    R += (255 * lx * 0.75f + 60 * ly) * fade + 0 * ly;
                    G += (60 * lx + 220 * ly) * fade;
                    B += (160 * lx + 255 * ly) * fade;
                }
            } else { // Starry Nebula
                R = 3 + 6 * v; G = 4 + 6 * v; B = 20 + 22 * v;
                add_glow(&R, &G, &B, u, v, 0.32f, 0.42f, 0.5f, 105, 50, 190, 0.8f);
                add_glow(&R, &G, &B, u, v, 0.72f, 0.6f, 0.48f, 25, 120, 200, 0.65f);
                add_glow(&R, &G, &B, u, v, 0.55f, 0.15f, 0.35f, 190, 70, 160, 0.4f);
                float s = hash2(x / 2, y / 2);
                if (s > 0.983f) {
                    float b = (s - 0.983f) / 0.017f;
                    R += 220 * b; G += 225 * b; B += 255 * b;
                }
            }
            int ir = (int)clampf(R, 0, 255), ig = (int)clampf(G, 0, 255), ib = (int)clampf(B, 0, 255);
            c->px[(size_t)y * w + x] = C(ir, ig, ib);
        }
    }
}

void theme_init(void) {
    theme_apply();
    for (int i = 0; i < WALL_COUNT; i++) {
        cv_init(&g_art_base[i], 320, 200);
        cv_init(&g_wall[i], UI_W, UI_H);
        cv_init(&g_blur[i], UI_W, UI_H);
        cv_init(&g_thumb[i], 480, 300);
        theme_art_generate(&g_art_base[i], i);
        g_upscale(&g_thumb[i], &g_art_base[i]);
        g_wall_ready[i] = 0;
    }
}

void theme_ensure_wall(int idx) {
    if (idx < 0 || idx >= WALL_COUNT || g_wall_ready[idx]) return;
    g_upscale(&g_wall[idx], &g_art_base[idx]);
    g_blur_canvas(&g_blur[idx], &g_art_base[idx], 24);
    g_wall_ready[idx] = 1;
}

const Canvas *theme_wallpaper(int idx) {
    idx = clampi(idx, 0, WALL_COUNT - 1);
    theme_ensure_wall(idx);
    return &g_wall[idx];
}
const Canvas *theme_wallpaper_blur(int idx) {
    idx = clampi(idx, 0, WALL_COUNT - 1);
    theme_ensure_wall(idx);
    return &g_blur[idx];
}
const Canvas *theme_thumb(int idx) {
    idx = clampi(idx, 0, WALL_COUNT - 1);
    return &g_thumb[idx];
}
