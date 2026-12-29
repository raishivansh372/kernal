/*
 * fablesplash.c — Fable Kernel boot animation for Linux fbdev (/dev/fb0)
 *
 * Parts of Fable OS. MIT/GPL-2.0 compatible.
 * Draws a smooth animated "FABLE" boot splash on the framebuffer:
 *   - deep-space gradient background with drifting particles
 *   - fading / pulsing FABLE wordmark with subtitle
 *   - animated loading bar
 * Handles 16/24/32 bpp framebuffers. Falls back cleanly if no fb is present.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

static struct fb_var_screeninfo var;
static struct fb_fix_screeninfo fix;
static uint8_t *fbmap;
static size_t fbsize;
static int fbfd = -1;

/* ---------- tiny 5x7 font (only glyphs Fable needs) ---------- */
static const uint8_t *glyph(char c)
{
    static const uint8_t A[7] = {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t B[7] = {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
    static const uint8_t D[7] = {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E};
    static const uint8_t E[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
    static const uint8_t F[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
    static const uint8_t G[7] = {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E};
    static const uint8_t H[7] = {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
    static const uint8_t I[7] = {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
    static const uint8_t K[7] = {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
    static const uint8_t L[7] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
    static const uint8_t M[7] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
    static const uint8_t N[7] = {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
    static const uint8_t O[7] = {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    static const uint8_t P[7] = {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
    static const uint8_t R[7] = {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
    static const uint8_t S[7] = {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
    static const uint8_t T[7] = {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
    static const uint8_t U[7] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
    static const uint8_t W[7] = {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
    static const uint8_t Y[7] = {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
    static const uint8_t N0[7] = {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
    static const uint8_t N3[7] = {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E};
    static const uint8_t N7[7] = {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
    static const uint8_t DOT[7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00};
    static const uint8_t DASH[7] = {0x00, 0x00, 0x00, 0x0E, 0x00, 0x00, 0x00};
    static const uint8_t ZERO[7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    switch (c) {
    case 'A': return A; case 'B': return B; case 'D': return D;
    case 'E': return E; case 'F': return F; case 'G': return G;
    case 'H': return H; case 'I': return I; case 'K': return K;
    case 'L': return L; case 'M': return M; case 'N': return N;
    case 'O': return O; case 'P': return P; case 'R': return R;
    case 'S': return S; case 'T': return T; case 'U': return U;
    case 'W': return W; case 'Y': return Y;
    case '0': return N0; case '3': return N3; case '7': return N7;
    case '.': return DOT; case '-': return DASH;
    default: return ZERO;
    }
}

/* ---------- framebuffer helpers ---------- */
static inline void fb_put(int x, int y, uint32_t rgb)
{
    if (x < 0 || y < 0 || x >= (int)var.xres || y >= (int)var.yres)
        return;
    unsigned int bpp = var.bits_per_pixel;
    size_t off = (size_t)y * fix.line_length + (size_t)x * (bpp / 8);
    if (off + bpp / 8 > fbsize)
        return;
    if (bpp == 32) {
        uint32_t v = ((rgb >> 16) & 0xff) << var.red.offset |
                     ((rgb >> 8) & 0xff) << var.green.offset |
                     (rgb & 0xff) << var.blue.offset;
        *(uint32_t *)(fbmap + off) = v;
    } else if (bpp == 16) {
        uint16_t r = (uint16_t)(((rgb >> 16) & 0xf8) << 8);
        uint16_t g = (uint16_t)(((rgb >> 8) & 0xfc) << 3);
        uint16_t b = (uint16_t)((rgb & 0xf8) >> 3);
        *(uint16_t *)(fbmap + off) = (uint16_t)(r | g | b);
    } else if (bpp == 24) {
        fbmap[off + 0] = (uint8_t)(rgb & 0xff);
        fbmap[off + 1] = (uint8_t)((rgb >> 8) & 0xff);
        fbmap[off + 2] = (uint8_t)((rgb >> 16) & 0xff);
    }
}

static inline void fb_fill_rect(int x0, int y0, int x1, int y1, uint32_t rgb)
{
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (int)var.xres) x1 = (int)var.xres;
    if (y1 > (int)var.yres) y1 = (int)var.yres;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            fb_put(x, y, rgb);
}

static inline uint32_t blend(uint32_t a, uint32_t b, int t)
{
    if (t < 0) t = 0;
    if (t > 255) t = 255;
    int ar = (a >> 16) & 0xff, ag = (a >> 8) & 0xff, ab = a & 0xff;
    int br = (b >> 16) & 0xff, bg = (b >> 8) & 0xff, bb = b & 0xff;
    int r = ar + (br - ar) * t / 255;
    int g = ag + (bg - ag) * t / 255;
    int bl = ab + (bb - ab) * t / 255;
    return (uint32_t)((r << 16) | (g << 8) | bl);
}

static int text_width(const char *s, int scale)
{
    int n = (int)strlen(s);
    return n > 0 ? n * 6 * scale - scale : 0;
}

static void draw_text(int x, int y, const char *s, int scale, uint32_t rgb)
{
    for (const char *p = s; *p; p++, x += 6 * scale) {
        const uint8_t *g = glyph(*p);
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (g[row] & (1 << (4 - col)))
                    fb_fill_rect(x + col * scale, y + row * scale,
                                 x + (col + 1) * scale, y + (row + 1) * scale, rgb);
    }
}

static void draw_centered(int y, const char *s, int scale, uint32_t rgb)
{
    int w = text_width(s, scale);
    draw_text(((int)var.xres - w) / 2, y, s, scale, rgb);
}

static uint64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}

static void msleep(int ms)
{
    struct timespec ts = {ms / 1000, (long)(ms % 1000) * 1000000L};
    nanosleep(&ts, NULL);
}

/* ---------- frame renderer ---------- */
static void render_frame(int W, int H, double progress, uint64_t t_ms)
{
    /* background: vertical gradient #070A1A -> #1A0F3A with slow pulse */
    int pulse = (int)(20.0 + 18.0 * (0.5 + 0.5 * __builtin_sin((double)t_ms / 420.0)));
    for (int y = 0; y < H; y++) {
        int k = y * 255 / (H > 1 ? H - 1 : 1);
        uint32_t base = blend(0x060818, 0x160B34, k);
        /* subtle horizontal sheen */
        uint32_t rowc = blend(base, 0x22336B, pulse * (H - y) / (H * 6));
        for (int x = 0; x < W; x++)
            fb_put(x, y, rowc);
    }

    /* drifting particles */
    for (int i = 0; i < 46; i++) {
        int seed = i * 7919 + 13;
        int sx = (seed * 37 + (int)(t_ms / (10 + (i % 7) * 4))) % W;
        int sy = (seed * 53) % (H * 3 / 4);
        int bright = 90 + (i * 53) % 140;
        uint32_t c = blend(0x1A1F45, 0xB8CCFF, bright);
        int sz = (i % 5 == 0) ? 3 : 2;
        fb_fill_rect(sx, sy, sx + sz, sy + sz, c);
    }

    /* fade-in / pulse */
    double intro = progress < 0.22 ? progress / 0.22 : 1.0;
    if (intro > 1.0) intro = 1.0;
    int bright = (int)(255.0 * (0.35 + 0.65 * intro));
    double sp = 0.5 + 0.5 * __builtin_sin((double)t_ms / 140.0);
    uint32_t accent = blend(0x35E0FF, 0xFFFFFF, (int)(sp * 110.0));
    uint32_t title = blend(0x23315A, accent, bright);

    /* main title FABLE with slight scale breathing on intro */
    int ts = W / 92;
    if (ts < 3) ts = 3;
    int tw = text_width("FABLE", ts);
    int tx = (W - tw) / 2;
    int ty = H * 36 / 100;
    /* glow shadow */
    draw_text(tx + 2, ty + 2, "FABLE", ts, 0x0A1024);
    draw_text(tx, ty, "FABLE", ts, title);

    /* underline sweep */
    int line_w = (int)(tw * (0.25 + 0.75 * progress));
    int ly = ty + 8 * ts + ts;
    fb_fill_rect((W - line_w) / 2, ly, (W + line_w) / 2, ly + ts / 2 + 1, accent);

    /* subtitle */
    int sub_s = W / 260;
    if (sub_s < 2) sub_s = 2;
    uint32_t subc = blend(0x1E2A55, 0xDCE8FF, bright);
    draw_centered(ly + ts * 2 + 4, "KERNEL 7.3 LTS", sub_s, subc);

    int tag_s = W / 360;
    if (tag_s < 2) tag_s = 2;
    draw_centered(H * 62 / 100, "SMOOTH - FAST - SAFE ROOT", tag_s,
                  blend(0x1D2447, 0x8FA9E8, bright));

    /* loading bar */
    int bw = W * 46 / 100;
    int bh = W / 190;
    if (bh < 4) bh = 4;
    int bx = (W - bw) / 2;
    int by = H * 74 / 100;
    fb_fill_rect(bx - 2, by - 2, bx + bw + 2, by + bh + 2, 0x2A3560);
    fb_fill_rect(bx, by, bx + bw, by + bh, 0x0C1228);
    int fill = (int)(bw * progress);
    if (fill > 4) {
        for (int x = 0; x < fill; x++) {
            int k = x * 255 / (bw > 1 ? bw - 1 : 1);
            uint32_t c = blend(0x35E0FF, 0x9B6CFF, k);
            fb_fill_rect(bx + x, by, bx + x + 1, by + bh, c);
        }
        /* moving highlight */
        int hx = bx + (int)((t_ms / 3) % (bw > 1 ? bw : 1));
        if (hx < bx + fill)
            fb_fill_rect(hx - 8, by, hx + 8 < bx + fill ? hx + 8 : bx + fill, by + bh,
                         0xFFFFFF);
    }

    /* status line */
    int st_s = W / 360;
    if (st_s < 2) st_s = 2;
    int dots = (int)((t_ms / 220) % 4);
    char status[40];
    snprintf(status, sizeof(status), "BOOTING%.*s", dots, "...");
    if (progress >= 1.0)
        strcpy(status, "READY");
    draw_centered(by + bh + bh * 2 + 6, progress >= 1.0 ? "READY" : status, st_s,
                  0xC9D6FF);

    /* corner wordmark */
    draw_text(18, 14, "FABLE", 2, 0x6F86C9);
    const char *v = "V1.0";
    draw_text(W - text_width(v, 2) - 18, 14, v, 2, 0x6F86C9);
}

int main(int argc, char **argv)
{
    int duration_ms = 3000;
    int selftest = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--duration") && i + 1 < argc)
            duration_ms = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--selftest"))
            selftest = 1;
        else if (!strcmp(argv[i], "--help")) {
            printf("fablesplash [--duration MS] [--selftest]\n");
            return 0;
        }
    }
    if (duration_ms < 100) duration_ms = 100;

    fbfd = open("/dev/fb0", O_RDWR);
    if (fbfd < 0) {
        printf("fablesplash: no /dev/fb0 (%s) - serial fallback\n", strerror(errno));
        return 0;
    }
    if (ioctl(fbfd, FBIOGET_FSCREENINFO, &fix) < 0 ||
        ioctl(fbfd, FBIOGET_VSCREENINFO, &var) < 0) {
        printf("fablesplash: fb ioctl failed: %s\n", strerror(errno));
        close(fbfd);
        return 0;
    }
    fbsize = (size_t)fix.line_length * var.yres;
    if (fix.smem_len && fbsize > fix.smem_len)
        fbsize = fix.smem_len;
    fbmap = mmap(NULL, fbsize, PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
    if (fbmap == MAP_FAILED) {
        printf("fablesplash: mmap failed: %s\n", strerror(errno));
        close(fbfd);
        return 0;
    }

    int W = (int)var.xres, H = (int)var.yres;
    printf("fablesplash: rendering %dx%d @ %ubpp for %dms\n", W, H,
           var.bits_per_pixel, duration_ms);

    uint64_t t0 = now_ms();
    int frame = 0;
    const int frame_ms = 33; /* ~30 fps */
    for (;;) {
        uint64_t t = now_ms() - t0;
        if (t > (uint64_t)duration_ms)
            break;
        double p = (double)t / (double)duration_ms;
        if (p > 1.0) p = 1.0;
        render_frame(W, H, p, t);
        frame++;
        uint64_t elapsed = now_ms() - t0;
        uint64_t target = (uint64_t)(frame * frame_ms);
        if (target > elapsed)
            msleep((int)(target - elapsed));
        if (selftest && frame >= 8)
            break;
    }
    /* final clean frame */
    render_frame(W, H, 1.0, (uint64_t)duration_ms);
    msync(fbmap, fbsize, MS_SYNC);
    printf("fablesplash: animation complete (%d frames)\n", frame);
    munmap(fbmap, fbsize);
    close(fbfd);
    return 0;
}
