#include "wm_state.h"
#include "atoms.h"

void wm_state_set(xcb_connection_t *conn, xcb_window_t win, uint32_t state) {
    uint32_t data[2] = { state, XCB_NONE };
    xcb_change_property(conn, XCB_PROP_MODE_REPLACE, win, g_atoms[ATOM_WM_STATE],
                         g_atoms[ATOM_WM_STATE], 32, 2, data);
}
