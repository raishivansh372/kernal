/* Fable OS — overlays: Control Center, on-screen keyboard, toast, cursor */
#include "fable.h"
#include <stdlib.h>
#include <ctype.h>

// ======================= CONTROL CENTER =======================
#define CC_X 720.0f
#define CC_Y 48.0f
#define CC_W 520.0f
#define CC_H 704.0f

typedef struct {
    const char *label;
    const char *sub;
    int id;        // 0 wifi, 1 bt, 2 airplane, 3 dark, 4 guard, 5 perf
    uint32_t col;
} CcTile;
static const CcTile g_cc_tiles[6] = {
    {"Wi-Fi", "", 0, 0xFF0A84FF},
    {"Bluetooth", "", 1, 0xFF0A84FF},
    {"Airplane", "", 2, 0xFFFF9F0A},
    {"Dark Mode", "", 3, 0xFF5E5CE6},
    {"Guard", "", 4, 0xFF30D158},
    {"Fast Mode", "", 5, 0xFFFF453A},
};
static void cc_tile_rect(int i, float ox, float oy, float *x, float *y, float *w, float *h) {
    int col = i % 3, row = i / 3;
    *w = (CC_W - 72 - 2 * 14) / 3.0f;
    *h = 112.0f;
    *x = ox + 36 + col * (*w + 14);
    *y = oy + 100 + row * (*h + 14);
}
static int cc_tile_on(int id) {
    switch (id) {
        case 0: return g_os.set.wifi && !g_os.set.airplane;
        case 1: return g_os.set.bluetooth && !g_os.set.airplane;
        case 2: return g_os.set.airplane;
        case 3: return g_os.set.dark;
        case 4: return g_os.set.guard_on;
        case 5: return g_os.set.perf_mode;
    }
    return 0;
}
static void cc_tile_icon(Canvas *c, int id, float cx, float cy, uint32_t col) {
    switch (id) {
        case 0: // wifi
            for (int i = 0; i < 3; i++) {
                float r = 6.0f + i * 7.0f;
                g_arc(c, cx, cy + 9, r, 2.6f, -2.36f, -0.78f, col, 255);
            }
            g_fill_circle(c, cx, cy + 9, 3.0f, col, 255);
            break;
        case 1: { // bluetooth rune
            g_line(c, cx, cy - 14, cx, cy + 14, 2.6f, col, 255);
            g_line(c, cx, cy - 14, cx + 8, cy - 6, 2.6f, col, 255);
            g_line(c, cx + 8, cy - 6, cx - 6, cy + 6, 2.6f, col, 255);
            g_line(c, cx, cy + 14, cx + 8, cy + 6, 2.6f, col, 255);
            g_line(c, cx + 8, cy + 6, cx - 6, cy - 6, 2.6f, col, 255);
            break;
        }
        case 2: // airplane (simple delta)
            g_line(c, cx - 13, cy + 2, cx + 14, cy + 2, 3.0f, col, 255);
            g_line(c, cx - 2, cy - 12, cx + 2, cy + 12, 3.0f, col, 255);
            g_line(c, cx - 13, cy - 8, cx - 3, cy - 4, 2.4f, col, 255);
            g_line(c, cx + 5, cy + 6, cx + 14, cy + 10, 2.4f, col, 255);
            break;
        case 3: { // crescent moon
            g_arc(c, cx - 1, cy, 8.0f, 5.2f, 0.72f, 5.56f, col, 255);
            break;
        }
        case 4: { // shield
            g_line(c, cx - 11, cy - 10, cx, cy - 14, 2.6f, col, 255);
            g_line(c, cx, cy - 14, cx + 11, cy - 10, 2.6f, col, 255);
            g_line(c, cx - 11, cy - 10, cx - 10, cy + 4, 2.6f, col, 255);
            g_line(c, cx + 11, cy - 10, cx + 10, cy + 4, 2.6f, col, 255);
            g_line(c, cx - 10, cy + 4, cx, cy + 14, 2.6f, col, 255);
            g_line(c, cx + 10, cy + 4, cx, cy + 14, 2.6f, col, 255);
            g_line(c, cx - 5, cy, cx - 1, cy + 4, 2.4f, col, 255);
            g_line(c, cx - 1, cy + 4, cx + 5, cy - 3, 2.4f, col, 255);
            break;
        }
        case 5: // zap
            g_line(c, cx + 4, cy - 14, cx - 7, cy + 1, 3.0f, col, 255);
            g_line(c, cx - 7, cy + 1, cx + 3, cy + 1, 3.0f, col, 255);
            g_line(c, cx + 3, cy + 1, cx - 4, cy + 14, 3.0f, col, 255);
            break;
    }
}

static void cc_slider_geom(int which, float ox, float oy, float *sx, float *sy, float *sw) {
    *sx = ox + 36;
    *sw = CC_W - 72;
    *sy = oy + (which == 1 ? 366.0f : 452.0f);
}

void cc_render(Canvas *c) {
    float p = clampf(g_os.cc_p.v, 0, 1);
    if (p <= 0.001f) return;
    int scrim = (int)(110 * p);
    g_fill_rect(c, 0, 0, UI_W, UI_H, C(0, 0, 0), scrim);
    float ox = CC_X + (1 - p) * 560.0f;
    float oy = CC_Y - (1 - p) * 20.0f;
    const Canvas *blur = theme_wallpaper_blur(g_os.set.wallpaper);
    g_shadow_rrect(c, ox + 8, oy + 14, CC_W, CC_H, 42, 22, 110, C(0, 0, 0));
    g_blit_rrect_region(c, ox, oy, CC_W, CC_H, 42, blur, ox, oy, CC_W, CC_H, 255);
    g_fill_rrect(c, ox, oy, CC_W, CC_H, 42, g_os.set.dark ? CA(18, 20, 28, 175) : CA(245, 247, 252, 175), 255);
    g_stroke_rrect(c, ox + 0.5f, oy + 0.5f, CC_W - 1, CC_H - 1, 42, 1.4f, CA(255, 255, 255, g_os.set.dark ? 55 : 200), 255);
    // header
    text_draw(c, ox + 36, oy + 32, "Control Center", 27, 1, C(255, 255, 255), 255, 0);
    text_draw(c, ox + CC_W - 36, oy + 40, "Fable OS", 15, 0, CA(255, 255, 255, 190), 255, 2);
    // tiles
    for (int i = 0; i < 6; i++) {
        float x, y, w, h; cc_tile_rect(i, ox, oy, &x, &y, &w, &h);
        const CcTile *t = &g_cc_tiles[i];
        int on = cc_tile_on(t->id);
        uint32_t base = t->col & 0x00FFFFFFu;
        if (on) {
            g_shadow_rrect(c, x, y, w, h, 26, 6, 40, C(0, 0, 0));
            g_fill_rrect_grad(c, x, y, w, h, 26, 0xFF000000u | base, 0xFF000000u | ((base * 8 / 10) & 0xFFFFFF), 255);
            g_stroke_rrect(c, x + 0.6f, y + 0.6f, w - 1.2f, h - 1.2f, 26, 1.2f, CA(255, 255, 255, 60), 255);
            cc_tile_icon(c, t->id, x + 34, y + 36, C(255, 255, 255));
        } else {
            g_fill_rrect(c, x, y, w, h, 26, CA(255, 255, 255, g_os.set.dark ? 28 : 150), 255);
            g_stroke_rrect(c, x + 0.6f, y + 0.6f, w - 1.2f, h - 1.2f, 26, 1.1f, CA(255, 255, 255, 55), 255);
            cc_tile_icon(c, t->id, x + 34, y + 36, CA(255, 255, 255, 215));
        }
        text_draw(c, x + 18, y + h - 34, t->label, 16, 1, C(255, 255, 255), 245, 0);
        if (t->id == 2 && on) text_draw(c, x + 18, y + h - 16, "radios off", 11, 0, CA(255, 255, 255, 190), 0, 0);
    }
    // sliders
    for (int which = 1; which <= 2; which++) {
        float sx, sy, sw; cc_slider_geom(which, ox, oy, &sx, &sy, &sw);
        float v = which == 1 ? g_os.set.brightness / 100.0f : g_os.set.volume / 100.0f;
        text_draw(c, sx, sy, which == 1 ? "Brightness" : "Volume", 15, 1, CA(255, 255, 255, 220), 255, 0);
        char pct[16]; snprintf(pct, sizeof(pct), "%d%%", (int)(v * 100 + 0.5f));
        text_draw(c, sx + sw, sy, pct, 14, 0, CA(255, 255, 255, 190), 255, 2);
        float by = sy + 28;
        g_fill_rrect(c, sx, by, sw, 50, 25, CA(255, 255, 255, 34), 255);
        g_fill_rrect(c, sx + 4, by + 4, (sw - 8) * clampf(v, 0.02f, 1.0f), 42, 21, CA(255, 255, 255, 235), 255);
        // icon on left
        uint32_t ic = C(30, 32, 40);
        if (which == 1) {
            g_fill_circle(c, sx + 34, by + 25, 7, ic, 240);
            for (int k = 0; k < 8; k++) {
                float a = k * (float)M_PI / 4;
                g_line(c, sx + 34 + cosf(a) * 11, by + 25 + sinf(a) * 11, sx + 34 + cosf(a) * 15, by + 25 + sinf(a) * 15, 2.4f, ic, 230);
            }
        } else {
            g_fill_rect(c, sx + 22, by + 21, 7, 8, ic, 240);
            g_fill_circle(c, sx + 31, by + 25, 8, ic, 240);
            g_arc(c, sx + 30, by + 25, 13, 2.4f, 5.2f, 7.3f, ic, 230);
        }
        g_fill_circle(c, sx + 4 + (sw - 8) * clampf(v, 0.02f, 1.0f), by + 25, 21, C(255, 255, 255), 255);
        g_shadow_rrect(c, sx + 4 + (sw - 8) * clampf(v, 0.02f, 1.0f) - 21, by + 25, 42, 2, 1, 4, 30, C(0, 0, 0));
    }
    // wallpaper swatches
    float wy = oy + 538;
    text_draw(c, ox + 36, wy, "Wallpaper", 15, 1, CA(255, 255, 255, 220), 255, 0);
    text_draw(c, ox + CC_W - 36, wy, theme_art_name(g_os.set.wallpaper), 14, 0, CA(255, 255, 255, 190), 255, 2);
    float sw = (CC_W - 72 - 5 * 10) / 6.0f;
    for (int i = 0; i < WALL_COUNT; i++) {
        float sx = ox + 36 + i * (sw + 10), sy = wy + 28;
        g_blit_rrect(c, sx, sy, sw, 46, 12, theme_thumb(i), 255);
        if (i == g_os.set.wallpaper) g_stroke_rrect(c, sx - 2.5f, sy - 2.5f, sw + 5, 51, 14, 3.0f, C(255, 255, 255), 255);
        else g_stroke_rrect(c, sx, sy, sw, 46, 12, 1.0f, CA(255, 255, 255, 70), 255);
    }
    // lock button
    float lx = ox + 36, ly = oy + 632, lw = CC_W - 72, lh = 52;
    g_fill_rrect(c, lx, ly, lw, lh, 26, CA(255, 255, 255, 230), 255);
    text_draw(c, lx + lw * 0.5f, ly + 14, "Lock Screen", 18, 1, C(24, 26, 34), 255, 1);
}

int cc_input(Input *in) {
    if (g_os.cc_p.v <= 0.02f && g_os.cc_p.target < 0.5f) return 0;
    float p = g_os.cc_p.v;
    if (p < 0.5f && !g_os.cc_p.active && g_os.cc_p.target < 0.5f) return 0;
    float ox = CC_X + (1 - clampf(p, 0, 1)) * 560.0f;
    float oy = CC_Y - (1 - clampf(p, 0, 1)) * 20.0f;
    // slider drag
    if (g_os.cc_slider == 1 || g_os.cc_slider == 2) {
        if (in->down) {
            float sx, sy, sw; cc_slider_geom(g_os.cc_slider, ox, oy, &sx, &sy, &sw);
            float v = clampf((in->x - sx) / sw, 0, 1);
            if (g_os.cc_slider == 1) g_os.set.brightness = (int)lroundf(v * 100);
            else g_os.set.volume = (int)lroundf(v * 100);
            return 1;
        }
        g_os.cc_slider = 0;
        return 1;
    }
    if (!in->pressed) return 0;
    if (!g_os.cc_p.active && g_os.cc_p.v < 0.9f) return 0;
    // tap outside panel closes
    if (in->x < ox || in->x > ox + CC_W || in->y < oy || in->y > oy + CC_H) {
        tw_to(&g_os.cc_p, 0, 0.30f, EASE_OUT_CUBIC, g_os.now);
        return 1;
    }
    // tiles
    for (int i = 0; i < 6; i++) {
        float x, y, w, h; cc_tile_rect(i, ox, oy, &x, &y, &w, &h);
        if (in->x >= x && in->x <= x + w && in->y >= y && in->y <= y + h) {
            const CcTile *t = &g_cc_tiles[i];
            switch (t->id) {
                case 0: g_os.set.wifi = !g_os.set.wifi; if (g_os.set.wifi) g_os.set.airplane = 0; os_toast("Wi-Fi %s", g_os.set.wifi ? "On" : "Off"); break;
                case 1: g_os.set.bluetooth = !g_os.set.bluetooth; if (g_os.set.bluetooth) g_os.set.airplane = 0; os_toast("Bluetooth %s", g_os.set.bluetooth ? "On" : "Off"); break;
                case 2: g_os.set.airplane = !g_os.set.airplane; os_toast("Airplane Mode %s", g_os.set.airplane ? "On" : "Off"); break;
                case 3: g_os.set.dark = !g_os.set.dark; theme_apply(); home_rebuild_all(); os_toast("Appearance: %s", g_os.set.dark ? "Dark" : "Light"); break;
                case 4: g_os.set.guard_on = !g_os.set.guard_on; os_toast("Safety Guard: %s", g_os.set.guard_on ? "ON" : "OFF (danger)"); break;
                case 5: g_os.set.perf_mode = !g_os.set.perf_mode; os_toast("Performance: %s", g_os.set.perf_mode ? "Fast" : "Smooth"); break;
            }
            return 1;
        }
    }
    // sliders
    for (int which = 1; which <= 2; which++) {
        float sx, sy, sw; cc_slider_geom(which, ox, oy, &sx, &sy, &sw);
        if (in->x >= sx - 16 && in->x <= sx + sw + 16 && in->y >= sy + 22 && in->y <= sy + 84) {
            g_os.cc_slider = which;
            float v = clampf((in->x - sx) / sw, 0, 1);
            if (which == 1) g_os.set.brightness = (int)lroundf(v * 100);
            else g_os.set.volume = (int)lroundf(v * 100);
            return 1;
        }
    }
    // wallpapers
    {
        float wy = oy + 538;
        float sw = (CC_W - 72 - 5 * 10) / 6.0f;
        for (int i = 0; i < WALL_COUNT; i++) {
            float sx = ox + 36 + i * (sw + 10), sy = wy + 28;
            if (in->x >= sx && in->x <= sx + sw && in->y >= sy && in->y <= sy + 46) {
                os_set_wallpaper(i);
                return 1;
            }
        }
    }
    // lock button
    {
        float lx = ox + 36, ly = oy + 632, lw = CC_W - 72, lh = 52;
        if (in->x >= lx && in->x <= lx + lw && in->y >= ly && in->y <= ly + lh) {
            tw_to(&g_os.cc_p, 0, 0.25f, EASE_OUT_CUBIC, g_os.now);
            os_lock();
            return 1;
        }
    }
    return 1; // swallow clicks inside open CC
}

// ======================= ON-SCREEN KEYBOARD =======================
static int g_kb_layer = 0; // 0 letters, 1 symbols
static double g_kb_shift_t = 0;
static char g_kb_flash = 0;
static double g_kb_flash_t = -100000;

static const char *g_kb_rows[4][10] = {
    {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"},
    {"a", "s", "d", "f", "g", "h", "j", "k", "l", ""},
    {"SHIFT", "z", "x", "c", "v", "b", "n", "m", "BKSP", ""},
    {"NUM", ",", " ", ".", "RET", "", "", "", "", ""}
};
static const char *g_kb_sym[4][10] = {
    {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
    {"-", "/", ":", ";", "(", ")", "$", "&", "@", "\""},
    {"#", ".", ",", "?", "!", "'", "*", "_", "BKSP", ""},
    {"ABC", ",", " ", ".", "RET", "", "", "", "", ""}
};

#define KB_KEY_GAP 7.0f
#define KB_SIDE 10.0f
#define KB_TOOLBAR 42.0f
#define KB_ROW_H 55.0f
#define KB_ROW_GAP 8.0f

static void kb_row_geom(int row, float top, float *y, float *h) {
    *y = top + KB_TOOLBAR + 8 + row * (KB_ROW_H + KB_ROW_GAP);
    *h = KB_ROW_H;
}

// Computes key rectangles for a row. Returns count.
typedef struct { float x, w; const char *label; int special; } KbKey;
static int kb_layout_row(int row, float top, KbKey *keys) {
    float y, h; kb_row_geom(row, top, &y, &h);
    const char *(*lay)[10] = g_kb_layer ? g_kb_sym : g_kb_rows;
    float avail = UI_W - 2 * KB_SIDE;
    int n = 0;
    if (row == 0) {
        float kw = (avail - 9 * KB_KEY_GAP) / 10.0f;
        for (int i = 0; i < 10; i++) {
            KbKey k = {KB_SIDE + i * (kw + KB_KEY_GAP), kw, lay[0][i], 0};
            keys[n++] = k;
        }
    } else if (row == 1) {
        float kw = (avail - 8 * KB_KEY_GAP) / 9.0f;
        float inset = (avail - (kw * 9 + KB_KEY_GAP * 8)) * 0.5f;
        for (int i = 0; i < 9; i++) {
            KbKey k = {KB_SIDE + inset + i * (kw + KB_KEY_GAP), kw, lay[1][i], 0};
            keys[n++] = k;
        }
    } else if (row == 2) {
        int nrow = g_kb_layer ? 9 : 9;
        float kw = 92.0f;
        float midw = (avail - 2 * kw - 2 * KB_KEY_GAP - (nrow - 1) * KB_KEY_GAP) / (nrow - 1);
        // Actually iOS: shift 86, 7 letters, bksp 92 -> total 10 items
        (void)midw;
        float total = avail;
        int letters = 7;
        float lw = (total - kw * 2 - 10 * KB_KEY_GAP) / letters;
        KbKey k0 = {KB_SIDE, kw, lay[2][0], 1};
        keys[n++] = k0;
        float x = KB_SIDE + kw + KB_KEY_GAP;
        for (int i = 0; i < letters; i++) {
            KbKey k = {x, lw, lay[2][1 + i], 0};
            keys[n++] = k;
            x += lw + KB_KEY_GAP;
        }
        KbKey kb = {x, kw, "BKSP", 2};
        keys[n++] = kb;
    } else {
        float y2, h2; kb_row_geom(row, top, &y2, &h2);
        (void)y2; (void)h2;
        float numw = 116.0f, retw = 150.0f;
        float rest = avail - numw - retw - 4 * KB_KEY_GAP;
        KbKey k0 = {KB_SIDE, numw, g_kb_layer ? "ABC" : "?123", 3};
        keys[n++] = k0;
        float x = KB_SIDE + numw + KB_KEY_GAP;
        float comma_w = rest * 0.24f, space_w = rest * 0.52f, dot_w = rest - comma_w - space_w;
        KbKey k1 = {x, comma_w, ",", 0}; keys[n++] = k1;
        x += comma_w + KB_KEY_GAP;
        KbKey k2 = {x, space_w, "space", 0}; keys[n++] = k2;
        x += space_w + KB_KEY_GAP;
        KbKey k3 = {x, dot_w, ".", 0}; keys[n++] = k3;
        x += dot_w + KB_KEY_GAP;
        KbKey k4 = {x, retw, "return", 4}; keys[n++] = k4;
    }
    return n;
}

void keyboard_render(Canvas *c) {
    float p = clampf(g_os.kb_p.v, 0, 1);
    if (p <= 0.001f) return;
    float top = UI_H - KB_HEIGHT * p;
    // background
    g_fill_rect(c, 0, top, UI_W, UI_H - top + 2, g_os.set.dark ? CA(28, 30, 40, 248) : CA(208, 210, 218, 248), 255);
    g_fill_rect(c, 0, top, UI_W, 1.2f, CA(255, 255, 255, g_os.set.dark ? 45 : 200), 255);
    // toolbar
    float ty = top + 3;
    g_fill_rrect(c, UI_W - 138, ty + 4, 124, 32, 16, CA(255, 255, 255, 40), 255);
    text_draw(c, UI_W - 76, ty + 10, "Hide", 16, 1, C(255, 255, 255), 240, 1);
    // down chevron
    g_line(c, UI_W - 36, ty + 16, UI_W - 28, ty + 24, 2.4f, C(255, 255, 255), 230);
    g_line(c, UI_W - 28, ty + 24, UI_W - 20, ty + 16, 2.4f, C(255, 255, 255), 230);
    const char *hint = g_os.app == APP_NOTES ? "Fable Notes" : g_os.app == APP_AI ? "Fable AI" : "Fable Terminal";
    text_draw(c, 22, ty + 11, hint, 15, 1, C(255, 255, 255), 170, 0);
    // rows
    for (int row = 0; row < 4; row++) {
        KbKey keys[12];
        int n = kb_layout_row(row, top, keys);
        float ky, kh; kb_row_geom(row, top, &ky, &kh);
        for (int i = 0; i < n; i++) {
            KbKey *k = &keys[i];
            int is_fn = k->special != 0;
            uint32_t bg;
            uint32_t fg = C(255, 255, 255);
            if (is_fn) {
                if (k->special == 4) { bg = C(10, 132, 255); fg = C(255, 255, 255); }
                else if (k->special == 1 && g_os.shift) { bg = C(255, 255, 255); fg = C(20, 22, 30); }
                else bg = CA(255, 255, 255, 58);
            } else {
                bg = CA(255, 255, 255, 225);
                fg = C(22, 22, 30);
            }
            if (g_kb_flash == (char)(row * 16 + i) && g_os.now - g_kb_flash_t < 110) {
                bg = is_fn ? CA(255, 255, 255, 110) : C(180, 210, 255);
            }
            g_fill_rrect(c, k->x, ky, k->w, kh, 10, bg, 255);
            // subtle bottom shadow line
            g_fill_rect(c, k->x + 6, ky + kh - 2, k->w - 12, 1.2f, CA(0, 0, 0, 48), 255);
            const char *lb = k->label;
            if (k->special == 1 && g_os.shift && !g_kb_layer) lb = "SHIFT";
            if (k->special == 2) {
                // backspace icon
                float cx = k->x + k->w * 0.5f, cy = ky + kh * 0.5f;
                g_line(c, cx - 12, cy, cx - 5, cy - 8, 2.6f, fg, 240);
                g_line(c, cx - 5, cy - 8, cx + 11, cy - 8, 2.6f, fg, 240);
                g_line(c, cx + 11, cy - 8, cx + 11, cy + 8, 2.6f, fg, 240);
                g_line(c, cx - 5, cy + 8, cx + 11, cy + 8, 2.6f, fg, 240);
                g_line(c, cx - 12, cy, cx - 5, cy + 8, 2.6f, fg, 240);
                g_line(c, cx - 1, cy - 3, cx + 6, cy + 4, 2.4f, fg, 240);
                g_line(c, cx + 6, cy - 3, cx - 1, cy + 4, 2.4f, fg, 240);
            } else if (k->special == 1) {
                // shift arrow
                float cx = k->x + k->w * 0.5f, cy = ky + kh * 0.5f;
                g_line(c, cx, cy - 11, cx - 12, cy + 2, 2.8f, fg, 245);
                g_line(c, cx, cy - 11, cx + 12, cy + 2, 2.8f, fg, 245);
                g_line(c, cx, cy - 3, cx, cy + 11, 2.8f, fg, 245);
                g_line(c, cx - 6, cy + 11, cx + 6, cy + 11, 2.8f, fg, 245);
            } else if (!strcmp(lb, "space")) {
                text_draw(c, k->x + k->w * 0.5f, ky + 17, "space", 17, 0, fg, 230, 1);
            } else if (!strcmp(lb, "return")) {
                text_draw(c, k->x + k->w * 0.5f, ky + 16, "return", 18, 1, fg, 250, 1);
            } else if (!strcmp(lb, "?123") || !strcmp(lb, "ABC")) {
                text_draw(c, k->x + k->w * 0.5f, ky + 17, lb, 18, 1, fg, 245, 1);
            } else {
                char one[2] = { (char)toupper((unsigned char)lb[0]), 0 };
                float fs = 30;
                if (g_kb_layer && strlen(lb) == 1) fs = 30;
                const char *disp = lb;
                if (!g_kb_layer && strlen(lb) == 1) {
                    disp = one;
                    if (!g_os.shift) { one[0] = lb[0]; }
                }
                text_draw(c, k->x + k->w * 0.5f, ky + (kh - fs * 0.72f) * 0.5f, disp, fs, 0, fg, 250, 1);
            }
        }
    }
}

int keyboard_input(Input *in) {
    float p = g_os.kb_p.v;
    if (p <= 0.02f) return 0;
    float top = UI_H - KB_HEIGHT * p;
    if (!in->pressed) return 0;
    if (in->y < top - 4) return 0;
    // toolbar hide button
    if (in->y <= top + KB_TOOLBAR) {
        if (in->x >= UI_W - 170) {
            g_os.kb_open = 0;
            tw_to(&g_os.kb_p, 0, 0.22f, EASE_OUT_CUBIC, g_os.now);
            return 1;
        }
        return 0;
    }
    for (int row = 0; row < 4; row++) {
        KbKey keys[12];
        int n = kb_layout_row(row, top, keys);
        float ky, kh; kb_row_geom(row, top, &ky, &kh);
        if (in->y < ky - 3 || in->y > ky + kh + 3) continue;
        for (int i = 0; i < n; i++) {
            KbKey *k = &keys[i];
            if (in->x < k->x || in->x > k->x + k->w) continue;
            g_kb_flash = (char)(row * 16 + i);
            g_kb_flash_t = g_os.now;
            switch (k->special) {
                case 1:
                    g_os.shift = !g_os.shift;
                    g_kb_shift_t = g_os.now;
                    break;
                case 2:
                    apps_backspace();
                    break;
                case 3:
                    g_kb_layer = !g_kb_layer;
                    break;
                case 4:
                    apps_return();
                    break;
                default: {
                    char s[2] = {0, 0};
                    if (!g_kb_layer && strlen(k->label) == 1) {
                        char ch = k->label[0];
                        if (g_os.shift) { ch = (char)toupper((unsigned char)ch); g_os.shift = 0; }
                        s[0] = ch;
                    } else {
                        s[0] = k->label[0];
                    }
                    if (s[0]) apps_text(s);
                    break;
                }
            }
            return 1;
        }
    }
    return 0;
}

// ======================= TOAST =======================
void toast_render(Canvas *c) {
    if (!g_os.toast[0]) return;
    double age = g_os.now - g_os.toast_start;
    if (age > 2800.0) return;
    float p_in = clampf((float)(age / 260.0), 0, 1);
    float p_out = clampf((float)((2750.0 - age) / 220.0), 0, 1);
    float p = fminf(p_in, p_out);
    int ti = (int)(ease_out_cubic(p_in) * 255);
    if (p_out < 1) ti = (int)(ti * ease_out_cubic(p_out));
    float tw = (float)text_w(g_os.toast, 17, 1) + 74;
    if (tw > UI_W - 120) tw = UI_W - 120;
    float x = (UI_W - tw) * 0.5f;
    float y = 30 - (1 - ease_out_cubic(p_in)) * 40;
    g_shadow_rrect(c, x, y, tw, 46, 23, 8, 70, C(0, 0, 0));
    g_fill_rrect(c, x, y, tw, 46, 23, CA(24, 26, 36, 238), ti);
    g_stroke_rrect(c, x + 0.5f, y + 0.5f, tw - 1, 45, 23, 1.2f, CA(255, 255, 255, 46), ti);
    int gcol = 255 * ti / 255;
    g_fill_circle(c, x + 30, y + 23, 11, C(52, 199, 89), gcol);
    g_line(c, x + 25, y + 23, x + 29, y + 27, 2.6f, C(255, 255, 255), gcol);
    g_line(c, x + 29, y + 27, x + 36, y + 19, 2.6f, C(255, 255, 255), gcol);
    text_draw(c, x + 50, y + 13, g_os.toast, 17, 1, C(255, 255, 255), ti, 0);
}

// ======================= CURSOR =======================
void cursor_render(Canvas *c) {
    if (!g_os.pointer_visible && !g_os.pointer_down) return;
    float x = g_os.px, y = g_os.py;
    float r = g_os.pointer_down ? 8.0f : 11.0f;
    g_fill_circle(c, x + 1.5f, y + 2.5f, r + 3.5f, C(0, 0, 0), 80);
    g_fill_circle(c, x, y, r + 2.5f, C(255, 255, 255), 215);
    g_fill_circle(c, x, y, r, g_os.pointer_down ? C(10, 132, 255) : C(30, 32, 42), g_os.pointer_down ? 245 : 230);
    g_stroke_circle(c, x, y, r + 2.5f, 1.5f, C(20, 20, 30), 120);
}
