/* Fable OS — entry point: fbdev live loop, headless PNG renderer, selftest */
#define _GNU_SOURCE
#include "fable.h"
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#ifdef FABLE_HAVE_ZLIB
#include <zlib.h>
#endif

// ======================= image writers =======================
#ifdef FABLE_HAVE_ZLIB
static void put_be32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8); p[3] = (unsigned char)v;
}
static void png_chunk(FILE *f, const char *type, const unsigned char *data, uint32_t len) {
    unsigned char hdr[8], crcb[4];
    put_be32(hdr, len);
    memcpy(hdr + 4, type, 4);
    fwrite(hdr, 1, 8, f);
    if (len) fwrite(data, 1, len, f);
    uLong crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, (const Bytef *)type, 4);
    if (len) crc = crc32(crc, (const Bytef *)data, len);
    put_be32(crcb, (uint32_t)crc);
    fwrite(crcb, 1, 4, f);
}
static int write_png(const char *path, const Canvas *c) {
    size_t stride = (size_t)c->w * 3 + 1;
    size_t rawlen = stride * (size_t)c->h;
    unsigned char *raw = (unsigned char *)malloc(rawlen);
    if (!raw) return -1;
    for (int y = 0; y < c->h; y++) {
        unsigned char *row = raw + (size_t)y * stride;
        const uint32_t *src = c->px + (size_t)y * c->w;
        row[0] = 0;
        for (int x = 0; x < c->w; x++) {
            uint32_t p = src[x];
            row[1 + x * 3 + 0] = (unsigned char)((p >> 16) & 255);
            row[1 + x * 3 + 1] = (unsigned char)((p >> 8) & 255);
            row[1 + x * 3 + 2] = (unsigned char)(p & 255);
        }
    }
    uLongf comp_len = compressBound((uLong)rawlen);
    unsigned char *comp = (unsigned char *)malloc(comp_len);
    if (!comp) { free(raw); return -1; }
    if (compress2(comp, &comp_len, raw, (uLong)rawlen, 6) != Z_OK) { free(raw); free(comp); return -1; }
    free(raw);
    FILE *f = fopen(path, "wb");
    if (!f) { free(comp); return -1; }
    static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    fwrite(sig, 1, 8, f);
    unsigned char ihdr[13];
    put_be32(ihdr, (uint32_t)c->w); put_be32(ihdr + 4, (uint32_t)c->h);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    png_chunk(f, "IHDR", ihdr, 13);
    png_chunk(f, "IDAT", comp, (uint32_t)comp_len);
    png_chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(comp);
    return 0;
}
#endif
static int write_ppm(const char *path, const Canvas *c) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P6\n%d %d\n255\n", c->w, c->h);
    for (int y = 0; y < c->h; y++) {
        const uint32_t *src = c->px + (size_t)y * c->w;
        for (int x = 0; x < c->w; x++) {
            unsigned char rgb[3] = {(unsigned char)((src[x] >> 16) & 255),
                                    (unsigned char)((src[x] >> 8) & 255),
                                    (unsigned char)(src[x] & 255)};
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
    return 0;
}
static int write_image(const char *outdir, const char *name, const Canvas *c) {
    char path[512];
    const char *slash = strrchr(name, '.');
#ifdef FABLE_HAVE_ZLIB
    if (!slash || strcmp(slash, ".png") == 0) {
        snprintf(path, sizeof(path), "%s/%s.png", outdir, name);
        return write_png(path, c);
    }
#else
    (void)slash;
#endif
    snprintf(path, sizeof(path), "%s/%s.ppm", outdir, name);
    return write_ppm(path, c);
}

// ======================= preview scenes =======================
static Canvas g_frame;

static void scene_reset(double t) {
    os_lock();
    g_os.now = t;
    g_os.set.dark = 1;
    g_os.set.wallpaper = 0;
    g_os.set.perf_mode = 0;
    g_os.set.guard_on = 1;
    g_os.set.brightness = 100;
    g_os.set.volume = 70;
    g_os.set.wifi = 1;
    g_os.set.bluetooth = 1;
    g_os.set.airplane = 0;
    g_os.toast[0] = 0;
    g_os.app = -1;
    g_os.app_closing = 0;
    g_os.kb_open = 0;
    g_os.shift = 0;
    g_os.cc_slider = 0;
    g_os.last_pointer_move = t - 10000;
    g_os.pointer_visible = 0;
    g_os.pointer_down = 0;
    tw_set(&g_os.lock_open, 0);
    tw_set(&g_os.app_p, 0);
    tw_set(&g_os.cc_p, 0);
    tw_set(&g_os.kb_p, 0);
    tw_set(&g_os.page, 0);
    apps_init();
    theme_apply();
    theme_ensure_wall(g_os.set.wallpaper);
    home_rebuild_all();
}

static void settle(double t) {
    g_os.last_pointer_move = t - 10000;
    os_update(t);
    os_render(&g_frame);
}

static void preview_open(int app, double t) {
    float x, y, sz;
    icon_slot(0, app, &x, &y, &sz);
    os_open_app(app, x, y, sz, sz);
    tw_set(&g_os.app_p, 1);
    g_os.apps.anim_until = t + 100000;
    g_os.last_pointer_move = t - 10000;
    os_update(t);
}

static const char *g_scene_names[] = {
    "01-lock", "02-home", "03-widgets", "04-settings", "05-control-center",
    "06-calculator", "07-terminal", "08-notes", "09-clock", "10-photos",
    "11-photo-view", "12-weather", "13-calendar", "14-files", "15-fable-ai",
    "16-light-home", "17-light-settings"
};
static const int g_scene_count = (int)(sizeof(g_scene_names) / sizeof(g_scene_names[0]));

static void preview_build(int scene, double t) {
    scene_reset(t);
    AppState *a = &g_os.apps;
    switch (scene) {
        case 0:
            tw_set(&g_os.lock_open, 0);
            break;
        case 1:
            tw_set(&g_os.lock_open, 0);
            g_os.screen = SCREEN_HOME;
            break;
        case 2:
            tw_set(&g_os.lock_open, 0);
            g_os.screen = SCREEN_HOME;
            tw_set(&g_os.page, 1);
            break;
        case 3:
            preview_open(APP_SETTINGS, t);
            break;
        case 4:
            g_os.screen = SCREEN_HOME;
            tw_to(&g_os.cc_p, 1, 0.4f, EASE_OUT_CUBIC, t - 1000);
            tw_set(&g_os.cc_p, 1);
            break;
        case 5:
            preview_open(APP_CALC, t);
            snprintf(a->calc_disp, sizeof(a->calc_disp), "1280");
            a->calc_acc = 1280; a->calc_op = 0; a->calc_fresh = 1;
            break;
        case 6:
            preview_open(APP_TERMINAL, t);
            a->term_count = 0;
            snprintf(a->term_lines[a->term_count++], 200, "Fable OS Terminal 1.0  (Linux 7.3.0-Fable aarch64)");
            snprintf(a->term_lines[a->term_count++], 200, "Root from first boot - Safety Guard active");
            snprintf(a->term_lines[a->term_count++], 200, "");
            snprintf(a->term_lines[a->term_count++], 200, "fable:~# uname -srm");
            snprintf(a->term_lines[a->term_count++], 200, "Linux 7.3.0-Fable aarch64");
            snprintf(a->term_lines[a->term_count++], 200, "fable:~# id");
            snprintf(a->term_lines[a->term_count++], 200, "uid=0(root) gid=0(root) groups=0(root)");
            snprintf(a->term_lines[a->term_count++], 200, "fable:~# fable-guard status");
            snprintf(a->term_lines[a->term_count++], 200, "[Fable Guard] ACTIVE - protecting /dev/vda*");
            snprintf(a->term_lines[a->term_count++], 200, "");
            snprintf(a->term_lines[a->term_count++], 200, "(Try the command chips below)");
            snprintf(a->term_lines[a->term_count++], 200, "");
            snprintf(a->term_in, sizeof(a->term_in), "fable-guard status");
            break;
        case 7:
            preview_open(APP_NOTES, t);
            a->note_sel = 0;
            g_os.kb_open = 1;
            tw_set(&g_os.kb_p, 1);
            break;
        case 8:
            preview_open(APP_CLOCK, t);
            break;
        case 9:
            preview_open(APP_PHOTOS, t);
            break;
        case 10:
            preview_open(APP_PHOTOS, t);
            a->photo_sel = 3;
            g_os.set.wallpaper = 3;
            theme_ensure_wall(3);
            home_rebuild_all();
            break;
        case 11:
            preview_open(APP_WEATHER, t);
            break;
        case 12:
            preview_open(APP_CALENDAR, t);
            break;
        case 13:
            preview_open(APP_FILES, t);
#ifdef FABLE_HOST
            {
                char cwd[200];
                if (getcwd(cwd, sizeof(cwd))) snprintf(a->files_path, sizeof(a->files_path), "%s", cwd);
            }
#endif
            break;
        case 14:
            preview_open(APP_AI, t);
            g_os.now = t;
            {
                const char *q = "tell me about the kernel";
                for (const char *p = q; *p; p++) { char s[2] = {*p, 0}; apps_text(s); }
                a->anim_until = t + 100000;
                apps_return();
                a->chat_typing_until = t - 10;
                apps_tick(t);
                a->anim_until = t + 100000;
            }
            break;
        case 15:
            g_os.set.dark = 0;
            g_os.set.wallpaper = 1;
            theme_apply();
            theme_ensure_wall(1);
            home_rebuild_all();
            g_os.screen = SCREEN_HOME;
            break;
        case 16:
            g_os.set.dark = 0;
            g_os.set.wallpaper = 3;
            theme_apply();
            theme_ensure_wall(3);
            home_rebuild_all();
            preview_open(APP_SETTINGS, t);
            break;
        default:
            break;
    }
}

void os_preview_scene(int scene, const char *outdir) {
    if (scene < 0 || scene >= g_scene_count) return;
    double t = 1000000.0 + scene * 10000.0;
    preview_build(scene, t);
    settle(t + 400);
    write_image(outdir, g_scene_names[scene], &g_frame);
}

// ======================= fbdev =======================
typedef struct {
    int fd;
    uint32_t *mem;
    size_t mem_len;
    struct fb_var_screeninfo var;
    struct fb_fix_screeninfo fix;
    int bpp;
} FbDev;

static int fb_open(FbDev *fb) {
    memset(fb, 0, sizeof(*fb));
    fb->fd = open("/dev/fb0", O_RDWR);
    if (fb->fd < 0) fb->fd = open("/dev/fb0", O_RDONLY);
    if (fb->fd < 0) return -1;
    if (ioctl(fb->fd, FBIOGET_VSCREENINFO, &fb->var) < 0) { close(fb->fd); fb->fd = -1; return -1; }
    if (ioctl(fb->fd, FBIOGET_FSCREENINFO, &fb->fix) < 0) { close(fb->fd); fb->fd = -1; return -1; }
    fb->mem_len = fb->fix.smem_len;
    if (fb->mem_len == 0) fb->mem_len = (size_t)fb->fix.line_length * fb->var.yres;
    fb->mem = (uint32_t *)mmap(NULL, fb->mem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fb->fd, 0);
    if (fb->mem == MAP_FAILED) { fb->mem = NULL; close(fb->fd); fb->fd = -1; return -1; }
    fb->bpp = fb->var.bits_per_pixel;
    return 0;
}
static void fb_present(FbDev *fb, const Canvas *c) {
    if (!fb->mem) return;
    int w = c->w, h = c->h;
    if (w > (int)fb->var.xres) w = (int)fb->var.xres;
    if (h > (int)fb->var.yres) h = (int)fb->var.yres;
    size_t stride = fb->fix.line_length ? fb->fix.line_length : (size_t)fb->var.xres_virtual * fb->bpp / 8;
    unsigned char *base = (unsigned char *)fb->mem;
    if (fb->bpp == 32) {
        for (int y = 0; y < h; y++) {
            uint32_t *dst = (uint32_t *)(base + (size_t)y * stride);
            const uint32_t *src = c->px + (size_t)y * c->w;
            for (int x = 0; x < w; x++) dst[x] = 0xFF000000u | (src[x] & 0x00FFFFFFu);
        }
    } else if (fb->bpp == 16) {
        for (int y = 0; y < h; y++) {
            uint16_t *dst = (uint16_t *)(base + (size_t)y * stride);
            const uint32_t *src = c->px + (size_t)y * c->w;
            for (int x = 0; x < w; x++) {
                uint32_t p = src[x];
                int r = (p >> 19) & 31, g = (p >> 10) & 63, b = (p >> 3) & 31;
                dst[x] = (uint16_t)((r << 11) | (g << 5) | b);
            }
        }
    }
}

// ======================= live loop =======================
static volatile sig_atomic_t g_stop = 0;
static void on_sig(int sig) { (void)sig; g_stop = 1; }

int main(int argc, char **argv) {
    const char *font_reg = "/usr/share/fonts/fable/DejaVuSans.ttf";
    const char *font_bold = "/usr/share/fonts/fable/DejaVuSans-Bold.ttf";
    const char *render_dir = NULL;
    int selftest = 0, live = 0, headless = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--live")) live = 1;
        else if (!strcmp(argv[i], "--render") && i + 1 < argc) render_dir = argv[++i];
        else if (!strcmp(argv[i], "--selftest")) selftest = 1;
        else if (!strcmp(argv[i], "--headless")) headless = 1;
        else if (!strcmp(argv[i], "--font-regular") && i + 1 < argc) font_reg = argv[++i];
        else if (!strcmp(argv[i], "--font-bold") && i + 1 < argc) font_bold = argv[++i];
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            printf("Fable OS UI %s\n", FABLE_OS_VERSION);
            printf("Usage: fableui [--live] [--headless] [--render DIR] [--selftest]\n");
            printf("                [--font-regular PATH] [--font-bold PATH]\n");
            return 0;
        }
    }
    const char *env_reg = getenv("FABLE_FONT_REGULAR");
    const char *env_bold = getenv("FABLE_FONT_BOLD");
    if (env_reg && *env_reg) font_reg = env_reg;
    if (env_bold && *env_bold) font_bold = env_bold;

    if (!font_init(font_reg, font_bold)) {
        fprintf(stderr, "fableui: error: could not load fonts (%s / %s)\n", font_reg, font_bold);
        return 2;
    }
    if (!render_dir && !selftest && !live) live = 1;

    if (render_dir) {
        mkdir(render_dir, 0755);
        cv_init(&g_frame, UI_W, UI_H);
        os_init();
        for (int i = 0; i < g_scene_count; i++) {
            os_preview_scene(i, render_dir);
            printf("rendered %s/%s.png\n", render_dir, g_scene_names[i]);
            fflush(stdout);
        }
        printf("FABLE_RENDER_DONE scenes=%d\n", g_scene_count);
        return 0;
    }

    if (selftest) {
        cv_init(&g_frame, UI_W, UI_H);
        os_init();
        double t = 500000.0;
        preview_build(0, t); settle(t + 400);
        if (text_w("Fable OS", 24, 1) < 40) { fprintf(stderr, "fableui: selftest failed: font metrics\n"); return 1; }
        preview_build(1, t + 10000); settle(t + 10400);
        preview_build(7, t + 20000); settle(t + 20400);
        preview_build(4, t + 30000); settle(t + 30400);
        // verify frame has non-trivial content
        long bright = 0;
        for (int i = 0; i < UI_W * UI_H; i += 7) {
            uint32_t p = g_frame.px[i];
            int r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
            bright += r + g + b;
        }
        if (bright / (UI_W * UI_H / 7 * 3) < 8) { fprintf(stderr, "fableui: selftest failed: frame is blank\n"); return 1; }
        printf("FABLE_UI_SELFTEST_OK fps_target=60 canvas=%dx%d fonts=ok text_w=%d\n",
               UI_W, UI_H, text_w("Fable OS", 24, 1));
        return 0;
    }

    // -------- live mode --------
    os_init();
    g_os.headless = headless;
    cv_init(&g_frame, UI_W, UI_H);
    input_init();
    FbDev fb;
    int have_fb = 0;
    if (!headless) {
        if (fb_open(&fb) == 0) {
            have_fb = 1;
            printf("fableui: fb0 %ux%u %dbpp stride=%u\n", fb.var.xres, fb.var.yres, fb.bpp, fb.fix.line_length);
        } else {
            fprintf(stderr, "fableui: warning: /dev/fb0 unavailable (%s), running headless\n", strerror(errno));
        }
    }
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    printf("FABLE_UI_BOOT Fable OS %s · %dx%d\n", FABLE_OS_VERSION, UI_W, UI_H);
    fflush(stdout);

    double prev = mono_ms();
    double next_frame = prev;
    int first = 1;
    while (!g_stop && !g_os.quit) {
        double now = mono_ms();
        float dt = (float)((now - prev) / 1000.0);
        if (dt > 0.1f) dt = 0.1f;
        prev = now;
        Input in;
        input_poll(&in, dt);
        os_input(&in);
        os_update(now);
        int need = os_needs_redraw(now);
        if (first || need) {
            os_render(&g_frame);
            if (have_fb) fb_present(&fb, &g_frame);
            if (first) {
                printf("FABLE_UI_READY\n");
                fflush(stdout);
                first = 0;
            }
        }
        // ~60 fps pacing
        next_frame += 16.6667;
        now = mono_ms();
        if (next_frame < now) next_frame = now;
        double wait_us = (next_frame - now) * 1000.0;
        if (wait_us > 1000) usleep((useconds_t)wait_us);
    }
    input_shutdown();
    if (have_fb) {
        if (fb.mem) munmap(fb.mem, fb.mem_len);
        if (fb.fd >= 0) close(fb.fd);
    }
    return 0;
}
