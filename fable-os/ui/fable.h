/* Fable OS — shared state, theme, apps and shell APIs */
#ifndef FABLE_H
#define FABLE_H

#include "fui.h"

#define FABLE_OS_VERSION "1.0"

enum { APP_CALC = 0, APP_NOTES, APP_TERMINAL, APP_SETTINGS, APP_CLOCK, APP_PHOTOS,
       APP_WEATHER, APP_CALENDAR, APP_FILES, APP_AI, APP_COUNT };
enum { SCREEN_LOCK = 0, SCREEN_HOME = 1, SCREEN_APP = 2 };
enum { EASE_LINEAR = 0, EASE_OUT_CUBIC, EASE_IN_OUT, EASE_OUT_BACK, EASE_OUT_EXPO, EASE_IN_CUBIC };
#define WALL_COUNT 6
#define APP_ICON_SIZE 132.0f
#define KB_HEIGHT 308

typedef struct { float v, from, target, dur; double t0; int active; int ease; } Tween;
void tw_to(Tween *t, float target, float dur, int ease, double now);
void tw_set(Tween *t, float v);
float tw_update(Tween *t, double now);
int tw_active(const Tween *t, double now);

typedef struct {
    int dark, wallpaper, perf_mode, guard_on, brightness, volume, wifi, bluetooth, airplane;
} Settings;

typedef struct { char title[64]; char body[512]; long mtime; } Note;
typedef struct { int from_user; char text[200]; } ChatMsg;

typedef struct {
    // calculator
    char calc_disp[32];
    double calc_acc;
    char calc_op;
    int calc_fresh;
    double calc_press_t;
    int calc_press_btn;
    // notes
    Note notes[24];
    int note_count;
    int note_sel; // -1 list, >=0 editor
    // terminal
    char term_lines[60][200];
    int term_count;
    char term_in[128];
    int term_len;
    // settings / sliders
    int active_slider; // 0 none, 1 brightness, 2 volume
    // photos
    int photo_sel; // -1 grid, else artwork idx
    // calendar
    int cal_y, cal_m, cal_sel;
    // files
    char files_path[200];
    int files_sel;
    int files_scroll;
    // ai chat
    ChatMsg chat[32];
    int chat_count;
    char chat_in[128];
    int chat_len;
    int chat_typing;
    double chat_typing_until;
    char chat_pending[200];
    // ui
    double anim_until;
    double open_time;
    int notes_title_focus;
} AppState;

typedef struct {
    uint32_t bg, bg2, card, card2, text, sub, sep, accent, accent2, fill, key_bg, key_text;
} Palette;

typedef struct {
    int screen;
    int app;
    Settings set;
    AppState apps;
    Tween lock_open;
    Tween app_p;
    Tween cc_p;
    Tween kb_p;
    Tween page;
    int page_drag;
    int app_closing;
    int trans_app;
    float icon_rect[4];
    // control center
    int cc_slider;
    // pointer
    float px, py;
    int pointer_down, pointer_pressed, pointer_released;
    int pointer_visible;
    double last_pointer_move;
    // keyboard
    int kb_open;
    int shift;
    // toast
    char toast[96];
    double toast_start;
    // time
    double now;
    double last_sec_tick;
    // flags
    int dirty;
    int headless;
    int quit;
    double click_time;
    float click_x, click_y;
    int home_page_drag_start;
} Os;

extern Os g_os;
extern Palette g_pal;

// shell
void os_init(void);
void os_input(Input *in);
void os_update(double now);
int os_needs_redraw(double now);
void os_render(Canvas *c);
void os_toast(const char *fmt, ...);
void os_open_app(int app, float ix, float iy, float iw, float ih);
void os_close_app(void);
void os_lock(void);
void os_set_wallpaper(int idx);
void os_power(int reboot_now);
void os_preview_scene(int scene, const char *outdir);
void draw_statusbar(Canvas *c, int on_dark, uint32_t fg, int dim);
void home_rebuild_all(void);
void desktop_render(Canvas *c);
void lock_render(Canvas *c);
void widgets_dynamic_render(Canvas *c);
void page_content_render(Canvas *c, int page);
void icon_slot(int page, int idx, float *x, float *y, float *sz);
void dock_slot(int idx, float *x, float *y, float *sz);

// theme
void theme_init(void);
void theme_apply(void);
const Canvas *theme_wallpaper(int idx);
const Canvas *theme_wallpaper_blur(int idx);
const Canvas *theme_thumb(int idx);
const char *theme_art_name(int idx);
void theme_ensure_wall(int idx);
void theme_art_generate(Canvas *c, int idx);

// icons
void icon_draw(Canvas *c, int app, float x, float y, float sz);
void icon_draw_fable(Canvas *c, float cx, float cy, float r, float alpha);
void icon_shadow(Canvas *c, float x, float y, float sz, float r);
const char *app_name(int app);
const char *app_sub(int app);
uint32_t app_accent(int app);

// apps
void apps_init(void);
void apps_render(Canvas *c);
void apps_input(Input *in);
void apps_text(const char *s);
void apps_backspace(void);
void apps_return(void);
void apps_tick(double now);
int ui_kb_height(void);
int app_uses_kb(int app);
void notes_render(Canvas *c);
void clock_render(Canvas *c);
void photos_render(Canvas *c);
void weather_render(Canvas *c);
void calendar_render(Canvas *c);
void files_render(Canvas *c);
void ai_render(Canvas *c);
void calc_handle(float x, float y, int pressed);
void notes_handle(float x, float y, int pressed, int released, float dx, float dy);
void photos_handle(float x, float y, int pressed);
void calendar_handle(float x, float y, int pressed);
void files_handle(float x, float y, int pressed, float dx, float dy);
void ai_handle(float x, float y, int pressed);

// overlays
void keyboard_render(Canvas *c);
int keyboard_input(Input *in);
void cc_render(Canvas *c);
int cc_input(Input *in);
void toast_render(Canvas *c);
void cursor_render(Canvas *c);

#endif
