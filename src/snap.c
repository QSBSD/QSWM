#define _GNU_SOURCE
#include <stdlib.h>
#include <xcb/xcb.h>
#include <xcb/xcb_keysyms.h>
#include "keysyms_min.h"
#include "snap.h"
#include "window.h"
#include "config.h"
#include "config_keys.h"

static xcb_keycode_t kc_left  = 0;
static xcb_keycode_t kc_right = 0;
static xcb_keycode_t kc_up    = 0;
static xcb_keycode_t kc_down  = 0;
static xcb_keycode_t kc_tab   = 0;

void snap_init(xcb_connection_t *conn, xcb_screen_t *screen) {
    xcb_key_symbols_t *keysyms = xcb_key_symbols_alloc(conn);
    if (!keysyms) return;

    xcb_keycode_t *k;
    k = xcb_key_symbols_get_keycode(keysyms, XK_Left);  if (k) { kc_left  = k[0]; free(k); }
    k = xcb_key_symbols_get_keycode(keysyms, XK_Right); if (k) { kc_right = k[0]; free(k); }
    k = xcb_key_symbols_get_keycode(keysyms, XK_Up);    if (k) { kc_up    = k[0]; free(k); }
    k = xcb_key_symbols_get_keycode(keysyms, XK_Down);  if (k) { kc_down  = k[0]; free(k); }
    k = xcb_key_symbols_get_keycode(keysyms, XK_Tab);   if (k) { kc_tab   = k[0]; free(k); }

    xcb_key_symbols_free(keysyms);

    const xcb_keycode_t meta[] = { kc_left, kc_right, kc_up, kc_down,
                                   kc_tab /* Meta+Tab - свернуть всё */ };
    for (size_t i = 0; i < sizeof(meta) / sizeof(meta[0]); i++)
        config_grab_key(conn, screen, XCB_MOD_MASK_4, meta[i], XCB_GRAB_MODE_ASYNC);

    /* Ctrl+Tab - открепить. Клавиатура замораживается (SYNC), чтобы для
       неприкреплённого окна вернуть нажатие приложению (вкладки браузера). */
    config_grab_key(conn, screen, XCB_MOD_MASK_CONTROL, kc_tab, XCB_GRAB_MODE_SYNC);
}

int snap_handle_key_press(xcb_connection_t *conn, xcb_screen_t *screen,
                           xcb_key_press_event_t *e) {
    uint16_t clean = (uint16_t)(e->state & CONFIG_MODS);

    if (kc_tab && e->detail == kc_tab && clean == XCB_MOD_MASK_CONTROL) {
        client_t *c = window_focused_client(conn);
        if (c && c->snapped && !c->fullscreen) {
            window_apply_snap(conn, screen, c, 0);
            xcb_allow_events(conn, XCB_ALLOW_ASYNC_KEYBOARD, e->time);
        } else {
            xcb_allow_events(conn, XCB_ALLOW_REPLAY_KEYBOARD, e->time);
        }
        return 1;
    }

    if (!(clean & XCB_MOD_MASK_4)) return 0;

    if (kc_tab && e->detail == kc_tab) {
        window_minimize_all(conn, screen);
        return 1;
    }
    static const int bits[4] = { SNAP_LEFT, SNAP_RIGHT, SNAP_TOP, SNAP_BOTTOM };
    const xcb_keycode_t kc[4] = { kc_left, kc_right, kc_up, kc_down };
    int i = 0;
    while (i < 4 && e->detail != kc[i]) i++;
    if (i == 4) return 0;

    xcb_query_keymap_reply_t *km =
        xcb_query_keymap_reply(conn, xcb_query_keymap(conn), NULL);
    if (!km) return 1;
    int mask = 0;
    for (int j = 0; j < 4; j++)
        if (km->keys[kc[j] / 8] & (1 << (kc[j] % 8))) mask |= bits[j];
    free(km);
    mask = (mask & ~bits[i ^ 1]) | bits[i]; /* нажатая сейчас важнее противоположной */

    client_t *c = window_focused_client(conn);
    if (c) window_apply_snap(conn, screen, c, mask);
    return 1;
}
