/* Fable OS — vector app icons (no bitmap assets) */
#include "fable.h"

const char *app_name(int app) {
    static const char *names[APP_COUNT] = {
        "Calculator", "Notes", "Terminal", "Settings", "Clock",
        "Photos", "Weather", "Calendar", "Files", "Fable AI"
    };
    return (app >= 0 && app < APP_COUNT) ? names[app] : "App";
}
const char *app_sub(int app) {
    static const char *subs[APP_COUNT] = {
        "Fast math", "Your ideas", "Root shell", "System", "Time",
        "Wallpapers", "Forecast", "Month view", "Browse", "Assistant"
    };
    return (app >= 0 && app < APP_COUNT) ? subs[app] : "";
}
uint32_t app_accent(int app) {
    static const uint32_t cols[APP_COUNT] = {
        0xFFFF9F0A, 0xFFFFD60A, 0xFF30D158, 0xFF8E8E93, 0xFFFFFFFF,
        0xFFFF375F, 0xFF0A84FF, 0xFFFF453A, 0xFF0A84FF, 0xFFBF5AF2
    };
    return (app >= 0 && app < APP_COUNT) ? cols[app] : 0xFF0A84FF;
}

static void icon_base(Canvas *c, float x, float y, float sz, uint32_t top, uint32_t bot) {
    float r = sz * 0.235f;
    g_shadow_rrect(c, x, y, sz, sz, r, sz * 0.075f, 75, C(0, 0, 0));
    g_fill_rrect_grad(c, x, y, sz, sz, r, top, bot, 255);
    g_stroke_rrect(c, x + 1.2f, y + 1.2f, sz - 2.4f, sz - 2.4f, r - 1.2f, 1.4f, C(255, 255, 255), 55);
}
void icon_shadow(Canvas *c, float x, float y, float sz, float r) {
    g_shadow_rrect(c, x, y, sz, sz, r, sz * 0.075f, 75, C(0, 0, 0));
}

void icon_draw_fable(Canvas *c, float cx, float cy, float r, float alpha) {
    g_shadow_rrect(c, cx - r, cy - r, r * 2, r * 2, r * 0.9f, r * 0.22f, (int)(70 * alpha / 255), C(0, 0, 0));
    g_fill_circle(c, cx, cy, r, C(120, 84, 245), alpha);
    g_fill_circle(c, cx - r * 0.22f, cy - r * 0.26f, r * 0.62f, C(210, 120, 255), (int)(150 * alpha / 255));
    g_fill_circle(c, cx + r * 0.30f, cy + r * 0.34f, r * 0.50f, C(255, 90, 170), (int)(150 * alpha / 255));
    float fs = r * 1.30f;
    text_draw(c, cx, cy - fs * 0.62f, "F", fs, 1, C(255, 255, 255), alpha, 1);
}

static void sparkle(Canvas *c, float cx, float cy, float r, uint32_t col, int alpha) {
    g_line(c, cx - r, cy, cx + r, cy, r * 0.34f, col, alpha);
    g_line(c, cx, cy - r, cx, cy + r, r * 0.34f, col, alpha);
    g_fill_circle(c, cx, cy, r * 0.24f, col, alpha);
}

void icon_draw(Canvas *c, int app, float x, float y, float sz) {
    float k = sz / 120.0f;
    switch (app) {
        case APP_CALC: {
            icon_base(c, x, y, sz, C(84, 86, 98), C(26, 27, 34));
            g_fill_rrect(c, x + 18 * k, y + 16 * k, sz - 36 * k, 22 * k, 6 * k, C(235, 238, 246), 220);
            for (int row = 0; row < 3; row++)
                for (int col = 0; col < 4; col++) {
                    float cx = x + (28 + col * 21.5f) * k, cy = y + (56 + row * 20.5f) * k;
                    uint32_t colr = (col == 3) ? C(255, 159, 10) : C(190, 194, 206);
                    g_fill_circle(c, cx + 7.5f * k, cy + 7.5f * k, 7.2f * k, colr, col == 3 ? 255 : 210);
                }
            break;
        }
        case APP_NOTES: {
            icon_base(c, x, y, sz, C(255, 254, 248), C(255, 238, 178));
            g_fill_rrect(c, x + 17 * k, y + 16 * k, sz - 34 * k, 30 * k, 10 * k, C(255, 214, 60), 255);
            g_fill_rect(c, x + 17 * k, y + 34 * k, sz - 34 * k, 13 * k, C(255, 214, 60), 255);
            for (int i = 0; i < 3; i++)
                g_fill_rrect(c, x + 26 * k, y + (60 + i * 17) * k, sz - 52 * k - (i == 2 ? 22 * k : 0), 6 * k, 3 * k,
                             C(150, 140, 110), 190);
            break;
        }
        case APP_TERMINAL: {
            icon_base(c, x, y, sz, C(44, 48, 60), C(8, 10, 14));
            text_draw(c, x + 20 * k, y + 34 * k, ">", 42 * k, 1, C(64, 240, 150), 255, 0);
            g_fill_rrect(c, x + 52 * k, y + 63 * k, 40 * k, 8 * k, 4 * k, C(64, 240, 150), 255);
            break;
        }
        case APP_SETTINGS: {
            icon_base(c, x, y, sz, C(140, 144, 158), C(66, 70, 84));
            float cx = x + sz * 0.5f, cy = y + sz * 0.5f;
            for (int i = 0; i < 8; i++) {
                float a = i * (float)M_PI / 4.0f;
                float x0 = cx + cosf(a) * sz * 0.30f, y0 = cy + sinf(a) * sz * 0.30f;
                float x1 = cx + cosf(a) * sz * 0.42f, y1 = cy + sinf(a) * sz * 0.42f;
                g_line(c, x0, y0, x1, y1, sz * 0.13f, C(245, 246, 250), 240);
            }
            g_fill_circle(c, cx, cy, sz * 0.30f, C(245, 246, 250), 250);
            g_fill_circle(c, cx, cy, sz * 0.145f, C(84, 88, 102), 255);
            break;
        }
        case APP_CLOCK: {
            icon_base(c, x, y, sz, C(252, 252, 254), C(220, 222, 230));
            float cx = x + sz * 0.5f, cy = y + sz * 0.5f, r = sz * 0.40f;
            g_fill_circle(c, cx, cy, r, C(255, 255, 255), 255);
            g_stroke_circle(c, cx, cy, r, 2.4f * k, C(36, 38, 46), 210);
            for (int i = 0; i < 12; i++) {
                float a = i * (float)M_PI / 6.0f;
                float r0 = r * (i % 3 == 0 ? 0.80f : 0.87f), r1 = r * 0.96f;
                g_line(c, cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * r1, cy - cosf(a) * r1,
                       (i % 3 == 0 ? 2.8f : 1.6f) * k, C(36, 38, 46), 230);
            }
            // 10:09 classic
            float ha = (10 + 9.0f / 60.0f) * (float)M_PI / 6.0f;
            float ma = 9.0f * (float)M_PI / 30.0f;
            g_line(c, cx, cy, cx + sinf(ha) * r * 0.50f, cy - cosf(ha) * r * 0.50f, 5.2f * k, C(30, 32, 40), 255);
            g_line(c, cx, cy, cx + sinf(ma) * r * 0.72f, cy - cosf(ma) * r * 0.72f, 3.6f * k, C(30, 32, 40), 255);
            g_fill_circle(c, cx, cy, 4.6f * k, C(255, 149, 0), 255);
            break;
        }
        case APP_PHOTOS: {
            icon_base(c, x, y, sz, C(255, 255, 255), C(236, 238, 244));
            float cx = x + sz * 0.5f, cy = y + sz * 0.5f;
            const uint32_t cols[8] = {
                C(255, 69, 58), C(255, 159, 10), C(255, 214, 10), C(48, 209, 88),
                C(50, 199, 186), C(10, 132, 255), C(94, 92, 230), C(255, 55, 95)
            };
            for (int i = 0; i < 8; i++) {
                float a = i * (float)M_PI / 4.0f;
                float px = cx + cosf(a) * sz * 0.17f, py = cy + sinf(a) * sz * 0.17f;
                g_fill_circle(c, px, py, sz * 0.145f, cols[i], 205);
            }
            g_fill_circle(c, cx, cy, sz * 0.09f, C(255, 255, 255), 170);
            break;
        }
        case APP_WEATHER: {
            icon_base(c, x, y, sz, C(70, 170, 255), C(20, 92, 225));
            float cx = x + sz * 0.63f, cy = y + sz * 0.36f;
            g_fill_circle(c, cx, cy, sz * 0.21f, C(255, 214, 90), 90);
            g_fill_circle(c, cx, cy, sz * 0.135f, C(255, 220, 100), 255);
            g_fill_circle(c, x + sz * 0.36f, y + sz * 0.63f, sz * 0.17f, C(250, 252, 255), 255);
            g_fill_circle(c, x + sz * 0.53f, y + sz * 0.56f, sz * 0.21f, C(255, 255, 255), 255);
            g_fill_circle(c, x + sz * 0.68f, y + sz * 0.65f, sz * 0.145f, C(245, 248, 255), 255);
            g_fill_rrect(c, x + sz * 0.30f, y + sz * 0.60f, sz * 0.46f, sz * 0.18f, sz * 0.09f, C(248, 251, 255), 255);
            break;
        }
        case APP_CALENDAR: {
            time_t tt = time(NULL);
            struct tm *tm = localtime(&tt);
            static const char *mons[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
            icon_base(c, x, y, sz, C(255, 255, 255), C(238, 238, 242));
            g_fill_rrect(c, x, y, sz, sz * 0.36f, sz * 0.235f, C(255, 59, 48), 255);
            g_fill_rect(c, x, y + sz * 0.20f, sz, sz * 0.16f, C(255, 59, 48), 255);
            text_draw(c, x + sz * 0.5f, y + sz * 0.055f, mons[tm ? tm->tm_mon : 0], sz * 0.145f, 1, C(255, 255, 255), 240, 1);
            char day[8];
            snprintf(day, sizeof(day), "%d", tm ? tm->tm_mday : 1);
            text_draw(c, x + sz * 0.5f, y + sz * 0.40f, day, sz * 0.52f, 1, C(24, 24, 30), 255, 1);
            break;
        }
        case APP_FILES: {
            icon_base(c, x, y, sz, C(96, 182, 255), C(26, 108, 240));
            g_fill_rrect(c, x + sz * 0.16f, y + sz * 0.24f, sz * 0.36f, sz * 0.20f, sz * 0.07f, C(215, 235, 255), 245);
            g_fill_rrect_grad(c, x + sz * 0.13f, y + sz * 0.33f, sz * 0.74f, sz * 0.44f, sz * 0.10f,
                              C(250, 252, 255), C(200, 226, 255), 255);
            g_fill_rect(c, x + sz * 0.20f, y + sz * 0.53f, sz * 0.60f, 2.4f * k, C(120, 168, 230), 120);
            break;
        }
        default: { // Fable AI
            icon_base(c, x, y, sz, C(168, 96, 255), C(236, 72, 164));
            float cx = x + sz * 0.5f, cy = y + sz * 0.5f;
            g_fill_circle(c, x + sz * 0.3f, y + sz * 0.30f, sz * 0.34f, C(255, 160, 255), 70);
            text_draw(c, cx, y + sz * 0.20f, "F", sz * 0.62f, 1, C(255, 255, 255), 250, 1);
            sparkle(c, x + sz * 0.76f, y + sz * 0.26f, sz * 0.08f, C(255, 255, 255), 220);
            sparkle(c, x + sz * 0.22f, y + sz * 0.74f, sz * 0.055f, C(255, 255, 255), 190);
            break;
        }
    }
}
