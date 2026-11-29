#include "main_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../prefs.h"
#include "../tools/draw_tools.h"
#include "../tools/tick_manager.h"
#include "current_fronters_menu.h"
#include "custom_fronts_menu.h"
#include "members_menu.h"
#include "settings_menu.h"

static Window* window = NULL;
static Layer* main_layer = NULL;
static bool members_loaded = false;
static bool custom_fronts_loaded = false;
static bool current_fronters_loaded = false;
static char status_text[64] = "Plurble";

static void up_click_handler(ClickRecognizerRef recognizer, void* context) {
    settings_menu_push(false);
}

static void center_click_handler(ClickRecognizerRef recognizer, void* context) {
    if (members_loaded) {
        members_menu_push();
    } else if (custom_fronts_loaded) {
        custom_fronts_menu_push();
    }
}

static void down_click_handler(ClickRecognizerRef recognizer, void* context) {
    if (current_fronters_loaded) {
        current_fronters_menu_push(false);
    }
}

static void click_config_provider(Window* window) {
    window_single_click_subscribe(BUTTON_ID_DOWN, down_click_handler);
    window_single_click_subscribe(BUTTON_ID_SELECT, center_click_handler);
    window_single_click_subscribe(BUTTON_ID_UP, up_click_handler);
}

static void main_layer_update_proc(Layer* layer, GContext* ctx) {
    GRect bounds = layer_get_bounds(layer);
    GRect padded_bounds = grect_inset(bounds, GEdgeInsets1(PLURBLE_TEXT_PADDING));

    GColor bg_color = settings_get_global_accent();
    GColor fg_color = gcolor_legible_over(bg_color);

    // fill background w accent color
    graphics_context_set_fill_color(ctx, bg_color);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);

    // draw status bar
    GRect status_bar_bounds = bounds;
    status_bar_bounds.size.h = STATUS_BAR_LAYER_HEIGHT;
    draw_status_bar(
        status_bar_bounds,
        status_text,
        bg_color,
        fg_color,
        ctx
    );

// draw main menu big text
#ifdef PBL_ROUND
    int16_t middle_line = padded_bounds.origin.y + (padded_bounds.size.h / 2);
#else
    int16_t middle_line = padded_bounds.origin.y + (padded_bounds.size.h / 3) - PLURBLE_TEXT_PADDING;
#endif
    GTextAlignment text_alignment = PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft);
    int16_t big_text_block_height = 100;
    GRect first_frontable_text_bounds = {
        {
            padded_bounds.origin.x,
            middle_line - (big_text_block_height / 2),
        },
        {padded_bounds.size.w, big_text_block_height}
    };
    Frontable first_f = cache_get_first_fronter();
    if (first_f != FRONTABLE_INVALID) {
        draw_frontable_text_full(
            first_f,
            first_frontable_text_bounds,
            true,
            fonts_get_system_font(PLURBLE_FONT_KEY_LARGE),
            fonts_get_system_font(PLURBLE_FONT_KEY_SUBTITLE),
            fg_color,
            text_alignment,
            ctx
        );
    } else {
        draw_text_vert_centered(
            "No Current\nFronters...",
            first_frontable_text_bounds,
            fonts_get_system_font(PLURBLE_FONT_KEY_LARGE),
            fg_color,
            text_alignment,
            GTextOverflowModeWordWrap,
            ctx
        );
    }

    // ~~~ other current fronters ~~~

    GFont sub_font = fonts_get_system_font(PLURBLE_FONT_KEY_SUBTITLE);
    // GFont main_font = fonts_get_system_font(PLURBLE_FONT_KEY_MAIN);
    GFont main_font = sub_font;

    GSize tmp_text_size = graphics_text_layout_get_content_size(
        "H",
        main_font,
        padded_bounds,
        GTextOverflowModeTrailingEllipsis,
        GTextAlignmentLeft
    );

    const IndexList* current_fronters = cache_get_current_fronters_list();

    uint16_t fronter_count = current_fronters->count;
    if (fronter_count > PLURBLE_MAIN_MENU_MAX_CURRENT_FRONTERS) {
        fronter_count = PLURBLE_MAIN_MENU_MAX_CURRENT_FRONTERS;
    }

    int16_t bottom_line = padded_bounds.origin.y + padded_bounds.size.h;
    bottom_line -= PLURBLE_MAIN_MENU_ARROW_SIZE;
    bottom_line -= PLURBLE_MAIN_MENU_ARROW_OFFSET;
    bottom_line -= PLURBLE_TEXT_PADDING;
    int16_t top_line = bottom_line - (fronter_count * (tmp_text_size.h + PLURBLE_TEXT_SEPARATION_VERT));

    for (uint16_t i = 1; i < fronter_count; i++) {
        GRect compact_bounds = {
            GPoint(
                padded_bounds.origin.x,
                top_line + (i * (tmp_text_size.h + PLURBLE_TEXT_SEPARATION_VERT))
            ),
            {padded_bounds.size.w, tmp_text_size.h}
        };

        Frontable f = current_fronters->data[i];

#ifndef PBL_ROUND
        draw_frontable_text_compact(
            f,
            compact_bounds,
            settings_get()->show_secondary_time_fronting,
            main_font,
            sub_font,
            fg_color,
            ctx
        );
#else
        draw_text_vert_centered(
            frontable_get_name(cache_get_frontables(), f),
            compact_bounds,
            main_font,
            fg_color,
            GTextAlignmentCenter,
            GTextOverflowModeTrailingEllipsis, ctx
        );
#endif
    }

    // bottom arrow
    graphics_context_set_stroke_width(ctx, PLURBLE_MAIN_MENU_ARROW_WIDTH);
    graphics_context_set_stroke_color(ctx, fg_color);
    GPoint arrow_bottom = {
        padded_bounds.origin.x + (padded_bounds.size.w / 2),
        padded_bounds.origin.y + padded_bounds.size.h - PLURBLE_MAIN_MENU_ARROW_OFFSET,
    };
    graphics_draw_line(
        ctx,
        arrow_bottom,
        // left
        GPoint(
            arrow_bottom.x - PLURBLE_MAIN_MENU_ARROW_SIZE,
            arrow_bottom.y - PLURBLE_MAIN_MENU_ARROW_SIZE
        )
    );
    graphics_draw_line(
        ctx,
        arrow_bottom,
        // right
        GPoint(
            arrow_bottom.x + PLURBLE_MAIN_MENU_ARROW_SIZE,
            arrow_bottom.y - PLURBLE_MAIN_MENU_ARROW_SIZE
        )
    );

    // litle circle indicator
    graphics_context_set_fill_color(ctx, fg_color);
    graphics_fill_circle(
        ctx,
        GPoint(
            bounds.origin.x + bounds.size.w,
            bounds.origin.y + bounds.size.h / 2
        ),
        PLURBLE_MAIN_MENU_DOT_RADIUS
    );
}

static void update_colors(GColor bg, GColor accent) {
    if (window != NULL) {
        window_set_background_color(window, bg);
    }
}

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }
}

static void window_load() {
    Layer* root_layer = window_get_root_layer(window);

    GRect menu_bounds = layer_get_bounds(root_layer);

    main_layer = layer_create(menu_bounds);
    layer_set_update_proc(main_layer, main_layer_update_proc);
    layer_add_child(root_layer, main_layer);

    if (settings_get()->show_time_fronting) {
        tick_manager_register_callback(tick_handler);
    }

    update_colors(settings_get()->background_color, settings_get()->accent_color);
}

static void window_unload() {
    layer_destroy(main_layer);
    main_layer = NULL;
}

void main_menu_push() {
    if (window == NULL) {
        window = window_create();
        window_set_window_handlers(
            window,
            (WindowHandlers) {
                .load = window_load,
                .unload = window_unload
            }
        );
        window_set_click_config_provider(window, (ClickConfigProvider)click_config_provider);

        settings_register_update_color_callback(update_colors);
    }

    window_stack_push(window, true);
}

void main_menu_deinit() {
    if (window != NULL) {
        window_destroy(window);
        window = NULL;
    }
}

void main_menu_mark_fronters_loaded() {
    current_fronters_loaded = true;

    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }
}

void main_menu_mark_members_loaded() {
    members_loaded = true;

    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }
}

void main_menu_mark_custom_fronts_loaded() {
    custom_fronts_loaded = true;

    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }
}

void main_menu_update_fetch_status(bool fetching) {
    if (fetching) {
        strncpy(status_text, "Loading...", sizeof(status_text));
    } else {
        strncpy(status_text, "Plurble", sizeof(status_text));
    }

    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }
}
