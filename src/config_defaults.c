#include <string.h>
#include <xcb/xcb.h>
#include "keysyms_min.h"
#include "config_defaults.h"

wm_config_t g_config;

void config_defaults(wm_config_t *cfg) {
    memset(cfg, 0, sizeof(*cfg));

    cfg->titlebar_height   = 24;
    cfg->button_size       = 16;
    cfg->alttab_icon_size  = 64;
    cfg->icon_left         = 1;
    cfg->alttab_position   = ALTTAB_POS_CENTER;
    /* чёрный (RGB уже обнулён memset) */
    cfg->titlebar_color.alpha  = 0xffff;
    cfg->alttab_bg_color.alpha = 0xffff;
    strncpy(cfg->launcher_cmd, "dmenu_run", sizeof(cfg->launcher_cmd) - 1);

    /* биндинги по умолчанию соответствуют примеру из config.conf */
    cfg->binding_count = 0;
    keybinding_t defs[] = {
        { XCB_MOD_MASK_1, XK_q,     0, ACTION_CLOSE    },
        { XCB_MOD_MASK_1, XK_f,     0, ACTION_MAXIMIZE },
        { XCB_MOD_MASK_1, XK_d,     0, ACTION_MINIMIZE },
        { XCB_MOD_MASK_1, XK_space, 0, ACTION_LAUNCHER },
        { 0,              XK_F11,   0, ACTION_FULLSCREEN },
    };
    for (size_t i = 0; i < sizeof(defs) / sizeof(defs[0]); i++)
        cfg->bindings[cfg->binding_count++] = defs[i];
}
