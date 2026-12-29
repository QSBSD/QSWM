#ifndef MYWM_CONFIG_H
#define MYWM_CONFIG_H

#include <xcb/xcb.h>
#include <xcb/render.h>

#define CONFIG_MAX_BINDINGS 128
#define CONFIG_CMD_MAX      256

/* модификаторы, значимые для биндингов: Lock, NumLock и кнопки мыши отсекаются */
#define CONFIG_MODS (XCB_MOD_MASK_SHIFT | XCB_MOD_MASK_CONTROL | \
                     XCB_MOD_MASK_1 | XCB_MOD_MASK_4)

typedef enum {
    ACTION_NONE = 0,
    ACTION_CLOSE,
    ACTION_MAXIMIZE,
    ACTION_MINIMIZE,
    ACTION_LAUNCHER,
    ACTION_FULLSCREEN,
    ACTION_EXEC      /* произвольная shell-команда, [exec] в config.conf */
} wm_action_t;

typedef struct {
    uint16_t      modifiers; /* маска XCB_MOD_MASK_* без учёта Lock/Mod2 */
    xcb_keysym_t  keysym;
    xcb_keycode_t keycode;   /* заполняется в config_grab_keys() */
    wm_action_t   action;
    char          command[CONFIG_CMD_MAX]; /* для ACTION_EXEC */
} keybinding_t;

typedef enum { ALTTAB_POS_CENTER = 0, ALTTAB_POS_TOP, ALTTAB_POS_BOTTOM } alttab_pos_t;

typedef struct {
    keybinding_t bindings[CONFIG_MAX_BINDINGS];
    int          binding_count;

    /* [appearance] */
    uint16_t     titlebar_height;
    uint16_t     button_size;
    int          icon_left;
    alttab_pos_t alttab_position;
    uint16_t     alttab_icon_size; /* размер ячейки Alt+Tab, px */
    xcb_render_color_t titlebar_color;
    xcb_render_color_t alttab_bg_color;

    /* команда, которую запускает биндинг launcher */
    char launcher_cmd[CONFIG_CMD_MAX];

    /* [icons].dir: каталог с "{app_class}.svg", приоритетнее системных тем */
    char icon_dir[256];
    int           fullscreen_to_icon; /* [general]: окна с иконкой из [icons].dir - на весь экран */
} wm_config_t;

/* Заполняется config_load() в wm_init(), дальше читается напрямую. */
extern wm_config_t g_config;

/* Функции конфигурации разнесены по модулям:
   - config_defaults.h — config_defaults()
   - config_load.h     — config_load()
   - config_keys.h      — config_grab_keys(), config_find_binding()
   - config_exec.h      — config_spawn_launcher(), config_run_autostart()
   - config_numlock.h   — config_detect_numlock(), config_numlock_mask()
   Этот заголовок содержит только общие типы, чтобы каждый модуль мог
   подключать его без циклических зависимостей. */

#endif
