#include "current_fronters_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../prefs.h"
#include "frontable_menu.h"

static FrontableMenu* menu = NULL;
static TextLayer* text_layer = NULL;
static bool empty = false;

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
    if (menu != NULL) {
        Window* window = frontable_menu_get_window(menu);
        Layer* root = window_get_root_layer(window);
        layer_mark_dirty(root);
    }
}

static void draw_row(
    FrontableMenu* menu,
    GContext* ctx,
    const Layer* cell_layer,
    Frontable selected_f,
    Group selected_g
) {
    if (selected_f == FRONTABLE_INVALID) {
        return;
    }

    const FrontableSystem* fs = cache_get_frontables();
    uint32_t time_started_fronting = fs->f_time_started_fronting[selected_f];
    bool compact = settings_get()->compact_member_list;
    bool show_time = settings_get()->show_time_fronting;

    time_t time_now = 0;
    time_ms(&time_now, NULL);

    // HH:MM:SS
    char time_fronting_str[16] = {'\0'};
    uint32_t diff = time_now - time_started_fronting;
    uint32_t hours = diff / 60 / 60;
    uint32_t minutes = (diff - (hours * 60 * 60)) / 60;
    uint32_t seconds = (diff - (minutes * 60) - (hours * 60 * 60));
    snprintf(
        time_fronting_str,
        sizeof(time_fronting_str),
        "%lu:%02lu:%02lu",
        hours,
        minutes,
        seconds
    );

    const char* bl_text = NULL;
    if (frontable_get_is_custom(fs, selected_f)) {
        if (settings_get()->custom_front_text[0] != '\0') {
            bl_text = settings_get()->custom_front_text;
        }
    } else if (settings_get()->show_pronouns) {
        bl_text = frontable_get_pronouns(fs, selected_f);
    }

    // placeholder "..." for when time hasn't loaded yet
    if (time_started_fronting == 0) {
        strncpy(time_fronting_str, "...", sizeof(time_fronting_str));
    }

    frontable_menu_draw_cell_custom(
        menu,
        ctx,
        cell_layer,
        frontable_get_name(fs, selected_f),
        !compact ? bl_text : NULL,
        (!compact && show_time) ? time_fronting_str : NULL,
        frontable_get_color(fs, selected_f)
    );
}

static void menu_select(MenuLayer* menu_layer, MenuIndex* cell_index, void* context) {
    frontable_menu_select(menu, cell_index);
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
        tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
    }
}

static void window_unload(Window* window) {
    text_layer_destroy(text_layer);
    text_layer = NULL;

    tick_timer_service_unsubscribe();
}

void current_fronters_menu_push() {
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
    }

    current_fronters_menu_update_is_empty();
    frontable_menu_window_push(menu, false, true);
}

void current_fronters_menu_deinit() {
    if (menu != NULL) {
        frontable_menu_destroy(menu);
        menu = NULL;
    }
}

void current_fronters_menu_update_colors() {
    if (menu != NULL) {
        frontable_menu_set_group_color(menu, settings_get()->background_color);
        frontable_menu_update_colors(menu);
        frontable_menu_clamp_selected_index(menu);
    }

    if (text_layer != NULL) {
        text_layer_set_background_color(text_layer, settings_get()->background_color);
        text_layer_set_text_color(text_layer, gcolor_legible_over(settings_get()->background_color));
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
