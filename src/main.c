#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
#  include <windows.h>
#  include <commdlg.h>
#endif

#include "gl.h"
#include "core.h"
#include "renderer.h"
#include "palette.h"
#include "mapping.h"
#include "overlay.h"
#include "memory_watcher.h"
#include "ui.h"
#include "libretro.h"
#include "controls.h"

/* ── Constants ───────────────────────────────────────────────────── */
#define WIN_W       1152   /* 384 × 3 */
#define WIN_H        672   /* 224 × 3 */
#define CORE_NAME   "mednafen_vb_libretro.dll"
#define CONFIG_FILE "config.txt"
#define PALETTE_DIR "palettes"

/* ── Input state ─────────────────────────────────────────────────── */
static int16_t s_joypad[16];

/* ── Pixel format reported by core ──────────────────────────────── */
static int s_pixel_fmt = RETRO_PIXEL_FORMAT_XRGB8888;

/* ── Palette cache ───────────────────────────────────────────────── */
#define MAX_PALETTES 64
typedef struct { char stem[64]; Palette data; } PaletteEntry;
static PaletteEntry s_pal_cache[MAX_PALETTES];
static int          s_pal_count = 0;
static const char  *s_active_stem = NULL;

/* ── Audio ───────────────────────────────────────────────────────── */
static SDL_AudioDeviceID s_audio_dev = 0;

/* ── ROM file picker ─────────────────────────────────────────────── */
static bool pick_rom(char *out, int max_len) {
#ifdef _WIN32
    OPENFILENAMEA ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = "Virtual Boy ROM\0*.vb;*.VB\0All Files\0*.*\0";
    ofn.lpstrFile   = out;
    ofn.nMaxFile    = max_len;
    ofn.lpstrTitle  = "Select Virtual Boy Wario Land ROM (.vb)";
    /* OFN_NOCHANGEDIR: the dialog must NOT change our working directory,
       otherwise config.txt would be saved next to the ROM instead of the exe. */
    ofn.Flags       = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameA(&ofn) != 0;
#else
    fprintf(stderr, "No file picker available. Place ROM path in %s\n", CONFIG_FILE);
    return false;
#endif
}

static bool load_config(char *rom_path, int max_len) {
    FILE *f = fopen(CONFIG_FILE, "r");
    if (!f) return false;
    bool ok = fgets(rom_path, max_len, f) != NULL;
    fclose(f);
    if (ok) {
        char *nl = strchr(rom_path, '\n');
        if (nl) *nl = '\0';
        char *cr = strchr(rom_path, '\r');
        if (cr) *cr = '\0';
    }
    return ok && rom_path[0] != '\0';
}

static void save_config(const char *rom_path) {
    FILE *f = fopen(CONFIG_FILE, "w");
    if (f) { fputs(rom_path, f); fclose(f); }
}

/* ── Palette apply (called by memory_watcher) ────────────────────── */
static void apply_palette_by_stem(const char *stem);

/* ── Palette loader ──────────────────────────────────────────────── */
static const Palette *get_palette(const char *stem) {
    /* Check cache first */
    for (int i = 0; i < s_pal_count; i++) {
        if (!strcmp(s_pal_cache[i].stem, stem))
            return &s_pal_cache[i].data;
    }
    if (s_pal_count >= MAX_PALETTES) return NULL;

    /* Try Custom folder, then SGB folder */
    char path[512];
    const char *folders[] = { "Custom", "SGB", NULL };
    PaletteEntry *e = &s_pal_cache[s_pal_count];

    for (int i = 0; folders[i]; i++) {
        snprintf(path, sizeof(path), "%s/%s/%s.slangp",
                 PALETTE_DIR, folders[i], stem);
        if (palette_load(&e->data, path)) {
            strncpy(e->stem, stem, sizeof(e->stem) - 1);
            s_pal_count++;
            return &e->data;
        }
    }
    fprintf(stderr, "palette not found: %s\n", stem);
    return NULL;
}

static void apply_palette_by_stem(const char *stem) {
    const Palette *p = get_palette(stem);
    if (p) {
        renderer_set_palette(p);
        s_active_stem = stem;
    }
}

/* ── Libretro callbacks ──────────────────────────────────────────── */
static int s_frame_count_cb = 0;

static void video_cb(const void *data, unsigned w, unsigned h, size_t pitch) {
    s_pixel_fmt = core_get_pixel_format();
    renderer_set_frame(data, w, h, pitch, s_pixel_fmt);
}

static size_t audio_cb(const int16_t *data, size_t frames) {
    if (s_audio_dev) {
        /* If queue grows too large, clear it to prevent ever-increasing latency */
        if (SDL_GetQueuedAudioSize(s_audio_dev) > 8192)
            SDL_ClearQueuedAudio(s_audio_dev);
        SDL_QueueAudio(s_audio_dev, data, (Uint32)(frames * 2 * sizeof(int16_t)));
    }
    return frames;
}

static void input_poll_cb(void) {
    /* State is updated in the SDL event loop */
}

static int16_t input_state_cb(unsigned port, unsigned device,
                               unsigned index, unsigned id) {
    (void)index;
    if (port != 0 || device != RETRO_DEVICE_JOYPAD || id >= 16) return 0;
    return s_joypad[id];
}

/* ── SDL key → VB joypad mapping ─────────────────────────────────── */
static void handle_key(SDL_Keycode key, int down) {
    overlay_handle_input(key, down);
    if (overlay_is_visible()) return;

    /* Look up the (user-configurable) binding for this key. */
    for (int i = 0; i < controls_count(); i++) {
        if (key == controls_key(i))
            s_joypad[controls_retro_id(i)] = down;
    }
}

/* ── Viewport: letterbox the content to preserve the 384:224 aspect ── */
static void update_viewport(SDL_Window *win) {
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(win, &w, &h);
    if (w <= 0 || h <= 0) return;

    const float target = (float)WIN_W / (float)WIN_H; /* 1152/672 = 12:7 */
    float win_aspect = (float)w / (float)h;

    int vw, vh, vx, vy;
    if (win_aspect > target) {           /* too wide → pillarbox (side bars) */
        vh = h;
        vw = (int)(h * target + 0.5f);
        vx = (w - vw) / 2;
        vy = 0;
    } else {                             /* too tall → letterbox (top/bottom) */
        vw = w;
        vh = (int)(w / target + 0.5f);
        vx = 0;
        vy = (h - vh) / 2;
    }
    glViewport(vx, vy, vw, vh);
}

static void toggle_fullscreen(SDL_Window *win) {
    Uint32 flags = SDL_GetWindowFlags(win);
    bool is_fs = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(win, is_fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

/* ── Entry point ─────────────────────────────────────────────────── */
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

#ifdef _WIN32
    /* Anchor the working directory to the .exe location so config.txt,
       the libretro DLL and palettes/ resolve no matter how it's launched
       (double-click, shortcut, command line from another folder). */
    {
        char exe_path[MAX_PATH];
        DWORD n = GetModuleFileNameA(NULL, exe_path, sizeof(exe_path));
        if (n > 0 && n < sizeof(exe_path)) {
            char *slash = strrchr(exe_path, '\\');
            if (slash) {
                *slash = '\0';
                SetCurrentDirectoryA(exe_path);
            }
        }
    }
#endif

    /* ── Resolve ROM path ──────────────────────────────────────── */
    char rom_path[512] = {0};
    if (!load_config(rom_path, sizeof(rom_path))) {
        if (!pick_rom(rom_path, sizeof(rom_path))) {
            fprintf(stderr, "No ROM selected. Exiting.\n");
            return 1;
        }
        save_config(rom_path);
    }

    /* ── SDL init ──────────────────────────────────────────────── */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    SDL_Window *window = SDL_CreateWindow(
        "VB Wario Land",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    if (!gl_ctx) {
        fprintf(stderr, "SDL_GL_CreateContext: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(1); /* vsync */

    /* ── Load OpenGL extensions ────────────────────────────────── */
    if (!gl_load()) {
        fprintf(stderr, "Failed to load OpenGL extensions\n");
        return 1;
    }

    /* ── Audio device ──────────────────────────────────────────── */
    SDL_AudioSpec want = {0}, got = {0};
    want.freq     = 44100;
    want.format   = AUDIO_S16SYS;
    want.channels = 2;
    want.samples  = 512;
    s_audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &got, 0);
    if (s_audio_dev) SDL_PauseAudioDevice(s_audio_dev, 0);

    /* ── Renderer ──────────────────────────────────────────────── */
    if (!renderer_init()) {
        fprintf(stderr, "renderer_init failed\n");
        return 1;
    }

    /* ── UI system ────────────────────────────────────────────── */
    ui_init(WIN_W, WIN_H);

    /* ── Overlay Menu ──────────────────────────────────────────── */
    overlay_init();

    /* ── Controls (loads controls.txt, or writes defaults) ─────── */
    controls_load();

    /* ── Memory Watcher ────────────────────────────────────────── */
    memory_watcher_init(apply_palette_by_stem);
    memory_watcher_set_addresses(0x9178, 0xb96c, 0x00f4);

    /* ── Emulator core ─────────────────────────────────────────── */
    core_set_video_cb(video_cb);
    core_set_audio_cb(audio_cb);
    core_set_input_poll_cb(input_poll_cb);
    core_set_input_state_cb(input_state_cb);

    if (!core_load(CORE_NAME)) return 1;
    if (!core_load_game(rom_path)) return 1;

    CoreAVInfo av = core_get_avinfo();
    double frame_ms = 1000.0 / av.fps;

    /* Set the initial (letterboxed) viewport. */
    update_viewport(window);

    /* ── Main loop ─────────────────────────────────────────────── */
    bool running = true;
    int frame_count = 0;
    while (running) {
        Uint64 frame_start = SDL_GetTicks64();

        /* Events */
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_WINDOWEVENT &&
                (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                 ev.window.event == SDL_WINDOWEVENT_RESIZED)) {
                update_viewport(window);
            }
            if (ev.type == SDL_KEYDOWN || ev.type == SDL_KEYUP) {
                /* Fullscreen toggle: F11 or Alt+Enter (handled before joypad) */
                if (ev.type == SDL_KEYDOWN &&
                    (ev.key.keysym.sym == SDLK_F11 ||
                     (ev.key.keysym.sym == SDLK_RETURN &&
                      (ev.key.keysym.mod & KMOD_ALT)))) {
                    toggle_fullscreen(window);
                    update_viewport(window);
                    continue;
                }
                bool overlay_was_open = overlay_is_visible();
                handle_key(ev.key.keysym.sym, ev.type == SDL_KEYDOWN ? 1 : 0);
                /* Only quit on Escape if the overlay wasn't consuming it */
                if (ev.type == SDL_KEYDOWN &&
                    ev.key.keysym.sym == SDLK_ESCAPE &&
                    !overlay_was_open)
                    running = false;
            }
        }

        s_frame_count_cb = frame_count;
        core_run();

        const uint8_t *wram = core_get_wram();

        /* Load initial palette if not already loaded */
        if (!s_active_stem) {
            const Palette *p = get_palette("Sunny Beach Day");
            if (p) {
                renderer_set_palette(p);
                s_active_stem = "Sunny Beach Day";
            }
        }

        /* Auto-save SRAM every ~5 seconds */
        if (frame_count > 0 && frame_count % 300 == 0)
            core_save_sram();

        /* Memory Watcher - detect state changes and apply palettes */
        memory_watcher_update(wram);

        /* Game renders first, overlay draws on top */
        renderer_draw();

        /* Overlay update and draw on top of game */
        overlay_update(wram);
        overlay_draw_with_wram(wram);

        SDL_GL_SwapWindow(window);
        frame_count++;

        /* Frame timing */
        Uint64 elapsed = SDL_GetTicks64() - frame_start;
        if (elapsed < (Uint64)frame_ms)
            SDL_Delay((Uint32)(frame_ms - elapsed));
    }

    /* ── Cleanup ───────────────────────────────────────────────── */
    core_unload();
    renderer_shutdown();
    if (s_audio_dev) SDL_CloseAudioDevice(s_audio_dev);
    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
