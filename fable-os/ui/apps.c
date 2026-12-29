/* Fable OS — apps: dispatch, Calculator, Terminal, Settings */
#include "fable.h"
#include <stdlib.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/stat.h>

// ---------------- shared helpers ----------------
static void app_header(Canvas *c, const char *title, const char *sub) {
    text_draw(c, 48, 56, title, 40, 1, g_pal.text, 255, 0);
    if (sub) text_draw(c, 48, 104, sub, 17, 0, g_pal.sub, 255, 0);
}
static void toggle_draw(Canvas *c, float x, float y, int on) {
    g_fill_rrect(c, x, y, 64, 36, 18, on ? C(52, 199, 89) : CA(120, 120, 128, 70), 255);
    g_fill_circle(c, x + (on ? 46 : 18), y + 18, 15, C(255, 255, 255), 255);
}
static void draw_slider(Canvas *c, float x, float y, float w, float v, uint32_t accent) {
    g_fill_rrect(c, x, y, w, 12, 6, CA(120, 120, 128, 60), 255);
    g_fill_rrect(c, x, y, w * clampf(v, 0, 1), 12, 6, accent, 255);
    float kx = x + w * clampf(v, 0, 1), ky = y + 6;
    g_fill_circle(c, kx, ky + 1.5f, 17, C(0, 0, 0), 26);
    g_fill_circle(c, kx, ky, 15, C(255, 255, 255), 255);
    g_stroke_circle(c, kx, ky, 15, 1.3f, C(60, 60, 70), 55);
}
static void draw_slider_icon(Canvas *c, int which, float x, float y, uint32_t col) {
    if (which == 1) { // sun
        g_fill_circle(c, x, y, 7, col, 230);
        for (int i = 0; i < 8; i++) {
            float a = i * (float)M_PI / 4;
            g_line(c, x + cosf(a) * 11, y + sinf(a) * 11, x + cosf(a) * 15, y + sinf(a) * 15, 2.6f, col, 220);
        }
    } else { // speaker
        g_fill_rect(c, x - 11, y - 4, 7, 8, col, 230);
        g_fill_circle(c, x - 2, y, 8, col, 230);
        g_arc(c, x, y, 12, 2.4f, 5.4f, 7.1f, col, 220);
        g_arc(c, x, y, 18, 2.4f, 5.5f, 7.0f, col, 180);
    }
}

// ---------------- text input dispatch ----------------
int app_uses_kb(int app) { return app == APP_NOTES || app == APP_TERMINAL || app == APP_AI; }

void apps_text(const char *s) {
    AppState *a = &g_os.apps;
    if (!s || !*s) return;
    if (g_os.app == APP_NOTES && a->note_sel >= 0 && a->note_sel < a->note_count) {
        Note *n = &a->notes[a->note_sel];
        size_t len = strlen(n->body);
        size_t add = strlen(s);
        if (len + add < sizeof(n->body) - 1) { memcpy(n->body + len, s, add + 1); n->mtime = time(NULL); }
    } else if (g_os.app == APP_TERMINAL) {
        size_t len = strlen(a->term_in);
        if (len + 1 < sizeof(a->term_in)) { a->term_in[len] = s[0]; a->term_in[len + 1] = 0; }
    } else if (g_os.app == APP_AI) {
        size_t len = strlen(a->chat_in);
        if (len + 1 < sizeof(a->chat_in)) { a->chat_in[len] = s[0]; a->chat_in[len + 1] = 0; }
    }
    a->anim_until = g_os.now + 0.1;
}

void apps_backspace(void) {
    AppState *a = &g_os.apps;
    char *buf = NULL;
    if (g_os.app == APP_NOTES && a->note_sel >= 0 && a->note_sel < a->note_count) buf = a->notes[a->note_sel].body;
    else if (g_os.app == APP_TERMINAL) buf = a->term_in;
    else if (g_os.app == APP_AI) buf = a->chat_in;
    if (buf) {
        size_t len = strlen(buf);
        if (len > 0) buf[len - 1] = 0;
    }
    a->anim_until = g_os.now + 0.1;
}

static void terminal_run(const char *cmd);
static void ai_send(void);

void apps_return(void) {
    AppState *a = &g_os.apps;
    if (g_os.app == APP_TERMINAL) {
        terminal_run(a->term_in);
        a->term_in[0] = 0;
    } else if (g_os.app == APP_AI) {
        ai_send();
    } else if (g_os.app == APP_NOTES && a->note_sel >= 0 && a->note_sel < a->note_count) {
        apps_text("\n");
    }
    a->anim_until = g_os.now + 0.1;
}

// ---------------- Calculator ----------------
typedef struct { const char *label; int kind; } CalcBtn; // kind 0 digit/fn, 1 op, 2 accent eq
static const CalcBtn g_calc_btns[19] = {
    {"AC", 3}, {"+/-", 3}, {"%", 3}, {"/", 1},
    {"7", 0}, {"8", 0}, {"9", 0}, {"*", 1},
    {"4", 0}, {"5", 0}, {"6", 0}, {"-", 1},
    {"1", 0}, {"2", 0}, {"3", 0}, {"+", 1},
    {"0", 0}, {".", 0}, {"=", 2}
};
static void calc_rect(int i, float *x, float *y, float *w, float *h) {
    float x0 = 64, y0 = 244, gap = 14;
    float bw = (UI_W - 2 * x0 - 3 * gap) / 4.0f;
    float bh = (UI_H - y0 - 44 - 4 * gap) / 5.0f;
    if (i < 16) {
        int r = i / 4, c = i % 4;
        *x = x0 + c * (bw + gap); *y = y0 + r * (bh + gap); *w = bw; *h = bh;
    } else if (i == 16) {
        *x = x0; *y = y0 + 4 * (bh + gap); *w = bw * 2 + gap; *h = bh;
    } else if (i == 17) {
        *x = x0 + 2 * (bw + gap); *y = y0 + 4 * (bh + gap); *w = bw; *h = bh;
    } else {
        *x = x0 + 3 * (bw + gap); *y = y0 + 4 * (bh + gap); *w = bw; *h = bh;
    }
}
static void calc_format(char *dst, size_t n, double v) {
    if (v == (long long)v && fabs(v) < 1e12) snprintf(dst, n, "%lld", (long long)v);
    else {
        snprintf(dst, n, "%.9g", v);
    }
}
static void calc_set_display(double v) {
    char b[32]; calc_format(b, sizeof(b), v);
    snprintf(g_os.apps.calc_disp, sizeof(g_os.apps.calc_disp), "%s", b);
}
static double calc_current(void) { return atof(g_os.apps.calc_disp); }
static double calc_apply(double a, double b, char op) {
    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/': return b == 0 ? 0 : a / b;
        default: return b;
    }
}
static void calc_press_label(const char *label) {
    AppState *a = &g_os.apps;
    if (!strcmp(label, "AC")) {
        snprintf(a->calc_disp, sizeof(a->calc_disp), "0");
        a->calc_acc = 0; a->calc_op = 0; a->calc_fresh = 1;
    } else if (!strcmp(label, "+/-")) {
        double v = calc_current();
        if (v != 0) { v = -v; calc_set_display(v); }
    } else if (!strcmp(label, "%")) {
        double v = calc_current() / 100.0;
        calc_set_display(v);
    } else if (!strcmp(label, "=")) {
        if (a->calc_op) {
            double r = calc_apply(a->calc_acc, calc_current(), a->calc_op);
            if (a->calc_op == '/' && calc_current() == 0) snprintf(a->calc_disp, sizeof(a->calc_disp), "Error");
            else calc_set_display(r);
            a->calc_op = 0; a->calc_fresh = 1; a->calc_acc = r;
        }
    } else if (strlen(label) == 1 && strchr("+-*/", label[0])) {
        if (a->calc_op && !a->calc_fresh) {
            double r = calc_apply(a->calc_acc, calc_current(), a->calc_op);
            calc_set_display(r);
            a->calc_acc = r;
        } else {
            a->calc_acc = calc_current();
        }
        a->calc_op = label[0]; a->calc_fresh = 1;
    } else if (!strcmp(label, ".")) {
        if (a->calc_fresh) { snprintf(a->calc_disp, sizeof(a->calc_disp), "0."); a->calc_fresh = 0; }
        else if (!strchr(a->calc_disp, '.')) strncat(a->calc_disp, ".", sizeof(a->calc_disp) - strlen(a->calc_disp) - 1);
    } else { // digit 0-9
        if (a->calc_fresh) { snprintf(a->calc_disp, sizeof(a->calc_disp), "%s", label); a->calc_fresh = 0; }
        else if (strlen(a->calc_disp) < 12) {
            if (!strcmp(a->calc_disp, "0")) snprintf(a->calc_disp, sizeof(a->calc_disp), "%s", label);
            else strncat(a->calc_disp, label, sizeof(a->calc_disp) - strlen(a->calc_disp) - 1);
        }
    }
    a->anim_until = g_os.now + 0.16;
}
void calc_handle(float x, float y, int pressed) {
    if (!pressed) return;
    AppState *a = &g_os.apps;
    for (int i = 0; i < 19; i++) {
        float bx, by, bw, bh; calc_rect(i, &bx, &by, &bw, &bh);
        if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) {
            a->calc_press_btn = i; a->calc_press_t = g_os.now;
            calc_press_label(g_calc_btns[i].label);
            return;
        }
    }
}
static void calc_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    // subtle header
    text_draw(c, 48, 54, "Calculator", 26, 1, g_pal.sub, 255, 0);
    int len = (int)strlen(a->calc_disp);
    float fs = len > 9 ? fmaxf(54, 100 - (len - 9) * 6) : 100;
    text_draw(c, UI_W - 64, 118, a->calc_disp, fs, 1, g_pal.text, 255, 2);
    for (int i = 0; i < 19; i++) {
        float bx, by, bw, bh; calc_rect(i, &bx, &by, &bw, &bh);
        const CalcBtn *b = &g_calc_btns[i];
        double dt = g_os.now - a->calc_press_t;
        float sc = (a->calc_press_btn == i && dt < 0.14) ? (1.0f - 0.035f * (float)(1 - dt / 0.14)) : 1.0f;
        float x = bx + bw * (1 - sc) * 0.5f, y = by + bh * (1 - sc) * 0.5f, w = bw * sc, h = bh * sc;
        int op = b->kind == 1 || b->kind == 2;
        uint32_t top, bot, txt;
        if (g_os.set.dark) {
            if (b->kind == 1 || b->kind == 2) { top = C(255, 168, 30); bot = C(255, 138, 0); txt = C(255, 255, 255); }
            else if (b->kind == 3) { top = C(96, 100, 112); bot = C(78, 82, 94); txt = C(255, 255, 255); }
            else { top = C(66, 68, 80); bot = C(48, 50, 60); txt = C(255, 255, 255); }
        } else {
            if (b->kind == 1 || b->kind == 2) { top = C(255, 168, 30); bot = C(255, 138, 0); txt = C(255, 255, 255); }
            else if (b->kind == 3) { top = C(212, 214, 222); bot = C(196, 198, 208); txt = C(20, 20, 26); }
            else { top = C(252, 252, 255); bot = C(232, 234, 240); txt = C(20, 20, 26); }
        }
        (void)op;
        g_shadow_rrect(c, x, y, w, h, 26, 5, 32, C(0, 0, 0));
        g_fill_rrect_grad(c, x, y, w, h, 26, top, bot, 255);
        g_stroke_rrect(c, x + 1, y + 1, w - 2, h - 2, 25, 1.2f, C(255, 255, 255), b->kind == 0 ? 28 : 55);
        text_draw(c, x + w * 0.5f, y + h * 0.5f - 22, b->label, 34, 1, txt, 255, 1);
    }
}

// ---------------- Terminal ----------------
static void term_add(const char *line) {
    AppState *a = &g_os.apps;
    if (a->term_count >= 60) {
        memmove(a->term_lines[0], a->term_lines[1], sizeof(a->term_lines[0]) * 59);
        a->term_count = 59;
    }
    snprintf(a->term_lines[a->term_count], sizeof(a->term_lines[0]), "%s", line);
    a->term_count++;
}
static void term_init(void) {
    AppState *a = &g_os.apps;
    if (a->term_count > 0) return;
    term_add("Fable OS Terminal 1.0  (Linux 7.3.0-Fable aarch64)");
    term_add("Root from first boot · Safety Guard active");
    term_add("Type 'help' for commands, or tap a chip below.");
    term_add("");
}
static void terminal_run(const char *raw) {
    AppState *a = &g_os.apps;
    char cmd[200];
    snprintf(cmd, sizeof(cmd), "%s", raw);
    // trim
    char *s = cmd; while (*s == ' ') s++;
    if (!*s) return;
    char echo[240];
    snprintf(echo, sizeof(echo), "fable:~# %s", s);
    term_add(echo);
    if (!strcmp(s, "clear")) { a->term_count = 0; return; }
    if (!strcmp(s, "help")) {
        term_add("Built-ins: help, clear, uname, id, fable-guard status");
        term_add("Try: free -m, df -h, cat /proc/version, ls /");
        term_add("Safety Guard blocks raw writes to /dev/vda & destructive rm.");
        return;
    }
    if (!strcmp(s, "exit")) { term_add("(Use the home bar to close Terminal)"); return; }
    char shell_cmd[512];
    const char *gstate = g_os.set.guard_on ? "on" : "off";
    snprintf(shell_cmd, sizeof(shell_cmd),
             "FABLE_GUARD_STATE=%s timeout 3 sh -c '. /etc/fable/guard.sh 2>/dev/null; export PATH=\"$PATH:/usr/sbin:/sbin:/usr/bin:/bin\"; %s' 2>&1",
             gstate, s);
    FILE *fp = popen(shell_cmd, "r");
    if (!fp) { term_add("[error] could not run command"); return; }
    char line[220];
    int n = 0;
    while (fgets(line, sizeof(line), fp) && n < 26) {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        term_add(line);
        n++;
    }
    pclose(fp);
    if (n == 0) term_add("(no output)");
    term_add("");
}
static void term_rects(float *input_y, float *chips_y, float *content_bottom) {
    int kb = ui_kb_height();
    *input_y = UI_H - kb - (kb > 0 ? 62 : 80);
    *chips_y = *input_y - 46;
    *content_bottom = *chips_y - 12;
}
static const char *g_term_chips[6] = {"uname -a", "id", "fable-guard status", "free -m", "df -h", "clear"};
static void terminal_handle(float x, float y, int pressed, int released) {
    AppState *a = &g_os.apps;
    (void)released;
    if (!pressed) return;
    float iy, cy, cb; term_rects(&iy, &cy, &cb);
    if (y >= iy - 4 && y <= iy + 54) { // input bar -> focus keyboard
        if (!g_os.kb_open) { g_os.kb_open = 1; tw_to(&g_os.kb_p, 1, 0.2, EASE_OUT_CUBIC, g_os.now); }
        a->anim_until = g_os.now + 0.25;
        return;
    }
    if (y >= cy - 6 && y <= cy + 36) {
        float xcur = 24;
        for (int i = 0; i < 6; i++) {
            float w = text_w(g_term_chips[i], 15, 0) + 28;
            if (x >= xcur && x <= xcur + w) {
                if (!strcmp(g_term_chips[i], "clear")) {
                    a->term_count = 0;
                } else {
                    terminal_run(g_term_chips[i]);
                }
                a->anim_until = g_os.now + 0.15;
                return;
            }
            xcur += w + 10;
        }
    }
}
static void terminal_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, C(10, 13, 19), 255);
    // top glow accent
    g_fill_rect_grad(c, 0, 0, UI_W, 186, CA(20, 40, 34, 120), CA(10, 13, 19, 0), 255);
    text_draw(c, 40, 42, "Terminal", 28, 1, C(235, 245, 240), 255, 0);
    text_draw(c, 40, 78, "Fable root shell · uid 0 · Safety Guard active", 15, 0, C(70, 220, 140), 220, 0);
    // window dots
    g_fill_circle(c, UI_W - 96, 56, 7, C(255, 95, 86), 255);
    g_fill_circle(c, UI_W - 70, 56, 7, C(255, 189, 46), 255);
    g_fill_circle(c, UI_W - 44, 56, 7, C(39, 201, 63), 255);
    float iy, cy, cb; term_rects(&iy, &cy, &cb);
    // terminal lines, bottom aligned
    float lh = 24.0f;
    int maxlines = (int)((cb - 106) / lh);
    if (maxlines < 3) maxlines = 3;
    int start = a->term_count > maxlines ? a->term_count - maxlines : 0;
    float ty = cb - (float)(a->term_count - start) * lh;
    if (ty < 104) ty = 104;
    for (int i = start; i < a->term_count; i++) {
        const char *line = a->term_lines[i];
        uint32_t col = C(214, 228, 220);
        if (!strncmp(line, "fable:~#", 8)) col = C(90, 240, 160);
        else if (!strncmp(line, "[Fable Guard] BLOCKED", 21)) col = C(255, 120, 110);
        text_draw(c, 28, ty, line, 17, 0, col, 240, 0);
        ty += lh;
    }
    // chips
    float xcur = 24;
    for (int i = 0; i < 6; i++) {
        float w = text_w(g_term_chips[i], 15, 0) + 28;
        if (xcur + w > UI_W - 16) break;
        g_fill_rrect(c, xcur, cy - 8, w, 34, 17, C(26, 34, 44), 255);
        g_stroke_rrect(c, xcur + 0.5f, cy - 7.5f, w - 1, 33, 17, 1.2f, C(80, 120, 140), 110);
        text_draw(c, xcur + 14, cy - 1, g_term_chips[i], 15, 0, C(170, 225, 215), 240, 0);
        xcur += w + 10;
    }
    // input bar
    g_fill_rrect(c, 20, iy, UI_W - 40, 50, 16, C(22, 28, 36), 255);
    g_stroke_rrect(c, 20.5f, iy + 0.5f, UI_W - 41, 49, 16, 1.5f, C(64, 220, 140), 110);
    text_draw(c, 38, iy + 12, "fable:~#", 18, 1, C(70, 230, 150), 255, 0);
    float tx = 136;
    if (a->term_in[0]) {
        text_draw(c, tx, iy + 12, a->term_in, 18, 0, C(235, 245, 240), 255, 0);
        tx += text_w(a->term_in, 18, 0);
    } else {
        text_draw(c, tx, iy + 12, "Type a command...", 18, 0, C(110, 125, 130), 220, 0);
    }
    if ((int)(g_os.now * 2) % 2 == 0 && g_os.now < a->anim_until + 100000)
        g_fill_rect(c, tx + 2, iy + 10, 9, 24, C(90, 240, 160), 220);
    // keyboard toggle button
    float kx = UI_W - 86, ky = iy + 9;
    g_fill_rrect(c, kx, ky, 48, 32, 10, g_os.kb_open ? C(64, 200, 140) : C(40, 48, 58), 230);
    g_stroke_rrect(c, kx + 11, ky + 8, 26, 16, 4, 2.0f, g_os.kb_open ? C(10, 30, 22) : C(190, 200, 210), 240);
    for (int i = 0; i < 3; i++)
        g_fill_circle(c, kx + 16 + i * 7, ky + 14, 1.7f, g_os.kb_open ? C(10, 30, 22) : C(190, 200, 210), 240);
    (void)xcur;
}

// ---------------- Settings ----------------
static void wall_card_thumb(int i, float *x, float *y) {
    *x = 48 + 28 + i * 88;
    *y = 248 + 78;
}
static int settings_wall_hit(float x, float y) {
    for (int i = 0; i < WALL_COUNT; i++) {
        float tx, ty; wall_card_thumb(i, &tx, &ty);
        if (x >= tx && x <= tx + 80 && y >= ty && y <= ty + 50) return i;
    }
    return -1;
}
static void settings_render(Canvas *c) {
    AppState *a = &g_os.apps;
    g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255);
    app_header(c, "Settings", "Fable OS 1.0 · Personalize your experience");
    float lx = 48, rx = 652, cw = 580;
    // ---- left: appearance
    g_fill_rrect(c, lx, 132, cw, 104, 26, g_pal.card, 255);
    text_draw(c, lx + 28, 154, "Dark Mode", 22, 1, g_pal.text, 255, 0);
    text_draw(c, lx + 28, 186, "Deep space theme", 15, 0, g_pal.sub, 255, 0);
    toggle_draw(c, lx + cw - 92, 166, g_os.set.dark);
    // ---- wallpaper
    g_fill_rrect(c, lx, 248, cw, 214, 26, g_pal.card, 255);
    text_draw(c, lx + 28, 268, "Wallpaper", 22, 1, g_pal.text, 255, 0);
    text_draw(c, lx + cw - 28, 274, theme_art_name(g_os.set.wallpaper), 16, 0, g_pal.sub, 255, 2);
    for (int i = 0; i < WALL_COUNT; i++) {
        float tx, ty; wall_card_thumb(i, &tx, &ty);
        const Canvas *th = theme_thumb(i);
        g_blit_rrect(c, tx, ty, 80, 50, 10, th, 255);
        if (i == g_os.set.wallpaper)
            g_stroke_rrect(c, tx - 3, ty - 3, 86, 56, 13, 3.2f, g_pal.accent, 255);
        else
            g_stroke_rrect(c, tx, ty, 80, 50, 10, 1.2f, g_pal.sep, 200);
    }
    text_draw(c, lx + 28, 418, "Tap a swatch to change the wallpaper", 14, 0, g_pal.sub, 220, 0);
    // ---- performance
    g_fill_rrect(c, lx, 474, cw, 128, 26, g_pal.card, 255);
    text_draw(c, lx + 28, 492, "Performance", 22, 1, g_pal.text, 255, 0);
    {
        float sx = lx + 28, sy = 536, sw = cw - 56, sh = 44;
        g_fill_rrect(c, sx, sy, sw, sh, 14, g_pal.card2, 255);
        float half = sw * 0.5f;
        float selx = g_os.set.perf_mode ? sx + half : sx;
        g_fill_rrect(c, selx + 2, sy + 2, half - 4, sh - 4, 12, g_pal.accent, 255);
        text_draw(c, sx + half * 0.5f, sy + 10, "Smooth", 17, 1, g_os.set.perf_mode ? g_pal.text : C(255, 255, 255), 255, 1);
        text_draw(c, sx + half * 1.5f, sy + 10, "Fast", 17, 1, g_os.set.perf_mode ? C(255, 255, 255) : g_pal.text, 255, 1);
    }
    // ---- right: display
    g_fill_rrect(c, rx, 132, cw, 120, 26, g_pal.card, 255);
    text_draw(c, rx + 28, 150, "Brightness", 21, 1, g_pal.text, 255, 0);
    draw_slider_icon(c, 1, rx + 40, 206, g_pal.sub);
    draw_slider(c, rx + 78, 200, cw - 124, g_os.set.brightness / 100.0f, C(255, 204, 60));
    // ---- sound
    g_fill_rrect(c, rx, 268, cw, 120, 26, g_pal.card, 255);
    text_draw(c, rx + 28, 286, "Volume", 21, 1, g_pal.text, 255, 0);
    draw_slider_icon(c, 2, rx + 42, 342, g_pal.sub);
    draw_slider(c, rx + 78, 336, cw - 124, g_os.set.volume / 100.0f, g_pal.accent);
    // ---- safety guard
    g_fill_rrect(c, rx, 404, cw, 108, 26, g_pal.card, 255);
    text_draw(c, rx + 28, 422, "Fable Safety Guard", 21, 1, g_pal.text, 255, 0);
    text_draw(c, rx + 28, 456, g_os.set.guard_on ? "ON · blocks brick-prone raw writes" : "OFF · danger override enabled", 15, 0,
              g_os.set.guard_on ? C(52, 199, 89) : C(255, 120, 110), 240, 0);
    toggle_draw(c, rx + cw - 92, 440, g_os.set.guard_on);
    // ---- about
    g_fill_rrect(c, rx, 528, cw, 152, 26, g_pal.card, 255);
    struct utsname un; uname(&un);
    char kver[160]; snprintf(kver, sizeof(kver), "%s %s %s", un.sysname, un.release, un.machine);
    text_draw(c, rx + 28, 546, "About", 21, 1, g_pal.text, 255, 0);
    text_draw(c, rx + cw - 28, 550, "Fable OS " FABLE_OS_VERSION, 16, 1, g_pal.accent, 255, 2);
    text_draw(c, rx + 28, 588, kver, 15, 0, g_pal.sub, 255, 0);
    text_draw(c, rx + 28, 614, "Root from first boot · Safety Guard · QEMU virt", 15, 0, g_pal.sub, 255, 0);
    text_draw(c, rx + 28, 640, "Smooth + Fast profile · PREEMPT HZ=1000", 15, 0, g_pal.sub, 255, 0);
    // ---- bottom buttons
    const char *labels[3] = {"Lock Screen", "Reboot", "Power Off"};
    for (int i = 0; i < 3; i++) {
        float bx = 48 + i * 400, by = 704, bw = 384, bh = 52;
        uint32_t top = i == 2 ? C(70, 32, 34) : g_pal.card;
        uint32_t bot = i == 2 ? C(52, 24, 26) : g_pal.card;
        g_fill_rrect_grad(c, bx, by, bw, bh, 16, top, bot, 255);
        g_stroke_rrect(c, bx + 0.5f, by + 0.5f, bw - 1, bh - 1, 16, 1.2f, g_pal.sep, 220);
        text_draw(c, bx + bw * 0.5f, by + 15, labels[i], 17, 1, i == 2 ? C(255, 110, 110) : g_pal.text, 255, 1);
    }
    (void)a;
}
void settings_handle(Input *in) {
    AppState *a = &g_os.apps;
    float lx = 48, rx = 652, cw = 580;
    float bx = in->x, by = in->y;
    // active slider drag
    if (a->active_slider == 1 || a->active_slider == 2) {
        if (in->down) {
            float sw = cw - 124, sx = rx + 78;
            float v = clampf((bx - sx) / sw, 0, 1);
            if (a->active_slider == 1) g_os.set.brightness = (int)lroundf(v * 100);
            else g_os.set.volume = (int)lroundf(v * 100);
            a->anim_until = g_os.now + 0.15;
            return;
        } else {
            a->active_slider = 0;
        }
    }
    if (!in->pressed) return;
    // dark mode toggle
    if (bx >= lx + cw - 100 && bx <= lx + cw - 20 && by >= 158 && by <= 206) {
        g_os.set.dark = !g_os.set.dark;
        theme_apply();
        home_rebuild_all();
        os_toast("Appearance: %s", g_os.set.dark ? "Dark" : "Light");
        a->anim_until = g_os.now + 0.2;
        return;
    }
    int wi = settings_wall_hit(bx, by);
    if (wi >= 0) {
        os_set_wallpaper(wi);
        a->anim_until = g_os.now + 0.2;
        return;
    }
    // perf segments
    if (bx >= lx + 28 && bx <= lx + cw - 28 && by >= 536 && by <= 580) {
        g_os.set.perf_mode = (bx > lx + 28 + (cw - 56) * 0.5f) ? 1 : 0;
        os_toast("Performance: %s", g_os.set.perf_mode ? "Fast" : "Smooth");
        a->anim_until = g_os.now + 0.2;
        return;
    }
    // brightness slider press
    float sw = cw - 124, sx = rx + 78;
    if (bx >= sx - 14 && bx <= sx + sw + 14 && by >= 182 && by <= 232) {
        a->active_slider = 1;
        g_os.set.brightness = (int)lroundf(clampf((bx - sx) / sw, 0, 1) * 100);
        a->anim_until = g_os.now + 0.2;
        return;
    }
    // volume slider press
    if (bx >= sx - 14 && bx <= sx + sw + 14 && by >= 318 && by <= 368) {
        a->active_slider = 2;
        g_os.set.volume = (int)lroundf(clampf((bx - sx) / sw, 0, 1) * 100);
        a->anim_until = g_os.now + 0.2;
        return;
    }
    // guard toggle
    if (bx >= rx + cw - 100 && bx <= rx + cw - 20 && by >= 432 && by <= 484) {
        g_os.set.guard_on = !g_os.set.guard_on;
        os_toast("Safety Guard: %s", g_os.set.guard_on ? "ON" : "OFF (danger)");
        a->anim_until = g_os.now + 0.2;
        return;
    }
    // bottom buttons
    if (by >= 704 && by <= 756) {
        int idx = (int)((bx - 48) / 400);
        if (idx >= 0 && idx < 3 && bx <= 48 + idx * 400 + 384) {
            if (idx == 0) os_lock();
            else if (idx == 1) os_power(1);
            else os_power(0);
        }
    }
}

// ---------------- dispatch ----------------
void apps_input(Input *in) {
    int app = g_os.app;
    // keyboard / physical keys
    for (int i = 0; i < in->nkeys; i++) {
        int k = in->keys[i];
        if (k == FK_ESC) { os_close_app(); return; }
        if (app == APP_CALC) {
            if (k >= 32 && k < 127) {
                char lb[2] = {(char)k, 0};
                if (strchr("0123456789.+-*/%", (char)k)) calc_press_label(lb);
            } else if (k == FK_ENTER) calc_press_label("=");
            else if (k == FK_BACKSPACE) calc_press_label("AC");
        } else if (app == APP_TERMINAL || app == APP_NOTES || app == APP_AI) {
            if (app == APP_NOTES && g_os.apps.note_sel < 0) continue;
            if (k == FK_BACKSPACE || k == FK_DELETE) apps_backspace();
            else if (k == FK_ENTER) apps_return();
            else if (k >= 32 && k < 127) { char s[2] = {(char)k, 0}; apps_text(s); }
        } else if (app == APP_PHOTOS) {
            AppState *a = &g_os.apps;
            if (a->photo_sel >= 0) {
                if (k == FK_LEFT) a->photo_sel = (a->photo_sel + WALL_COUNT - 1) % WALL_COUNT;
                else if (k == FK_RIGHT) a->photo_sel = (a->photo_sel + 1) % WALL_COUNT;
                else if (k == FK_ENTER) os_set_wallpaper(a->photo_sel);
            }
        } else if (app == APP_CALENDAR) {
            AppState *a = &g_os.apps;
            int d = (k == FK_LEFT) ? -1 : (k == FK_RIGHT) ? 1 : 0;
            if (d) { a->cal_m += d; if (a->cal_m < 0) { a->cal_m = 11; a->cal_y--; } if (a->cal_m > 11) { a->cal_m = 0; a->cal_y++; } }
        } else if (app == APP_FILES) {
            AppState *a = &g_os.apps;
            if (k == FK_DOWN) a->files_scroll++;
            if (k == FK_UP && a->files_scroll > 0) a->files_scroll--;
        }
    }
    // pointer clicks
    switch (app) {
        case APP_CALC: calc_handle(in->x, in->y, in->pressed); break;
        case APP_NOTES: notes_handle(in->x, in->y, in->pressed, in->released, in->dx, in->dy); break;
        case APP_TERMINAL: terminal_handle(in->x, in->y, in->pressed, in->released); break;
        case APP_SETTINGS: settings_handle(in); break;
        case APP_CLOCK: break;
        case APP_PHOTOS: photos_handle(in->x, in->y, in->pressed); break;
        case APP_WEATHER: break;
        case APP_CALENDAR: calendar_handle(in->x, in->y, in->pressed); break;
        case APP_FILES: files_handle(in->x, in->y, in->pressed, in->dx, in->dy); break;
        case APP_AI: ai_handle(in->x, in->y, in->pressed); break;
        default: break;
    }
}

void apps_tick(double now) {
    (void)now;
    AppState *a = &g_os.apps;
    if (g_os.app == APP_AI && a->chat_typing && now >= a->chat_typing_until) {
        a->chat_typing = 0;
        if (a->chat_count < 32) {
            snprintf(a->chat[a->chat_count].text, sizeof(a->chat[0].text), "%s", a->chat_pending);
            a->chat[a->chat_count].from_user = 0;
            a->chat_count++;
        }
        a->anim_until = now + 0.2;
    }
}

void apps_render(Canvas *c) {
    switch (g_os.app) {
        case APP_CALC: calc_render(c); break;
        case APP_NOTES: notes_render(c); break;
        case APP_TERMINAL: terminal_render(c); break;
        case APP_SETTINGS: settings_render(c); break;
        case APP_CLOCK: clock_render(c); break;
        case APP_PHOTOS: photos_render(c); break;
        case APP_WEATHER: weather_render(c); break;
        case APP_CALENDAR: calendar_render(c); break;
        case APP_FILES: files_render(c); break;
        case APP_AI: ai_render(c); break;
        default: g_fill_rect(c, 0, 0, UI_W, UI_H, g_pal.bg, 255); break;
    }
}

static void ai_send(void) {
    AppState *a = &g_os.apps;
    char in[128];
    snprintf(in, sizeof(in), "%s", a->chat_in);
    // trim
    char *s = in; while (*s == ' ') s++;
    if (!*s) return;
    if (!strcmp(s, "clear")) { a->chat_count = 0; a->chat_in[0] = 0; a->chat_typing = 0; return; }
    if (a->chat_count < 31) {
        snprintf(a->chat[a->chat_count].text, sizeof(a->chat[0].text), "%s", s);
        a->chat[a->chat_count].from_user = 1;
        a->chat_count++;
    }
    a->chat_in[0] = 0;
    // build local reply
    char low[128]; snprintf(low, sizeof(low), "%s", s);
    for (char *p = low; *p; p++) *p = (char)tolower((unsigned char)*p);
    char reply[200];
    struct utsname un; uname(&un);
    if (strstr(low, "hello") || strstr(low, "hi") || strstr(low, "hey")) {
        snprintf(reply, sizeof(reply), "Hey Boss! Great to see you. Smooth, fast, safe-root — what are we building today?");
    } else if (strstr(low, "time") || strstr(low, "date")) {
        time_t tt = time(NULL); struct tm *tm = localtime(&tt);
        char ds[64]; strftime(ds, sizeof(ds), "%A, %B %d - %H:%M", tm);
        snprintf(reply, sizeof(reply), "It is %s on this QEMU clock, Boss.", ds);
    } else if (strstr(low, "kernel") || strstr(low, "uname") || strstr(low, "linux")) {
        snprintf(reply, sizeof(reply), "Running %s %s on %s - Fable Kernel 7.3 LTS, PREEMPT, HZ=1000.", un.sysname, un.release, un.machine);
    } else if (strstr(low, "guard") || strstr(low, "safe") || strstr(low, "brick")) {
        snprintf(reply, sizeof(reply), "Fable Safety Guard is %s. It blocks raw writes to /dev/vda* and destructive rm -rf. Override with: fable-guard allow-danger",
                 g_os.set.guard_on ? "ON" : "OFF");
    } else if (strstr(low, "who are you") || strstr(low, "fable") || strstr(low, "your name")) {
        snprintf(reply, sizeof(reply), "I am Fable - your personal on-device assistant, built for Boss. Fable OS 1.0 with Linux 7.3.");
    } else if (strstr(low, "joke")) {
        snprintf(reply, sizeof(reply), "Why did the kernel cross the road? To schedule the other side, Boss!");
    } else if (strstr(low, "uptime")) {
        FILE *f = fopen("/proc/uptime", "r"); double up = 0;
        if (f) { if (fscanf(f, "%lf", &up) != 1) up = 0; fclose(f); }
        snprintf(reply, sizeof(reply), "System uptime: %d seconds and counting.", (int)up);
    } else if (strstr(low, "memory") || strstr(low, "ram")) {
        long total = 0, avail = 0; char key[64]; long val; char unit[16]; FILE *f = fopen("/proc/meminfo", "r");
        if (f) {
            while (fscanf(f, "%63s %ld %15s", key, &val, unit) == 3) {
                if (!strcmp(key, "MemTotal:")) total = val;
                if (!strcmp(key, "MemAvailable:")) avail = val;
            }
            fclose(f);
        }
        snprintf(reply, sizeof(reply), "Memory: %ld MB available of %ld MB total.", avail / 1024, total / 1024);
    } else if (strstr(low, "battery")) {
        snprintf(reply, sizeof(reply), "Battery: 87%% (simulated - QEMU virt has no battery, Boss).");
    } else if (strstr(low, "wallpaper") || strstr(low, "theme")) {
        snprintf(reply, sizeof(reply), "Open Settings or Photos, Boss - 6 handcrafted wallpapers and a dark/light switch await.");
    } else if (strstr(low, "help")) {
        snprintf(reply, sizeof(reply), "Ask me about: kernel, guard, memory, uptime, time, battery, wallpaper, or say 'joke'. I am an offline demo assistant.");
    } else {
        snprintf(reply, sizeof(reply), "Interesting, Boss! I am an on-device demo assistant in v1.0. Try: kernel, guard, memory, uptime, time, joke, help.");
    }
    snprintf(a->chat_pending, sizeof(a->chat_pending), "%s", reply);
    a->chat_typing = 1;
    a->chat_typing_until = g_os.now + 0.75;
    a->anim_until = g_os.now + 0.1;
}

void apps_init(void) {
    AppState *a = &g_os.apps;
    memset(a, 0, sizeof(*a));
    a->calc_disp[0] = '0'; a->calc_disp[1] = 0; a->calc_fresh = 1;
    a->note_sel = -1; a->photo_sel = -1; a->active_slider = 0; a->calc_press_btn = -1;
    a->note_count = 2;
    snprintf(a->notes[0].title, sizeof(a->notes[0].title), "Welcome to Fable OS");
    snprintf(a->notes[0].body, sizeof(a->notes[0].body), "Hey Boss! Welcome to Fable OS 1.0.\n\nThis is Notes. Tap here and use the on-screen or physical keyboard to type. Everything is smooth, fast and rooted from first boot.");
    a->notes[0].mtime = time(NULL);
    snprintf(a->notes[1].title, sizeof(a->notes[1].title), "QEMU test checklist");
    snprintf(a->notes[1].body, sizeof(a->notes[1].body), "1. Lock screen -> slide up to unlock.\n2. Swipe home for Widgets page.\n3. Open Settings -> switch Dark / Light.\n4. Open Control Center (top-right).\n5. Terminal -> fable-guard status.\n6. Enjoy Fable OS!");
    a->notes[1].mtime = time(NULL) - 3600;
    time_t tt = time(NULL); struct tm *tm = localtime(&tt);
    a->cal_y = tm ? tm->tm_year + 1900 : 2026;
    a->cal_m = tm ? tm->tm_mon : 11;
    a->cal_sel = tm ? tm->tm_mday : 29;
    snprintf(a->files_path, sizeof(a->files_path), "/");
    a->chat_count = 1;
    snprintf(a->chat[0].text, sizeof(a->chat[0].text), "Hey Boss! I am Fable, your on-device assistant. Try asking about the kernel, guard, memory, uptime or say 'joke'.");
    a->chat[0].from_user = 0;
    term_init();
}
