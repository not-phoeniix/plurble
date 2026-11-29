#include "main_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../prefs.h"
#include "../tools/draw_tools.h"
#include "c/frontables/frontable_system.h"
#include "current_fronters_menu.h"
#include "custom_fronts_menu.h"
#include "members_menu.h"
#include "settings_menu.h"

static Window* window = NULL;
// static TextLayer* status_bar_text_layer = NULL;
// static Layer* status_bar_layer = NULL;
static Layer* main_layer = NULL;
static bool members_loaded = false;
static bool custom_fronts_loaded = false;
static bool current_fronters_loaded = false;
static bool custom_fronts_hidden = true;
static char status_text[64] = "Plurble";

static void up_click_handler(ClickRecognizerRef recognizer, void* context) {
    settings_menu_push();
}

static void center_click_handler(ClickRecognizerRef recognizer, void* context) {
    members_menu_push();
}

static void down_click_handler(ClickRecognizerRef recognizer, void* context) {
    current_fronters_menu_push();
}

static void click_config_provider(Window* window) {
    window_single_click_subscribe(BUTTON_ID_DOWN, down_click_handler);
    window_single_click_subscribe(BUTTON_ID_SELECT, center_click_handler);
    window_single_click_subscribe(BUTTON_ID_UP, up_click_handler);
}

// static void select(int index, void* context) {
//     switch (index) {
//         case 0:
//             if (current_fronters_loaded) {
//                 current_fronters_menu_push();
//             }
//             break;

//         case 1:
//             if (members_loaded) {
//                 members_menu_push();
//             }
//             break;

//         case 2:
//             // NOTE: this is somewhat hardcoded for menu order
//             //   (according to hidden status)
//             if (!custom_fronts_hidden) {
//                 if (custom_fronts_loaded) {
//                     custom_fronts_menu_push();
//                 }
//             } else {
//                 settings_menu_push();
//             }
//             break;

//         case 3:
//             if (!custom_fronts_hidden) {
//                 settings_menu_push();
//             }
//             break;
//     }
// }

// static void status_bar_update_proc(Layer* layer, GContext* ctx) {
//     graphics_context_set_fill_color(ctx, settings_get()->background_color);
//     graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
// }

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
    int16_t middle_line = padded_bounds.origin.y + (padded_bounds.size.h / PBL_IF_ROUND_ELSE(2, 3));
    GTextAlignment text_alignment = PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft);
    GRect first_frontable_text_bounds = {
        {padded_bounds.origin.x, middle_line},
        {padded_bounds.size.w, 1}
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
            "No Current Fronters",
            first_frontable_text_bounds,
            fonts_get_system_font(PLURBLE_FONT_KEY_LARGE),
            fg_color,
            text_alignment,
            ctx
        );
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
    // if (simple_menu_layer != NULL) {
    //     menu_layer_set_highlight_colors(
    //         simple_menu_layer_get_menu_layer(simple_menu_layer),
    //         settings_get_global_accent(),
    //         gcolor_legible_over(settings_get_global_accent())
    //     );
    //     menu_layer_set_normal_colors(
    //         simple_menu_layer_get_menu_layer(simple_menu_layer),
    //         bg,
    //         gcolor_legible_over(bg)
    //     );
    // }

    // if (status_bar_text_layer != NULL) {
    //     text_layer_set_background_color(status_bar_text_layer, bg);
    //     text_layer_set_text_color(status_bar_text_layer, gcolor_legible_over(bg));
    // }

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

    // ~~~ create menu items ~~~

    // uint32_t item_count = 0;

    // items[item_count++] = (SimpleMenuItem) {
    //     .title = "Fronters",
    //     .icon = NULL,
    //     .callback = select
    // };

    // items[item_count++] = (SimpleMenuItem) {
    //     .title = "Members",
    //     .subtitle = members_loaded ? NULL : "loading members...",
    //     .icon = NULL,
    //     .callback = select
    // };

    // if (!custom_fronts_hidden) {
    //     items[item_count++] = (SimpleMenuItem) {
    //         .title = "Custom Fronts",
    //         .subtitle = custom_fronts_loaded ? NULL : "loading custom fronts...",
    //         .icon = NULL,
    //         .callback = select
    //     };
    // }

    // items[item_count++] = (SimpleMenuItem) {
    //     .title = "Settings",
    //     .subtitle = NULL,
    //     .icon = NULL,
    //     .callback = select
    // };

    // sections[0] = (SimpleMenuSection) {
    //     .items = items,
    //     .num_items = item_count,
    // };

    GRect menu_bounds = layer_get_bounds(root_layer);

    // #ifndef PBL_ROUND
    //     // only offset if not round, that way round watches
    //     //   keep the highlighted option centered !
    //     menu_bounds.origin.y += STATUS_BAR_LAYER_HEIGHT;
    //     menu_bounds.size.h -= STATUS_BAR_LAYER_HEIGHT;
    // #endif

    // simple_menu_layer = simple_menu_layer_create(
    //     menu_bounds,
    //     window,
    //     sections,
    //     1,
    //     NULL
    // );

    // layer_add_child(root_layer, simple_menu_layer_get_layer(simple_menu_layer));

    main_layer = layer_create(menu_bounds);
    layer_set_update_proc(main_layer, main_layer_update_proc);
    layer_add_child(root_layer, main_layer);

    // ~~~ create status bar layers ~~~

    // GRect status_bar_bounds = layer_get_bounds(root_layer);
    // status_bar_bounds.size.h = STATUS_BAR_LAYER_HEIGHT;

    // GRect status_bar_text_bounds = status_bar_bounds;
    // status_bar_text_bounds.size.h = PLURBLE_FONT_KEY_STATUS_BAR_HEIGHT;
    // grect_align(&status_bar_text_bounds, &status_bar_bounds, GAlignCenter, false);

#ifndef PBL_ROUND
    // shift status bar text up 3 pixels for non round watches!
    // status_bar_text_bounds.origin.y -= 3;
#endif

    // status_bar_layer = layer_create(status_bar_bounds);
    // layer_set_update_proc(status_bar_layer, status_bar_update_proc);

    // status_bar_text_layer = text_layer_create(status_bar_text_bounds);
    // text_layer_set_font(status_bar_text_layer, fonts_get_system_font(PLURBLE_FONT_KEY_STATUS_BAR));
    // text_layer_set_text_alignment(status_bar_text_layer, GTextAlignmentCenter);
    // text_layer_set_text(status_bar_text_layer, status_bar_text);

    // layer_add_child(status_bar_layer, text_layer_get_layer(status_bar_text_layer));
    // layer_add_child(root_layer, status_bar_layer);

    if (settings_get()->show_time_fronting) {
        tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
    }

    update_colors(settings_get()->background_color, settings_get()->accent_color);
    main_menu_update_fronters_subtitle();
}

static void window_unload() {
    // simple_menu_layer_destroy(simple_menu_layer);
    // simple_menu_layer = NULL;
    layer_destroy(main_layer);
    main_layer = NULL;
    // text_layer_destroy(status_bar_text_layer);
    // status_bar_text_layer = NULL;
    // layer_destroy(status_bar_layer);
    // status_bar_layer = NULL;

    tick_timer_service_unsubscribe();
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
    // items[0].subtitle = NULL;
    // if (simple_menu_layer != NULL) {
    //     layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    // }
    if (main_layer != NULL) {
        layer_mark_dirty(main_layer);
    }

    current_fronters_loaded = true;

    bool cf_hidden_now = cache_get_custom_fronts_list()->count == 0;
    // rebuild main menu if custom front hidden status changes
    if (cf_hidden_now != custom_fronts_hidden) {
        custom_fronts_hidden = cf_hidden_now;

        // NOTE: this may boot people back to the main menu
        //   from other submenus after loading <//3
        window_stack_pop_all(false);
        main_menu_push();
    }
}

void main_menu_update_fronters_subtitle() {
    static char s_subtitle[64] = {'\0'};

    const FrontableSystem* fs = cache_get_frontables();
    const IndexList* current_fronters = cache_get_current_fronters_list();

    if (current_fronters->count == 0) {
        strncpy(s_subtitle, "no one is fronting", sizeof(s_subtitle));
    } else {
        strncpy(s_subtitle, "", sizeof(s_subtitle));

        int32_t remaining_length = sizeof(s_subtitle) - 1;
        for (uint16_t i = 0; i < current_fronters->count; i++) {
            // we check for 2 since the separator length is 2
            if (remaining_length <= 2) break;

            Frontable f = current_fronters->data[i];
            const char* f_name = frontable_get_name(fs, f);
            uint16_t len = strlen(f_name);

            // add comma separator for iterations past the first one
            if (i != 0) {
                strcat(s_subtitle, ", ");
                len += 2;
            }

            strncat(s_subtitle, f_name, remaining_length);

            remaining_length -= len;
        }

        // ensure we're null-termiating
        s_subtitle[sizeof(s_subtitle) - 1] = '\0';
    }

    // items[0].subtitle = s_subtitle;

    // if (simple_menu_layer != NULL) {
    //     layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    // }
}

void main_menu_mark_members_loaded() {
    // items[1].subtitle = NULL;
    // if (simple_menu_layer != NULL) {
    //     layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    // }

    members_loaded = true;
}

void main_menu_mark_custom_fronts_loaded() {
    // items[2].subtitle = NULL;
    // if (simple_menu_layer != NULL) {
    //     layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    // }

    custom_fronts_loaded = true;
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

    // if (status_bar_text_layer != NULL) {
    //     layer_mark_dirty(text_layer_get_layer(status_bar_text_layer));
    // }
}
