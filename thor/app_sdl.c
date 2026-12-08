/* macOS app: two windows with the AYN Thor's two screens, sound and controls (SDL3), the game drawn through ANGLE
   (OpenGL ES, as on Android). SDL's windows and events stay on the main thread; the game runs on its own threads. */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <EGL/eglext_angle.h>
#include <GLES2/gl2.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "rt.h"
#include "target.h"
#include "panel.h"
#include "thor.h"

void thor_layer_size(void *layer, int w, int h, float points_w);   /* macos.m */
int iw_main(int argc, char **argv);
int GsGpu_Init(void);

static SDL_Window *s_top, *s_bot;
static void *s_layer;
static int s_gui;

/* ------------------------------------------------------------------ the top screen */
static EGLDisplay s_dpy;
static EGLSurface s_surf;
int plat_gl_init(void) {
    const EGLint da[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE, EGL_NONE};
    PFNEGLGETPLATFORMDISPLAYEXTPROC gpd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    s_dpy = gpd ? gpd(EGL_PLATFORM_ANGLE_ANGLE, (void *)EGL_DEFAULT_DISPLAY, da) : EGL_NO_DISPLAY;
    if (!eglInitialize(s_dpy, NULL, NULL)) return -1;
    eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint ca[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8,
                         EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE};
    EGLConfig cfg;
    EGLint n = 0;
    if (!eglChooseConfig(s_dpy, ca, &cfg, 1, &n) || !n) return -1;
    s_surf = eglCreateWindowSurface(s_dpy, cfg, (EGLNativeWindowType)s_layer, NULL);
    const EGLint cta[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    EGLContext ctx = eglCreateContext(s_dpy, cfg, EGL_NO_CONTEXT, cta);
    if (s_surf == EGL_NO_SURFACE || ctx == EGL_NO_CONTEXT || !eglMakeCurrent(s_dpy, s_surf, s_surf, ctx)) {
        rt_log("GPU: EGL error %x", eglGetError());
        return -1;
    }
    eglSwapInterval(s_dpy, 1);
    EGLint w = 0, h = 0;
    eglQuerySurface(s_dpy, s_surf, EGL_WIDTH, &w);
    eglQuerySurface(s_dpy, s_surf, EGL_HEIGHT, &h);
    rt_log("top screen: %d x %d", w, h);
    return 0;
}
void plat_gl_screen(int *w, int *h) { *w = THOR_TOP_W; *h = THOR_TOP_H; }
void *plat_gl_proc(const char *name) { return (void *)eglGetProcAddress(name); }
static const char *s_shot;   /* --shots DIR: a picture of both screens every few seconds */
static volatile int s_shot_top, s_shot_n;
static volatile uint32_t s_presents;
void plat_gl_present(int w, int h) {
    s_presents++;
    if (s_shot_top) {
        SDL_Surface *s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ABGR8888);
        if (s) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
            SDL_FlipSurface(s, SDL_FLIP_VERTICAL);
            char p[600];
            snprintf(p, sizeof p, "%s/top-%03d.bmp", s_shot, s_shot_n);
            SDL_SaveBMP(s, p);
            SDL_DestroySurface(s);
        }
        s_shot_top = 0;
    }
    eglSwapBuffers(s_dpy, s_surf);
}

/* ------------------------------------------------------------------ sound */
static SDL_AudioStream *s_audio;
static int s_grain;
static volatile int s_peak, s_under, s_clip;   /* (--shots) the loudest sample; times the sound ran out */
int plat_audio_open(int rate, int grain) {
    SDL_AudioSpec sp = {SDL_AUDIO_S16LE, 2, rate};
    s_grain = grain;
    s_audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sp, NULL, NULL);
    if (!s_audio) { rt_log("audio: %s", SDL_GetError()); return -1; }
    SDL_ResumeAudioStreamDevice(s_audio);
    return 0;
}
void plat_audio_output(const int16_t *f) {
    static int started;
    if (SDL_GetAudioStreamQueued(s_audio) == 0 && started) s_under++;
    started = 1;
    for (int i = 0; i < s_grain * 2; i++) {
        int a = abs(f[i]);
        if (a > s_peak) s_peak = a;
        if (a >= 32767) s_clip++;
    }
    /* the queue paces the game's mixer: about 40 ms ahead */
    for (int i = 0; i < 200 && SDL_GetAudioStreamQueued(s_audio) > 48 * 40 * 4; i++) plat_sleep_us(1000);
    SDL_PutAudioStreamData(s_audio, f, s_grain * 4);
}

/* ------------------------------------------------------------------ controls */
static SDL_Gamepad *s_pad;
static volatile uint32_t s_buttons;
static volatile uint32_t s_sticks = 0x80808080u;   /* right x, right y, left x, left y */
uint32_t pad_script_buttons(void);
uint32_t plat_pad_buttons(void) { return s_buttons | pad_script_buttons(); }
void plat_pad_sticks(uint8_t out[4]) { uint32_t v = s_sticks; memcpy(out, &v, 4); }

static uint8_t axis(SDL_GamepadAxis a) {
    int v = SDL_GetGamepadAxis(s_pad, a) / 256 + 128;
    return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
}
static void read_controls(void) {
    static const struct { SDL_Scancode k; SDL_GamepadButton g; uint32_t b; } map[] = {
        {SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP, 0x1000}, {SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 0x2000},
        {SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN, 0x4000}, {SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT, 0x8000},
        {SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_NORTH, 0x0010}, {SDL_SCANCODE_L, SDL_GAMEPAD_BUTTON_EAST, 0x0020},
        {SDL_SCANCODE_K, SDL_GAMEPAD_BUTTON_SOUTH, 0x0040}, {SDL_SCANCODE_J, SDL_GAMEPAD_BUTTON_WEST, 0x0080},
        {SDL_SCANCODE_Q, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 0x0004}, {SDL_SCANCODE_E, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 0x0008},
        {SDL_SCANCODE_U, SDL_GAMEPAD_BUTTON_INVALID, 0x0001}, {SDL_SCANCODE_O, SDL_GAMEPAD_BUTTON_INVALID, 0x0002},
        {SDL_SCANCODE_RETURN, SDL_GAMEPAD_BUTTON_START, 0x0800}, {SDL_SCANCODE_BACKSPACE, SDL_GAMEPAD_BUTTON_BACK, 0x0100}};
    const bool *k = SDL_GetKeyboardState(NULL);
    uint32_t b = 0;
    uint8_t st[4] = {0x80, 0x80, 0x80, 0x80};
    for (size_t i = 0; i < SDL_arraysize(map); i++)
        if (k[map[i].k] || (s_pad && map[i].g != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(s_pad, map[i].g))) b |= map[i].b;
    if (s_pad) {
        if (SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000) b |= 0x0001;
        if (SDL_GetGamepadAxis(s_pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8000) b |= 0x0002;
        st[0] = axis(SDL_GAMEPAD_AXIS_RIGHTX); st[1] = axis(SDL_GAMEPAD_AXIS_RIGHTY);
        st[2] = axis(SDL_GAMEPAD_AXIS_LEFTX);  st[3] = axis(SDL_GAMEPAD_AXIS_LEFTY);
    }
    if (k[SDL_SCANCODE_A]) st[2] = 0;
    if (k[SDL_SCANCODE_D]) st[2] = 255;
    if (k[SDL_SCANCODE_W]) st[3] = 0;
    if (k[SDL_SCANCODE_S]) st[3] = 255;
    uint32_t v;
    memcpy(&v, st, 4);
    s_sticks = v;
    s_buttons = b;
}

/* ------------------------------------------------------------------ the game's thread */
void thor_fatal_text(void) {
    if (!s_gui) return;
    panel_message("GAME STOPPED", "See data/log.txt");
    for (;;) pause();   /* (rt_fatal would close the app: keep the message up) */
}
static int s_gltest;
static void *game_thread(void *arg) {
    (void)arg;
    thor_thread_setup();
    if (s_gltest) {
        plat_init();
        g_ram = plat_alloc_ram(IW_RAM_SIZE);
        GsGpu_Init();
        rt_log("gltest: renderer ready");
        return NULL;
    }
    iw_main(0, NULL);
    thor_fatal_text();
    return NULL;
}

static void demo(double t) {
    PanelState s = {1, 1, {{0}}};
    for (int i = 0; i < 2; i++) {
        double p = t * (i ? 0.31 : 0.23);
        s.p[i] = (PanelFighter){(float)(3000 * (0.6 + 0.35 * cos(p))), 3000, (float)(7000 * (0.5 + 0.4 * sin(p * 2))), 7000,
                                (float)(500 + 450 * sin(p)), 1000, i ? 0.0f : 60.0f};
    }
    panel_set(&s);
}

static void save_panel(SDL_Surface *s, const char *dir, const char *name) {
    char p[600];
    panel_draw(s->pixels);
    snprintf(p, sizeof p, "%s/%s.bmp", dir, name);
    SDL_SaveBMP(s, p);
}

int main(int argc, char **argv) {
    int preview = 0;
    double quit_after = 0, shot_every = 5;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--preview")) preview = 1;
        else if (!strcmp(argv[i], "--gltest")) s_gltest = 1;
        else if (!strcmp(argv[i], "--quit-after") && i + 1 < argc) quit_after = atof(argv[++i]);
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) s_shot = argv[++i];
        else if (!strcmp(argv[i], "--shot-every") && i + 1 < argc) shot_every = atof(argv[++i]);
    }
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    s_gui = 1;
    /* both screens at the Thor's proportions (132.8 mm and 75.1 mm wide), as big as fits on the Mac */
    SDL_Rect u = {0, 0, 1440, 860};
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &u);
    const float bars = 64, mm_h = 74.7f + 65.4f;
    float mm = ((float)u.h - bars) / mm_h;
    if (mm * 132.8f > (float)u.w) mm = (float)u.w / 132.8f;
    if (mm > 960.0f / 132.8f) mm = 960.0f / 132.8f;
    int tw = (int)(mm * 132.8f), th = tw * 9 / 16, bw = (int)(mm * 75.1f), bh = bw * PANEL_H / PANEL_W;
    s_top = SDL_CreateWindow("Infinite World: top screen", tw, th, SDL_WINDOW_METAL | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    s_bot = SDL_CreateWindow("Infinite World: bottom screen", bw, bh, SDL_WINDOW_HIGH_PIXEL_DENSITY);
    SDL_Renderer *r = s_bot ? SDL_CreateRenderer(s_bot, NULL) : NULL;
    SDL_MetalView mv = s_top ? SDL_Metal_CreateView(s_top) : NULL;
    if (!s_top || !r || !mv) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_SetWindowPosition(s_top, u.x + (u.w - tw) / 2, u.y + 30);
    SDL_SetWindowPosition(s_bot, u.x + (u.w - bw) / 2, u.y + 60 + th);
    s_layer = SDL_Metal_GetLayer(mv);
    thor_layer_size(s_layer, THOR_TOP_W, THOR_TOP_H, (float)tw);
    SDL_Texture *tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, PANEL_W, PANEL_H);
    SDL_Surface *sf = SDL_CreateSurface(PANEL_W, PANEL_H, SDL_PIXELFORMAT_ABGR8888);
    if (!tex || !sf) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    if (sf->pitch != PANEL_W * 4) { fprintf(stderr, "unexpected picture layout\n"); return 1; }
    SDL_SetRenderVSync(r, 1);
#ifdef IW_STUB_GAME
    panel_message("DISC NEEDED", "Run ./build-mac.sh with your ISO");
#else
    panel_message("DRAGON BALL Z", "Starting");
#endif
    int start = s_gltest;
#ifndef IW_STUB_GAME
    start |= !preview;
#endif
    if (start) {
        pthread_attr_t at;
        pthread_t t;
        pthread_attr_init(&at);
        pthread_attr_setstacksize(&at, 16u << 20);
        pthread_create(&t, &at, game_thread, NULL);
    }
    Uint64 t0 = SDL_GetTicks(), last = 0, last_shot = t0;
    for (int run = 1; run;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) run = 0;
            else if (e.type == SDL_EVENT_GAMEPAD_ADDED && !s_pad) s_pad = SDL_OpenGamepad(e.gdevice.which);
            else if (e.type == SDL_EVENT_GAMEPAD_REMOVED && s_pad && e.gdevice.which == SDL_GetGamepadID(s_pad)) {
                SDL_CloseGamepad(s_pad);
                s_pad = NULL;
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.windowID == SDL_GetWindowID(s_bot))
                panel_touch((int)(e.button.x * PANEL_W / (float)bw), (int)(e.button.y * PANEL_H / (float)bh));
        }
        read_controls();
        Uint64 now = SDL_GetTicks();
        if (preview) demo((double)(now - t0) / 1000.0);
        if (quit_after > 0 && (double)(now - t0) / 1000.0 > quit_after) run = 0;
        if (s_shot && now - last_shot >= (Uint64)(shot_every * 1000.0)) {
            extern volatile uint32_t g_task_steps;
            static uint32_t fp, fs;
            char name[32];
            fprintf(stderr, "shot %d at %.1f s: %.1f pictures/s, %.1f steps/s; sound peak %d, %d samples cut, ran out %d times\n", s_shot_n + 1, (double)(now - t0) / 1000.0,
                    (double)(s_presents - fp) * 1000.0 / (double)(now - last_shot), (double)(g_task_steps - fs) * 1000.0 / (double)(now - last_shot), s_peak, s_clip, s_under);
            s_peak = s_clip = 0;
            fp = s_presents;
            fs = g_task_steps;
            last_shot = now;
            s_shot_n++;
            s_shot_top = 1;
            snprintf(name, sizeof name, "bottom-%03d", s_shot_n);
            save_panel(sf, s_shot, name);
        }
        if (now - last >= 33) {   /* the bottom screen at 30 fps */
            last = now;
            panel_draw(sf->pixels);
            SDL_UpdateTexture(tex, NULL, sf->pixels, sf->pitch);
            SDL_RenderTexture(r, tex, NULL, NULL);
            SDL_RenderPresent(r);
        }
        SDL_Delay(2);
    }
    fflush(NULL);
    _exit(0);   /* (the game's threads never end) */
}
