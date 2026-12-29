#ifndef MYWM_CONFIG_KEYS_H
#define MYWM_CONFIG_KEYS_H

#include <xcb/xcb.h>
#include "config.h"

/* Пассивный граб mods+keycode на root в 4 вариантах, чтобы NumLock/CapsLock
   не мешали. keyboard_mode - XCB_GRAB_MODE_ASYNC или _SYNC. keycode == 0
   игнорируется. */
void config_grab_key(xcb_connection_t *conn, xcb_screen_t *screen, uint16_t mods,
                      xcb_keycode_t keycode, uint8_t keyboard_mode);

/* Грабит все биндинги g_config. */
void config_grab_keys(xcb_connection_t *conn, xcb_screen_t *screen);

/* Ищет биндинг по state/keycode события KeyPress (Lock/NumLock отброшены).
   Возвращает NULL, если не найден. */
const keybinding_t *config_find_binding(uint16_t state, xcb_keycode_t keycode);

#endif
