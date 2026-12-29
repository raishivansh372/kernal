/* Fable OS — apps: Notes, Clock, Photos, Weather, Calendar, Files, Fable AI */
#include "fable.h"
#include <stdlib.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static void hdr(Canvas *c, const char *title, const char *sub) {
    text_draw(c, 48, 56, title, 40, 1, g_pal.text, 255, 0);
    if (sub) text_draw(c, 48, 104, sub, 17, 0, g_pal.sub, 255, 0);
}
static void chevron_left(Canvas *c, float cx, float cy, float s, uint32_t col, int alpha) {
    g_line(c, cx + s * 0.35f, cy - s, cx - s * 0.35f, cy, s * 0.26f, col, alpha);
    g_line(c, cx - s * 0.35f, cy, cx + s * 0.35f, cy + s, s * 0.26f, col, alpha);
}
static void chevron_right(Canvas *c, float cx, float cy, float s, uint32_t col, int alpha) {
    g_line(c, cx - s * 0.35f, cy - s, cx + s * 0.35f, cy, s * 0.26f, col, alpha);
    g_line(c, cx + s * 0.35f, cy, cx - s * 0.35f, cy + s, s * 0.26f, col, alpha);
}
static void note_title_from_body(const Note *n, char *out, size_t outsz) {
    size_t i = 0;
    while (i + 1 < outsz && n->body[i] && n->body[i] != '\n') { out[i] = n->body[i]; i++; }
    out[i] = 0;
    if (!out[0]) snprintf(out, outsz, "New Note");
}

// ======================= NOTES =======================
#define NOTES_PER_ROW 2
static void notes_card_rect(int idx, float *x, float *y, float *w, float *h) {
    int col = idx % 2, row = idx / 2;
    *w = 578; *h = 148;
    *x = 48 + col * (578 + 20);
    *y = 132 + row * (148 + 18);
    (void)NOTES_PER_ROW;
}
void notes_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    if (a->note_sel < 0) {
        hdr(c, "Notes", "Your ideas, smooth and simple");
        // new note button
        g_fill_rrect_grad(c, UI_W - 48 - 148, 54, 148, 46, 23, C(255, 214, 60), C(255, 196, 30), 255);
        text_draw(c, UI_W - 48 - 74, 66, "+ New Note", 17, 1, C(30, 26, 8), 255, 1);
        for (int i = 0; i < a->note_count && i < 8; i++) {
            float x, y, w, h; notes_card_rect(i, &x, &y, &w, &h);
            Note *n = &a->notes[i];
            char title[64]; note_title_from_body(n, title, sizeof(title));
            g_shadow_rrect(c, x, y, w, h, 24, 8, 35, C(0, 0, 0));
            g_fill_rrect_grad(c, x, y, w, h, 24, g_pal.card, g_pal.card, 255);
            g_stroke_rrect(c, x + 0.5f, y + 0.5f, w - 1, h - 1, 24, 1.2f, g_pal.sep, 220);
            // yellow strip
            g_fill_rrect(c, x + 22, y + 24, 6, 34, 3, C(255, 200, 40), 255);
            text_draw(c, x + 42, y + 22, title, 23, 1, g_pal.text, 255, 0);
            // preview (first 90 chars after title)
            char preview[200];
            const char *nl = strchr(n->body, '\n');
            if (nl) snprintf(preview, sizeof(preview), "%s", nl + 1);
            else preview[0] = 0;
            text_wrap(c, x + 42, y + 62, w - 72, 16, 0, g_pal.sub, 235, preview, 2);
            char tm[48]; time_t tt = n->mtime; struct tm *lt = localtime(&tt);
            strftime(tm, sizeof(tm), "%b %d, %H:%M", lt);
            text_draw(c, x + w - 24, y + h - 30, tm, 13, 0, g_pal.sub, 200, 2);
        }
    } else {
        Note *n = &a->notes[a->note_sel];
        // top nav
        g_fill_rrect(c, 40, 50, 128, 44, 22, g_pal.card, 255);
        chevron_left(c, 66, 72, 9, g_pal.text, 255);
        text_draw(c, 88, 62, "Notes", 18, 1, g_pal.text, 255, 0);
        text_draw(c, UI_W / 2, 60, "Note", 24, 1, g_pal.text, 255, 1);
        g_fill_rrect(c, UI_W - 40 - 120, 50, 120, 44, 22, CA(255, 69, 58, 36), 255);
        text_draw(c, UI_W - 40 - 60, 62, "Delete", 17, 1, C(255, 100, 90), 255, 1);
        int kb = ui_kb_height();
        float bx = 48, by = 118, bw = UI_W - 96, bh = UI_H - by - kb - (kb > 0 ? 18 : 44);
        if (bh < 120) bh = 120;
        g_fill_rrect(c, bx, by, bw, bh, 26, g_pal.card, 255);
        g_stroke_rrect(c, bx + 0.5f, by + 0.5f, bw - 1, bh - 1, 26, 1.2f, g_pal.sep, 220);
        float inner_w = bw - 64;
        int lines = text_wrap(c, bx + 32, by + 26, inner_w, 22, 0, g_pal.text, 255, n->body, 40);
        if (lines == 0 || !n->body[0]) {
            text_draw(c, bx + 32, by + 26, "Tap here to start typing...", 22, 0, g_pal.sub, 220, 0);
        }
        if (!g_os.kb_open) {
            text_draw(c, bx + 32, by + bh - 38, "Tap the note to open the keyboard", 14, 0, g_pal.sub, 200, 0);
        }
    }
}
void notes_handle(float x, float y, int pressed, int released, float dx, float dy) {
    (void)released; (void)dx; (void)dy;
    AppState *a = &g_os.apps;
    if (!pressed) return;
    if (a->note_sel < 0) {
        if (x >= UI_W - 48 - 148 && x <= UI_W - 48 && y >= 54 && y <= 100) {
            if (a->note_count < 24) {
                int idx = a->note_count++;
                memset(&a->notes[idx], 0, sizeof(Note));
                a->notes[idx].mtime = time(NULL);
                a->note_sel = idx;
                g_os.kb_open = 1;
                tw_to(&g_os.kb_p, 1, 0.22, EASE_OUT_CUBIC, g_os.now);
                a->anim_until = g_os.now + 0.25;
            }
            return;
        }
        for (int i = 0; i < a->note_count && i < 8; i++) {
            float cx, cy, cw, ch; notes_card_rect(i, &cx, &cy, &cw, &ch);
            if (x >= cx && x <= cx + cw && y >= cy && y <= cy + ch) {
                a->note_sel = i;
                a->anim_until = g_os.now + 0.12;
                return;
            }
        }
    } else {
        // back button
        if (x >= 40 && x <= 168 && y >= 50 && y <= 94) {
            a->note_sel = -1;
            g_os.kb_open = 0;
            tw_to(&g_os.kb_p, 0, 0.2, EASE_OUT_CUBIC, g_os.now);
            a->anim_until = g_os.now + 0.22;
            return;
        }
        // delete
        if (x >= UI_W - 160 && x <= UI_W - 40 && y >= 50 && y <= 94) {
            for (int i = a->note_sel; i < a->note_count - 1; i++) a->notes[i] = a->notes[i + 1];
            if (a->note_count > 0) a->note_count--;
            a->note_sel = -1;
            g_os.kb_open = 0;
            tw_to(&g_os.kb_p, 0, 0.2, EASE_OUT_CUBIC, g_os.now);
            os_toast("Note deleted");
            a->anim_until = g_os.now + 0.22;
            return;
        }
        int kb = ui_kb_height();
        float bx = 48, by = 118, bw = UI_W - 96, bh = UI_H - by - kb - (kb > 0 ? 18 : 44);
        if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) {
            if (!g_os.kb_open) {
                g_os.kb_open = 1;
                tw_to(&g_os.kb_p, 1, 0.22, EASE_OUT_CUBIC, g_os.now);
                a->anim_until = g_os.now + 0.25;
            }
        }
    }
}

// ======================= CLOCK =======================
void clock_render(Canvas *c) {
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    hdr(c, "Clock", "Live local time & world clocks");
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    time_t tt = ts.tv_sec; struct tm *tm = localtime(&tt);
    float sec = tm->tm_sec + ts.tv_nsec / 1e9f;
    float min = tm->tm_min + sec / 60.0f;
    float hr = (tm->tm_hour % 12) + min / 60.0f;
    // analog card
    float cx = 330, cy = 450, r = 195;
    g_shadow_rrect(c, cx - r - 34, cy - r - 34, 2 * r + 68, 2 * r + 68, 220, 10, 40, C(0, 0, 0));
    g_fill_circle(c, cx, cy, r + 30, g_pal.card, 255);
    g_fill_circle(c, cx, cy, r, g_pal.card2, 255);
    g_stroke_circle(c, cx, cy, r + 30, 2, g_pal.sep, 200);
    for (int i = 0; i < 60; i++) {
        float a = i * (float)M_PI / 30.0f;
        float r0 = (i % 5 == 0) ? r * 0.86f : r * 0.92f, r1 = r * 0.96f;
        float th = (i % 5 == 0) ? 5.0f : 2.0f;
        g_line(c, cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * r1, cy - cosf(a) * r1, th,
               i % 5 == 0 ? g_pal.text : g_pal.sub, i % 5 == 0 ? 240 : 150);
    }
    const char *nums[4] = {"12", "3", "6", "9"};
    for (int i = 0; i < 4; i++) {
        float a = i * (float)M_PI / 2.0f;
        text_draw(c, cx + sinf(a) * r * 0.72f, cy - cosf(a) * r * 0.72f - 22, nums[i], 38, 1, g_pal.text, 255, 1);
    }
    float ha = hr * (float)M_PI / 6.0f, ma = min * (float)M_PI / 30.0f, sa = sec * (float)M_PI / 30.0f;
    g_line(c, cx - sinf(ha) * r * 0.12f, cy + cosf(ha) * r * 0.12f, cx + sinf(ha) * r * 0.48f, cy - cosf(ha) * r * 0.48f, 13, g_pal.text, 255);
    g_line(c, cx - sinf(ma) * r * 0.16f, cy + cosf(ma) * r * 0.16f, cx + sinf(ma) * r * 0.72f, cy - cosf(ma) * r * 0.72f, 8, g_pal.text, 255);
    g_line(c, cx - sinf(sa) * r * 0.20f, cy + cosf(sa) * r * 0.20f, cx + sinf(sa) * r * 0.80f, cy - cosf(sa) * r * 0.80f, 2.6f, C(255, 69, 58), 255);
    g_fill_circle(c, cx, cy, 10, C(255, 149, 0), 255);
    g_fill_circle(c, cx, cy, 4, g_pal.card, 255);
    // digital panel
    char tbuf[16], dbuf[64];
    strftime(tbuf, sizeof(tbuf), "%H:%M", tm);
    strftime(dbuf, sizeof(dbuf), "%A, %B %d", tm);
    text_draw(c, 640, 168, tbuf, 122, 1, g_pal.text, 255, 0);
    text_draw(c, 648, 312, dbuf, 26, 0, g_pal.sub, 255, 0);
    g_fill_rrect(c, 648, 358, 96, 32, 16, CA(52, 199, 89, 50), 255);
    text_draw(c, 696, 365, "LOCAL", 13, 1, C(52, 199, 89), 255, 1);
    // world clocks
    float wx = 648, wy = 420, ww = 560, wh = 300;
    g_fill_rrect(c, wx, wy, ww, wh, 28, g_pal.card, 255);
    g_stroke_rrect(c, wx + 0.5f, wy + 0.5f, ww - 1, wh - 1, 28, 1.2f, g_pal.sep, 200);
    text_draw(c, wx + 28, wy + 22, "World Clock", 19, 1, g_pal.text, 255, 0);
    const char *cities[3] = {"Tokyo", "London", "New York"};
    int offs[3] = {9, 0, -5};
    for (int i = 0; i < 3; i++) {
        time_t t2 = tt + offs[i] * 3600;
        struct tm *g = gmtime(&t2);
        char wb[16]; strftime(wb, sizeof(wb), "%H:%M", g);
        float ry = wy + 64 + i * 74;
        g_fill_circle(c, wx + 44, ry + 26, 22, i == 0 ? C(255, 89, 94) : i == 1 ? C(90, 120, 255) : C(120, 200, 255), 45);
        text_draw(c, wx + 44, ry + 12, wb, 15, 1, g_pal.text, 255, 1);
        text_draw(c, wx + 84, ry + 8, cities[i], 20, 1, g_pal.text, 255, 0);
        char dayn[32]; strftime(dayn, sizeof(dayn), "%a", g);
        text_draw(c, wx + ww - 28, ry + 12, dayn, 16, 0, g_pal.sub, 255, 2);
        text_draw(c, wx + 84, ry + 34, offs[i] == 0 ? "UTC" : (offs[i] > 0 ? "UTC+9" : "UTC-5"), 13, 0, g_pal.sub, 200, 0);
        if (i < 2) g_fill_rect(c, wx + 28, ry + 62, ww - 56, 1, g_pal.sep, 200);
    }
}

// ======================= PHOTOS =======================
static void photo_card_rect(int i, float *x, float *y, float *w, float *h) {
    int col = i % 3, row = i / 3;
    *w = 378; *h = 278;
    *x = 48 + col * (378 + 24);
    *y = 140 + row * (278 + 24);
}
static int photo_back_hit(float x, float y) { return x >= 32 && x <= 170 && y >= 44 && y <= 90; }
void photos_render(Canvas *c) {
    AppState *a = &g_os.apps;
    if (a->photo_sel < 0) {
        g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
        hdr(c, "Photos", "Procedural wallpapers & artwork — no downloads needed");
        for (int i = 0; i < WALL_COUNT; i++) {
            float x, y, w, h; photo_card_rect(i, &x, &y, &w, &h);
            g_shadow_rrect(c, x, y, w, h, 24, 8, 38, C(0, 0, 0));
            g_fill_rrect_grad(c, x, y, w, h, 24, g_pal.card, g_pal.card, 255);
            g_blit_rrect(c, x + 10, y + 10, w - 20, 204, 16, theme_thumb(i), 255);
            text_draw(c, x + 22, y + 228, theme_art_name(i), 20, 1, g_pal.text, 255, 0);
            if (i == g_os.set.wallpaper)
                text_draw(c, x + w - 22, y + 232, "CURRENT", 11, 1, g_pal.accent, 255, 2);
        }
    } else {
        int i = a->photo_sel;
        const Canvas *w = theme_wallpaper(i);
        cv_copy(c, w);
        // dark top/bottom gradients
        g_fill_rect_grad(c, 0, 0, UI_W, 160, CA(0, 0, 0, 150), CA(0, 0, 0, 0), 255);
        g_fill_rect_grad(c, 0, 640, UI_W, 160, CA(0, 0, 0, 0), CA(0, 0, 0, 190), 255);
        g_fill_rrect(c, 32, 44, 142, 46, 23, CA(20, 20, 26, 170), 255);
        chevron_left(c, 60, 67, 9, C(255, 255, 255), 255);
        text_draw(c, 84, 56, "Photos", 18, 1, C(255, 255, 255), 255, 0);
        // title pill
        {
            const char *an = theme_art_name(i);
            float tw = (float)text_w(an, 24, 1) + 64;
            g_fill_rrect(c, UI_W / 2.0f - tw * 0.5f, 630, tw, 46, 23, CA(18, 18, 24, 150), 255);
            text_draw(c, UI_W / 2.0f, 638, an, 24, 1, C(255, 255, 255), 255, 1);
        }
        // prev / next
        g_fill_circle(c, UI_W / 2 - 220, 722, 26, CA(20, 20, 26, 160), 255);
        g_fill_circle(c, UI_W / 2 + 220, 722, 26, CA(20, 20, 26, 160), 255);
        chevron_left(c, UI_W / 2 - 220, 722, 9, C(255, 255, 255), 255);
        chevron_right(c, UI_W / 2 + 220, 722, 9, C(255, 255, 255), 255);
        // set wallpaper button
        g_fill_rrect(c, UI_W / 2 - 120, 696, 240, 52, 26, i == g_os.set.wallpaper ? CA(255, 255, 255, 62) : C(10, 132, 255), 252);
        g_stroke_rrect(c, UI_W / 2 - 119.5f, 696.5f, 239, 51, 26, 1.2f, CA(255, 255, 255, 90), 255);
        text_draw(c, UI_W / 2, 711, i == g_os.set.wallpaper ? "Current Wallpaper" : "Set as Wallpaper", 18, 1, C(255, 255, 255), 255, 1);
    }
}
void photos_handle(float x, float y, int pressed) {
    AppState *a = &g_os.apps;
    if (!pressed) return;
    if (a->photo_sel < 0) {
        for (int i = 0; i < WALL_COUNT; i++) {
            float cx, cy, cw, ch; photo_card_rect(i, &cx, &cy, &cw, &ch);
            if (x >= cx && x <= cx + cw && y >= cy && y <= cy + ch) {
                a->photo_sel = i;
                a->anim_until = g_os.now + 0.15;
                return;
            }
        }
    } else {
        if (photo_back_hit(x, y)) { a->photo_sel = -1; a->anim_until = g_os.now + 0.12; return; }
        if (x >= UI_W / 2 - 120 && x <= UI_W / 2 + 120 && y >= 692 && y <= 752) {
            os_set_wallpaper(a->photo_sel);
            a->anim_until = g_os.now + 0.15;
            return;
        }
        if (y >= 690 && y <= 758) {
            if (x >= UI_W / 2 - 260 && x <= UI_W / 2 - 180) { a->photo_sel = (a->photo_sel + WALL_COUNT - 1) % WALL_COUNT; a->anim_until = g_os.now + 0.12; }
            else if (x >= UI_W / 2 + 180 && x <= UI_W / 2 + 260) { a->photo_sel = (a->photo_sel + 1) % WALL_COUNT; a->anim_until = g_os.now + 0.12; }
        }
    }
}

// ======================= WEATHER =======================
void weather_render(Canvas *c) {
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    hdr(c, "Weather", "Offline demo forecast");
    // hero card
    float x = 48, y = 128, w = UI_W - 96, h = 340;
    g_shadow_rrect(c, x, y, w, h, 34, 12, 45, C(0, 0, 0));
    g_fill_rrect_grad(c, x, y, w, h, 34, C(42, 126, 250), C(96, 176, 255), 255);
    // sun
    float sx = x + w - 190, sy = y + 110;
    g_fill_circle(c, sx, sy, 84, CA(255, 224, 130, 45), 255);
    g_fill_circle(c, sx, sy, 54, C(255, 214, 90), 255);
    // clouds
    g_fill_circle(c, sx - 130, sy + 34, 40, CA(255, 255, 255, 210), 255);
    g_fill_circle(c, sx - 78, sy + 18, 52, CA(255, 255, 255, 235), 255);
    g_fill_circle(c, sx - 18, sy + 44, 36, CA(255, 255, 255, 215), 255);
    g_fill_rrect(c, sx - 170, sy + 34, 176, 46, 23, CA(255, 255, 255, 225), 255);
    text_draw(c, x + 44, y + 38, "QEMU City", 28, 1, C(255, 255, 255), 245, 0);
    text_draw(c, x + 38, y + 78, "26°", 132, 1, C(255, 255, 255), 255, 0);
    text_draw(c, x + 48, y + 238, "Mostly Sunny", 26, 0, C(255, 255, 255), 235, 0);
    text_draw(c, x + 48, y + 278, "H: 29°   L: 18°   Feels like 27°", 19, 0, C(255, 255, 255), 200, 0);
    // hourly card
    float hy = 488, hh = 136;
    g_fill_rrect(c, x, hy, w, hh, 28, g_pal.card, 255);
    g_stroke_rrect(c, x + 0.5f, hy + 0.5f, w - 1, hh - 1, 28, 1.2f, g_pal.sep, 200);
    const char *hours[6] = {"Now", "13", "14", "15", "16", "17"};
    int temps[6] = {26, 27, 28, 28, 27, 25};
    for (int i = 0; i < 6; i++) {
        float cx = x + w * (i + 0.5f) / 6.0f;
        text_draw(c, cx, hy + 18, hours[i], 15, 0, g_pal.sub, 240, 1);
        float sy2 = hy + 58;
        g_fill_circle(c, cx, sy2, 15, i < 4 ? C(255, 204, 60) : C(180, 200, 230), 240);
        if (i >= 4) g_fill_circle(c, cx + 8, sy2 + 6, 11, C(235, 240, 250), 255);
        char tb[8]; snprintf(tb, sizeof(tb), "%d°", temps[i]);
        text_draw(c, cx, hy + 88, tb, 19, 1, g_pal.text, 255, 1);
    }
    // 5-day card
    float fy = 640, fh = 124;
    g_fill_rrect(c, x, fy, w, fh, 28, g_pal.card, 255);
    g_stroke_rrect(c, x + 0.5f, fy + 0.5f, w - 1, fh - 1, 28, 1.2f, g_pal.sep, 200);
    time_t tt = time(NULL);
    const char *days[5] = {"Mon", "Tue", "Wed", "Thu", "Fri"};
    int hi[5] = {29, 28, 27, 30, 28}, lo[5] = {18, 19, 17, 20, 18};
    for (int i = 0; i < 5; i++) {
        time_t t2 = tt + (i + 1) * 86400; struct tm *tm = localtime(&t2);
        char dn[16]; strftime(dn, sizeof(dn), "%a", tm);
        float cx = x + 120 + i * 236;
        text_draw(c, cx, fy + 24, dn[0] ? dn : days[i], 18, 1, g_pal.text, 255, 0);
        g_fill_circle(c, cx + 16, fy + 72, 13, i % 2 ? C(255, 204, 60) : C(180, 200, 230), 235);
        char hb[32]; snprintf(hb, sizeof(hb), "%d° / %d°", hi[i], lo[i]);
        text_draw(c, cx + 44, fy + 60, hb, 18, 0, g_pal.sub, 255, 0);
    }
}

// ======================= CALENDAR =======================
static int days_in_month(int y, int m) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 1 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return d[m];
}
static const char *g_months[12] = {"January", "February", "March", "April", "May", "June",
                                   "July", "August", "September", "October", "November", "December"};
static void cal_grid(float *gx, float *gy, float *cw, float *ch) {
    *gx = 140; *gy = 120; *cw = 1000; *ch = 630;
}
void calendar_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    hdr(c, "Calendar", "Month view");
    float gx, gy, cw, ch; cal_grid(&gx, &gy, &cw, &ch);
    g_fill_rrect(c, gx, gy, cw, ch, 30, g_pal.card, 255);
    g_stroke_rrect(c, gx + 0.5f, gy + 0.5f, cw - 1, ch - 1, 30, 1.2f, g_pal.sep, 200);
    char title[64]; snprintf(title, sizeof(title), "%s %d", g_months[a->cal_m], a->cal_y);
    text_draw(c, gx + cw * 0.5f, gy + 26, title, 34, 1, g_pal.text, 255, 1);
    // prev/next circles
    g_fill_circle(c, gx + 64, gy + 46, 24, g_pal.fill, 255);
    g_fill_circle(c, gx + cw - 64, gy + 46, 24, g_pal.fill, 255);
    chevron_left(c, gx + 64, gy + 46, 9, g_pal.text, 255);
    chevron_right(c, gx + cw - 64, gy + 46, 9, g_pal.text, 255);
    const char *wd[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    float colw = 7.0f;
    for (int i = 0; i < 7; i++) {
        float cx = gx + (i + 0.5f) * (cw / colw);
        text_draw(c, cx, gy + 104, wd[i], 13, 1, i == 0 || i == 6 ? C(255, 90, 85) : g_pal.sub, 235, 1);
    }
    struct tm first; memset(&first, 0, sizeof(first));
    first.tm_year = a->cal_y - 1900; first.tm_mon = a->cal_m; first.tm_mday = 1; first.tm_hour = 12;
    mktime(&first);
    int wday = first.tm_wday;
    int ndays = days_in_month(a->cal_y, a->cal_m);
    time_t tt = time(NULL); struct tm *now = localtime(&tt);
    int today_y = now ? now->tm_year + 1900 : 0, today_m = now ? now->tm_mon : -1, today_d = now ? now->tm_mday : -1;
    float grid_y = gy + 144, rowh = 76;
    for (int d = 1; d <= ndays; d++) {
        int idx = wday + d - 1;
        int col = idx % 7, row = idx / 7;
        float cx = gx + (col + 0.5f) * (cw / colw);
        float cy = grid_y + row * rowh + rowh * 0.5f - 4;
        int is_today = (a->cal_y == today_y && a->cal_m == today_m && d == today_d);
        int is_sel = (a->cal_y == today_y && a->cal_m == today_m && d == a->cal_sel);
        if (is_today) g_fill_circle(c, cx, cy, 27, C(255, 69, 58), 255);
        else if (is_sel) g_fill_circle(c, cx, cy, 27, g_pal.fill, 255);
        char db[8]; snprintf(db, sizeof(db), "%d", d);
        text_draw(c, cx, cy - 14, db, 22, is_today, is_today ? C(255, 255, 255) : g_pal.text, 255, 1);
    }
}
void calendar_handle(float x, float y, int pressed) {
    if (!pressed) return;
    AppState *a = &g_os.apps;
    float gx, gy, cw, ch; cal_grid(&gx, &gy, &cw, &ch);
    if (x >= gx + 32 && x <= gx + 96 && y >= gy + 14 && y <= gy + 78) {
        a->cal_m--; if (a->cal_m < 0) { a->cal_m = 11; a->cal_y--; }
        a->anim_until = g_os.now + 0.1; return;
    }
    if (x >= gx + cw - 96 && x <= gx + cw - 32 && y >= gy + 14 && y <= gy + 78) {
        a->cal_m++; if (a->cal_m > 11) { a->cal_m = 0; a->cal_y++; }
        a->anim_until = g_os.now + 0.1; return;
    }
    if (x < gx || x > gx + cw || y < gy + 134 || y > gy + 144 + 6 * 76) return;
    int col = (int)((x - gx) / (cw / 7.0f));
    int row = (int)((y - (gy + 144)) / 76.0f);
    if (col < 0 || col > 6 || row < 0 || row > 5) return;
    struct tm first; memset(&first, 0, sizeof(first));
    first.tm_year = a->cal_y - 1900; first.tm_mon = a->cal_m; first.tm_mday = 1; first.tm_hour = 12;
    mktime(&first);
    int day = row * 7 + col - first.tm_wday + 1;
    if (day >= 1 && day <= days_in_month(a->cal_y, a->cal_m)) {
        a->cal_sel = day;
        a->anim_until = g_os.now + 0.1;
    }
}

// ======================= FILES =======================
typedef struct { char name[96]; int isdir; long size; } FileEnt;
static int files_load(FileEnt *ents, int max) {
    AppState *a = &g_os.apps;
    const char *path = a->files_path;
    int n = 0;
    strncpy(ents[n].name, "..", sizeof(ents[n].name));
    ents[n].isdir = 1; ents[n].size = 0; n++;
    DIR *d = opendir(path);
    if (!d) return n;
    struct dirent *de;
    while ((de = readdir(d)) && n < max) {
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
        if (de->d_name[0] == '.' && strcmp(path, "/root")) continue; // hide dotfiles except in /root
        char full[512];
        if (!strcmp(path, "/")) snprintf(full, sizeof(full), "/%s", de->d_name);
        else snprintf(full, sizeof(full), "%s/%s", path, de->d_name);
        struct stat st;
        if (stat(full, &st) != 0) continue;
        snprintf(ents[n].name, sizeof(ents[n].name), "%s", de->d_name);
        ents[n].isdir = S_ISDIR(st.st_mode);
        ents[n].size = (long)st.st_size;
        n++;
    }
    closedir(d);
    // insertion sort: dirs first, name asc (skip "..")
    for (int i = 1; i < n; i++) {
        FileEnt key = ents[i]; int j = i - 1;
        while (j >= 0) {
            int swap = 0;
            if (ents[j].name[0] == '.' && ents[j].name[1] == '.' && !ents[j].name[2]) break;
            if (key.name[0] == '.' && key.name[1] == '.' && !key.name[2]) break;
            if (ents[j].isdir != key.isdir) swap = key.isdir > ents[j].isdir;
            else swap = strcasecmp(ents[j].name, key.name) > 0;
            if (!swap) break;
            ents[j + 1] = ents[j]; j--;
        }
        ents[j + 1] = key;
    }
    return n;
}
#define FILES_VISIBLE 10
static void files_row_rect(int row, float *x, float *y, float *w, float *h) {
    *x = 68; *y = 150 + row * 55; *w = UI_W - 136; *h = 50;
}
void files_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    hdr(c, "Files", a->files_path);
    if (a->files_scroll < 0) a->files_scroll = 0;
    FileEnt ents[96];
    int n = files_load(ents, 96);
    int maxscroll = n > FILES_VISIBLE ? n - FILES_VISIBLE : 0;
    if (a->files_scroll > maxscroll) a->files_scroll = maxscroll;
    for (int row = 0; row < FILES_VISIBLE && row + a->files_scroll < n; row++) {
        int i = row + a->files_scroll;
        float x, y, w, h; files_row_rect(row, &x, &y, &w, &h);
        g_fill_rrect(c, x, y, w, h, 16, g_pal.card, 255);
        g_stroke_rrect(c, x + 0.5f, y + 0.5f, w - 1, h - 1, 16, 1.0f, g_pal.sep, 160);
        float ix = x + 16, iy = y + 10;
        if (ents[i].isdir) {
            g_fill_rrect(c, ix + 2, iy + 2, 18, 10, 4, C(90, 170, 255), 255);
            g_fill_rrect(c, ix, iy + 8, 34, 22, 6, C(60, 145, 250), 255);
        } else {
            g_fill_rrect(c, ix + 4, iy + 1, 26, 32, 6, g_pal.card2, 255);
            g_stroke_rrect(c, ix + 4.5f, iy + 1.5f, 25, 31, 6, 1.2f, g_pal.sub, 160);
            g_fill_rect(c, ix + 10, iy + 12, 14, 2, g_pal.sub, 170);
            g_fill_rect(c, ix + 10, iy + 18, 14, 2, g_pal.sub, 170);
            g_fill_rect(c, ix + 10, iy + 24, 9, 2, g_pal.sub, 170);
        }
        text_draw(c, x + 68, y + 13, ents[i].name, 20, 0, g_pal.text, 255, 0);
        if (ents[i].isdir) {
            text_draw(c, x + w - 48, y + 15, ">", 18, 1, g_pal.sub, 220, 2);
        } else {
            char sz[32];
            if (ents[i].size >= 1024) snprintf(sz, sizeof(sz), "%ld KB", ents[i].size / 1024 + 1);
            else snprintf(sz, sizeof(sz), "%ld B", ents[i].size);
            text_draw(c, x + w - 24, y + 16, sz, 15, 0, g_pal.sub, 230, 2);
        }
    }
    // scroll buttons
    if (maxscroll > 0) {
        g_fill_circle(c, UI_W - 44, 240, 24, g_pal.card, 255);
        g_fill_circle(c, UI_W - 44, 700, 24, g_pal.card, 255);
        text_draw(c, UI_W - 44, 226, "^", 22, 1, g_pal.text, 255, 1);
        text_draw(c, UI_W - 44, 686, "v", 22, 1, g_pal.text, 255, 1);
    }
}
void files_handle(float x, float y, int pressed, float dx, float dy) {
    (void)dx; (void)dy;
    AppState *a = &g_os.apps;
    FileEnt ents[96];
    int n = files_load(ents, 96);
    int maxscroll = n > FILES_VISIBLE ? n - FILES_VISIBLE : 0;
    if (pressed && x >= UI_W - 72 && x <= UI_W - 16) {
        if (y >= 212 && y <= 268 && a->files_scroll > 0) { a->files_scroll--; a->anim_until = g_os.now + 0.1; return; }
        if (y >= 672 && y <= 728 && a->files_scroll < maxscroll) { a->files_scroll++; a->anim_until = g_os.now + 0.1; return; }
    }
    if (!pressed) return;
    for (int row = 0; row < FILES_VISIBLE && row + a->files_scroll < n; row++) {
        float rx, ry, rw, rh; files_row_rect(row, &rx, &ry, &rw, &rh);
        if (x >= rx && x <= rx + rw && y >= ry && y <= ry + rh) {
            int i = row + a->files_scroll;
            if (ents[i].isdir) {
                char np[220];
                if (!strcmp(ents[i].name, "..")) {
                    if (!strcmp(a->files_path, "/")) return;
                    strncpy(np, a->files_path, sizeof(np));
                    char *sl = strrchr(np, '/');
                    if (sl) *sl = 0;
                    if (!np[0]) strcpy(np, "/");
                } else if (!strcmp(a->files_path, "/")) {
                    snprintf(np, sizeof(np), "/%s", ents[i].name);
                } else {
                    snprintf(np, sizeof(np), "%s/%s", a->files_path, ents[i].name);
                }
                if (strlen(np) < sizeof(np) - 1) {
                    snprintf(a->files_path, sizeof(a->files_path), "%s", np);
                    a->files_scroll = 0;
                }
            } else {
                char full[400];
                if (!strcmp(a->files_path, "/")) snprintf(full, sizeof(full), "/%s", ents[i].name);
                else snprintf(full, sizeof(full), "%s/%s", a->files_path, ents[i].name);
                os_toast("%s · %ld bytes", full, ents[i].size);
            }
            a->anim_until = g_os.now + 0.12;
            return;
        }
    }
}

// ======================= FABLE AI =======================
static void ai_input_rect(float *y) {
    int kb = ui_kb_height();
    *y = UI_H - kb - (kb > 0 ? 68 : 84);
}
static void ai_arrow_up(Canvas *c, float cx, float cy, uint32_t col) {
    g_line(c, cx, cy + 9, cx, cy - 9, 3.2f, col, 255);
    g_line(c, cx, cy - 9, cx - 7, cy - 2, 3.2f, col, 255);
    g_line(c, cx, cy - 9, cx + 7, cy - 2, 3.2f, col, 255);
}
void ai_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    // header
    icon_draw_fable(c, 74, 74, 24, 255);
    text_draw(c, 110, 50, "Fable AI", 30, 1, g_pal.text, 255, 0);
    text_draw(c, 110, 86, "On-device assistant · private & offline", 15, 0, g_pal.sub, 235, 0);
    g_fill_rect(c, 48, 116, UI_W - 96, 1, g_pal.sep, 200);
    float iy; ai_input_rect(&iy);
    float input_h = 50;
    float area_top = 132, area_bot = iy - 14;
    // messages from bottom up
    float ybot = area_bot;
    float maxw = 620;
    for (int i = a->chat_count - 1; i >= 0; i--) {
        const ChatMsg *m = &a->chat[i];
        float fs = 18, lh = fs * 1.32f;
        int lines = text_wrap(NULL, 0, 0, maxw - 36, fs, 0, 0, 0, m->text, 4);
        if (lines < 1) lines = 1;
        float bh = lines * lh + 22;
        float bw = maxw;
        int tw = text_w(m->text, fs, 0);
        if (tw + 36 < bw) bw = (float)tw + 36;
        if (bw < 110) bw = 110;
        ybot -= bh;
        if (ybot < area_top) break;
        float bx = m->from_user ? (UI_W - 52 - bw) : 94;
        g_shadow_rrect(c, bx, ybot, bw, bh, 22, 4, 24, C(0, 0, 0));
        if (m->from_user) {
            g_fill_rrect_grad(c, bx, ybot, bw, bh, 22, C(10, 132, 255), C(74, 96, 255), 255);
        } else {
            g_fill_rrect(c, bx, ybot, bw, bh, 22, g_pal.card, 255);
            g_stroke_rrect(c, bx + 0.5f, ybot + 0.5f, bw - 1, bh - 1, 22, 1.1f, g_pal.sep, 200);
            if (i == a->chat_count - 1 || a->chat[i - 1].from_user) {
                icon_draw_fable(c, 68, ybot + bh - 22, 15, 255);
            }
        }
        text_wrap(c, bx + 18, ybot + 11, maxw - 36, fs, 0, m->from_user ? C(255, 255, 255) : g_pal.text, 255, m->text, 4);
        ybot -= 10;
    }
    if (a->chat_typing) {
        float bh = 44, bw = 96;
        ybot -= bh;
        float bx = 94;
        g_fill_rrect(c, bx, ybot, bw, bh, 22, g_pal.card, 255);
        for (int d = 0; d < 3; d++) {
            float ph = sinf((float)g_os.now / 140.0f - d * 0.9f);
            int al = 110 + (int)(120 * (ph * 0.5f + 0.5f));
            g_fill_circle(c, bx + 28 + d * 20, ybot + 22, 5.5f, g_pal.sub, al);
        }
    }
    // input bar
    float ix = 48, iw = UI_W - 96;
    g_fill_rrect(c, ix, iy, iw, input_h, 25, g_pal.card, 255);
    g_stroke_rrect(c, ix + 0.5f, iy + 0.5f, iw - 1, input_h - 1, 25, 1.4f, g_os.kb_open ? g_pal.accent : g_pal.sep, 230);
    if (a->chat_in[0]) text_draw(c, ix + 26, iy + 13, a->chat_in, 19, 0, g_pal.text, 255, 0);
    else text_draw(c, ix + 26, iy + 13, "Message Fable...", 19, 0, g_pal.sub, 200, 0);
    // send button
    float sx = ix + iw - 34, sy = iy + input_h * 0.5f;
    int can_send = a->chat_in[0] != 0;
    g_fill_circle(c, sx, sy, 20, can_send ? g_pal.accent : g_pal.fill, 255);
    ai_arrow_up(c, sx, sy, can_send ? C(255, 255, 255) : g_pal.sub);
}
void ai_handle(float x, float y, int pressed) {
    if (!pressed) return;
    AppState *a = &g_os.apps;
    float iy; ai_input_rect(&iy);
    float ix = 48, iw = UI_W - 96;
    if (x >= ix + iw - 58 && x <= ix + iw - 8 && y >= iy && y <= iy + 50) {
        if (a->chat_in[0]) {
            // send via apps_return -> ai_send is private in apps.c; duplicate small logic by calling apps_return
            // apps_return dispatches APP_AI to ai_send (in apps.c)
            extern void apps_return(void);
            apps_return();
            a->anim_until = g_os.now + 0.2;
        }
        return;
    }
    if (x >= ix && x <= ix + iw && y >= iy && y <= iy + 50) {
        if (!g_os.kb_open) {
            g_os.kb_open = 1;
            tw_to(&g_os.kb_p, 1, 0.22, EASE_OUT_CUBIC, g_os.now);
            a->anim_until = g_os.now + 0.25;
        }
    }
}
