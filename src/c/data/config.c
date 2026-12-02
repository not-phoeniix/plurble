#include "config.h"
#include "../data/frontable_cache.h"

#define MAX_COLOR_CALLBACKS 16

static ClaySettings settings;
static UpdateColorCallback color_callbacks[MAX_COLOR_CALLBACKS];
static uint16_t color_callback_count = 0;

static void set_defaults() {
    settings.accent_color = GColorChromeYellow;
    settings.background_color = GColorWhite;
    settings.compact_member_list = false;
    settings.member_color_highlight = false;
    settings.member_color_tag = PBL_IF_COLOR_ELSE(PBL_IF_ROUND_ELSE(false, true), false);
    settings.global_fronter_accent = false;
    settings.api_key_valid = false;
    settings.group_title_accent = false;
    settings.show_groups = true;
    settings.hide_members_in_root = true;
    settings.show_pronouns = true;
    settings.show_time_fronting = true;
    settings.show_secondary_time_fronting = true;
    // settings.show_pfp = false;
    strncpy(settings.custom_front_text, "[custom]", sizeof(settings.custom_front_text));
}

static void apply(bool update_colors) {
    if (update_colors) {
        for (uint16_t i = 0; i < color_callback_count; i++) {
            color_callbacks[i](settings.background_color, settings.accent_color);
        }
    }

    // always redraw currently shown window when applying config
    Window* top_window = window_stack_get_top_window();
    if (top_window != NULL) {
        Layer* window_layer = window_get_root_layer(top_window);
        layer_mark_dirty(window_layer);
    }
}

void settings_register_update_color_callback(UpdateColorCallback callback) {
    if (color_callback_count >= MAX_COLOR_CALLBACKS) {
        APP_LOG(
            APP_LOG_LEVEL_ERROR,
            "ERR: Max color callback count reached! Cannot add new callback"
        );
        return;
    }

    color_callbacks[color_callback_count++] = callback;
}

GColor settings_get_global_accent() {
    Frontable first_fronter = cache_get_first_fronter();
    GColor color;

    if (settings.global_fronter_accent && first_fronter != FRONTABLE_INVALID) {
        color = frontable_get_color(
            cache_get_frontables(),
            first_fronter
        );
    } else {
        color = settings.accent_color;
    }

    if (color.argb == settings.background_color.argb) {
        color = gcolor_legible_over(settings.background_color);
    }

    return color;
}

ClaySettings* settings_get() {
    return &settings;
}

void settings_load() {
    set_defaults();
    persist_read_data(SETTINGS_KEY, &settings, sizeof(ClaySettings));
    apply(true);
}

void settings_save(bool update_colors) {
    persist_write_data(SETTINGS_KEY, &settings, sizeof(ClaySettings));
    apply(update_colors);
}
