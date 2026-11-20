#include "main_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "current_fronters_menu.h"
#include "custom_fronts_menu.h"
#include "members_menu.h"
#include "settings_menu.h"

static Window* window = NULL;
static SimpleMenuLayer* simple_menu_layer = NULL;
static SimpleMenuItem items[4];
static SimpleMenuSection sections[1];
static TextLayer* status_bar_text_layer = NULL;
static Layer* status_bar_layer = NULL;
static bool members_loaded = false;
static bool custom_fronts_loaded = false;
static bool current_fronters_loaded = false;
static bool custom_fronts_hidden = true;
static char status_bar_text[64] = "Plurble";

static void select(int index, void* context) {
    switch (index) {
        case 0:
            if (current_fronters_loaded) {
                current_fronters_menu_push();
            }
            break;

        case 1:
            if (members_loaded) {
                members_menu_push();
            }
            break;

        case 2:
            // NOTE: this is somewhat hardcoded for menu order
            //   (according to hidden status)
            if (!custom_fronts_hidden) {
                if (custom_fronts_loaded) {
                    custom_fronts_menu_push();
                }
            } else {
                settings_menu_push();
            }
            break;

        case 3:
            if (!custom_fronts_hidden) {
                settings_menu_push();
            }
            break;
    }
}

static void status_bar_update_proc(Layer* layer, GContext* ctx) {
    graphics_context_set_fill_color(ctx, settings_get()->background_color);
    graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
}

static void window_load() {
    Layer* root_layer = window_get_root_layer(window);

    // ~~~ create menu items ~~~

    uint32_t item_count = 0;

    items[item_count++] = (SimpleMenuItem) {
        .title = "Fronters",
        .icon = NULL,
        .callback = select
    };

    items[item_count++] = (SimpleMenuItem) {
        .title = "Members",
        .subtitle = members_loaded ? NULL : "loading members...",
        .icon = NULL,
        .callback = select
    };

    if (!custom_fronts_hidden) {
        items[item_count++] = (SimpleMenuItem) {
            .title = "Custom Fronts",
            .subtitle = custom_fronts_loaded ? NULL : "loading custom fronts...",
            .icon = NULL,
            .callback = select
        };
    }

    items[item_count++] = (SimpleMenuItem) {
        .title = "Settings",
        .subtitle = NULL,
        .icon = NULL,
        .callback = select
    };

    sections[0] = (SimpleMenuSection) {
        .items = items,
        .num_items = item_count,
    };

    GRect menu_bounds = layer_get_bounds(root_layer);

#if !defined(PBL_ROUND)
    // only offset if not round, that way round watches
    //   keep the highlighted option centered !
    menu_bounds.origin.y += STATUS_BAR_LAYER_HEIGHT;
    menu_bounds.size.h -= STATUS_BAR_LAYER_HEIGHT;
#endif

    simple_menu_layer = simple_menu_layer_create(
        menu_bounds,
        window,
        sections,
        1,
        NULL
    );

    layer_add_child(root_layer, simple_menu_layer_get_layer(simple_menu_layer));

    // ~~~ create status bar layers ~~~

    GRect status_bar_bounds = layer_get_bounds(root_layer);
    status_bar_bounds.size.h = STATUS_BAR_LAYER_HEIGHT;

    GRect status_bar_text_bounds = status_bar_bounds;
    status_bar_text_bounds.size.h = 14;
    grect_align(&status_bar_text_bounds, &status_bar_bounds, GAlignCenter, false);

#if !defined(PBL_ROUND)
    // shift status bar text up 3 pixels for non round watches!
    status_bar_text_bounds.origin.y -= 3;
#endif

    status_bar_layer = layer_create(status_bar_bounds);
    layer_set_update_proc(status_bar_layer, status_bar_update_proc);

    status_bar_text_layer = text_layer_create(status_bar_text_bounds);
    // TODO: set status bar text to a bigger font on bigger watches
    text_layer_set_font(status_bar_text_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
    text_layer_set_text_alignment(status_bar_text_layer, GTextAlignmentCenter);
    text_layer_set_text(status_bar_text_layer, status_bar_text);

    layer_add_child(status_bar_layer, text_layer_get_layer(status_bar_text_layer));
    layer_add_child(root_layer, status_bar_layer);

    main_menu_update_colors();
    main_menu_update_fronters_subtitle();
}

static void window_unload() {
    simple_menu_layer_destroy(simple_menu_layer);
    simple_menu_layer = NULL;
    text_layer_destroy(status_bar_text_layer);
    status_bar_text_layer = NULL;
    layer_destroy(status_bar_layer);
    status_bar_layer = NULL;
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
    }

    window_stack_push(window, true);
}

void main_menu_update_colors() {
    ClaySettings* settings = settings_get();

    if (simple_menu_layer != NULL) {
        menu_layer_set_highlight_colors(
            simple_menu_layer_get_menu_layer(simple_menu_layer),
            settings_get_global_accent(),
            gcolor_legible_over(settings_get_global_accent())
        );
        menu_layer_set_normal_colors(
            simple_menu_layer_get_menu_layer(simple_menu_layer),
            settings->background_color,
            gcolor_legible_over(settings->background_color)
        );
    }

    if (status_bar_text_layer != NULL) {
        text_layer_set_background_color(status_bar_text_layer, settings->background_color);
        text_layer_set_text_color(status_bar_text_layer, gcolor_legible_over(settings->background_color));
    }

    if (window != NULL) {
        window_set_background_color(window, settings->background_color);
    }
}

void main_menu_deinit() {
    if (window != NULL) {
        window_destroy(window);
        window = NULL;
    }
}

void main_menu_mark_fronters_loaded() {
    items[0].subtitle = NULL;
    if (simple_menu_layer != NULL) {
        layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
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

    items[0].subtitle = s_subtitle;

    if (simple_menu_layer != NULL) {
        layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    }
}

void main_menu_mark_members_loaded() {
    items[1].subtitle = NULL;
    if (simple_menu_layer != NULL) {
        layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    }

    members_loaded = true;
}

void main_menu_mark_custom_fronts_loaded() {
    items[2].subtitle = NULL;
    if (simple_menu_layer != NULL) {
        layer_mark_dirty(simple_menu_layer_get_layer(simple_menu_layer));
    }

    custom_fronts_loaded = true;
}

void main_menu_update_fetch_status(bool fetching) {
    if (fetching) {
        strncpy(status_bar_text, "Loading...", sizeof(status_bar_text));
    } else {
        strncpy(status_bar_text, "Plurble", sizeof(status_bar_text));
    }

    if (status_bar_text_layer != NULL) {
        layer_mark_dirty(text_layer_get_layer(status_bar_text_layer));
    }
}
