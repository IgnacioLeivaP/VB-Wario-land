#include "memory_watcher.h"
#include "mapping.h"
#include "renderer.h"
#include "palette.h"
#include <stdio.h>

static MemoryWatcher s_watcher = {
    .addr_level = 0x9178,
    .addr_room_id = 0xb96c,
    .addr_music = 0x00f4,
    .configured = false,
    .prev_level = 0xff,
    .prev_room_id = 0xff,
    .prev_music = 0xff,
    .changes_detected = 0
};

static const char *s_last_palette = NULL;
static palette_apply_fn s_apply_fn = NULL;

void memory_watcher_init(palette_apply_fn fn) {
    s_apply_fn = fn;
    s_watcher.configured = true;
    s_watcher.changes_detected = 0;
    fprintf(stderr, "Memory Watcher initialized\n");
}

void memory_watcher_set_addresses(uint16_t level, uint16_t room_id, uint16_t music) {
    s_watcher.addr_level = level;
    s_watcher.addr_room_id = room_id;
    s_watcher.addr_music = music;
    s_watcher.configured = true;
    fprintf(stderr, "Memory Watcher configured: level=0x%04x room=0x%04x music=0x%04x\n",
            level, room_id, music);
}

void memory_watcher_update(const uint8_t *wram) {
    if (!wram) return;

    uint8_t curr_level = wram[s_watcher.addr_level];
    uint8_t curr_room_id = wram[s_watcher.addr_room_id];
    uint8_t curr_music = wram[s_watcher.addr_music];

    bool level_changed = (curr_level != s_watcher.prev_level);
    bool room_changed = (curr_room_id != s_watcher.prev_room_id);
    bool music_changed = (curr_music != s_watcher.prev_music);

    if (level_changed || room_changed || music_changed) {
        s_watcher.changes_detected++;
        fprintf(stderr, "State changed: level=%d room=0x%02x music=0x%02x\n",
                curr_level, curr_room_id, curr_music);

        /* Get new palette and apply */
        const char *new_palette = mapping_get_palette(curr_room_id, curr_level, curr_music);
        if (new_palette != s_last_palette) {
            fprintf(stderr, "Palette: %s\n", new_palette);
            s_last_palette = new_palette;
            if (s_apply_fn) s_apply_fn(new_palette);
        }
    }

    s_watcher.prev_level = curr_level;
    s_watcher.prev_room_id = curr_room_id;
    s_watcher.prev_music = curr_music;
}

bool memory_watcher_get_current_state(uint8_t *out_level, uint8_t *out_room_id, uint8_t *out_music) {
    if (!s_watcher.configured) return false;
    *out_level = s_watcher.prev_level;
    *out_room_id = s_watcher.prev_room_id;
    *out_music = s_watcher.prev_music;
    return true;
}

int memory_watcher_changes(void) {
    return s_watcher.changes_detected;
}
