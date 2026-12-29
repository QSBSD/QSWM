#include <string.h>
#include <xcb/xcb.h>
#include "ewmh.h"
#include "window.h"
#include "atoms.h"

#define EWMH_MAX_CLIENTS 1024

static xcb_window_t check_window = XCB_NONE;

/* _NET_CLIENT_LIST в порядке появления окон. */
static xcb_window_t g_client_list[EWMH_MAX_CLIENTS];
static int g_client_count = 0;

static void write_client_list(xcb_connection_t *conn, xcb_screen_t *screen) {
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_CLIENT_LIST], XCB_ATOM_WINDOW, 32,
                         (uint32_t)g_client_count, g_client_list);
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_CLIENT_LIST_STACKING], XCB_ATOM_WINDOW, 32,
                         (uint32_t)g_client_count, g_client_list);
}

void ewmh_init(xcb_connection_t *conn, xcb_screen_t *screen) {
    /* _NET_SUPPORTING_WM_CHECK (wm-spec §Root Window Properties): окно-
       "маячок" 1x1, никогда не мапится. Его наличие с валидным именем -
       то, как сторонние тулзы отличают "здесь работает EWMH-совместимый
       WM" от "WM вообще нет". */
    check_window = xcb_generate_id(conn);
    xcb_create_window(conn, XCB_COPY_FROM_PARENT, check_window, screen->root,
                       -1, -1, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                       screen->root_visual, 0, NULL);

    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, check_window,
                         g_atoms[ATOM_NET_SUPPORTING_WM_CHECK], XCB_ATOM_WINDOW, 32, 1, &check_window);
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_SUPPORTING_WM_CHECK], XCB_ATOM_WINDOW, 32, 1, &check_window);

    static const char wm_name[] = "QSWM";
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, check_window,
                         g_atoms[ATOM_NET_WM_NAME], g_atoms[ATOM_UTF8_STRING], 8,
                         (uint32_t)(sizeof(wm_name) - 1), wm_name);

    xcb_atom_t supported[] = {
        g_atoms[ATOM_NET_SUPPORTED],
        g_atoms[ATOM_NET_CLIENT_LIST],
        g_atoms[ATOM_NET_CLIENT_LIST_STACKING],
        g_atoms[ATOM_NET_ACTIVE_WINDOW],
        g_atoms[ATOM_NET_SUPPORTING_WM_CHECK],
        g_atoms[ATOM_NET_WM_NAME],
        g_atoms[ATOM_NET_NUMBER_OF_DESKTOPS],
        g_atoms[ATOM_NET_CURRENT_DESKTOP],
        g_atoms[ATOM_NET_WM_STATE],
        g_atoms[ATOM_NET_WM_STATE_MAXIMIZED_VERT],
        g_atoms[ATOM_NET_WM_STATE_MAXIMIZED_HORZ],
        g_atoms[ATOM_NET_WM_STATE_FULLSCREEN],
        g_atoms[ATOM_NET_WM_STATE_HIDDEN],
    };
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_SUPPORTED], XCB_ATOM_ATOM, 32,
                         sizeof(supported) / sizeof(supported[0]), supported);

    /* QSWM не поддерживает несколько виртуальных столов - объявляем один,
       текущий, чтобы пейджеры не показывали пустое/некорректное число. */
    uint32_t one = 1, zero = 0;
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_NUMBER_OF_DESKTOPS], XCB_ATOM_CARDINAL, 32, 1, &one);
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_CURRENT_DESKTOP], XCB_ATOM_CARDINAL, 32, 1, &zero);

    write_client_list(conn, screen);
    ewmh_set_active_window(conn, screen, XCB_NONE);
}

void ewmh_cleanup(xcb_connection_t *conn) {
    if (check_window != XCB_NONE) {
        xcb_destroy_window(conn, check_window);
        check_window = XCB_NONE;
    }
}

void ewmh_client_added(xcb_connection_t *conn, xcb_screen_t *screen, xcb_window_t win) {
    if (g_client_count == EWMH_MAX_CLIENTS) return;
    g_client_list[g_client_count++] = win;
    write_client_list(conn, screen);
}

void ewmh_client_removed(xcb_connection_t *conn, xcb_screen_t *screen, xcb_window_t win) {
    for (int i = 0; i < g_client_count; i++) {
        if (g_client_list[i] != win) continue;
        g_client_count--;
        memmove(&g_client_list[i], &g_client_list[i + 1],
                (size_t)(g_client_count - i) * sizeof(g_client_list[0]));
        write_client_list(conn, screen);
        return;
    }
}

void ewmh_set_active_window(xcb_connection_t *conn, xcb_screen_t *screen, xcb_window_t win) {
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, screen->root,
                         g_atoms[ATOM_NET_ACTIVE_WINDOW], XCB_ATOM_WINDOW, 32, 1, &win);
}

void ewmh_update_wm_state(xcb_connection_t *conn, client_t *c) {
    xcb_atom_t state[4];
    int n = 0;
    if (c->maximized && !c->snapped) {
        state[n++] = g_atoms[ATOM_NET_WM_STATE_MAXIMIZED_VERT];
        state[n++] = g_atoms[ATOM_NET_WM_STATE_MAXIMIZED_HORZ];
    }
    if (c->fullscreen) state[n++] = g_atoms[ATOM_NET_WM_STATE_FULLSCREEN];
    if (c->minimized)  state[n++] = g_atoms[ATOM_NET_WM_STATE_HIDDEN];

    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, c->win,
                         g_atoms[ATOM_NET_WM_STATE], XCB_ATOM_ATOM, 32, (uint32_t)n, state);
}

/* _NET_WM_STATE action values (wm-spec §_NET_WM_STATE). */
#define _NET_WM_STATE_REMOVE 0
#define _NET_WM_STATE_ADD    1
#define _NET_WM_STATE_TOGGLE 2

void ewmh_handle_client_message(xcb_connection_t *conn, xcb_screen_t *screen,
                                 xcb_client_message_event_t *e) {
    if (e->type == g_atoms[ATOM_NET_WM_STATE]) {
        client_t *c = client_find_by_window(e->window);
        if (!c) return;

        uint32_t action = e->data.data32[0];
        xcb_atom_t prop1 = (xcb_atom_t)e->data.data32[1];
        xcb_atom_t prop2 = (xcb_atom_t)e->data.data32[2];

        int wants_fullscreen = (prop1 == g_atoms[ATOM_NET_WM_STATE_FULLSCREEN] ||
                                 prop2 == g_atoms[ATOM_NET_WM_STATE_FULLSCREEN]);
        if (!wants_fullscreen) return;

        int should_be_fullscreen;
        switch (action) {
            case _NET_WM_STATE_ADD:    should_be_fullscreen = 1; break;
            case _NET_WM_STATE_REMOVE: should_be_fullscreen = 0; break;
            case _NET_WM_STATE_TOGGLE: should_be_fullscreen = !c->fullscreen; break;
            default: return;
        }

        if (should_be_fullscreen != c->fullscreen)
            window_toggle_fullscreen(conn, screen, c);
        return;
    }

    if (e->type != g_atoms[ATOM_NET_ACTIVE_WINDOW]) return;

    client_t *c = client_find_by_window(e->window);
    if (!c) return;

    /* Свёрнутое окно нужно сперва вернуть на экран (frame был unmap'нут
       при minimize) - как и в alttab_handle_key_release(), иначе Raise/
       фокус ниже ничего не покажут. */
    if (c->minimized)
        window_toggle_minimize(conn, screen, c);

    uint32_t stack_mode = XCB_STACK_MODE_ABOVE;
    xcb_configure_window(conn, c->frame, XCB_CONFIG_WINDOW_STACK_MODE, &stack_mode);
    window_set_focus(conn, screen, c);
}
