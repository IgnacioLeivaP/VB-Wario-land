#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef void (*palette_apply_fn)(const char *palette_stem);

typedef struct {
    uint16_t addr_level;
    uint16_t addr_room_id;
    uint16_t addr_music;
    bool configured;

    uint8_t prev_level;
    uint8_t prev_room_id;
    uint8_t prev_music;

    int changes_detected;
} MemoryWatcher;

void memory_watcher_init(palette_apply_fn fn);
void memory_watcher_update(const uint8_t *wram);
void memory_watcher_set_addresses(uint16_t level, uint16_t room_id, uint16_t music);
bool memory_watcher_get_current_state(uint8_t *out_level, uint8_t *out_room_id, uint8_t *out_music);
int memory_watcher_changes(void);
