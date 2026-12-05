#include "custom_fronts_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../tools/draw_tools.h"
#include "frontable_menu.h"
#include <pebble.h>

static FrontableMenu* menu = NULL;

static void select(MenuLayer* menu_layer, MenuIndex* cell_index, void* context) {
    frontable_menu_select(menu, cell_index);
}

static void draw_cell(FrontableMenu* menu, GContext* ctx, const Layer* cell_layer, bool selected, Frontable f, Group g) {
    if (f == FRONTABLE_INVALID) {
        return;
    }

    GColor frontable_color = frontable_get_color(cache_get_frontables(), f);
    GColor bg_color = selected ? frontable_color : settings_get()->background_color;

    GRect layer_bounds = layer_get_bounds(cell_layer);
    GRect padded_bounds = grect_inset(layer_bounds, GEdgeInsets1(PLURBLE_TEXT_PADDING));

    draw_frontable_text_full(
        f,
        padded_bounds,
        false,
        fonts_get_system_font(PLURBLE_FONT_KEY_MAIN),
        fonts_get_system_font(PLURBLE_FONT_KEY_SUBTITLE),
        gcolor_legible_over(bg_color),
        PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft),
        ctx
    );

    if (settings_get()->member_color_tag) {
        draw_menu_color_tag(frontable_color, layer_bounds, ctx);
    }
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

    frontable_menu_window_push(menu, false, false);
}

void custom_fronts_menu_deinit() {
    if (menu != NULL) {
        frontable_menu_destroy(menu);
        menu = NULL;
    }
}
