#include "current_fronters_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../prefs.h"
#include "../tools/draw_tools.h"
#include "../tools/tick_manager.h"
#include "frontable_menu.h"
#include <pebble.h>

static FrontableMenu* menu = NULL;
static TextLayer* text_layer = NULL;
static bool empty = false;

static void draw_row(
    FrontableMenu* menu,
    GContext* ctx,
    const Layer* cell_layer,
    bool selected,
    Frontable f,
    Group g
) {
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
        settings_get()->show_time_fronting,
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

static void menu_select(MenuLayer* menu_layer, MenuIndex* cell_index, void* context) {
    frontable_menu_select(menu, cell_index);
}

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
    if (menu != NULL) {
        Window* window = frontable_menu_get_window(menu);
        Layer* root = window_get_root_layer(window);
        layer_mark_dirty(root);
    }
}

static void window_load(Window* window) {
    Layer* root_layer = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(root_layer);
    GRect text_bounds = {
        .origin = (GPoint) {.x = 0, .y = 0},
        .size = {
            .w = 130,
            .h = 80
        }
    };

    grect_align(&text_bounds, &bounds, GAlignCenter, false);

    text_layer = text_layer_create(text_bounds);
    text_layer_set_font(text_layer, fonts_get_system_font(PLURBLE_FONT_KEY_MAIN));
    text_layer_set_text(text_layer, "No one is currently fronting...");
    text_layer_set_background_color(text_layer, settings_get()->background_color);
    text_layer_set_text_color(text_layer, gcolor_legible_over(settings_get()->background_color));
    text_layer_set_text_alignment(text_layer, GTextAlignmentCenter);

    if (cache_get_current_fronters_list()->count == 0) {
        layer_add_child(root_layer, text_layer_get_layer(text_layer));
        empty = true;
    } else {
        empty = false;
    }

    if (settings_get()->show_time_fronting) {
        tick_manager_register_callback(tick_handler);
    }
}

static void window_unload(Window* window) {
    text_layer_destroy(text_layer);
    text_layer = NULL;
}

static void update_colors(GColor bg, GColor accent) {
    if (menu != NULL) {
        frontable_menu_set_group_color(menu, bg);
        frontable_menu_update_colors(menu, bg);
        frontable_menu_clamp_selected_index(menu);
    }

    if (text_layer != NULL) {
        text_layer_set_background_color(text_layer, bg);
        text_layer_set_text_color(text_layer, gcolor_legible_over(bg));
    }
}

void current_fronters_menu_push(bool animated) {
    if (menu == NULL) {
        MemberMenuCallbacks callbacks = {
            .draw_row = draw_row,
            .select = menu_select,
            .window_load = window_load,
            .window_unload = window_unload
        };

        FrontableMenuGroupData group_data = {
            .g = GROUP_INVALID,
            .name = "Fronters",
            .color = settings_get()->background_color,
            .frontables = cache_get_current_fronters_list(),
        };

        menu = frontable_menu_create(callbacks, group_data);
        settings_register_update_color_callback(update_colors);
    }

    current_fronters_menu_update_is_empty();
    frontable_menu_window_push(menu, false, animated);
}

void current_fronters_menu_deinit() {
    if (menu != NULL) {
        frontable_menu_destroy(menu);
        menu = NULL;
    }
}

void current_fronters_menu_update_is_empty() {
    // don't update anything if text layer doesn't exist lol
    if (text_layer == NULL) {
        return;
    }

    bool current_is_empty = cache_get_first_fronter() == FRONTABLE_INVALID;

    // don't update any states if the empty flag is
    //   already the same as the desired state
    if (empty == current_is_empty) {
        return;
    }

    // get layer pointers
    Window* window = frontable_menu_get_window(menu);
    Layer* root_layer = window_get_root_layer(window);
    Layer* layer = text_layer_get_layer(text_layer);

    // always remove parent so duplicates do not occur, then
    //   if set to show then re-add layer as child of root
    if (current_is_empty) {
        layer_add_child(root_layer, layer);
    } else {
        layer_remove_from_parent(layer);
    }

    // mark to redraw every update, update boolean flag
    empty = current_is_empty;
    layer_mark_dirty(root_layer);
}
