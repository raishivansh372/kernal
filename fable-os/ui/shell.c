/* Fable OS — shell: tweens, lock screen, desktop, dock, windows, transitions */
#include "fable.h"
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/reboot.h>
#include <ctype.h>

Os g_os;

static Canvas g_homePage[2], g_dockCache, g_layer, g_appCache;
static int g_home_built = 0;
static int g_dock_style = -1;
static int g_app_dirty = 1;
static int g_anim_this_frame = 0;
static int g_prev_sec = -1;
static int g_lock_drag = 0;
static float g_lock_start_y = 0;
static int g_page_drag = 0;
static float g_page_start_x = 0, g_page_start_pos = 0, g_page_drag_x0 = 0, g_page_drag_y0 = 0;
static float g_page_vel = 0;
static double g_page_drag_t = 0;
static int g_press_widget = -1;
static float g_press_x = 0, g_press_y = 0;
static int g_toast_was_active = 0;

static const int g_dock_apps[4] = {APP_TERMINAL, APP_NOTES, APP_PHOTOS, APP_SETTINGS};

// ---------------- tween ----------------
static float ease_apply(int ease, float t) {
    switch (ease) {
        case EASE_OUT_CUBIC: return ease_out_cubic(t);
        case EASE_IN_OUT: return ease_in_out(t);
        case EASE_OUT_BACK: return ease_out_back(t);
        case EASE_OUT_EXPO: return ease_out_expo(t);
        case EASE_IN_CUBIC: return ease_in_cubic(t);
        default: return t;
    }
}
void tw_set(Tween *t, float v) { t->v = v; t->from = v; t->target = v; t->active = 0; t->t0 = 0; t->dur = 0; }
void tw_to(Tween *t, float target, float dur, int ease, double now) {
    t->from = t->v; t->target = target; t->dur = dur; t->t0 = now; t->ease = ease; t->active = 1;
}
float tw_update(Tween *t, double now) {
    if (!t->active) return t->v;
    float p = t->dur > 0 ? (float)((now - t->t0) / (t->dur * 1000.0)) : 1.0f;
    if (p >= 1.0f) { t->v = t->target; t->active = 0; return t->v; }
    if (p < 0) p = 0;
    t->v = t->from + (t->target - t->from) * ease_apply(t->ease, p);
    return t->v;
}
int tw_active(const Tween *t, double now) { return t->active && now < t->t0 + t->dur * 1000.0; }

int ui_kb_height(void) { return (int)(KB_HEIGHT * g_os.kb_p.v + 0.5f); }

// ---------------- app metadata / layout ----------------
void icon_slot(int page, int idx, float *x, float *y, float *sz) {
    (void)page;
    int col = idx % 5, row = idx / 5;
    *sz = APP_ICON_SIZE;
    *x = 640.0f + (col - 2) * 224.0f - APP_ICON_SIZE * 0.5f;
    *y = 144.0f + row * 224.0f;
}
void dock_slot(int idx, float *x, float *y, float *sz) {
    *sz = 84.0f;
    float cx = 640.0f + (idx - 1.5f) * 150.0f;
    *x = cx - *sz * 0.5f;
    *y = 686.0f;
}

// ---------------- system stats (cached) ----------------
static double g_stats_t = -1;
static char g_stat_uptime[32] = "0s";
static int g_stat_mem_used = 0, g_stat_mem_total = 0;
static void update_stats(double now) {
    if (g_stats_t >= 0 && now - g_stats_t < 1000) return;
    g_stats_t = now;
    FILE *f = fopen("/proc/uptime", "r");
    double up = 0;
    if (f) { if (fscanf(f, "%lf", &up) != 1) up = 0; fclose(f); }
    int s = (int)up;
    if (s >= 3600) snprintf(g_stat_uptime, sizeof(g_stat_uptime), "%dh %dm", s / 3600, (s % 3600) / 60);
    else if (s >= 60) snprintf(g_stat_uptime, sizeof(g_stat_uptime), "%dm %ds", s / 60, s % 60);
    else snprintf(g_stat_uptime, sizeof(g_stat_uptime), "%ds", s);
    long total = 0, avail = 0; char key[64], unit[16]; long val;
    f = fopen("/proc/meminfo", "r");
    if (f) {
        while (fscanf(f, "%63s %ld %15s", key, &val, unit) == 3) {
            if (!strcmp(key, "MemTotal:")) total = val;
            else if (!strcmp(key, "MemAvailable:")) avail = val;
        }
        fclose(f);
    }
    g_stat_mem_total = (int)(total / 1024);
    g_stat_mem_used = (int)((total - avail) / 1024);
}

// ---------------- status bar ----------------
void draw_statusbar(Canvas *c, int on_dark, uint32_t fg, int dim) {
    (void)dim;
    time_t tt = time(NULL); struct tm *tm = localtime(&tt);
    char tb[16]; strftime(tb, sizeof(tb), "%H:%M", tm);
    if (on_dark) text_draw(c, 45, 12, tb, 19, 1, C(0, 0, 0), 110, 0);
    text_draw(c, 44, 11, tb, 19, 1, fg, 245, 0);
    // signal bars
    int bx = UI_W - 158, by = 28;
    for (int i = 0; i < 4; i++) {
        float h = 5 + i * 3.2f;
        g_fill_rrect(c, (float)(bx + i * 6), (float)by - h, 4.2f, h, 1.6f, fg, (int)(245 * fg >> 24 ? 245 : 245));
    }
    // wifi
    float wx = (float)(UI_W - 112), wy = 26.0f;
    for (int i = 0; i < 3; i++) {
        float r = 5.0f + i * 5.0f;
        g_arc(c, wx, wy + 2, r, 2.2f, -0.82f, 0.82f, fg, 235);
    }
    g_fill_circle(c, wx, wy + 1, 2.2f, fg, 240);
    // battery
    float batx = (float)(UI_W - 74), baty = 14.0f;
    g_stroke_rrect(c, batx, baty, 34, 17, 5, 1.8f, fg, 190);
    g_fill_rrect(c, batx + 3, baty + 3, 28 * 0.87f, 11, 2.5f, fg, 230);
    g_fill_rrect(c, batx + 36, baty + 5, 3, 7, 1.5f, fg, 170);
}

// ---------------- widgets / home page content ----------------
static void widget_card(Canvas *c, float x, float y, float w, float h) {
    const Canvas *blur = theme_wallpaper_blur(g_os.set.wallpaper);
    g_blit_rrect_region(c, x, y, w, h, 32, blur, x, y, w, h, 255);
    if (g_os.set.dark) g_fill_rrect(c, x, y, w, h, 32, CA(22, 22, 30, 155), 255);
    else g_fill_rrect(c, x, y, w, h, 32, CA(255, 255, 255, 150), 255);
    if (g_os.set.dark) g_stroke_rrect(c, x + 0.5f, y + 0.5f, w - 1, h - 1, 32, 1.3f, CA(255, 255, 255, 40), 255);
    else g_stroke_rrect(c, x + 0.5f, y + 0.5f, w - 1, h - 1, 32, 1.3f, CA(255, 255, 255, 210), 255);
}
static void widget_rect(int i, float *x, float *y, float *w, float *h) {
    *w = 540; *h = 256;
    *x = (i % 2 == 0) ? 88.0f : 652.0f;
    *y = (i < 2) ? 100.0f : 374.0f;
}

void page_content_render(Canvas *c, int page) {
    if (page == 0) {
        for (int i = 0; i < APP_COUNT; i++) {
            float x, y, sz; icon_slot(0, i, &x, &y, &sz);
            icon_draw(c, i, x, y, sz);
            const char *name = app_name(i);
            text_draw(c, x + sz * 0.5f + 1, y + sz + 11, name, 18, 1, C(0, 0, 0), 120, 1);
            text_draw(c, x + sz * 0.5f, y + sz + 10, name, 18, 1, C(255, 255, 255), 250, 1);
        }
    } else {
        float x, y, w, h;
        // 0: Clock
        widget_rect(0, &x, &y, &w, &h);
        widget_card(c, x, y, w, h);
        text_draw(c, x + 28, y + 22, "CLOCK", 12, 1, g_pal.sub, 255, 0);
        // 1: Weather
        widget_rect(1, &x, &y, &w, &h);
        widget_card(c, x, y, w, h);
        text_draw(c, x + 28, y + 22, "WEATHER", 12, 1, g_pal.sub, 255, 0);
        g_fill_circle(c, x + w - 78, y + 74, 32, C(255, 206, 84), 245);
        g_fill_circle(c, x + w - 118, y + 92, 22, C(245, 248, 255), 235);
        g_fill_circle(c, x + w - 86, y + 86, 28, C(255, 255, 255), 245);
        g_fill_circle(c, x + w - 56, y + 96, 19, C(244, 247, 255), 235);
        text_draw(c, x + 26, y + 64, "26°", 76, 1, g_pal.text, 255, 0);
        text_draw(c, x + 32, y + 162, "Mostly Sunny", 21, 1, g_pal.text, 245, 0);
        text_draw(c, x + 32, y + 198, "QEMU City · H:29° L:18°", 15, 0, g_pal.sub, 240, 0);
        // 2: Fable AI
        widget_rect(2, &x, &y, &w, &h);
        widget_card(c, x, y, w, h);
        icon_draw_fable(c, x + 62, y + 62, 28, 255);
        text_draw(c, x + 104, y + 42, "Fable AI", 24, 1, g_pal.text, 255, 0);
        text_draw(c, x + 104, y + 76, "Your on-device assistant", 15, 0, g_pal.sub, 240, 0);
        text_draw(c, x + 32, y + 122, "Smooth. Fast. Safe-root.", 24, 1, g_pal.text, 250, 0);
        text_draw(c, x + 32, y + 160, "Ask me about your kernel, guard,", 17, 0, g_pal.sub, 240, 0);
        text_draw(c, x + 32, y + 186, "memory or just say hello, Boss.", 17, 0, g_pal.sub, 240, 0);
        g_fill_rrect(c, x + 32, y + 216, 172, 30, 15, g_pal.accent, 230);
        text_draw(c, x + 118, y + 222, "Open Fable AI", 13, 1, C(255, 255, 255), 255, 1);
        // 3: System
        widget_rect(3, &x, &y, &w, &h);
        widget_card(c, x, y, w, h);
        text_draw(c, x + 28, y + 22, "SYSTEM", 12, 1, g_pal.sub, 255, 0);
    }
}

void widgets_dynamic_render(Canvas *c) {
    double now = g_os.now;
    update_stats(now);
    float x, y, w, h;
    // clock widget
    widget_rect(0, &x, &y, &w, &h);
    time_t tt = time(NULL); struct tm *tm = localtime(&tt);
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    char tb[16], db[48];
    strftime(tb, sizeof(tb), "%H:%M", tm);
    strftime(db, sizeof(db), "%A, %d %B", tm);
    text_draw(c, x + 26, y + 58, tb, 68, 1, g_pal.text, 255, 0);
    text_draw(c, x + 30, y + 152, db, 19, 0, g_pal.sub, 245, 0);
    g_fill_rrect(c, x + 30, y + 190, 150, 34, 17, g_pal.fill, 255);
    text_draw(c, x + 105, y + 199, "QEMU virt", 13, 1, g_pal.sub, 255, 1);
    // mini analog
    float cx = x + 428, cy = y + 128, r = 72;
    g_fill_circle(c, cx, cy, r + 3, g_pal.sep, 120);
    g_fill_circle(c, cx, cy, r, g_pal.card, 210);
    for (int i = 0; i < 12; i++) {
        float a = i * (float)M_PI / 6;
        float r0 = i % 3 == 0 ? r * 0.80f : r * 0.88f, r1 = r * 0.95f;
        g_line(c, cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * r1, cy - cosf(a) * r1,
               i % 3 == 0 ? 2.6f : 1.6f, g_pal.text, 220);
    }
    float sec = tm->tm_sec + ts.tv_nsec / 1e9f;
    float min = tm->tm_min + sec / 60.0f;
    float hr = (tm->tm_hour % 12) + min / 60.0f;
    float ha = hr * (float)M_PI / 6, ma = min * (float)M_PI / 30, sa = sec * (float)M_PI / 30;
    g_line(c, cx, cy, cx + sinf(ha) * r * 0.46f, cy - cosf(ha) * r * 0.46f, 5.0f, g_pal.text, 255);
    g_line(c, cx, cy, cx + sinf(ma) * r * 0.68f, cy - cosf(ma) * r * 0.68f, 3.4f, g_pal.text, 255);
    g_line(c, cx, cy, cx + sinf(sa) * r * 0.76f, cy - cosf(sa) * r * 0.76f, 1.8f, C(255, 69, 58), 255);
    g_fill_circle(c, cx, cy, 4.5f, C(255, 149, 0), 255);
    // system widget
    widget_rect(3, &x, &y, &w, &h);
    struct {
        const char *k; char v[48]; uint32_t col;
    } rows[4];
    snprintf(rows[0].v, sizeof(rows[0].v), "%s", g_stat_uptime);
    snprintf(rows[1].v, sizeof(rows[1].v), "%d / %d MB", g_stat_mem_used, g_stat_mem_total);
    rows[2].k = "Kernel"; snprintf(rows[2].v, sizeof(rows[2].v), "7.3.0-Fable");
    rows[3].k = "Safety Guard"; snprintf(rows[3].v, sizeof(rows[3].v), "%s", g_os.set.guard_on ? "ON" : "OFF");
    const char *keys[4] = {"Uptime", "Memory", "Kernel", "Safety Guard"};
    for (int i = 0; i < 4; i++) {
        float ry = y + 66 + i * 44;
        text_draw(c, x + 30, ry, keys[i], 17, 0, g_pal.sub, 245, 0);
        uint32_t col = g_pal.text;
        if (i == 3) col = g_os.set.guard_on ? C(52, 199, 89) : C(255, 120, 110);
        text_draw(c, x + w - 30, ry, rows[i].v, 17, 1, col, 255, 2);
        if (i < 3) g_fill_rect(c, x + 30, ry + 30, w - 60, 1, g_pal.sep, 170);
    }
}

void home_rebuild_all(void) {
    g_home_built = 0;
    g_dock_style = -1;
    g_os.dirty = 1;
}

static void home_ensure_built(void) {
    int style = g_os.set.wallpaper | (g_os.set.dark << 8);
    if (g_dock_style == style && g_home_built) return;
    if (!g_home_built) {
        cv_clear_transparent(&g_homePage[0]);
        page_content_render(&g_homePage[0], 0);
        cv_clear_transparent(&g_homePage[1]);
        page_content_render(&g_homePage[1], 1);
        g_home_built = 1;
    }
    if (g_dock_style != style) {
        cv_clear_transparent(&g_dockCache);
        const Canvas *blur = theme_wallpaper_blur(g_os.set.wallpaper);
        g_blit_rrect_region(&g_dockCache, 0, 0, 640, 104, 38, blur, 320, 676, 640, 104, 255);
        if (g_os.set.dark) g_fill_rrect(&g_dockCache, 0, 0, 640, 104, 38, CA(22, 22, 30, 120), 255);
        else g_fill_rrect(&g_dockCache, 0, 0, 640, 104, 38, CA(255, 255, 255, 130), 255);
        g_stroke_rrect(&g_dockCache, 0.5f, 0.5f, 639, 103, 38, 1.4f, CA(255, 255, 255, g_os.set.dark ? 62 : 220), 255);
        for (int i = 0; i < 4; i++) {
            float x, y, sz; dock_slot(i, &x, &y, &sz);
            icon_draw(&g_dockCache, g_dock_apps[i], x - 320.0f, y - 676.0f, sz);
        }
        g_dock_style = style;
    }
}

void desktop_render(Canvas *c) {
    home_ensure_built();
    cv_copy(c, theme_wallpaper(g_os.set.wallpaper));
    float p = g_os.page.v;
    if (p < 0.999f) g_blit(c, -p * UI_W, 0, UI_W, UI_H, &g_homePage[0], 255);
    if (p > 0.001f) g_blit(c, (1.0f - p) * UI_W, 0, UI_W, UI_H, &g_homePage[1], 255);
    if (p > 0.995f) widgets_dynamic_render(c);
    // page dots
    for (int i = 0; i < 2; i++) {
        float a = clampf(1.0f - fabsf(p - i), 0.35f, 1.0f);
        if (i == (int)lroundf(p)) {
            g_fill_rrect(c, 640 + (i == 0 ? -22 : 6), 648, 16, 7, 3.5f, C(255, 255, 255), (int)(235 * a));
        } else {
            g_fill_circle(c, i == 0 ? 640 - 18 : 640 + 18, 651.5f, 3.5f, C(255, 255, 255), (int)(150 * a));
        }
    }
    g_blit(c, 320, 676, 640, 104, &g_dockCache, 255);
    draw_statusbar(c, 1, C(255, 255, 255), 255);
}

// ---------------- lock screen ----------------
void lock_render(Canvas *c) {
    cv_copy(c, theme_wallpaper(g_os.set.wallpaper));
    g_fill_rect_grad(c, 0, 0, UI_W, 240, CA(0, 0, 0, 80), CA(0, 0, 0, 0), 255);
    g_fill_rect_grad(c, 0, 560, UI_W, 240, CA(0, 0, 0, 0), CA(0, 0, 0, 130), 255);
    draw_statusbar(c, 1, C(255, 255, 255), 255);
    time_t tt = time(NULL); struct tm *tm = localtime(&tt);
    char clock[16], date[64];
    strftime(clock, sizeof(clock), "%H:%M", tm);
    strftime(date, sizeof(date), "%A, %d %B", tm);
    text_draw(c, UI_W / 2.0f, 96, clock, 152, 1, C(0, 0, 0), 85, 1);
    text_draw(c, UI_W / 2.0f, 92, clock, 152, 1, C(255, 255, 255), 255, 1);
    text_draw(c, UI_W / 2.0f, 264, date, 28, 0, C(255, 255, 255), 235, 1);
    // weather pill
    float chipw = 372, chx = (UI_W - chipw) * 0.5f, chy = 328;
    g_fill_rrect(c, chx, chy, chipw, 54, 27, CA(255, 255, 255, 34), 255);
    g_stroke_rrect(c, chx + 0.5f, chy + 0.5f, chipw - 1, 53, 27, 1.2f, CA(255, 255, 255, 50), 255);
    g_fill_circle(c, chx + 36, chy + 27, 10, C(255, 212, 92), 245);
    text_draw(c, chx + 58, chy + 15, "26°  Mostly Sunny · QEMU City", 19, 1, C(255, 255, 255), 242, 0);
    // notification card
    float nx = 290, ny = 436, nw = 700, nh = 128;
    const Canvas *blur = theme_wallpaper_blur(g_os.set.wallpaper);
    g_blit_rrect_region(c, nx, ny, nw, nh, 30, blur, nx, ny, nw, nh, 250);
    g_fill_rrect(c, nx, ny, nw, nh, 30, CA(20, 22, 32, 150), 255);
    g_stroke_rrect(c, nx + 0.5f, ny + 0.5f, nw - 1, nh - 1, 30, 1.2f, CA(255, 255, 255, 55), 255);
    icon_draw_fable(c, nx + 56, ny + 54, 26, 255);
    text_draw(c, nx + 96, ny + 28, "FABLE OS", 15, 1, C(255, 255, 255), 220, 0);
    text_draw(c, nx + nw - 28, ny + 28, "now", 15, 0, C(255, 255, 255), 170, 2);
    text_draw(c, nx + 96, ny + 54, "Welcome home, Boss.", 23, 1, C(255, 255, 255), 255, 0);
    text_draw(c, nx + 96, ny + 88, "Slide up to unlock - root ready from first boot.", 16, 0, C(255, 255, 255), 225, 0);
    // slide hint
    float bob = sinf((float)g_os.now / 420.0f) * 4.0f;
    text_draw(c, UI_W / 2.0f, 668, "Slide up to unlock", 19, 1, C(255, 255, 255), 215, 1);
    g_line(c, UI_W / 2.0f - 13, 730 + bob, UI_W / 2.0f, 716 + bob, 3.6f, C(255, 255, 255), 230);
    g_line(c, UI_W / 2.0f, 716 + bob, UI_W / 2.0f + 13, 730 + bob, 3.6f, C(255, 255, 255), 230);
    g_fill_rrect(c, UI_W / 2.0f - 70, 764, 140, 6, 3, C(255, 255, 255), 190);
}

// ---------------- global render ----------------
void os_render(Canvas *c) {
    home_ensure_built();
    if (g_os.screen == SCREEN_LOCK) {
        float lo = g_os.lock_open.v;
        if (lo <= 0.0005f) {
            lock_render(c);
        } else {
            desktop_render(c);
            lock_render(&g_layer);
            g_blit(c, 0, -lo * UI_H * 0.88f, UI_W, UI_H, &g_layer, (int)(255 * (1.0f - lo * 0.55f)));
        }
    } else if (g_os.screen == SCREEN_HOME) {
        desktop_render(c);
    } else {
        float p = g_os.app_p.v;
        if (p >= 0.999f && !g_os.app_closing) {
            cv_copy(c, &g_appCache);
            int term = g_os.app == APP_TERMINAL;
            uint32_t fg = term ? C(255, 255, 255) : g_pal.text;
            draw_statusbar(c, term || g_os.set.dark, fg, 255);
            g_fill_rrect(c, UI_W / 2.0f - 70, UI_H - 22, 140, 5, 2.5f, fg, 150);
        } else {
            desktop_render(c);
            g_fill_rect(c, 0, 0, UI_W, UI_H, C(0, 0, 0), (int)(85 * p));
            float ix = g_os.icon_rect[0], iy = g_os.icon_rect[1], iw = g_os.icon_rect[2], ih = g_os.icon_rect[3];
            float rx = lerpf(ix, 0, p), ry = lerpf(iy, 0, p), rw = lerpf(iw, UI_W, p), rh = lerpf(ih, UI_H, p);
            float rad = lerpf(iw * 0.235f, 0, clampf(p * 1.3f, 0, 1));
            g_shadow_rrect(c, rx, ry, rw, rh, rad > 0 ? rad : 4, 16, 90, C(0, 0, 0));
            g_blit_rrect(c, rx, ry, rw, rh, rad, &g_appCache, 255);
        }
    }
    if (g_os.cc_p.v > 0.001f) cc_render(c);
    if (g_os.screen == SCREEN_APP && g_os.kb_p.v > 0.001f) keyboard_render(c);
    toast_render(c);
    cursor_render(c);
}

// ---------------- actions ----------------
void os_toast(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vsnprintf(g_os.toast, sizeof(g_os.toast), fmt, ap);
    va_end(ap);
    g_os.toast_start = g_os.now;
    g_toast_was_active = 1;
    g_os.dirty = 1;
}

void os_open_app(int app, float ix, float iy, float iw, float ih) {
    if (app < 0 || app >= APP_COUNT) return;
    g_os.app = app;
    g_os.trans_app = app;
    g_os.screen = SCREEN_APP;
    g_os.app_closing = 0;
    g_os.icon_rect[0] = ix; g_os.icon_rect[1] = iy; g_os.icon_rect[2] = iw; g_os.icon_rect[3] = ih;
    tw_set(&g_os.app_p, 0);
    tw_to(&g_os.app_p, 1, 0.42f, EASE_OUT_CUBIC, g_os.now);
    g_os.kb_open = 0;
    tw_set(&g_os.kb_p, 0);
    g_os.apps.active_slider = 0;
    if (app == APP_NOTES) g_os.apps.note_sel = -1;
    if (app == APP_PHOTOS) g_os.apps.photo_sel = -1;
    if (app == APP_FILES) g_os.apps.files_scroll = 0;
    g_os.apps.open_time = g_os.now;
    g_app_dirty = 1;
    g_os.dirty = 1;
}

void os_close_app(void) {
    if (g_os.screen != SCREEN_APP || g_os.app_closing) return;
    g_os.app_closing = 1;
    g_os.kb_open = 0;
    tw_to(&g_os.kb_p, 0, 0.15f, EASE_OUT_CUBIC, g_os.now);
    tw_to(&g_os.app_p, 0, 0.30f, EASE_OUT_CUBIC, g_os.now);
    g_os.dirty = 1;
}

void os_lock(void) {
    g_os.screen = SCREEN_LOCK;
    tw_set(&g_os.lock_open, 0);
    g_os.kb_open = 0;
    tw_set(&g_os.kb_p, 0);
    tw_set(&g_os.cc_p, 0);
    tw_set(&g_os.app_p, 0);
    g_os.app_closing = 0;
    g_os.cc_slider = 0;
    g_os.dirty = 1;
}

void os_set_wallpaper(int idx) {
    idx = clampi(idx, 0, WALL_COUNT - 1);
    g_os.set.wallpaper = idx;
    theme_ensure_wall(idx);
    home_rebuild_all();
    os_toast("Wallpaper: %s", theme_art_name(idx));
}

void os_power(int reboot_now) {
    sync();
    if (reboot(reboot_now ? RB_AUTOBOOT : RB_POWER_OFF) != 0) {
        sync();
        _exit(0);
    }
}

// ---------------- input ----------------
static void unlock_now(void) {
    tw_to(&g_os.lock_open, 1, 0.55f, EASE_OUT_CUBIC, g_os.now);
    g_lock_drag = 0;
    g_os.dirty = 1;
}

static void lock_input(Input *in) {
    for (int i = 0; i < in->nkeys; i++) {
        int k = in->keys[i];
        if (k == FK_ENTER || k == ' ' || k == FK_UP) { unlock_now(); return; }
    }
    if (in->pressed) {
        if (in->y >= 640) unlock_now();
        else { g_lock_drag = 1; g_lock_start_y = in->y; }
        g_os.dirty = 1;
        return;
    }
    if (g_lock_drag) {
        if (in->down) {
            float p = clampf((g_lock_start_y - in->y) / 230.0f, 0, 1);
            tw_set(&g_os.lock_open, p);
            g_os.dirty = 1;
        } else if (in->released) {
            g_lock_drag = 0;
            if (g_os.lock_open.v > 0.28f) tw_to(&g_os.lock_open, 1, 0.5f, EASE_OUT_CUBIC, g_os.now);
            else tw_to(&g_os.lock_open, 0, 0.36f, EASE_OUT_CUBIC, g_os.now);
            g_os.dirty = 1;
        }
    }
}

static int hit_rect(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

static void open_control_center(void) {
    tw_to(&g_os.cc_p, 1, 0.40f, EASE_OUT_CUBIC, g_os.now);
    g_os.cc_slider = 0;
    g_os.dirty = 1;
}

static void home_input(Input *in) {
    double now = g_os.now;
    if (in->pressed) {
        g_press_x = in->x; g_press_y = in->y; g_press_widget = -1;
        if (in->x >= 1060 && in->y <= 46) { open_control_center(); return; }
        // page dots
        if (in->y >= 634 && in->y <= 668 && in->x >= 600 && in->x <= 680) {
            int target = in->x < 640 ? 0 : 1;
            tw_to(&g_os.page, (float)target, 0.38f, EASE_OUT_CUBIC, now);
            return;
        }
        // dock icons
        for (int i = 0; i < 4; i++) {
            float x, y, sz; dock_slot(i, &x, &y, &sz);
            if (hit_rect(in->x, in->y, x - 8, y - 8, sz + 16, sz + 16)) {
                os_open_app(g_dock_apps[i], x, y, sz, sz);
                return;
            }
        }
        int pcur = (int)lroundf(g_os.page.v);
        if (pcur == 0) {
            for (int i = 0; i < APP_COUNT; i++) {
                float x, y, sz; icon_slot(0, i, &x, &y, &sz);
                if (hit_rect(in->x, in->y, x - 6, y - 6, sz + 12, sz + 44)) {
                    os_open_app(i, x, y, sz, sz);
                    return;
                }
            }
        } else {
            // widget click targets (open on release if not dragged)
            int wa = -1;
            for (int i = 0; i < 4; i++) {
                float x, y, w, h; widget_rect(i, &x, &y, &w, &h);
                if (hit_rect(in->x, in->y, x, y, w, h)) {
                    wa = (i == 0) ? APP_CLOCK : (i == 1) ? APP_WEATHER : (i == 2) ? APP_AI : APP_SETTINGS;
                    break;
                }
            }
            g_press_widget = wa;
        }
        // start page drag
        g_page_drag = 1;
        g_page_start_x = in->x;
        g_page_start_pos = g_os.page.v;
        g_page_drag_x0 = in->x; g_page_drag_y0 = in->y;
        g_page_vel = 0;
        g_page_drag_t = now;
        tw_set(&g_os.page, g_os.page.v);
        g_os.dirty = 1;
        return;
    }
    if (g_page_drag) {
        if (in->down) {
            float dx = in->x - g_page_start_x;
            float nv = clampf(g_page_start_pos - dx / (float)UI_W, 0, 1);
            double dt = (now - g_page_drag_t) / 1000.0;
            if (dt > 0.004) {
                g_page_vel = (nv - g_os.page.v) / (float)dt;
                g_page_drag_t = now;
            }
            g_os.page.v = nv;
            if (in->dx != 0) g_os.dirty = 1;
        } else if (in->released) {
            g_page_drag = 0;
            float moved = fabsf(in->x - g_page_drag_x0) + fabsf(in->y - g_page_drag_y0);
            if (g_press_widget >= 0 && moved < 16) {
                int i = (g_press_widget == APP_CLOCK) ? 0 : (g_press_widget == APP_WEATHER) ? 1 :
                        (g_press_widget == APP_AI) ? 2 : 3;
                float x, y, w, h; widget_rect(i, &x, &y, &w, &h);
                os_open_app(g_press_widget, x, y, w, h);
                g_press_widget = -1;
                return;
            }
            g_press_widget = -1;
            float target;
            if (g_page_vel < -0.35f) target = 1.0f;
            else if (g_page_vel > 0.35f) target = 0.0f;
            else target = (float)clampi((int)lroundf(g_os.page.v), 0, 1);
            tw_to(&g_os.page, target, 0.38f, EASE_OUT_CUBIC, now);
            g_os.dirty = 1;
        }
    }
}

static void app_screen_input(Input *in) {
    double now = g_os.now;
    if (in->pressed) {
        if (in->x >= 1060 && in->y <= 46) { open_control_center(); return; }
        if (g_os.app_p.v >= 0.99f && !g_os.app_closing && g_os.app_p.target > 0.5f &&
            in->y >= UI_H - 36 && in->x >= UI_W / 2 - 150 && in->x <= UI_W / 2 + 150) {
            os_close_app();
            return;
        }
    }
    if (g_os.kb_open || g_os.kb_p.v > 0.01f) {
        if (in->pressed && in->y >= UI_H - ui_kb_height() - 8) {
            if (keyboard_input(in)) { g_os.dirty = 1; return; }
        }
    }
    apps_input(in);
}

void os_input(Input *in) {
    g_os.px = in->x; g_os.py = in->y;
    g_os.pointer_down = in->down;
    if (in->pressed || in->released || in->nkeys > 0) g_os.dirty = 1;
    if (in->pressed) g_os.last_pointer_move = g_os.now;
    if (in->dx != 0 || in->dy != 0) g_os.last_pointer_move = g_os.now;
    // control center overlay takes precedence
    if (g_os.cc_p.v > 0.02f || g_os.cc_p.target > 0.5f) {
        if (cc_input(in)) { g_os.dirty = 1; return; }
    }
    if (g_os.screen == SCREEN_LOCK) lock_input(in);
    else if (g_os.screen == SCREEN_HOME) home_input(in);
    else if (g_os.screen == SCREEN_APP) app_screen_input(in);
}

// ---------------- update ----------------
void os_update(double now) {
    g_os.now = now;
    g_anim_this_frame = 0;
    Tween *tw[5] = {&g_os.lock_open, &g_os.app_p, &g_os.cc_p, &g_os.kb_p, &g_os.page};
    for (int i = 0; i < 5; i++) {
        if (tw[i]->active) {
            if (i == 4 && g_page_drag) continue;
            tw_update(tw[i], now);
            g_anim_this_frame = 1;
        }
    }
    if (g_os.kb_p.active || g_os.kb_p.v > 0.001f) {
        // app layout depends on keyboard height while animating
        if (g_os.screen == SCREEN_APP) g_app_dirty = 1;
    }
    if (g_os.screen == SCREEN_LOCK && g_os.lock_open.target >= 0.99f && !g_os.lock_open.active &&
        g_os.lock_open.v >= 0.999f) {
        g_os.screen = SCREEN_HOME;
        tw_set(&g_os.lock_open, 0);
        g_os.dirty = 1;
    }
    if (g_os.screen == SCREEN_APP && g_os.app_closing && !g_os.app_p.active) {
        g_os.app_closing = 0;
        g_os.screen = SCREEN_HOME;
        tw_set(&g_os.app_p, 0);
        g_os.dirty = 1;
    }
    apps_tick(now);
    // toast lifetime
    if (g_os.toast[0]) {
        double age = now - g_os.toast_start;
        if (age >= 2800) { g_os.toast[0] = 0; g_os.dirty = 1; g_toast_was_active = 0; }
        else if (age < 360) { g_anim_this_frame = 1; }
        else if (age > 2460) { g_anim_this_frame = 1; }
    }
    // 1-second tick
    int sec = (int)(now / 1000.0);
    if (sec != g_prev_sec) { g_prev_sec = sec; g_os.dirty = 1; }
    // pointer visibility
    g_os.pointer_visible = (now - g_os.last_pointer_move < 3000.0 || g_os.pointer_down) ? 1 : 0;
    // app cache repaint
    if (g_os.screen == SCREEN_APP) {
        int continuous = (g_os.app == APP_CLOCK) || g_os.apps.chat_typing || now < g_os.apps.anim_until ||
                         g_os.kb_p.active || (g_os.app == APP_AI && g_os.apps.chat_typing);
        if (g_app_dirty || continuous) {
            apps_render(&g_appCache);
            g_app_dirty = 0;
        }
    }
    // stats when widgets page visible
    if (g_os.screen == SCREEN_HOME && g_os.page.v > 0.5f) update_stats(now);
    (void)g_toast_was_active;
}

int os_needs_redraw(double now) {
    if (g_os.dirty || g_anim_this_frame) return 1;
    if (g_os.screen == SCREEN_APP) {
        if (g_os.app == APP_CLOCK) return 1;
        if (g_os.apps.chat_typing) return 1;
        if (now < g_os.apps.anim_until) return 1;
    }
    if (g_os.screen == SCREEN_LOCK && g_os.lock_open.active) return 1;
    if (g_os.cc_p.active || g_os.kb_p.active || g_os.page.active) return 1;
    return 0;
}

// ---------------- init ----------------
void os_init(void) {
    memset(&g_os, 0, sizeof(g_os));
    g_os.set.dark = 1;
    g_os.set.wallpaper = 0;
    g_os.set.perf_mode = 0;
    g_os.set.guard_on = 1;
    g_os.set.brightness = 100;
    g_os.set.volume = 70;
    g_os.set.wifi = 1;
    g_os.set.bluetooth = 1;
    g_os.set.airplane = 0;
    g_os.screen = SCREEN_LOCK;
    g_os.app = -1;
    g_os.px = UI_W * 0.5f; g_os.py = UI_H * 0.5f;
    tw_set(&g_os.lock_open, 0);
    tw_set(&g_os.app_p, 0);
    tw_set(&g_os.cc_p, 0);
    tw_set(&g_os.kb_p, 0);
    tw_set(&g_os.page, 0);
    g_os.now = mono_ms();
    g_os.last_pointer_move = g_os.now - 10000;
    apps_init();
    theme_init();
    theme_apply();
    theme_ensure_wall(g_os.set.wallpaper);
    cv_init(&g_homePage[0], UI_W, UI_H);
    cv_init(&g_homePage[1], UI_W, UI_H);
    cv_init(&g_dockCache, 640, 104);
    cv_init(&g_layer, UI_W, UI_H);
    cv_init(&g_appCache, UI_W, UI_H);
    home_rebuild_all();
    g_os.dirty = 1;
}
