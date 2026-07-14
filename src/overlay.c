#include "overlay.h"
#include "mapping.h"
#include "palette.h"
#include "renderer.h"
#include "ui.h"
#include "controls.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define SCALE   2.0f
#define CH      (8.0f * SCALE)   /* character height in pixels */
#define CW      (8.0f * SCALE)   /* character width */
#define PAD     12.0f
#define MENU_X  80.0f
#define MENU_Y  80.0f
#define MENU_W  400.0f

static OverlayContext s_ctx = {
    .screen = OVERLAY_HIDDEN,
    .menu_selection = 0,
    .addr_level   = 0x9178,
    .addr_room_id = 0xb96c,
    .addr_music   = 0x00f4,
    .addresses_configured = true,
    .current_palette = "Sunny Beach Day",
    .palette_selection = 0
};

static const char *s_menu_items[] = {
    "Palette Info",
    "Controls",
    "Address Config",
    "Info",
};
#define MENU_COUNT 4

void overlay_init(void) {
    /* ui_init is called from main with screen dimensions */
}

void overlay_toggle(void) {
    s_ctx.screen = (s_ctx.screen == OVERLAY_HIDDEN)
                   ? OVERLAY_MAIN_MENU
                   : OVERLAY_HIDDEN;
}

bool overlay_is_visible(void) {
    return s_ctx.screen != OVERLAY_HIDDEN;
}

void overlay_handle_input(int key, int down) {
    if (!down) return;

    if (s_ctx.screen == OVERLAY_HIDDEN) {
        if (key == '\t') overlay_toggle();
        return;
    }

    /* Rebinding mode captures the next key press (ESC cancels). */
    if (s_ctx.screen == OVERLAY_CONTROLS && s_ctx.control_rebinding) {
        s_ctx.control_rebinding = false;
        if (key != 27) { /* not ESC */
            controls_set_key(s_ctx.control_selection, key);
            controls_save();
        }
        return;
    }

    if (key == 27) { /* ESC */
        if (s_ctx.screen != OVERLAY_MAIN_MENU)
            s_ctx.screen = OVERLAY_MAIN_MENU;
        else
            overlay_toggle();
        return;
    }

    if (s_ctx.screen == OVERLAY_MAIN_MENU) {
        if (key == 273 || key == 119) /* Up / W */
            s_ctx.menu_selection = (s_ctx.menu_selection - 1 + MENU_COUNT) % MENU_COUNT;
        else if (key == 274 || key == 115) /* Down / S */
            s_ctx.menu_selection = (s_ctx.menu_selection + 1) % MENU_COUNT;
        else if (key == 13) { /* Enter */
            switch (s_ctx.menu_selection) {
                case 0: s_ctx.screen = OVERLAY_PALETTE_SELECTOR; break;
                case 1: s_ctx.screen = OVERLAY_CONTROLS;
                        s_ctx.control_selection = 0;             break;
                case 2: s_ctx.screen = OVERLAY_ADDRESS_CONFIG;   break;
                case 3: s_ctx.screen = OVERLAY_INFO;             break;
            }
        }
    } else if (s_ctx.screen == OVERLAY_CONTROLS) {
        int n = controls_count();
        if (key == 273) /* Up (arrows only; letters may be bindable) */
            s_ctx.control_selection = (s_ctx.control_selection - 1 + n) % n;
        else if (key == 274) /* Down */
            s_ctx.control_selection = (s_ctx.control_selection + 1) % n;
        else if (key == 13) /* Enter: start rebinding */
            s_ctx.control_rebinding = true;
    }
}

void overlay_update(const uint8_t *wram) {
    if (!wram || !s_ctx.addresses_configured) return;

    uint8_t level   = wram[s_ctx.addr_level];
    uint8_t room_id = wram[s_ctx.addr_room_id];
    uint8_t music   = wram[s_ctx.addr_music];

    const char *new_palette = mapping_get_palette(room_id, level, music);
    if (new_palette != s_ctx.current_palette) {
        s_ctx.current_palette = new_palette;
    }
}

/* ── Drawing helpers ─────────────────────────────────────────────── */
static void draw_window(float x, float y, float w, float h) {
    /* Dark background */
    ui_rect(x, y, w, h, 0.05f, 0.05f, 0.12f, 0.92f);
    /* Border */
    float bw = 2.0f;
    ui_rect(x,       y,       w,  bw, 0.4f,0.6f,1.0f,1.0f);
    ui_rect(x,       y+h-bw,  w,  bw, 0.4f,0.6f,1.0f,1.0f);
    ui_rect(x,       y,       bw, h,  0.4f,0.6f,1.0f,1.0f);
    ui_rect(x+w-bw,  y,       bw, h,  0.4f,0.6f,1.0f,1.0f);
}

static float draw_title(float x, float y, const char *title) {
    ui_text(x + PAD, y + PAD, SCALE, title, 1.0f, 0.8f, 0.2f);
    ui_rect(x, y + PAD + CH + 4, MENU_W, 1.0f, 0.4f,0.6f,1.0f,0.5f);
    return y + PAD + CH + 4 + 8.0f;
}

static void draw_main_menu(void) {
    float h = PAD + CH + 8 + MENU_COUNT * (CH + 6) + PAD;
    draw_window(MENU_X, MENU_Y, MENU_W, h);
    float cy = draw_title(MENU_X, MENU_Y, "VB WARIO PLAYER");

    for (int i = 0; i < MENU_COUNT; i++) {
        float ry = cy + i * (CH + 6) + 4;
        if (i == s_ctx.menu_selection) {
            ui_rect(MENU_X + 4, ry - 2, MENU_W - 8, CH + 4, 0.2f,0.4f,0.8f,0.6f);
            ui_text(MENU_X + PAD, ry, SCALE, ">", 1.0f,1.0f,1.0f);
        }
        ui_text(MENU_X + PAD + CW + 4, ry, SCALE, s_menu_items[i],
                i == s_ctx.menu_selection ? 1.0f : 0.75f,
                i == s_ctx.menu_selection ? 1.0f : 0.75f,
                i == s_ctx.menu_selection ? 1.0f : 0.75f);
    }

    /* Bottom hint */
    ui_text(MENU_X + PAD, MENU_Y + h - CH - 4, 1.0f,
            "TAB/ESC:close  Up/Down:nav  Enter:select",
            0.5f,0.5f,0.5f);
}

static void draw_palette_info(const uint8_t *wram) {
    char buf[128];
    float h = PAD + CH + 8 + 5 * (CH + 6) + PAD;
    draw_window(MENU_X, MENU_Y, MENU_W, h);
    float cy = draw_title(MENU_X, MENU_Y, "PALETTE INFO");

    snprintf(buf, sizeof(buf), "Palette : %s", s_ctx.current_palette ? s_ctx.current_palette : "---");
    ui_text(MENU_X + PAD, cy + 4, SCALE, buf, 0.4f,1.0f,0.6f);

    if (wram && s_ctx.addresses_configured) {
        snprintf(buf, sizeof(buf), "Level   : %d", wram[s_ctx.addr_level]);
        ui_text(MENU_X + PAD, cy + 4 + (CH+6)*1, SCALE, buf, 0.9f,0.9f,0.9f);
        snprintf(buf, sizeof(buf), "Room ID : 0x%02X", wram[s_ctx.addr_room_id]);
        ui_text(MENU_X + PAD, cy + 4 + (CH+6)*2, SCALE, buf, 0.9f,0.9f,0.9f);
        snprintf(buf, sizeof(buf), "Music   : 0x%02X", wram[s_ctx.addr_music]);
        ui_text(MENU_X + PAD, cy + 4 + (CH+6)*3, SCALE, buf, 0.9f,0.9f,0.9f);
    }

    ui_text(MENU_X + PAD, MENU_Y + h - CH - 4, 1.0f,
            "ESC: back", 0.5f,0.5f,0.5f);
}

static void draw_address_config(void) {
    char buf[128];
    float h = PAD + CH + 8 + 4 * (CH + 6) + PAD;
    draw_window(MENU_X, MENU_Y, MENU_W, h);
    float cy = draw_title(MENU_X, MENU_Y, "ADDRESS CONFIG");

    snprintf(buf, sizeof(buf), "Level   addr : 0x%04X", s_ctx.addr_level);
    ui_text(MENU_X + PAD, cy + 4 + (CH+6)*0, SCALE, buf, 0.9f,0.9f,0.9f);
    snprintf(buf, sizeof(buf), "Room ID addr : 0x%04X", s_ctx.addr_room_id);
    ui_text(MENU_X + PAD, cy + 4 + (CH+6)*1, SCALE, buf, 0.9f,0.9f,0.9f);
    snprintf(buf, sizeof(buf), "Music   addr : 0x%04X", s_ctx.addr_music);
    ui_text(MENU_X + PAD, cy + 4 + (CH+6)*2, SCALE, buf, 0.9f,0.9f,0.9f);

    ui_text(MENU_X + PAD, MENU_Y + h - CH - 4, 1.0f,
            "ESC: back", 0.5f,0.5f,0.5f);
}

static void draw_controls(void) {
    char buf[128];
    int n = controls_count();
    float row = CH + 4;
    float h = PAD + CH + 8 + n * row + row + PAD;
    draw_window(MENU_X, MENU_Y, MENU_W, h);
    float cy = draw_title(MENU_X, MENU_Y, "CONTROLS");

    for (int i = 0; i < n; i++) {
        float ry = cy + 4 + i * row;
        bool sel = (i == s_ctx.control_selection);
        if (sel)
            ui_rect(MENU_X + 4, ry - 2, MENU_W - 8, CH + 2, 0.2f,0.4f,0.8f,0.6f);

        const char *keyname = (sel && s_ctx.control_rebinding)
                              ? "<press a key>"
                              : controls_key_name(i);
        snprintf(buf, sizeof(buf), "%-7s : %s", controls_name(i), keyname);
        ui_text(MENU_X + PAD, ry, SCALE, buf,
                sel ? 1.0f : 0.85f,
                sel ? 1.0f : 0.85f,
                sel ? 0.4f : 0.85f);
    }

    ui_text(MENU_X + PAD, MENU_Y + h - CH - 4, 1.0f,
            "Up/Down:pick  Enter:rebind  ESC:back",
            0.5f,0.5f,0.5f);
}

static void draw_info(void) {
    float h = PAD + CH + 8 + 4 * (CH + 6) + PAD;
    draw_window(MENU_X, MENU_Y, MENU_W, h);
    float cy = draw_title(MENU_X, MENU_Y, "INFO");

    ui_text(MENU_X + PAD, cy + 4 + (CH+6)*0, SCALE, "VB Wario Player v1.0",    0.9f,0.9f,0.9f);
    ui_text(MENU_X + PAD, cy + 4 + (CH+6)*1, SCALE, "Dynamic palette system", 0.7f,0.7f,0.7f);
    ui_text(MENU_X + PAD, cy + 4 + (CH+6)*2, SCALE, "Core: Mednafen VB",      0.7f,0.7f,0.7f);

    ui_text(MENU_X + PAD, MENU_Y + h - CH - 4, 1.0f,
            "ESC: back", 0.5f,0.5f,0.5f);
}

void overlay_draw_with_wram(const uint8_t *wram) {
    if (s_ctx.screen == OVERLAY_HIDDEN) return;

    ui_begin();
    switch (s_ctx.screen) {
        case OVERLAY_MAIN_MENU:       draw_main_menu();            break;
        case OVERLAY_PALETTE_SELECTOR: draw_palette_info(wram);   break;
        case OVERLAY_ADDRESS_CONFIG:  draw_address_config();      break;
        case OVERLAY_CONTROLS:        draw_controls();            break;
        case OVERLAY_INFO:            draw_info();                 break;
        default: break;
    }
    ui_end();
}

void overlay_draw(void) {
    overlay_draw_with_wram(NULL);
}

void overlay_shutdown(void) {
    ui_shutdown();
}
