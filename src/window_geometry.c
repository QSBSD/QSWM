#include <xcb/xcb.h>
#include "window.h"
#include "config.h"
#include "ewmh.h"
#include "wm.h"

/* Геометрия вычисляется из normal и флагов — сохранять/восстанавливать нечего. */
void window_relayout(xcb_connection_t *conn, xcb_screen_t *screen, client_t *c) {
    int bare = c->fullscreen || c->snapped; /* без titlebar */
    uint16_t tb = bare ? 0 : g_config.titlebar_height;
    xcb_rectangle_t r = c->normal;

    if (bare || c->maximized) {
        uint16_t sw, sh;
        screen_get_size(conn, screen, &sw, &sh);
        r = (xcb_rectangle_t){ 0, 0, sw, (uint16_t)(sh - tb) };

        if (c->snapped && !c->fullscreen) {
            if (c->snapped & SNAP_LEFT)   r.width = sw / 2;
            if (c->snapped & SNAP_RIGHT)  { r.x = (int16_t)(sw / 2); r.width = (uint16_t)(sw - sw / 2); }
            if (c->snapped & SNAP_TOP)    r.height = sh / 2;
            if (c->snapped & SNAP_BOTTOM) { r.y = (int16_t)(sh / 2); r.height = (uint16_t)(sh - sh / 2); }
        } else {
            window_clamp_size(c, &r.width, &r.height);
        }
    }

    c->x = r.x; c->y = r.y; c->width = r.width; c->height = r.height;

    const uint16_t xywh = XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
                          XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT;
    uint32_t frame[] = { (uint32_t)r.x, (uint32_t)r.y, r.width, (uint32_t)(r.height + tb) };
    uint32_t child[] = { 0, tb, r.width, r.height };
    xcb_configure_window(conn, c->frame, xywh, frame);
    xcb_configure_window(conn, c->win, xywh, child);

    window_update_border(conn, c);
    window_send_synthetic_configure(conn, c);
    if (!bare) window_draw_decoration(conn, screen, c);
    ewmh_update_wm_state(conn, c);
}

void window_toggle_maximize(xcb_connection_t *conn, xcb_screen_t *screen, client_t *c) {
    if (c->minimized || c->fullscreen) return;
    c->maximized = c->snapped ? 1 : !c->maximized;
    c->snapped = 0;
    window_relayout(conn, screen, c);
}

void window_toggle_fullscreen(xcb_connection_t *conn, xcb_screen_t *screen, client_t *c) {
    if (c->minimized) return;
    c->fullscreen = !c->fullscreen;
    window_relayout(conn, screen, c);
    if (c->fullscreen) {
        uint32_t above = XCB_STACK_MODE_ABOVE;
        xcb_configure_window(conn, c->frame, XCB_CONFIG_WINDOW_STACK_MODE, &above);
    }
}

void window_apply_snap(xcb_connection_t *conn, xcb_screen_t *screen, client_t *c, int mask) {
    if (c->minimized || (!mask && !c->snapped)) return;
    c->snapped = mask;
    c->fullscreen = 0;
    window_relayout(conn, screen, c);
}
