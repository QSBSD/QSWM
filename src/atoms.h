#ifndef MYWM_ATOMS_H
#define MYWM_ATOMS_H

#include <xcb/xcb.h>

#define ATOM_LIST(X) \
    X(WM_STATE,                     "WM_STATE") \
    X(WM_PROTOCOLS,                 "WM_PROTOCOLS") \
    X(WM_DELETE_WINDOW,             "WM_DELETE_WINDOW") \
    X(UTF8_STRING,                  "UTF8_STRING") \
    X(NET_SUPPORTED,                "_NET_SUPPORTED") \
    X(NET_CLIENT_LIST,              "_NET_CLIENT_LIST") \
    X(NET_CLIENT_LIST_STACKING,     "_NET_CLIENT_LIST_STACKING") \
    X(NET_ACTIVE_WINDOW,            "_NET_ACTIVE_WINDOW") \
    X(NET_SUPPORTING_WM_CHECK,      "_NET_SUPPORTING_WM_CHECK") \
    X(NET_NUMBER_OF_DESKTOPS,       "_NET_NUMBER_OF_DESKTOPS") \
    X(NET_CURRENT_DESKTOP,          "_NET_CURRENT_DESKTOP") \
    X(NET_WM_NAME,                  "_NET_WM_NAME") \
    X(NET_WM_STATE,                 "_NET_WM_STATE") \
    X(NET_WM_STATE_MAXIMIZED_VERT,  "_NET_WM_STATE_MAXIMIZED_VERT") \
    X(NET_WM_STATE_MAXIMIZED_HORZ,  "_NET_WM_STATE_MAXIMIZED_HORZ") \
    X(NET_WM_STATE_FULLSCREEN,      "_NET_WM_STATE_FULLSCREEN") \
    X(NET_WM_STATE_HIDDEN,          "_NET_WM_STATE_HIDDEN") \
    X(NET_WM_WINDOW_TYPE,           "_NET_WM_WINDOW_TYPE") \
    X(NET_WM_WINDOW_TYPE_DOCK,      "_NET_WM_WINDOW_TYPE_DOCK") \
    X(NET_WM_WINDOW_TYPE_DESKTOP,   "_NET_WM_WINDOW_TYPE_DESKTOP") \
    X(NET_WM_WINDOW_TYPE_SPLASH,    "_NET_WM_WINDOW_TYPE_SPLASH") \
    X(NET_WM_WINDOW_TYPE_NOTIFICATION, "_NET_WM_WINDOW_TYPE_NOTIFICATION") \
    X(NET_WM_WINDOW_TYPE_DIALOG,    "_NET_WM_WINDOW_TYPE_DIALOG") \
    X(NET_WM_WINDOW_TYPE_UTILITY,   "_NET_WM_WINDOW_TYPE_UTILITY")

typedef enum {
#define ATOM_ENUM(id, name) ATOM_##id,
    ATOM_LIST(ATOM_ENUM)
#undef ATOM_ENUM
    ATOM_COUNT
} atom_id_t;

extern xcb_atom_t g_atoms[ATOM_COUNT];

/* Интернирует все атомы одним round-trip. Вызывается один раз из wm_init(). */
void atoms_init(xcb_connection_t *conn);

#endif
