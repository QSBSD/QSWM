#ifndef MYWM_ICONS_H
#define MYWM_ICONS_H

#include <xcb/xcb.h>
#include <xcb/render.h>

/* Инициализация кэша иконок и поиска ARGB32 PICTFORMAT (см.
   xrender_util.c). Вызывается один раз при старте WM, до первого
   window_manage()/alttab_draw(). */
void icons_init(xcb_connection_t *conn, xcb_screen_t *screen);

#define ICON_PATH_MAX 512

typedef enum { ICON_NONE, ICON_SYSTEM, ICON_CUSTOM } icon_source_t;

/* Поиск SVG на диске: {dir}/{app_class}.svg, затем {dir}/NAME.svg по слову
   NAME в заголовке, затем системные темы по app_class. path пуст при
   ICON_NONE. Результат хранит вызывающий код. */
icon_source_t icons_resolve(const char *app_class, const char *title,
                             char *path, size_t pathsz);

/* Рисует уже найденный SVG в квадрате [x, y, size, size]. Растр кэшируется по
   паре (путь, размер). Возвращает 0, если path пуст или файл не отрисовался. */
int icons_draw(xcb_render_picture_t dst, const char *path,
               int16_t x, int16_t y, uint16_t size);

/* Глифы кнопок декорации ("− □ ×"). Это простая геометрия (линия,
   прямоугольник, две диагонали), поэтому рисуются напрямую примитивами
   XCB core rendering (xcb_poly_line/xcb_poly_rectangle) в drawable —
   без XRender и без текста/шрифтов, в отличие от icons_draw() выше,
   который рендерит SVG-иконки приложений через nanosvg в offscreen
   pixmap и компонует их через RENDER. */
typedef enum {
    ICON_BTN_MINIMIZE,
    ICON_BTN_MAXIMIZE,
    ICON_BTN_CLOSE
} icon_button_t;

/* Рисует глиф кнопки which поверх drawable (окно или pixmap), центрируя
   его в квадрате [x, y, size, size]. conn/drawable — то, во что рисуем;
   функция сама создаёт и уничтожает временный GC цвета #d9d9e0.
   Возвращает 1 при успехе, 0 при недопустимом which или size. */
int icons_draw_button(xcb_connection_t *conn, xcb_drawable_t drawable,
                       icon_button_t which, int16_t x, int16_t y, uint16_t size);

/* Освобождает кэш иконок (все Picture и pixmap XRender). Вызывается при
   завершении работы WM. */
void icons_cleanup(void);

#endif
