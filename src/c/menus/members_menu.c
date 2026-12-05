#include "members_menu.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../prefs.h"
#include "../tools/draw_tools.h"
#include "../tools/string_tools.h"
#include "frontable_menu.h"
#include <pebble.h>

static FrontableMenu* root_menu = NULL;
// index list of frontables that belong to no groups
static IndexList hidden_root_index_list;

static FrontableMenu** menus = NULL;
static uint16_t num_groups = 0;

static bool groups_initialized = false;
static bool root_initialized = false;

//! you should make this not name-based, save group
//!   UIDs/hashes if possible in the future
static char prev_group_name[GROUP_NAME_LENGTH] = {'\0'};
static uint16_t prev_selected_index = 0;

static void select(MenuLayer* menu_layer, MenuIndex* cell_index, void* context) {
    FrontableMenu* menu = (FrontableMenu*)context;
    frontable_menu_select(menu, cell_index);
}

static void draw_cell(FrontableMenu* menu, GContext* ctx, const Layer* cell_layer, bool selected, Frontable f, Group g) {
    const GroupSystem* gs = cache_get_groups();
    const FrontableSystem* fs = cache_get_frontables();

    GRect bounds = layer_get_bounds(cell_layer);
    GRect padded_bounds = grect_inset(bounds, GEdgeInsets1(PLURBLE_TEXT_PADDING));
    GFont main_font = fonts_get_system_font(PLURBLE_FONT_KEY_MAIN);
    GFont sub_font = fonts_get_system_font(PLURBLE_FONT_KEY_SUBTITLE);
    GTextAlignment alignment = PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft);

    GColor tag_color = GColorBlack;
    GColor bg_color = settings_get()->background_color;

    if (group_valid(gs, g)) {
        tag_color = gs->g_color[g];
        if (selected) {
            bg_color = tag_color;
        }

        draw_frontable_cell_custom(
            group_get_name(gs, g),
            NULL,
            NULL,
            padded_bounds,
            main_font,
            sub_font,
            gcolor_legible_over(bg_color),
            alignment,
            ctx
        );

    } else if (frontable_valid(fs, f)) {
        tag_color = frontable_get_color(fs, f);
        if (selected) {
            bg_color = tag_color;
        }

        draw_frontable_text_full(
            f,
            padded_bounds,
            false,
            main_font,
            sub_font,
            gcolor_legible_over(bg_color),
            alignment,
            ctx
        );
    }

    if (settings_get()->member_color_tag) {
        draw_menu_color_tag(tag_color, bounds, ctx);
    }
}

static void update_colors(GColor bg, GColor accent) {
    if (root_initialized && groups_initialized) {
        frontable_menu_set_group_color(root_menu, bg);
        frontable_menu_update_colors(root_menu, bg);
        for (uint16_t i = 0; i < num_groups; i++) {
            frontable_menu_update_colors(menus[i], bg);
        }
    }
}

static void root_init() {
    index_list_create(&hidden_root_index_list);

    MemberMenuCallbacks callbacks = {
        .draw_row = draw_cell,
        .select = select,
        .window_load = NULL,
        .window_unload = NULL
    };

    FrontableMenuGroupData group_data = {
        .g = GROUP_INVALID,
        .name = "Members",
        .color = settings_get()->background_color,
    };
    if (settings_get()->hide_members_in_root && settings_get()->show_groups) {
        group_data.frontables = &hidden_root_index_list;
    } else {
        group_data.frontables = cache_get_members_list();
    }

    root_menu = frontable_menu_create(callbacks, group_data);
    settings_register_update_color_callback(update_colors);
}

static void root_deinit() {
    index_list_destroy(&hidden_root_index_list);
    frontable_menu_destroy(root_menu);
    root_menu = NULL;
}

static void groups_init() {
    // checking here too in case groups need to be initialized
    //   before the menu is pushed to the window stack and created
    if (!root_initialized) {
        root_init();
        root_initialized = true;
    }

    MemberMenuCallbacks callbacks = {
        .draw_row = draw_cell,
        .select = select,
        .window_load = NULL,
        .window_unload = NULL
    };

    const GroupSystem* gs = cache_get_groups();
    num_groups = gs->count;

    // create menu array and populate with menu pointers
    menus = (FrontableMenu**)malloc(sizeof(FrontableMenu*) * num_groups);
    for (Group g = 0; g < num_groups; g++) {
        FrontableMenuGroupData group_data = {
            .g = g,
            .name = group_get_name(gs, g),
            .color = gs->g_color[g],
            .frontables = &gs->g_frontables[g],
        };

        menus[g] = frontable_menu_create(callbacks, group_data);
    }

    // re-iterate to set parent menu pointers
    for (Group g = 0; g < num_groups; g++) {
        FrontableMenu* parent = root_menu;

        Group g_parent = gs->g_parent[g];
        if (group_valid(gs, g_parent)) {
            parent = menus[g_parent];
            printf(
                "parent to %s identified: %s",
                group_get_name(gs, g),
                group_get_name(gs, g_parent)
            );
        }

        frontable_menu_set_parent(menus[g], parent);
    }
}

static void groups_deinit() {
    if (menus != NULL) {
        for (uint16_t i = 0; i < num_groups; i++) {
            frontable_menu_destroy(menus[i]);
        }

        free(menus);
        menus = NULL;
    }

    if (root_menu != NULL) {
        frontable_menu_clear_children(root_menu);
    }

    index_list_clear(&hidden_root_index_list);

    num_groups = 0;
}

void members_menu_push() {
    if (!root_initialized) {
        root_init();
        root_initialized = true;
    }

    if (!groups_initialized) {
        groups_init();
        groups_initialized = true;
    }

    frontable_menu_window_push(root_menu, false, false);
}

void members_menu_deinit() {
    if (root_initialized) {
        root_deinit();
        root_initialized = false;
    }

    if (groups_initialized) {
        groups_deinit();
        groups_initialized = false;
    }
}

void members_menu_remove_groups() {
    APP_LOG(APP_LOG_LEVEL_INFO, "Removing members menu groups...");

    strncpy(prev_group_name, "", sizeof(prev_group_name));
    prev_selected_index = 0;

    if (groups_initialized) {
        FrontableMenu* shown_menu = NULL;

        APP_LOG(APP_LOG_LEVEL_DEBUG, "Searching for a group menu to restore after refresh...");

        // find shown window if any are shown
        Window* top_window = window_stack_get_top_window();
        for (uint16_t i = 0; i < num_groups; i++) {
            if (frontable_menu_get_window(menus[i]) == top_window) {
                shown_menu = menus[i];
                break;
            }
        }

        // save menu name, remove menu because it's about to be destroyed
        if (shown_menu != NULL) {
            APP_LOG(
                APP_LOG_LEVEL_DEBUG,
                "Found group menu '%s'",
                frontable_menu_get_name(shown_menu)
            );

            string_safe_copy(
                prev_group_name,
                frontable_menu_get_name(shown_menu),
                sizeof(prev_group_name)
            );

            prev_selected_index = frontable_menu_get_selected_index(shown_menu).row;
            printf("prev selected index to attempt to restore: %u", prev_selected_index);

            frontable_menu_window_pop_to_root(shown_menu, false);
        } else {
            APP_LOG(APP_LOG_LEVEL_DEBUG, "Group menu not identified, members menu must not be pushed to window stack.");
        }

        groups_deinit();
    }

    groups_initialized = false;

    APP_LOG(APP_LOG_LEVEL_INFO, "Groups removed!");
}

void members_menu_create_groups() {
    APP_LOG(APP_LOG_LEVEL_INFO, "Creating members menu groups...");

    groups_init();

    if (!settings_get()->show_groups) {
        frontable_menu_clear_children(root_menu);
    }

    if (settings_get()->hide_members_in_root && settings_get()->show_groups) {
        frontable_menu_set_frontables(root_menu, &hidden_root_index_list);
    } else {
        frontable_menu_set_frontables(root_menu, cache_get_members_list());
    }

    // find group again and push it back to the stack (if it exists)
    FrontableMenu* menu_to_restore = NULL;
    for (uint16_t i = 0; i < num_groups; i++) {
        // don't check if a group was never saved
        if (prev_group_name[0] == '\0') break;

        const char* name = frontable_menu_get_name(menus[i]);
        if (string_start_same(name, prev_group_name)) {
            menu_to_restore = menus[i];
            break;
        }
    }

    if (menu_to_restore != NULL) {
        APP_LOG(
            APP_LOG_LEVEL_DEBUG,
            "Found new group menu '%s' to restore!",
            frontable_menu_get_name(menu_to_restore)
        );

        printf("trying to restore menu with index: %u", prev_selected_index);
        frontable_menu_set_selected_index(menu_to_restore, prev_selected_index);
        frontable_menu_window_push(menu_to_restore, true, false);
    }

    groups_initialized = true;

    APP_LOG(APP_LOG_LEVEL_INFO, "Groups created!");
}

void members_menu_refresh_groupless_members() {
    APP_LOG(APP_LOG_LEVEL_INFO, "Searching for groupless members...");

    index_list_clear(&hidden_root_index_list);

    const GroupSystem* gs = cache_get_groups();
    const FrontableSystem* fs = cache_get_frontables();
    const IndexList* members = cache_get_members_list();

    for (uint16_t i = 0; i < members->count; i++) {
        Frontable m = members->data[i];
        bool in_group = false;

        // for each member, search every single group for itself
        for (Group g = 0; g < gs->count; g++) {
            in_group |= index_list_contains(&gs->g_frontables[g], m);
        }

        if (!in_group) {
            APP_LOG(
                APP_LOG_LEVEL_INFO,
                "Groupless member %s found!",
                frontable_get_name(fs, m)
            );
            index_list_add(&hidden_root_index_list, m);
        }
    }

    APP_LOG(APP_LOG_LEVEL_INFO, "Groupless member search finished!");
}
