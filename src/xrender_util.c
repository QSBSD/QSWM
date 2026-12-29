#include <stddef.h>
#include <stdlib.h>
#include "xrender_util.h"

static xcb_render_pictformat_t g_root_format = 0;
static xcb_render_pictformat_t g_argb32_format = 0;

static xcb_render_pictformat_t find_format_for_visual(
        const xcb_render_query_pict_formats_reply_t *reply, xcb_visualid_t visual) {
    xcb_render_pictscreen_iterator_t sit =
        xcb_render_query_pict_formats_screens_iterator(reply);
    for (; sit.rem; xcb_render_pictscreen_next(&sit)) {
        xcb_render_pictdepth_iterator_t dit =
            xcb_render_pictscreen_depths_iterator(sit.data);
        for (; dit.rem; xcb_render_pictdepth_next(&dit)) {
            xcb_render_pictvisual_iterator_t vit =
                xcb_render_pictdepth_visuals_iterator(dit.data);
            for (; vit.rem; xcb_render_pictvisual_next(&vit))
                if (vit.data->visual == visual) return vit.data->format;
        }
    }
    return 0;
}

static xcb_render_pictformat_t find_argb32_format(
        const xcb_render_query_pict_formats_reply_t *reply) {
    xcb_render_pictforminfo_iterator_t it =
        xcb_render_query_pict_formats_formats_iterator(reply);
    for (; it.rem; xcb_render_pictforminfo_next(&it)) {
        xcb_render_pictforminfo_t *f = it.data;
        if (f->type == XCB_RENDER_PICT_TYPE_DIRECT && f->depth == 32 &&
            f->direct.red_shift == 16   && f->direct.red_mask   == 0xff &&
            f->direct.green_shift == 8  && f->direct.green_mask == 0xff &&
            f->direct.blue_shift == 0   && f->direct.blue_mask  == 0xff &&
            f->direct.alpha_shift == 24 && f->direct.alpha_mask == 0xff)
            return f->id;
    }
    return 0;
}

void xrender_init(xcb_connection_t *conn, xcb_screen_t *screen) {
    xcb_render_query_pict_formats_reply_t *reply = xcb_render_query_pict_formats_reply(
        conn, xcb_render_query_pict_formats(conn), NULL);
    if (!reply) return;
    g_root_format = find_format_for_visual(reply, screen->root_visual);
    g_argb32_format = find_argb32_format(reply);
    free(reply);
}

xcb_render_pictformat_t xrender_argb32_format(void) {
    return g_argb32_format;
}

xcb_render_picture_t xrender_create_window_picture(xcb_connection_t *conn,
                                                    xcb_window_t window) {
    if (!g_root_format) return XCB_NONE;

    xcb_render_picture_t picture = xcb_generate_id(conn);
    xcb_render_create_picture(conn, picture, window, g_root_format, 0, NULL);
    return picture;
}

xcb_render_color_t xrender_color_rgba(double r, double g, double b, double a) {
    xcb_render_color_t c;
    c.red   = (uint16_t)(r * 65535.0 + 0.5);
    c.green = (uint16_t)(g * 65535.0 + 0.5);
    c.blue  = (uint16_t)(b * 65535.0 + 0.5);
    c.alpha = (uint16_t)(a * 65535.0 + 0.5);
    return c;
}
