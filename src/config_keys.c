#include <stdlib.h>
#include <xcb/xcb.h>
#include <xcb/xcb_keysyms.h>
#include "config_keys.h"
#include "config_numlock.h"

void config_grab_key(xcb_connection_t *conn, xcb_screen_t *screen, uint16_t mods,
                      xcb_keycode_t keycode, uint8_t keyboard_mode) {
    if (!keycode) return;
    uint16_t numlock = config_numlock_mask();
    uint16_t extra[] = {0, XCB_MOD_MASK_LOCK, numlock,
                         (uint16_t)(XCB_MOD_MASK_LOCK | numlock)};
    for (size_t i = 0; i < sizeof(extra) / sizeof(extra[0]); i++) {
        xcb_grab_key(conn, 1, screen->root, (uint16_t)(mods | extra[i]), keycode,
                     XCB_GRAB_MODE_ASYNC, keyboard_mode);
    }
}

void config_grab_keys(xcb_connection_t *conn, xcb_screen_t *screen) {
    xcb_key_symbols_t *keysyms = xcb_key_symbols_alloc(conn);
    if (!keysyms) return;

    for (int i = 0; i < g_config.binding_count; i++) {
        keybinding_t *kb = &g_config.bindings[i];

        xcb_keycode_t *kc = xcb_key_symbols_get_keycode(keysyms, kb->keysym);
        if (!kc) continue;
        kb->keycode = kc[0];
        free(kc);

        config_grab_key(conn, screen, kb->modifiers, kb->keycode, XCB_GRAB_MODE_ASYNC);
    }

    xcb_key_symbols_free(keysyms);
}

const keybinding_t *config_find_binding(uint16_t state, xcb_keycode_t keycode) {
    uint16_t clean_state = (uint16_t)(state & CONFIG_MODS);

    for (int i = 0; i < g_config.binding_count; i++) {
        const keybinding_t *kb = &g_config.bindings[i];
        if (kb->keycode == keycode && kb->modifiers == clean_state)
            return kb;
    }
    return NULL;
}
