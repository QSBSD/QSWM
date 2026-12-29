#include <stdlib.h>
#include <xcb/xcb.h>
#include "window.h"
#include "window_drag.h"
#include "config.h"

/* Move/resize мышью: геометрия кнопок, контур и обработчики указателя. */

typedef enum { DRAG_NONE, DRAG_MOVE, DRAG_RESIZE } drag_mode_t;

typedef enum {
    EDGE_NONE   = 0,
    EDGE_LEFT   = 1 << 0,
    EDGE_RIGHT  = 1 << 1,
    EDGE_BOTTOM = 1 << 2
} resize_edge_t;

typedef struct {
    drag_mode_t  mode;
    client_t    *client;
    int          edges;
    int16_t      pointer_start_x, pointer_start_y; /* координаты в root */
    int16_t      frame_start_x, frame_start_y;
    uint16_t     frame_start_w, frame_start_h;      /* клиентская область */
    /* положение контура; к окну применяется при отпускании кнопки */
    int          moved;
    int16_t      outline_x, outline_y;
    uint16_t     outline_w, outline_h;               /* клиентская область */
} drag_t;

static drag_t g_window_drag; /* нули: DRAG_NONE, client == NULL */

/* Прямоугольники трёх кнопок в системе координат frame, порядок слева
   направо всегда − ▢ ×. Блок кнопок анкерится к правому краю titlebar,
   если иконка приложения слева (icon_left=true, значение по умолчанию),
   и к левому краю, если иконка справа (icon_left=false из [appearance],
   пункт 6) — иначе иконка и кнопки накладывались бы друг на друга. */
void window_drag_button_rects(uint16_t frame_width, xcb_rectangle_t *close,
                               xcb_rectangle_t *maximize, xcb_rectangle_t *minimize) {
    uint16_t bs = g_config.button_size;
    int16_t  y  = (int16_t)((g_config.titlebar_height - bs) / 2);

    if (g_config.icon_left) {
        int16_t x = (int16_t)frame_width - BUTTON_MARGIN - bs;
        close->x = x; close->y = y; close->width = bs; close->height = bs;
        x = (int16_t)(x - (bs + BUTTON_GAP));
        maximize->x = x; maximize->y = y; maximize->width = bs; maximize->height = bs;
        x = (int16_t)(x - (bs + BUTTON_GAP));
        minimize->x = x; minimize->y = y; minimize->width = bs; minimize->height = bs;
    } else {
        int16_t x = BUTTON_MARGIN;
        minimize->x = x; minimize->y = y; minimize->width = bs; minimize->height = bs;
        x = (int16_t)(x + bs + BUTTON_GAP);
        maximize->x = x; maximize->y = y; maximize->width = bs; maximize->height = bs;
        x = (int16_t)(x + bs + BUTTON_GAP);
        close->x = x; close->y = y; close->width = bs; close->height = bs;
    }
}

#define OUTLINE_WIDTH 2
#define OUTLINE_COLOR 0x888888

static xcb_window_t sides[4]; /* верх, низ, лево, право */

static void outline_show(xcb_connection_t *conn, xcb_window_t root,
                         int16_t x, int16_t y, uint16_t w, uint16_t h) {
    uint32_t geom[4][4] = {
        { (uint32_t)x, (uint32_t)y, w, OUTLINE_WIDTH },
        { (uint32_t)x, (uint32_t)(y + h - OUTLINE_WIDTH), w, OUTLINE_WIDTH },
        { (uint32_t)x, (uint32_t)y, OUTLINE_WIDTH, h },
        { (uint32_t)(x + w - OUTLINE_WIDTH), (uint32_t)y, OUTLINE_WIDTH, h },
    };

    for (int i = 0; i < 4; i++) {
        if (sides[i] == XCB_NONE) {
            sides[i] = xcb_generate_id(conn);
            uint32_t values[2] = { OUTLINE_COLOR, 1 /* override_redirect */ };
            xcb_create_window(conn, XCB_COPY_FROM_PARENT, sides[i], root,
                               0, 0, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                               XCB_COPY_FROM_PARENT,
                               XCB_CW_BACK_PIXEL | XCB_CW_OVERRIDE_REDIRECT, values);
        }
        uint32_t values[5] = { geom[i][0], geom[i][1], geom[i][2], geom[i][3],
                               XCB_STACK_MODE_ABOVE };
        xcb_configure_window(conn, sides[i],
            XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y |
            XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT |
            XCB_CONFIG_WINDOW_STACK_MODE, values);
        xcb_map_window(conn, sides[i]);
    }
}

static void outline_hide(xcb_connection_t *conn) {
    for (int i = 0; i < 4; i++)
        if (sides[i] != XCB_NONE) xcb_unmap_window(conn, sides[i]);
}

/* Клиент уничтожается (window_unmanage/window_withdraw) — если он прямо
   сейчас "в руках" у активного move/resize, обнуляем g_window_drag, иначе
   g_window_drag.client останется висячим указателем (use-after-free в
   window_motion_notify()/window_button_release()). */
void window_drag_client_removed(xcb_connection_t *conn, client_t *removed_client) {
    if (g_window_drag.client != removed_client) return;

    if (g_window_drag.mode != DRAG_NONE) {
        xcb_ungrab_pointer(conn, XCB_CURRENT_TIME);
        outline_hide(conn);
    }
    g_window_drag.mode = DRAG_NONE;
    g_window_drag.client = NULL;
    g_window_drag.edges = EDGE_NONE;
}

static int in_rect(const xcb_rectangle_t *r, int16_t x, int16_t y) {
    return x >= r->x && x < r->x + r->width && y >= r->y && y < r->y + r->height;
}

/* Определяет, за какие края frame схватил указатель (в координатах frame).
   Верхний край не обрабатывается — там titlebar, отвечающий за перетаскивание. */
static int detect_resize_edges(client_t *c, int16_t x, int16_t y) {
    uint16_t frame_w = c->width;
    uint16_t frame_h = (uint16_t)(c->height + g_config.titlebar_height);
    int edges = EDGE_NONE;

    if (x < RESIZE_MARGIN)
        edges |= EDGE_LEFT;
    else if (x >= frame_w - RESIZE_MARGIN)
        edges |= EDGE_RIGHT;

    if (y >= frame_h - RESIZE_MARGIN)
        edges |= EDGE_BOTTOM;

    return edges;
}

void window_button_press(xcb_connection_t *conn, xcb_screen_t *screen, xcb_button_press_event_t *e) {
    client_t *c = client_find_by_frame(e->event);
    if (!c) {
        /* Событие не по frame, а по клиентскому окну c->win — приходит
           благодаря пассивному xcb_grab_button(), поставленному в
           window_manage() на каждое управляемое окно (см. комментарий
           там). Раньше клик по рабочей области неактивного окна вообще
           не долетал до WM, и оно не фокусировалось/не поднималось.
           Grab сделан с owner_events=1 и async-режимами без freeze,
           поэтому клиент сам получит тот же клик как обычно — здесь
           только фокус и подъём, move/resize тут не начинаем. */
        c = client_find_by_window(e->event);
        if (!c) {
            xcb_allow_events(conn, XCB_ALLOW_REPLAY_POINTER, e->time);
            return;
        }
        uint32_t stack_mode = XCB_STACK_MODE_ABOVE;
        xcb_configure_window(conn, c->frame, XCB_CONFIG_WINDOW_STACK_MODE, &stack_mode);
        window_set_focus(conn, screen, c);
        /* отдаём замороженный грэбом клик самому приложению */
        xcb_allow_events(conn, XCB_ALLOW_REPLAY_POINTER, e->time);
        return;
    }

    /* клик по декорации (titlebar/рамка захвата ресайза) */
    uint32_t stack_mode = XCB_STACK_MODE_ABOVE;
    xcb_configure_window(conn, c->frame, XCB_CONFIG_WINDOW_STACK_MODE, &stack_mode);
    window_set_focus(conn, screen, c);

    uint16_t tb = g_config.titlebar_height;
    if (e->event_y < tb) {
        xcb_rectangle_t rc, rm, rn;
        window_drag_button_rects(c->width, &rc, &rm, &rn);

        if (in_rect(&rc, e->event_x, e->event_y)) {
            window_close(conn, c);
            return;
        }
        if (in_rect(&rm, e->event_x, e->event_y)) {
            window_toggle_maximize(conn, screen, c);
            return;
        }
        if (in_rect(&rn, e->event_x, e->event_y)) {
            window_toggle_minimize(conn, screen, c);
            return;
        }
    }

    if (c->maximized || c->minimized || c->fullscreen || c->snapped) return; /* не двигаем/не ресайзим */

    /* detect_resize_edges() смотрит только на x для LEFT/RIGHT, не зная,
       что клик пришёлся в titlebar — раньше клик у бокового края
       titlebar (в пределах RESIZE_MARGIN от края, но не по кнопке)
       ошибочно запускал горизонтальный DRAG_RESIZE вместо перетаскивания
       окна. Titlebar (кроме кнопок, уже обработанных выше) — всегда move;
       боковые/нижняя зоны ресайза действуют только в клиентской области. */
    int edges;
    int on_side = e->event_x < 0 || e->event_x >= c->width;
    if (e->event_y < tb && !on_side) {
        edges = EDGE_NONE;
    } else {
        edges = detect_resize_edges(c, e->event_x, e->event_y);
        if (edges == EDGE_NONE) return; /* клик в клиентской области вне зон захвата */
    }

    xcb_grab_pointer_cookie_t gc = xcb_grab_pointer(
        conn, 0, screen->root,
        XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION,
        XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC,
        XCB_NONE, XCB_NONE, XCB_CURRENT_TIME);
    xcb_grab_pointer_reply_t *gr = xcb_grab_pointer_reply(conn, gc, NULL);
    if (!gr || gr->status != XCB_GRAB_STATUS_SUCCESS) {
        free(gr);
        return;
    }
    free(gr);

    g_window_drag.client = c;
    g_window_drag.moved = 0;
    g_window_drag.pointer_start_x = e->root_x;
    g_window_drag.pointer_start_y = e->root_y;
    g_window_drag.frame_start_x = c->x;
    g_window_drag.frame_start_y = c->y;
    g_window_drag.frame_start_w = c->width;
    g_window_drag.frame_start_h = c->height;

    if (edges != EDGE_NONE) {
        g_window_drag.mode = DRAG_RESIZE;
        g_window_drag.edges = edges;
    } else {
        g_window_drag.mode = DRAG_MOVE;
        g_window_drag.edges = EDGE_NONE;
    }
}

void window_motion_notify(xcb_connection_t *conn, xcb_motion_notify_event_t *e) {
    if (g_window_drag.mode == DRAG_NONE || !g_window_drag.client) return;
    client_t *c = g_window_drag.client;

    int16_t dx = (int16_t)(e->root_x - g_window_drag.pointer_start_x);
    int16_t dy = (int16_t)(e->root_y - g_window_drag.pointer_start_y);

    g_window_drag.moved = 1;
    int32_t new_x = g_window_drag.frame_start_x;
    int32_t new_y = g_window_drag.frame_start_y;
    int32_t new_w = g_window_drag.frame_start_w;
    int32_t new_h = g_window_drag.frame_start_h;

    if (g_window_drag.mode == DRAG_MOVE) {
        new_x += dx;
        new_y += dy;
    }

    if (g_window_drag.edges & EDGE_RIGHT)
        new_w = (int32_t)g_window_drag.frame_start_w + dx;
    if (g_window_drag.edges & EDGE_LEFT) {
        new_w = (int32_t)g_window_drag.frame_start_w - dx;
        new_x = (int32_t)g_window_drag.frame_start_x + dx;
    }
    if (g_window_drag.edges & EDGE_BOTTOM)
        new_h = (int32_t)g_window_drag.frame_start_h + dy;

    if (g_window_drag.mode == DRAG_RESIZE && new_w < c->min_width) {
        if (g_window_drag.edges & EDGE_LEFT)
            new_x = (int32_t)g_window_drag.frame_start_x + g_window_drag.frame_start_w - c->min_width;
        new_w = c->min_width;
    }
    if (g_window_drag.mode == DRAG_RESIZE && new_h < c->min_height)
        new_h = c->min_height;

    /* WM_NORMAL_HINTS PMaxSize (window_hints.c): некоторые приложения
       (калькуляторы, диалоги, ...) объявляют жёсткий верхний предел
       размера - раньше это никак не проверялось, и такое окно можно было
       растянуть мышью сколько угодно, хотя само приложение всё равно не
       перерисовалось бы за пределами заявленного максимума. */
    if (g_window_drag.mode == DRAG_RESIZE && c->max_width && new_w > c->max_width) {
        if (g_window_drag.edges & EDGE_LEFT)
            new_x = (int32_t)g_window_drag.frame_start_x + g_window_drag.frame_start_w - c->max_width;
        new_w = c->max_width;
    }
    if (g_window_drag.mode == DRAG_RESIZE && c->max_height && new_h > c->max_height)
        new_h = c->max_height;

    g_window_drag.outline_x = (int16_t)new_x;
    g_window_drag.outline_y = (int16_t)new_y;
    g_window_drag.outline_w = (uint16_t)new_w;
    g_window_drag.outline_h = (uint16_t)new_h;

    outline_show(conn, e->root, (int16_t)new_x, (int16_t)new_y,
        (uint16_t)(new_w + 2 * FRAME_BORDER),
        (uint16_t)(new_h + g_config.titlebar_height + 2 * FRAME_BORDER));
}

void window_button_release(xcb_connection_t *conn, xcb_screen_t *screen, xcb_button_release_event_t *e) {
    if (g_window_drag.mode == DRAG_NONE) return;

    /* конечная позиция берётся из самого события отпускания */
    if (g_window_drag.moved) {
        xcb_motion_notify_event_t last = {0};
        last.root   = e->root;
        last.root_x = e->root_x;
        last.root_y = e->root_y;
        window_motion_notify(conn, &last);
    }

    client_t *c = g_window_drag.client;

    xcb_ungrab_pointer(conn, XCB_CURRENT_TIME);

    g_window_drag.mode = DRAG_NONE;
    g_window_drag.client = NULL;
    g_window_drag.edges = EDGE_NONE;

    /* при resize ширина titlebar изменилась — перерисовываем декорацию
       с актуальным размером и положением кнопок */
    outline_hide(conn);
    if (!c) return;

    /* пока тянули, окно могли развернуть, прикрепить или свернуть хоткеем */
    if (g_window_drag.moved && !c->maximized && !c->fullscreen &&
        !c->snapped && !c->minimized) {
        c->normal = (xcb_rectangle_t){ g_window_drag.outline_x, g_window_drag.outline_y,
                                       g_window_drag.outline_w, g_window_drag.outline_h };
        window_relayout(conn, screen, c);
        return;
    }

    if (!c->fullscreen && !c->snapped) window_draw_decoration(conn, screen, c);
}
