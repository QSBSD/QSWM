#ifndef MYWM_SNAP_H
#define MYWM_SNAP_H

#include <xcb/xcb.h>
#include "window.h"

/* Снэппинг окон по Meta+стрелки (левая/правая половина экрана, при
   зажатии второй стрелки — уточнение до четверти), Meta+Tab (свернуть
   все окна) и Ctrl+Tab (открепить текущее окно от снэппинга). Грабит
   свои комбинации клавиш напрямую на root, как altTab.c грабит Alt+Tab —
   в обход статической таблицы биндингов config.c, потому что четверть
   экрана определяется по двум одновременно зажатым стрелкам, а не по
   одному статичному сочетанию клавиш. */

void snap_init(xcb_connection_t *conn, xcb_screen_t *screen);

/* Обрабатывает KeyPress. Возвращает 1, если событие относилось к одной
   из наших комбинаций (и, значит, дальше его обрабатывать не нужно —
   в частности, не передавать в alttab_handle_key_press), иначе 0. */
int snap_handle_key_press(xcb_connection_t *conn, xcb_screen_t *screen,
                           xcb_key_press_event_t *e);

#endif
