#ifndef MYWM_XRENDER_UTIL_H
#define MYWM_XRENDER_UTIL_H

#include <xcb/xcb.h>
#include <xcb/render.h>

/* Один раз за запуск запрашивает PICTFORMAT'ы: для root visual и ARGB32. */
void xrender_init(xcb_connection_t *conn, xcb_screen_t *screen);

/* ARGB32 (premultiplied) для pixmap с SVG-иконками; 0, если его нет. */
xcb_render_pictformat_t xrender_argb32_format(void);

/* Picture поверх окна с root visual; XCB_NONE, если формат не найден. */
xcb_render_picture_t xrender_create_window_picture(xcb_connection_t *conn,
                                                    xcb_window_t window);

/* Переводит цвет в формате с плавающей точкой [0.0, 1.0] в
   xcb_render_color_t (компоненты 0..65535, которого ждёт RENDER).
   Значения вне диапазона не проверяются — вызывающий код передаёт
   только литеральные константы. */
xcb_render_color_t xrender_color_rgba(double r, double g, double b, double a);

#endif
