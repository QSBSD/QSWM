#include <stdlib.h>
#include <string.h>
#include "atoms.h"

xcb_atom_t g_atoms[ATOM_COUNT];

void atoms_init(xcb_connection_t *conn) {
    static const char *const names[ATOM_COUNT] = {
#define ATOM_NAME(id, name) name,
        ATOM_LIST(ATOM_NAME)
#undef ATOM_NAME
    };
    xcb_intern_atom_cookie_t cookies[ATOM_COUNT];

    for (int i = 0; i < ATOM_COUNT; i++)
        cookies[i] = xcb_intern_atom(conn, 0, (uint16_t)strlen(names[i]), names[i]);

    for (int i = 0; i < ATOM_COUNT; i++) {
        xcb_intern_atom_reply_t *r = xcb_intern_atom_reply(conn, cookies[i], NULL);
        g_atoms[i] = r ? r->atom : XCB_ATOM_NONE;
        free(r);
    }
}
