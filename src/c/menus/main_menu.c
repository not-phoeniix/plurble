#include "main_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../messaging/messaging.h"
#include "../prefs.h"
#include "../tools/draw_tools.h"
#include "../tools/tick_manager.h"
#include "current_fronters_menu.h"
#include "custom_fronts_menu.h"
#include "members_menu.h"
#include "settings_menu.h"

// menu stuff
static Window* window = NULL;
static Layer* main_layer = NULL;
static bool members_loaded = false;
static bool custom_fronts_loaded = false;
static bool current_fronters_loaded = false;
static char status_text[64] = "Plurble";

// fetch stuff
static bool fetching = false;
static char refetch_item_str[64] = "Re-fetch data";
static AppTimer* fetch_timeout_timer = NULL;

typedef struct {
    const char* label;
    void (*on_selected)();
} DropdownItem;

// dropdown stuff
static Layer* dropdown_layer = NULL;
static bool dropdown_open = false;
static uint16_t dropdown_selected_index = 0;
static DropdownItem dropdown_items[8];
static uint16_t dropdown_item_count = 0;
static GPoint dropdown_anim_origin_closed = GPointZero;
static GPoint dropdown_anim_origin_open = {0, PLURBLE_MAIN_MENU_DROPDOWN_HEIGHT / 2};

static void create_and_schedule_dropdown_anim(bool open) {
    PropertyAnimation* pa_dropdown = property_animation_create_bounds_origin(
        main_layer, &dropdown_anim_origin_closed, &dropdown_anim_origin_open
    );
    Animation* dropdown_anim = property_animation_get_animation(pa_dropdown);

    animation_set_duration(dropdown_anim, PLURBLE_MAIN_MENU_DROPDOWN_ANIM_DURATION_MS);
    animation_set_reverse(dropdown_anim, !open);

    animation_schedule(dropdown_anim);
}

static void update_and_mark_layers_dirty() {
    if (dropdown_open) {
        strncpy(
            status_text,
            dropdown_items[dropdown_selected_index].label,
            sizeof(status_text)
        );
    } else {
        if (fetching) {
            strncpy(status_text, "Loading...", sizeof(status_text));
        } else {
            strncpy(status_text, "Plurble", sizeof(status_text));
        }
    }

    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }
    if (dropdown_open && dropdown_layer != NULL) {
        layer_mark_dirty(dropdown_layer);
    }
}

#pragma region // fetch stuff

static void reset_fetch_name_callback(void* data) {
    strncpy(refetch_item_str, "Re-fetch data", sizeof(refetch_item_str));
    fetching = false;
    update_and_mark_layers_dirty();
}

static void fetch_timeout_name_callback(void* data) {
    strncpy(refetch_item_str, "Fetch timed out :(", sizeof(refetch_item_str));
    update_and_mark_layers_dirty();
    fetch_timeout_timer = NULL;

    app_timer_register(4000, reset_fetch_name_callback, NULL);
}

static void refetch_data() {
    if (!fetching) {
        fetching = true;
        messaging_fetch_data();
        strncpy(refetch_item_str, "Fetching...", sizeof(refetch_item_str));
        fetch_timeout_timer = app_timer_register(10000, fetch_timeout_name_callback, NULL);
    }
}

void main_menu_confirm_frontable_fetch() {
    if (fetch_timeout_timer != NULL) {
        app_timer_cancel(fetch_timeout_timer);
        fetch_timeout_timer = NULL;
    }

    strncpy(refetch_item_str, "Fetched :D", sizeof(refetch_item_str));
    app_timer_register(2000, reset_fetch_name_callback, NULL);
}

#pragma endregion

static void open_dropdown(bool animate) {
    if (animate) {
        create_and_schedule_dropdown_anim(true);
    } else {
        GRect bounds = layer_get_bounds(main_layer);
        bounds.origin = dropdown_anim_origin_open;
        layer_set_bounds(main_layer, bounds);
        layer_mark_dirty(main_layer);
    }
    dropdown_open = true;
    dropdown_selected_index = 0;

    update_and_mark_layers_dirty();
}

static void close_dropdown(bool animate) {
    if (animate) {
        create_and_schedule_dropdown_anim(false);
    } else {
        GRect bounds = layer_get_bounds(main_layer);
        bounds.origin = dropdown_anim_origin_closed;
        layer_set_bounds(main_layer, bounds);
        layer_mark_dirty(main_layer);
    }
    dropdown_open = false;

    update_and_mark_layers_dirty();
}

static void exit_app() {
    window_stack_pop(false);
}

static void dropdown_items_init() {
    dropdown_items[dropdown_item_count++] = (DropdownItem) {
        .label = "Settings",
        .on_selected = settings_menu_push,
    };

    dropdown_items[dropdown_item_count++] = (DropdownItem) {
        .label = refetch_item_str,
        .on_selected = refetch_data,
    };

    dropdown_items[dropdown_item_count++] = (DropdownItem) {
        .label = "Exit app",
        .on_selected = exit_app,
    };
}

static void dropdown_items_deinit() {
    dropdown_item_count = 0;
}

static void up_click_handler(ClickRecognizerRef recognizer, void* context) {
    if (!dropdown_open) {
        open_dropdown(true);
    } else {
        if (dropdown_selected_index == 0) {
            dropdown_selected_index = dropdown_item_count - 1;
        } else {
            dropdown_selected_index--;
        }

        update_and_mark_layers_dirty();
    }
}

static void down_click_handler(ClickRecognizerRef recognizer, void* context) {
    if (!dropdown_open) {
        if (current_fronters_loaded) {
            current_fronters_menu_push(false);
        }
    } else {
        if (dropdown_selected_index == dropdown_item_count - 1) {
            dropdown_selected_index = 0;
        } else {
            dropdown_selected_index++;
        }

        update_and_mark_layers_dirty();
    }
}

static void center_click_handler(ClickRecognizerRef recognizer, void* context) {
    if (!dropdown_open) {
        if (members_loaded) {
            members_menu_push();
        } else if (custom_fronts_loaded) {
            custom_fronts_menu_push();
        }
    } else {
        dropdown_items[dropdown_selected_index].on_selected();
        close_dropdown(false);
    }
}

static void back_click_handler(ClickRecognizerRef recognizer, void* context) {
    if (!dropdown_open) {
        window_stack_pop(true);
    } else {
        close_dropdown(true);
    }
}

static void click_config_provider(Window* window) {
    window_single_click_subscribe(BUTTON_ID_DOWN, down_click_handler);
    window_single_click_subscribe(BUTTON_ID_SELECT, center_click_handler);
    window_single_click_subscribe(BUTTON_ID_UP, up_click_handler);
    window_single_click_subscribe(BUTTON_ID_BACK, back_click_handler);
}

static void main_layer_update_proc(Layer* layer, GContext* ctx) {
    GRect bounds = layer_get_bounds(layer);
    GRect padded_bounds = grect_inset(bounds, GEdgeInsets1(PLURBLE_TEXT_PADDING));

    Frontable first_f = cache_get_first_fronter();
    GColor bg_color = settings_get()->accent_color;
    if (first_f != FRONTABLE_INVALID) {
        bg_color = frontable_get_color(cache_get_frontables(), first_f);
    }
    GColor fg_color = gcolor_legible_over(bg_color);

    // fill background w accent color
    graphics_context_set_fill_color(ctx, bg_color);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);

    bool show_pfp = settings_get()->show_pfp &&
                    cache_get_current_fronters_list()->count > 0;
    bool big_mode = show_pfp && cache_get_current_fronters_list()->count == 1;

#ifdef PBL_ROUND
    show_pfp &= big_mode;

    int16_t middle_line = padded_bounds.origin.y + (padded_bounds.size.h / 2);
    if (big_mode) {
        middle_line += FRONTABLE_PFP_SIZE * 2 / 3;
    }
#else
    int16_t middle_line;
    if (big_mode) {
        middle_line = padded_bounds.origin.y + (padded_bounds.size.h * 4 / 5);
    } else {
        middle_line = padded_bounds.origin.y + (padded_bounds.size.h / 3) - PLURBLE_TEXT_PADDING;
    }
#endif

    // pfp bitmap drawing !!!
    if (show_pfp) {
        uint16_t scale = 1 + PBL_IF_ROUND_ELSE(0, big_mode);

        GPoint origin = GPoint(
            padded_bounds.origin.x + padded_bounds.size.w - (FRONTABLE_PFP_SIZE * scale),
            middle_line - (FRONTABLE_PFP_SIZE * scale / 2)
        );
        if (big_mode) {
            origin = padded_bounds.origin;
#ifdef PLURBLE_LARGE_SCREEN
            origin.y += STATUS_BAR_LAYER_HEIGHT;
#endif

#ifdef PBL_ROUND
            origin.y = padded_bounds.origin.y + (padded_bounds.size.h / 2) - (FRONTABLE_PFP_SIZE * scale);
            origin.x = padded_bounds.origin.x + (padded_bounds.size.w / 2) - (FRONTABLE_PFP_SIZE * scale / 2);
#endif
        }

        draw_image_scaled(
            cache_get_pfp_indices(),
            cache_get_pfp_palette(),
            FRONTABLE_PFP_SIZE,
            FRONTABLE_PFP_SIZE,
            origin,
            scale,
            main_layer,
            ctx
        );
    }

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
    GTextAlignment text_alignment = PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft);
    int16_t big_text_block_height = 100;
    GRect first_frontable_text_bounds = {
        {
            padded_bounds.origin.x,
            middle_line - (big_text_block_height / 2),
        },
        {
            padded_bounds.size.w - ((FRONTABLE_PFP_SIZE + PLURBLE_TEXT_SEPARATION_HORIZ) * show_pfp * !big_mode),
            big_text_block_height,
        }
    };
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
    if (!dropdown_open) {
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
}

static void dropdown_layer_update_proc(Layer* layer, GContext* ctx) {
    GColor bg_color = settings_get()->background_color;
    GColor fg_color = gcolor_legible_over(bg_color);

    GRect bounds = layer_get_bounds(layer);
    graphics_context_set_fill_color(ctx, bg_color);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);

    int16_t total_items_width = (PLURBLE_MAIN_MENU_DROPDOWN_ICON_WIDTH * dropdown_item_count) +
                                (PLURBLE_MAIN_MENU_DROPDOWN_ICON_SEPARATION * (dropdown_item_count - 1));
    int16_t start_x = (bounds.origin.x + (bounds.size.w / 2)) -
                      (total_items_width / 2);
    int16_t y = (bounds.origin.y + (bounds.size.h / 2)) -
                (PLURBLE_MAIN_MENU_DROPDOWN_ICON_WIDTH / 2) +
                PLURBLE_MAIN_MENU_DROPDOWN_ICON_OFFSET;

    graphics_context_set_stroke_width(ctx, 2);
    graphics_context_set_stroke_color(ctx, fg_color);
    graphics_context_set_fill_color(ctx, fg_color);

    for (uint16_t i = 0; i < dropdown_item_count; i++) {
        int16_t x = start_x + ((PLURBLE_MAIN_MENU_DROPDOWN_ICON_WIDTH + PLURBLE_MAIN_MENU_DROPDOWN_ICON_SEPARATION) * i);
        GRect item_bounds = {
            .origin = {x, y},
            .size = {
                PLURBLE_MAIN_MENU_DROPDOWN_ICON_WIDTH,
                PLURBLE_MAIN_MENU_DROPDOWN_ICON_WIDTH,
            }
        };

        GPoint tl = item_bounds.origin;
        GPoint tr = item_bounds.origin;
        tr.x += item_bounds.size.w;
        GPoint bl = item_bounds.origin;
        bl.y += item_bounds.size.h;
        GPoint br = bl;
        br.x += item_bounds.size.w;

        graphics_draw_line(ctx, tl, tr);
        graphics_draw_line(ctx, tr, br);
        graphics_draw_line(ctx, br, bl);
        graphics_draw_line(ctx, bl, tl);

        if (i == dropdown_selected_index) {
            graphics_fill_rect(ctx, item_bounds, 0, GCornerNone);
        }
    }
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
    GRect root_bounds = layer_get_bounds(root_layer);

    GRect dropdown_bounds = root_bounds;
    dropdown_bounds.size.h = PLURBLE_MAIN_MENU_DROPDOWN_HEIGHT;
    dropdown_layer = layer_create(dropdown_bounds);
    layer_set_update_proc(dropdown_layer, dropdown_layer_update_proc);
    layer_add_child(root_layer, dropdown_layer);

    main_layer = layer_create(root_bounds);
    layer_set_update_proc(main_layer, main_layer_update_proc);
    layer_add_child(root_layer, main_layer);

    if (settings_get()->show_time_fronting) {
        tick_manager_register_callback(tick_handler);
    }

    update_colors(settings_get()->background_color, settings_get()->accent_color);
}

static void window_unload() {
    layer_destroy(dropdown_layer);
    dropdown_layer = NULL;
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
        dropdown_items_init();
    }

    window_stack_push(window, true);
}

void main_menu_deinit() {
    if (window != NULL) {
        window_destroy(window);
        window = NULL;
        dropdown_items_deinit();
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
