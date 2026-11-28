#include "custom_fronts_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "frontable_menu.h"
#include <pebble.h>

static FrontableMenu* menu = NULL;

static void select(MenuLayer* menu_layer, MenuIndex* cell_index, void* context) {
    frontable_menu_select(menu, cell_index);
}

static void draw_cell(FrontableMenu* menu, GContext* ctx, const Layer* cell_layer, Frontable selected_f, Group selected_g) {
    if (selected_f == FRONTABLE_INVALID) {
        return;
    }

    const FrontableSystem* fs = cache_get_frontables();
    bool compact = settings_get()->compact_member_list;

    char* label = NULL;
    if (!compact && settings_get()->custom_front_text[0] != '\0') {
        label = settings_get()->custom_front_text;
    }

    frontable_menu_draw_cell_custom(
        menu,
        ctx,
        cell_layer,
        frontable_get_name(fs, selected_f),
        label,
        NULL,
        frontable_get_color(fs, selected_f)
    );
}

static void update_colors(GColor bg, GColor accent) {
    if (menu != NULL) {
        frontable_menu_set_group_color(menu, bg);
        frontable_menu_update_colors(menu, bg);
    }
}

void custom_fronts_menu_push() {
    if (menu == NULL) {
        MemberMenuCallbacks callbacks = {
            .draw_row = draw_cell,
            .select = select,
            .window_load = NULL,
            .window_unload = NULL
        };

        FrontableMenuGroupData group_data = {
            .g = GROUP_INVALID,
            .name = "Custom Fronts",
            .color = settings_get()->background_color,
            .frontables = cache_get_custom_fronts_list()
        };

        menu = frontable_menu_create(callbacks, group_data);
        settings_register_update_color_callback(update_colors);
    }

    frontable_menu_window_push(menu, false, true);
}

void custom_fronts_menu_deinit() {
    if (menu != NULL) {
        frontable_menu_destroy(menu);
        menu = NULL;
    }
}
