#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    OVERLAY_HIDDEN,
    OVERLAY_MAIN_MENU,
    OVERLAY_ADDRESS_CONFIG,
    OVERLAY_PALETTE_SELECTOR,
    OVERLAY_CONTROLS,
    OVERLAY_INFO
} OverlayScreen;

typedef struct {
    OverlayScreen screen;
    int menu_selection;

    uint16_t addr_level;
    uint16_t addr_room_id;
    uint16_t addr_music;
    bool addresses_configured;

    const char *current_palette;
    int palette_selection;

    int control_selection;   /* highlighted binding in the controls screen */
    bool control_rebinding;  /* true while waiting for the user to press a key */
} OverlayContext;

void overlay_init(void);
void overlay_update(const uint8_t *wram);
void overlay_draw(void);
void overlay_draw_with_wram(const uint8_t *wram);
void overlay_handle_input(int key, int down);
void overlay_toggle(void);
bool overlay_is_visible(void);
void overlay_shutdown(void);
