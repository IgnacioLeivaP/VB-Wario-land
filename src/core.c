#include "core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#  include <windows.h>
typedef HMODULE DylibHandle;
static DylibHandle dylib_load(const char *p) { return LoadLibraryA(p); }
static void *dylib_sym(DylibHandle h, const char *s) { return (void *)GetProcAddress(h, s); }
static void  dylib_close(DylibHandle h) { FreeLibrary(h); }
#else
#  include <dlfcn.h>
typedef void *DylibHandle;
static DylibHandle dylib_load(const char *p) { return dlopen(p, RTLD_LAZY); }
static void *dylib_sym(DylibHandle h, const char *s) { return dlsym(h, s); }
static void  dylib_close(DylibHandle h) { dlclose(h); }
#endif

/* ── Core function pointers ─────────────────────────────────────── */
static DylibHandle s_lib;

static void   (*s_retro_init)(void);
static void   (*s_retro_deinit)(void);
static bool   (*s_retro_load_game)(const struct retro_game_info *);
static void   (*s_retro_unload_game)(void);
static void   (*s_retro_run)(void);
static void   (*s_retro_get_system_av_info)(struct retro_system_av_info *);
static void  *(*s_retro_get_memory_data)(unsigned);
static size_t (*s_retro_get_memory_size)(unsigned);
static void   (*s_retro_set_environment)(retro_environment_t);
static void   (*s_retro_set_video_refresh)(retro_video_refresh_t);
static void   (*s_retro_set_audio_sample_batch)(retro_audio_sample_batch_t);
static void   (*s_retro_set_input_poll)(retro_input_poll_t);
static void   (*s_retro_set_input_state)(retro_input_state_t);

/* ── Host callbacks ──────────────────────────────────────────────── */
static retro_video_refresh_t       s_video_cb;
static retro_audio_sample_batch_t  s_audio_cb;
static retro_input_poll_t          s_input_poll_cb;
static retro_input_state_t         s_input_state_cb;

static struct retro_system_av_info s_avinfo;
static char s_srm_path[512] = {0};

static int s_pixel_format = RETRO_PIXEL_FORMAT_0RGB1555;

static bool env_cb(unsigned cmd, void *data) {
    switch (cmd) {
        case 10: /* SET_PIXEL_FORMAT */
            s_pixel_format = *(int *)data;
            return true;

        case 9: { /* GET_SYSTEM_DIRECTORY */
            static const char *sysdir = ".";
            *(const char **)data = sysdir;
            return true;
        }

        case 15: { /* GET_VARIABLE */
            struct retro_variable *var = (struct retro_variable *)data;
            if (!var->key) return false;
            if (!strcmp(var->key, "vb_3dmode")) {
                var->value = "left";
                return true;
            }
            if (!strcmp(var->key, "vb_cpu_emulation")) {
                var->value = "accurate";
                return true;
            }
            return false;
        }

        case 17: /* GET_VARIABLE_UPDATE */
            *(bool *)data = false;
            return true;

        case 16: /* SET_VARIABLES — just acknowledge */
        case 18: /* SET_SUPPORT_NO_GAME */
            return true;

        default:
            return false;
    }
}

int core_get_pixel_format(void) { return s_pixel_format; }

/* Load a symbol and store it via memcpy to avoid function-pointer cast UB. */
#define SYM(var, name)                                                      \
    do {                                                                     \
        void *_p = dylib_sym(s_lib, name);                                   \
        if (!_p) { fprintf(stderr, "core: missing symbol: %s\n", name);     \
                   return false; }                                           \
        memcpy(&(var), &_p, sizeof(_p));                                     \
    } while (0)

bool core_load(const char *dll_path) {
    s_lib = dylib_load(dll_path);
    if (!s_lib) {
        fprintf(stderr, "core: cannot load %s\n", dll_path);
        return false;
    }

    SYM(s_retro_init,                  "retro_init");
    SYM(s_retro_deinit,                "retro_deinit");
    SYM(s_retro_load_game,             "retro_load_game");
    SYM(s_retro_unload_game,           "retro_unload_game");
    SYM(s_retro_run,                   "retro_run");
    SYM(s_retro_get_system_av_info,    "retro_get_system_av_info");
    SYM(s_retro_get_memory_data,       "retro_get_memory_data");
    SYM(s_retro_get_memory_size,       "retro_get_memory_size");
    SYM(s_retro_set_environment,       "retro_set_environment");
    SYM(s_retro_set_video_refresh,     "retro_set_video_refresh");
    SYM(s_retro_set_audio_sample_batch,"retro_set_audio_sample_batch");
    SYM(s_retro_set_input_poll,        "retro_set_input_poll");
    SYM(s_retro_set_input_state,       "retro_set_input_state");

    s_retro_set_environment(env_cb);
    s_retro_set_video_refresh(s_video_cb);
    s_retro_set_audio_sample_batch(s_audio_cb);
    s_retro_set_input_poll(s_input_poll_cb);
    s_retro_set_input_state(s_input_state_cb);
    s_retro_init();

    return true;
}

bool core_load_game(const char *rom_path) {
    FILE *f = fopen(rom_path, "rb");
    if (!f) {
        fprintf(stderr, "core: cannot open ROM: %s\n", rom_path);
        return false;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    void *data = malloc(size);
    if (!data) { fclose(f); return false; }
    fread(data, 1, (size_t)size, f);
    fclose(f);

    /* Build .srm path: same name as ROM but with .srm extension */
    strncpy(s_srm_path, rom_path, sizeof(s_srm_path) - 1);
    char *dot = strrchr(s_srm_path, '.');
    if (dot) strcpy(dot, ".srm");
    else strncat(s_srm_path, ".srm", sizeof(s_srm_path) - strlen(s_srm_path) - 1);

    struct retro_game_info info = { rom_path, data, (size_t)size, NULL };
    bool ok = s_retro_load_game(&info);
    free(data);

    if (!ok) {
        fprintf(stderr, "core: failed to load ROM: %s\n", rom_path);
        return false;
    }
    s_retro_get_system_av_info(&s_avinfo);

    /* Load existing SRAM if available */
    void *sram = s_retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    size_t sram_size = s_retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if (sram && sram_size > 0) {
        FILE *sf = fopen(s_srm_path, "rb");
        if (sf) {
            fread(sram, 1, sram_size, sf);
            fclose(sf);
            fprintf(stderr, "core: loaded SRAM from %s\n", s_srm_path);
        }
    }

    return true;
}

void core_run(void)    { s_retro_run(); }

void core_save_sram(void) {
    if (!s_retro_get_memory_data || !s_srm_path[0]) return;
    void *sram = s_retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    size_t sram_size = s_retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    if (!sram || sram_size == 0) return;
    FILE *f = fopen(s_srm_path, "wb");
    if (f) {
        fwrite(sram, 1, sram_size, f);
        fclose(f);
        fprintf(stderr, "core: saved SRAM to %s\n", s_srm_path);
    }
}

void core_unload(void) {
    if (!s_lib) return;
    core_save_sram();
    s_retro_unload_game();
    s_retro_deinit();
    dylib_close(s_lib);
    s_lib = NULL;
}

void core_set_video_cb(retro_video_refresh_t cb)           { s_video_cb = cb; }
void core_set_audio_cb(retro_audio_sample_batch_t cb)      { s_audio_cb = cb; }
void core_set_input_poll_cb(retro_input_poll_t cb)         { s_input_poll_cb = cb; }
void core_set_input_state_cb(retro_input_state_t cb)       { s_input_state_cb = cb; }

static int s_wram_type_printed = 0;

const uint8_t *core_get_wram(void) {
    if (!s_retro_get_memory_data) return NULL;

    /* Try different memory types and print values at known addresses */
    if (!s_wram_type_printed) {
        fprintf(stderr, "\n=== Memory type scan ===\n");
        int mem_types[] = { RETRO_MEMORY_SYSTEM_RAM, RETRO_MEMORY_SAVE_RAM,
                            RETRO_MEMORY_VIDEO_RAM, RETRO_MEMORY_RTC_RAM, 4, 5, 6, 7 };
        const char *mem_names[] = { "SYSTEM_RAM", "SAVE_RAM", "VIDEO_RAM", "RTC_RAM",
                                    "TYPE_4", "TYPE_5", "TYPE_6", "TYPE_7" };
        for (int i = 0; i < 8; i++) {
            const uint8_t *ram = (const uint8_t *)s_retro_get_memory_data(mem_types[i]);
            if (ram) {
                fprintf(stderr, "%s: [0xb96c]=0x%02x [0x9178]=0x%02x [0x00f4]=0x%02x\n",
                        mem_names[i], ram[0xb96c], ram[0x9178], ram[0x00f4]);
            } else {
                fprintf(stderr, "%s: NULL\n", mem_names[i]);
            }
        }
        fprintf(stderr, "========================\n\n"); fflush(stderr);
        s_wram_type_printed = 1;
    }

    /* SYSTEM_RAM is the VB WRAM (65536 bytes) */
    const uint8_t *sys = (const uint8_t *)s_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    if (sys) return sys;
    return (const uint8_t *)s_retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
}

CoreAVInfo core_get_avinfo(void) {
    CoreAVInfo av;
    av.fps    = s_avinfo.timing.fps    > 0 ? s_avinfo.timing.fps    : 50.273;
    av.width  = s_avinfo.geometry.base_width  > 0 ? s_avinfo.geometry.base_width  : 384;
    av.height = s_avinfo.geometry.base_height > 0 ? s_avinfo.geometry.base_height : 224;
    return av;
}
