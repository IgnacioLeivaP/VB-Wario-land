#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "libretro.h"

typedef struct {
    double   fps;
    unsigned width;
    unsigned height;
} CoreAVInfo;

bool core_load(const char *dll_path);
bool core_load_game(const char *rom_path);
void core_run(void);
void core_unload(void);
void core_save_sram(void);

void core_set_video_cb(retro_video_refresh_t cb);
void core_set_audio_cb(retro_audio_sample_batch_t cb);
void core_set_input_poll_cb(retro_input_poll_t cb);
void core_set_input_state_cb(retro_input_state_t cb);

/* Pointer to VB WRAM (64 KB). Valid after core_load_game(). */
const uint8_t *core_get_wram(void);

CoreAVInfo core_get_avinfo(void);
int core_get_pixel_format(void);
