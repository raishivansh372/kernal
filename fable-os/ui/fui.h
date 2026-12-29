/* Fable OS — low level framebuffer / vector UI toolkit */
#ifndef FUI_H
#define FUI_H

#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#define UI_W 1280
#define UI_H 800

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct { uint32_t *px; int w, h; } Canvas;

static inline uint32_t C(int r, int g, int b) {
    return 0xFF000000u | ((uint32_t)(r & 255) << 16) | ((uint32_t)(g & 255) << 8) | (uint32_t)(b & 255);
}
static inline uint32_t CA(int r, int g, int b, int a) {
    return ((uint32_t)(a & 255) << 24) | ((uint32_t)(r & 255) << 16) | ((uint32_t)(g & 255) << 8) | (uint32_t)(b & 255);
}
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float ease_out_cubic(float t) { float u = 1 - t; return 1 - u * u * u; }
static inline float ease_in_cubic(float t) { return t * t * t; }
static inline float ease_in_out(float t) { return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2; }
static inline float ease_out_back(float t) { float c1 = 1.70158f, c3 = c1 + 1, u = t - 1; return 1 + c3 * u * u * u + c1 * u * u; }
static inline float ease_out_expo(float t) { return t >= 1 ? 1 : 1 - powf(2, -10 * t); }

uint32_t col_lerp(uint32_t a, uint32_t b, float t);
uint32_t col_alpha(uint32_t c, int a);

void cv_init(Canvas *c, int w, int h);
void cv_free(Canvas *c);
void cv_clear(Canvas *c, uint32_t col);
void cv_clear_transparent(Canvas *c);
void cv_copy(Canvas *dst, const Canvas *src);

void g_blend(Canvas *c, int x, int y, uint32_t col, int a);
void g_fill_rect(Canvas *c, float x, float y, float w, float h, uint32_t col, int alpha);
void g_fill_rect_grad(Canvas *c, float x, float y, float w, float h, uint32_t top, uint32_t bot, int alpha);
void g_fill_rrect(Canvas *c, float x, float y, float w, float h, float r, uint32_t col, int alpha);
void g_fill_rrect_grad(Canvas *c, float x, float y, float w, float h, float r, uint32_t top, uint32_t bot, int alpha);
void g_stroke_rrect(Canvas *c, float x, float y, float w, float h, float r, float t, uint32_t col, int alpha);
void g_shadow_rrect(Canvas *c, float x, float y, float w, float h, float r, float spread, int alpha, uint32_t col);
void g_fill_circle(Canvas *c, float cx, float cy, float r, uint32_t col, int alpha);
void g_stroke_circle(Canvas *c, float cx, float cy, float r, float t, uint32_t col, int alpha);
void g_arc(Canvas *c, float cx, float cy, float r, float t, float a0, float a1, uint32_t col, int alpha);
void g_line(Canvas *c, float x0, float y0, float x1, float y1, float t, uint32_t col, int alpha);
void g_blit(Canvas *dst, float x, float y, float w, float h, const Canvas *src, int alpha);
void g_blit_rrect(Canvas *dst, float x, float y, float w, float h, float r, const Canvas *src, int alpha);
void g_blit_rrect_region(Canvas *dst, float x, float y, float w, float h, float r,
                         const Canvas *src, float sx, float sy, float sw, float sh, int alpha);
void g_tex_rrect_region(Canvas *dst, float x, float y, float w, float h, float r,
                        const Canvas *src, float sx, float sy, float sw, float sh, int alpha);
void g_blur_canvas(Canvas *dst, const Canvas *src, int radius);
void g_upscale(Canvas *dst, const Canvas *src);

int font_init(const char *regular, const char *bold);
int text_w(const char *s, float size, int bold);
int text_draw(Canvas *c, float x, float y, const char *s, float size, int bold, uint32_t col, int alpha, int align);
int text_wrap(Canvas *c, float x, float y, float maxw, float size, int bold, uint32_t col, int alpha,
              const char *s, int maxlines);
int text_h(float size);

#define FK_ESC 0x10001
#define FK_ENTER 0x10002
#define FK_BACKSPACE 0x10003
#define FK_SHIFT 0x10004
#define FK_TAB 0x10005
#define FK_UP 0x10006
#define FK_DOWN 0x10007
#define FK_LEFT 0x10008
#define FK_RIGHT 0x10009
#define FK_DELETE 0x1000A

typedef struct {
    int has_pointer;
    float x, y;       // design coordinates (1280x800)
    int down;         // held
    int pressed;      // went down this frame
    int released;     // went up this frame
    float dx, dy;     // movement this frame
    int keys[16];
    int nkeys;
} Input;

int input_init(void);
void input_poll(Input *in, float dt);
void input_shutdown(void);

double mono_ms(void);

#endif
