/* Fable OS — evdev input (virtio-tablet / mouse / touchscreen + keyboard) */
#include "fable.h"
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/input.h>
#include <linux/input-event-codes.h>
#include <stdlib.h>

#define MAX_DEVS 24
typedef struct {
    int fd;
    int abs_x, abs_y;   // evdev abs codes, 0 if not absolute
    int minx, maxx, miny, maxy;
    int rel;
} Dev;

static Dev g_devs[MAX_DEVS];
static int g_ndevs;
static int g_dev_fd[32];
static int g_scan_inited;
static float g_px = UI_W * 0.5f, g_py = UI_H * 0.5f;
static int g_down = 0;
static int g_shift = 0;
static int g_pointer_seen = 0;

static void add_abs(int fd, int code_x, int code_y) {
    struct input_absinfo xi, yi;
    if (ioctl(fd, EVIOCGABS(code_x), &xi) < 0) return;
    if (ioctl(fd, EVIOCGABS(code_y), &yi) < 0) return;
    if (xi.maximum <= xi.minimum || yi.maximum <= yi.minimum) return;
    Dev *d = &g_devs[g_ndevs++];
    d->fd = fd; d->abs_x = code_x; d->abs_y = code_y;
    d->minx = xi.minimum; d->maxx = xi.maximum;
    d->miny = yi.minimum; d->maxy = yi.maximum;
    d->rel = 0;
}

/* Try to classify one /dev/input/eventN. Returns 1 if a usable device was added. */
static int probe_device(int idx, int fd) {
    unsigned long evbits[(EV_MAX + 8 * sizeof(long)) / (8 * sizeof(long))];
    unsigned long absbits[(ABS_MAX + 8 * sizeof(long)) / (8 * sizeof(long))];
    memset(evbits, 0, sizeof(evbits));
    memset(absbits, 0, sizeof(absbits));
    int ok = 0;
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0) return 0;
    int has_abs = (evbits[0] >> EV_ABS) & 1;
    int has_rel = (evbits[0] >> EV_REL) & 1;
    int has_key = (evbits[0] >> EV_KEY) & 1;
    if (has_abs && ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits) >= 0) {
        int before = g_ndevs;
        if ((absbits[0] >> ABS_X) & 1) add_abs(fd, ABS_X, ABS_Y);
        else if (ABS_MT_POSITION_X < ABS_MAX && ((absbits[0] >> ABS_MT_POSITION_X) & 1))
            add_abs(fd, ABS_MT_POSITION_X, ABS_MT_POSITION_Y);
        if (g_ndevs > before) {
            g_dev_fd[idx] = fd;
            ok = 1;
        }
    }
    if (!ok && has_rel && g_ndevs < MAX_DEVS) {
        Dev *d = &g_devs[g_ndevs++];
        d->fd = fd; d->abs_x = 0; d->abs_y = 0; d->rel = 1;
        g_dev_fd[idx] = fd;
        ok = 1;
    }
    if (!ok && has_key && g_ndevs < MAX_DEVS) {
        Dev *d = &g_devs[g_ndevs++];
        d->fd = fd; d->abs_x = 0; d->abs_y = 0; d->rel = 0;
        g_dev_fd[idx] = fd;
        ok = 1;
    }
    return ok;
}

static void input_scan(void) {
    for (int i = 0; i < 32 && g_ndevs < MAX_DEVS; i++) {
        if (g_dev_fd[i] != -1) continue;
        char path[64];
        snprintf(path, sizeof(path), "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        if (!probe_device(i, fd)) {
            close(fd);
            g_dev_fd[i] = -2; // not usable, don't retry forever
        }
    }
}

int input_init(void) {
    g_ndevs = 0;
    g_shift = 0; g_down = 0; g_pointer_seen = 0;
    g_px = UI_W * 0.5f; g_py = UI_H * 0.5f;
    for (int i = 0; i < 32; i++) g_dev_fd[i] = -1;
    g_scan_inited = 1;
    input_scan();
    return g_ndevs;
}

void input_shutdown(void) {
    for (int i = 0; i < g_ndevs; i++) if (g_devs[i].fd >= 0) close(g_devs[i].fd);
    for (int i = 0; i < 32; i++) if (g_dev_fd[i] >= 0) g_dev_fd[i] = -1;
    g_ndevs = 0;
}

static int key_to_code(int code, int shift) {
    if (code >= KEY_A && code <= KEY_Z) {
        char c = (char)('a' + (code - KEY_A));
        if (shift) c = (char)(c - 'a' + 'A');
        return (unsigned char)c;
    }
    if (code >= KEY_1 && code <= KEY_9) {
        const char *base = "123456789", *sh = "!@#$%^&*(";
        int i = code - KEY_1;
        return (unsigned char)(shift ? sh[i] : base[i]);
    }
    if (code == KEY_0) return shift ? ')' : '0';
    if (code >= KEY_KP1 && code <= KEY_KP9) return (unsigned char)('1' + (code - KEY_KP1));
    if (code == KEY_KP0) return '0';
    switch (code) {
        case KEY_SPACE: return ' ';
        case KEY_MINUS: return shift ? '_' : '-';
        case KEY_EQUAL: return shift ? '+' : '=';
        case KEY_LEFTBRACE: return shift ? '{' : '[';
        case KEY_RIGHTBRACE: return shift ? '}' : ']';
        case KEY_SEMICOLON: return shift ? ':' : ';';
        case KEY_APOSTROPHE: return shift ? '"' : '\'';
        case KEY_GRAVE: return shift ? '~' : '`';
        case KEY_BACKSLASH: return shift ? '|' : '\\';
        case KEY_COMMA: return shift ? '<' : ',';
        case KEY_DOT: return shift ? '>' : '.';
        case KEY_SLASH: return shift ? '?' : '/';
        case KEY_KPASTERISK: return '*';
        case KEY_KPPLUS: return '+';
        case KEY_KPMINUS: return '-';
        case KEY_KPDOT: return '.';
        case KEY_KPSLASH: return '/';
        case KEY_ENTER:
        case KEY_KPENTER: return FK_ENTER;
        case KEY_ESC: return FK_ESC;
        case KEY_BACKSPACE: return FK_BACKSPACE;
        case KEY_DELETE: return FK_DELETE;
        case KEY_TAB: return FK_TAB;
        case KEY_UP: return FK_UP;
        case KEY_DOWN: return FK_DOWN;
        case KEY_LEFT: return FK_LEFT;
        case KEY_RIGHT: return FK_RIGHT;
        default: return 0;
    }
}

void input_poll(Input *in, float dt) {
    static int poll_ticks = 0;
    (void)dt;
    if (g_scan_inited && ++poll_ticks >= 60) {
        poll_ticks = 0;
        input_scan();
    }
    memset(in, 0, sizeof(*in));
    float prev_x = g_px, prev_y = g_py;
    int prev_down = g_down;
    for (int i = 0; i < g_ndevs; i++) {
        Dev *d = &g_devs[i];
        struct input_event ev;
        int n;
        while ((n = (int)read(d->fd, &ev, sizeof(ev))) == (int)sizeof(ev)) {
            if (ev.type == EV_ABS) {
                if (d->abs_x && ev.code == d->abs_x) {
                    float nx = (float)(ev.value - d->minx) / (float)(d->maxx - d->minx) * (UI_W - 1);
                    g_px = clampf(nx, 0, UI_W - 1);
                    g_pointer_seen = 1;
                } else if (d->abs_y && ev.code == d->abs_y) {
                    float ny = (float)(ev.value - d->miny) / (float)(d->maxy - d->miny) * (UI_H - 1);
                    g_py = clampf(ny, 0, UI_H - 1);
                    g_pointer_seen = 1;
                }
            } else if (ev.type == EV_REL) {
                if (ev.code == REL_X) { g_px = clampf(g_px + ev.value, 0, UI_W - 1); g_pointer_seen = 1; }
                else if (ev.code == REL_Y) { g_py = clampf(g_py + ev.value, 0, UI_H - 1); g_pointer_seen = 1; }
            } else if (ev.type == EV_KEY) {
                if (ev.code == BTN_LEFT || ev.code == BTN_TOUCH || ev.code == BTN_MOUSE) {
                    g_down = ev.value ? 1 : 0;
                } else if (ev.code == KEY_LEFTSHIFT || ev.code == KEY_RIGHTSHIFT) {
                    g_shift = ev.value ? 1 : 0;
                } else if (ev.value == 1) {
                    int k = key_to_code(ev.code, g_shift);
                    if (k && in->nkeys < 16) in->keys[in->nkeys++] = k;
                }
            }
        }
    }
    in->has_pointer = g_pointer_seen;
    in->x = g_px; in->y = g_py;
    in->dx = g_px - prev_x; in->dy = g_py - prev_y;
    in->down = g_down;
    in->pressed = (!prev_down && g_down) ? 1 : 0;
    in->released = (prev_down && !g_down) ? 1 : 0;
}
