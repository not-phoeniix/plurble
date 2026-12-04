#include "messaging.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../menus/current_fronters_menu.h"
#include "../menus/error_menu.h"
#include "../menus/main_menu.h"
#include "../menus/members_menu.h"
#include "../menus/setup_prompt_menu.h"
#include "../tools/string_tools.h"
#include "message_keys.auto.h"
#include <pebble.h>

#define DELIMETER ';'

// make sure these defines match the enum type in types.ts
#define ERROR_CODE_API_KEY_INVALID 1

//! NOTE: add "${workspaceFolder}/build/include/" to your
//!   include paths folder to get rid of the warnings about
//!   MESSAGE_KEY_WhateverKeys being undefined !!!!

static bool frontables_being_sent = false;
static bool groups_being_sent = false;
static bool current_fronts_being_sent = false;

static void handle_settings_inbox(DictionaryIterator* iter, ClaySettings* settings, bool* update_colors) {
    Tuple* dark_mode = dict_find(iter, MESSAGE_KEY_DarkMode);
    if (dark_mode != NULL) {
        if (dark_mode->value->int16) {
            settings->background_color = GColorBlack;
            settings->accent_color = GColorWhite;
        } else {
            settings->background_color = GColorWhite;
            settings->accent_color = GColorBlack;
        }
        *update_colors = true;
    }

    Tuple* accent_color = dict_find(iter, MESSAGE_KEY_AccentColor);
    if (accent_color != NULL) {
        settings->accent_color = GColorFromHEX(accent_color->value->int32);
        *update_colors = true;
    }

    Tuple* background_color = dict_find(iter, MESSAGE_KEY_BackgroundColor);
    if (background_color != NULL) {
        settings->background_color = GColorFromHEX(background_color->value->int32);
        *update_colors = true;
    }

    Tuple* member_color_highlight = dict_find(iter, MESSAGE_KEY_MemberColorHighlight);
    if (member_color_highlight != NULL) {
        settings->member_color_highlight = PBL_IF_COLOR_ELSE(
            member_color_highlight->value->int16,
            false
        );
        *update_colors = true;
    }

    Tuple* member_color_tag = dict_find(iter, MESSAGE_KEY_MemberColorTag);
    if (member_color_tag != NULL) {
        settings->member_color_tag = PBL_IF_COLOR_ELSE(
            member_color_tag->value->int16,
            false
        );
        *update_colors = true;
    }

    Tuple* global_fronter_accent = dict_find(iter, MESSAGE_KEY_GlobalFronterAccent);
    if (global_fronter_accent != NULL) {
        settings->global_fronter_accent = PBL_IF_COLOR_ELSE(
            global_fronter_accent->value->int16,
            false
        );
        *update_colors = true;
    }

    Tuple* group_title_accent = dict_find(iter, MESSAGE_KEY_GroupTitleAccent);
    if (group_title_accent != NULL) {
        settings->group_title_accent = PBL_IF_COLOR_ELSE(
            group_title_accent->value->int16,
            false
        );
        *update_colors = true;
    }

    Tuple* hide_members_in_root = dict_find(iter, MESSAGE_KEY_HideMembersInRoot);
    if (hide_members_in_root != NULL) {
        settings->hide_members_in_root = hide_members_in_root->value->int16;
        *update_colors = true;
        members_menu_remove_groups();
        members_menu_create_groups();
    }

    Tuple* show_pronouns = dict_find(iter, MESSAGE_KEY_ShowPronouns);
    if (show_pronouns != NULL) {
        settings->show_pronouns = show_pronouns->value->int16;
    }

    Tuple* show_time_fronting = dict_find(iter, MESSAGE_KEY_ShowTimeFronting);
    if (show_time_fronting != NULL) {
        settings->show_time_fronting = show_time_fronting->value->int16;
    }

    Tuple* custom_front_text = dict_find(iter, MESSAGE_KEY_CustomFrontText);
    if (custom_front_text != NULL) {
        strncpy(settings->custom_front_text, custom_front_text->value->cstring, sizeof(settings->custom_front_text) - 1);
    }

    Tuple* enable_pfp = dict_find(iter, MESSAGE_KEY_EnablePfp);
    if (enable_pfp != NULL) {
        settings->show_pfp = enable_pfp->value->int16;
    }
}

static uint32_t uint32_from_byte_arr(uint8_t* start) {
    uint32_t num = 0;
    num |= (start[0] & 0xFF) << 24;
    num |= (start[1] & 0xFF) << 16;
    num |= (start[2] & 0xFF) << 8;
    num |= (start[3] & 0xFF) << 0;
    return num;
}

// returns whether or not data has finished sending
static bool handle_api_frontables(DictionaryIterator* iter) {
    static uint16_t frontable_counter = 0;
    static uint16_t total_frontables = 0;

    Tuple* num_total_frontables = dict_find(iter, MESSAGE_KEY_NumTotalFrontables);
    if (num_total_frontables != NULL) {
        total_frontables = num_total_frontables->value->int32;
        frontable_counter = 0;

        APP_LOG(
            APP_LOG_LEVEL_INFO,
            "Identified start of frontable message sequence, expected total transfer count: %u",
            total_frontables
        );

        frontables_being_sent = true;
    }

    Tuple* frontable_hash = dict_find(iter, MESSAGE_KEY_FrontableHash);
    Tuple* frontable_name = dict_find(iter, MESSAGE_KEY_FrontableName);
    Tuple* frontable_color = dict_find(iter, MESSAGE_KEY_FrontableColor);
    Tuple* frontable_pronouns = dict_find(iter, MESSAGE_KEY_FrontablePronouns);
    Tuple* frontable_is_custom = dict_find(iter, MESSAGE_KEY_FrontableIsCustom);
    Tuple* frontable_group_bits = dict_find(iter, MESSAGE_KEY_FrontableGroupBitField);
    Tuple* frontable_batch_size = dict_find(iter, MESSAGE_KEY_NumFrontablesInBatch);

    bool recieved_frontables = false;

    // handle frontable byte data being sent
    if (
        frontable_hash != NULL &&
        frontable_name != NULL &&
        frontable_color != NULL &&
        frontable_pronouns != NULL &&
        frontable_is_custom != NULL &&
        frontable_group_bits != NULL &&
        frontable_batch_size != NULL
    ) {
        int32_t batch_size = frontable_batch_size->value->int32;
        uint8_t* hash_byte_arr = frontable_hash->value->data;
        uint8_t* color_byte_arr = frontable_color->value->data;
        uint8_t* is_custom_byte_arr = frontable_is_custom->value->data;
        char* names_combined = frontable_name->value->cstring;
        char* pronouns_combined = frontable_pronouns->value->cstring;
        uint8_t* group_bits_byte_arr = frontable_group_bits->value->data;

        uint16_t names_length = 0;
        char** names = string_split(names_combined, DELIMETER, &names_length);
        uint16_t pronouns_length = 0;
        char** pronouns = string_split(pronouns_combined, DELIMETER, &pronouns_length);

        for (int32_t i = 0; i < batch_size; i++) {
            uint32_t hash = uint32_from_byte_arr(hash_byte_arr + (i * sizeof(uint32_t)));
            uint32_t bitfield = uint32_from_byte_arr(group_bits_byte_arr + (i * sizeof(uint32_t)));
            uint8_t is_custom = is_custom_byte_arr[i];
            uint8_t color = color_byte_arr[i];

            FrontableData data = (FrontableData) {
                .name = names[i],
                .pronouns = pronouns[i],
                .hash = hash,
                .group_bit_field = bitfield,
                .time_started_fronting = 0,
                .packed_data = frontable_make_packed_data(
                    false,
                    is_custom,
                    (GColor) {.argb = color}
                ),
            };

            cache_replace_frontable(&data, frontable_counter);
            recieved_frontables = true;

            frontable_counter++;
            APP_LOG(
                APP_LOG_LEVEL_DEBUG,
                "Recieved frontable '%s'! Index: %u/%u",
                names[i],
                frontable_counter,
                total_frontables
            );
        }

        string_array_free(names, names_length);
        string_array_free(pronouns, pronouns_length);
    }

    if (frontable_counter >= total_frontables && recieved_frontables) {
        APP_LOG(APP_LOG_LEVEL_INFO, "All frontables recieved!");

        cache_set_frontable_count(total_frontables);

        total_frontables = 0;
        frontable_counter = 0;

        return true;

    } else if (!recieved_frontables) {
        APP_LOG(APP_LOG_LEVEL_INFO, "No frontables in message detected!");
    }

    // frontables were specified if this message key is found,
    //   so we wanna mark the frontables as dirty in the queue and clear them out to zero!
    if (num_total_frontables != NULL && num_total_frontables->value->int32 == 0) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Frontables specified to clear to 0 in this message!");
        return true;
    }

    return false;
}

// returns whether or not data has finished sending
static bool handle_api_current_fronts(DictionaryIterator* iter) {
    // using regular ints here so APP_LOG printf doesn't yell at me lol
    static int current_front_counter = 0;
    static int total_current_fronters = 0;

    Tuple* num_current_fronters = dict_find(iter, MESSAGE_KEY_NumCurrentFronters);
    if (num_current_fronters != NULL) {
        total_current_fronters = num_current_fronters->value->int32;
        current_front_counter = 0;

        APP_LOG(
            APP_LOG_LEVEL_INFO,
            "Identified start of current fronter message sequence, expected total transfer count: %d",
            total_current_fronters
        );

        cache_clear_pfp();

        current_fronts_being_sent = true;
    }

    // handle current fronters byte data being sent
    Tuple* current_fronter = dict_find(iter, MESSAGE_KEY_CurrentFronter);
    Tuple* current_fronter_start_time = dict_find(iter, MESSAGE_KEY_CurrentFrontStartTime);
    Tuple* current_fronter_batch_size = dict_find(iter, MESSAGE_KEY_NumCurrentFrontersInBatch);
    if (
        current_fronter != NULL &&
        current_fronter_start_time != NULL &&
        current_fronter_batch_size != NULL
    ) {
        int32_t batch_size = current_fronter_batch_size->value->int32;

        uint8_t* hash_byte_arr = current_fronter->value->data;
        uint8_t* start_time_byte_arr = current_fronter_start_time->value->data;

        for (int32_t i = 0; i < batch_size; i++) {
            uint32_t hash = uint32_from_byte_arr(hash_byte_arr + (i * sizeof(uint32_t)));
            uint32_t time_started_fronting = uint32_from_byte_arr(
                start_time_byte_arr + (i * sizeof(uint32_t))
            );

            cache_queue_add_current_fronter(hash, time_started_fronting);

            current_front_counter++;
            APP_LOG(
                APP_LOG_LEVEL_DEBUG,
                "Recieved current front '%lu'! Index: %d/%d",
                hash,
                current_front_counter,
                total_current_fronters
            );
        }
    }

    if (
        (current_front_counter >= total_current_fronters && total_current_fronters != 0) ||
        (num_current_fronters != NULL && total_current_fronters == 0)
    ) {
        APP_LOG(APP_LOG_LEVEL_INFO, "All current fronters recieved!");

        total_current_fronters = 0;
        current_front_counter = 0;

        return true;
    }

    return false;
}

// returns whether or not data has finished sending
static bool handle_api_groups(DictionaryIterator* iter) {
    // using regular ints here so APP_LOG printf doesn't yell at me lol
    static int group_counter = 0;
    static int total_groups = 0;

    Tuple* num_total_groups = dict_find(iter, MESSAGE_KEY_NumTotalGroups);
    if (num_total_groups != NULL) {
        total_groups = num_total_groups->value->int32;
        group_counter = 0;

        APP_LOG(
            APP_LOG_LEVEL_INFO,
            "Identified start of group message sequence, expected total transfer count: %d",
            total_groups
        );

        groups_being_sent = true;
    }

    Tuple* group_name = dict_find(iter, MESSAGE_KEY_GroupName);
    Tuple* group_color = dict_find(iter, MESSAGE_KEY_GroupColor);
    Tuple* group_batch_size = dict_find(iter, MESSAGE_KEY_NumGroupsInBatch);
    Tuple* group_parent_index = dict_find(iter, MESSAGE_KEY_GroupParentIndex);

    bool recieved_groups = false;

    if (
        group_name != NULL &&
        group_color != NULL &&
        group_parent_index != NULL &&
        group_batch_size != NULL
    ) {
        int32_t batch_size = group_batch_size->value->int32;
        uint8_t* color_byte_arr = group_color->value->data;
        uint8_t* parent_indices = group_parent_index->value->data;
        char* names_combined = group_name->value->cstring;

        uint16_t names_length = 0;
        char** names = string_split(names_combined, DELIMETER, &names_length);

        // create groups!
        for (int32_t i = 0; i < batch_size; i++) {
            GroupData data = (GroupData) {
                .name = names[i],
                .color = (GColor) {.argb = color_byte_arr[i]},
                .parent_idx = ((Group)parent_indices[i] - 1)
            };

            cache_replace_group(&data, group_counter);

            recieved_groups = true;

            group_counter++;
            APP_LOG(
                APP_LOG_LEVEL_DEBUG,
                "Recieved group '%s'! Index: %d/%d",
                names[i],
                group_counter,
                total_groups
            );
        }

        string_array_free(names, names_length);
    }

    if (group_counter >= total_groups && recieved_groups) {
        APP_LOG(APP_LOG_LEVEL_INFO, "All groups recieved!");

        cache_set_group_count(total_groups);

        total_groups = 0;
        group_counter = 0;

        return true;

    } else if (!recieved_groups) {
        APP_LOG(APP_LOG_LEVEL_INFO, "No groups recognized in message!");
    }

    // groups were specified if this message key is found,
    //   so we wanna mark the groups as dirty in the queue and clear them out to zero!
    if (num_total_groups != NULL && num_total_groups->value->int32 == 0) {
        APP_LOG(APP_LOG_LEVEL_INFO, "Groups specified to clear to 0 in this message!");
        return true;
    }

    return false;
}

// returns whether or not data has finished sending
static bool handle_api_pixels(DictionaryIterator* iter) {
    // using regular ints here so APP_LOG printf doesn't yell at me lol
    static int pixel_counter = 0;
    static int total_pixels = 0;

    Tuple* num_pixels = dict_find(iter, MESSAGE_KEY_NumPfpPixels);
    if (num_pixels != NULL) {
        total_pixels = num_pixels->value->int32;
        pixel_counter = 0;

        APP_LOG(
            APP_LOG_LEVEL_INFO,
            "Identified start of pixel message sequence, expected total transfer count: %d",
            pixel_counter
        );
    }

    // handle current fronters byte data being sent
    Tuple* pixels = dict_find(iter, MESSAGE_KEY_PfpPixel);
    Tuple* pixel_batch_size = dict_find(iter, MESSAGE_KEY_NumPfpPixelsInBatch);
    if (pixels != NULL) {
        int32_t batch_size = pixel_batch_size->value->int32;

        uint8_t* pixel_byte_arr = pixels->value->data;

        for (int32_t i = 0; i < batch_size; i++) {
            uint8_t pixel = pixel_byte_arr[i];

            cache_set_pfp_pixel(pixel, pixel_counter);

            pixel_counter++;

            static uint16_t percent_prev = 1000;
            // trying to avoid floats by adding precision
            uint16_t percent = (pixel_counter * 1000 / total_pixels) / 10;
            if (percent % 10 == 0 && percent != percent_prev) {
                APP_LOG(
                    APP_LOG_LEVEL_DEBUG,
                    "Image send progress: %u\%",
                    percent
                );
            }
            percent_prev = percent;
        }
    }

    if (
        (pixel_counter >= total_pixels && total_pixels != 0) ||
        (num_pixels != NULL && total_pixels == 0)
    ) {
        APP_LOG(APP_LOG_LEVEL_INFO, "All pixels recieved!");

        total_pixels = 0;
        pixel_counter = 0;

        return true;
    }

    return false;
}

static void update_cached_groups_and_frontables() {
    members_menu_remove_groups();
    cache_update_frontable_lists();
    members_menu_create_groups();

    members_menu_refresh_groupless_members();

    main_menu_mark_members_loaded();
    main_menu_mark_fronters_loaded();
    main_menu_mark_custom_fronts_loaded();
    main_menu_update_fetch_status(false);
    main_menu_confirm_frontable_fetch();
}

static void flush_cache_current_fronters() {
    cache_queue_flush_current_fronters();
    current_fronters_menu_update_is_empty();
}

static void handle_api_inbox(DictionaryIterator* iter, ClaySettings* settings, bool* update_colors) {
    static bool groups_dirty = false;
    static bool frontables_dirty = false;
    static bool current_fronts_dirty = false;

    if (handle_api_groups(iter)) {
        groups_dirty = true;
    }
    if (handle_api_frontables(iter)) {
        frontables_dirty = true;
    }
    if (handle_api_current_fronts(iter)) {
        current_fronts_dirty = true;
    }

    // init/deinit pfp memory if setting changes
    static bool show_pfp_prev = false;
    bool show_pfp_now = settings_get()->show_pfp;
    if (show_pfp_prev != show_pfp_now) {
        if (show_pfp_now) {
            cache_pfp_init();
        } else {
            cache_pfp_deinit();
        }
    }
    show_pfp_prev = show_pfp_now;

    if (settings_get()->show_pfp) {
        handle_api_pixels(iter);
    }

    // data flushing has two situations:
    //   either all data is being sent
    //   OR
    //   only current fronts are being sent
    if (frontables_being_sent && groups_being_sent && current_fronts_being_sent) {
        if (groups_dirty && frontables_dirty && current_fronts_dirty) {
            APP_LOG(APP_LOG_LEVEL_INFO, "Member && group && current_front messages dirty, flushing cache and updating app data!");

            printf("free memory on heap before flush: %lu", (uint32_t)heap_bytes_free());
            update_cached_groups_and_frontables();
            flush_cache_current_fronters();

            *update_colors = true;

            groups_dirty = false;
            frontables_dirty = false;
            current_fronts_dirty = false;

            groups_being_sent = false;
            frontables_being_sent = false;
            current_fronts_being_sent = false;

            printf("free memory on heap after flush: %lu", (uint32_t)heap_bytes_free());
        }

    } else if (current_fronts_being_sent) {
        if (current_fronts_dirty) {
            APP_LOG(APP_LOG_LEVEL_INFO, "Current front messages dirty, flushing cache and updating app data!");

            printf("free memory on heap before flush: %lu", (uint32_t)heap_bytes_free());
            flush_cache_current_fronters();
            current_fronts_dirty = false;
            current_fronts_being_sent = false;

            *update_colors = true;

            printf("free memory on heap after flush: %lu", (uint32_t)heap_bytes_free());
        }
    }
}

static void handle_error_inbox(DictionaryIterator* iter, ClaySettings* settings) {
    Tuple* api_key_valid = dict_find(iter, MESSAGE_KEY_ApiKeyValid);
    if (api_key_valid != NULL) {
        settings->api_key_valid = api_key_valid->value->int16;

        if (settings->api_key_valid && setup_prompt_menu_shown()) {
            window_stack_pop_all(false);
            main_menu_push();
        } else if (!settings->api_key_valid && !setup_prompt_menu_shown()) {
            window_stack_pop_all(false);
            setup_prompt_menu_push();
        }
    }

    Tuple* error_message = dict_find(iter, MESSAGE_KEY_ErrorMessage);
    if (error_message != NULL) {
        error_menu_show(error_message->value->cstring);
    }
}

static void inbox_recieved_handler(DictionaryIterator* iter, void* context) {
    ClaySettings* settings = settings_get();

    bool should_update_menu_colors = false;

    handle_settings_inbox(iter, settings, &should_update_menu_colors);
    handle_api_inbox(iter, settings, &should_update_menu_colors);
    handle_error_inbox(iter, settings);

    settings_save(should_update_menu_colors);
}

static void inbox_dropped_callback(AppMessageResult reason, void* context) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped. Reason: %d", (int)reason);
}

static void outbox_sent_handler(DictionaryIterator* iter, void* context) {
    APP_LOG(APP_LOG_LEVEL_INFO, "outbox sent!");
}

static void outbox_failed_callback(DictionaryIterator* iter, AppMessageResult reason, void* context) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox failed. Reason: %d", (int)reason);
}

void messaging_init() {
    app_message_register_inbox_received(inbox_recieved_handler);
    app_message_register_inbox_dropped(inbox_dropped_callback);
    app_message_register_outbox_sent(outbox_sent_handler);
    app_message_register_outbox_failed(outbox_failed_callback);

    app_message_open(4096, APP_MESSAGE_OUTBOX_SIZE_MINIMUM);
}

static void front_message(uint32_t frontable_hash, const uint32_t message_key) {
    DictionaryIterator* iter;

    AppMessageResult result = app_message_outbox_begin(&iter);
    if (result == APP_MSG_OK) {
        dict_write_int32(iter, message_key, (frontable_hash - (0xFFFFFFFF / 2)));

        result = app_message_outbox_send();

        if (result != APP_MSG_OK) {
            APP_LOG(APP_LOG_LEVEL_ERROR, "Error sending front message data: %d", (int)result);
        }

    } else {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Error preparing front message outbox: %d", (int)result);
    }
}

static void bool_message(const uint32_t key, bool value) {
    DictionaryIterator* iter;

    AppMessageResult result = app_message_outbox_begin(&iter);
    if (result == APP_MSG_OK) {
        dict_write_int16(iter, key, value);

        result = app_message_outbox_send();

        if (result != APP_MSG_OK) {
            APP_LOG(APP_LOG_LEVEL_ERROR, "Error outbox message: %d", (int)result);
        }

    } else {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Error preparing message outbox: %d", (int)result);
    }
}

void messaging_add_to_front(Frontable f) {
    front_message(
        cache_get_frontables()->f_hash[f],
        MESSAGE_KEY_AddFrontRequest
    );
}

void messaging_set_as_front(Frontable f) {
    front_message(
        cache_get_frontables()->f_hash[f],
        MESSAGE_KEY_SetFrontRequest
    );
}

void messaging_remove_from_front(Frontable f) {
    front_message(
        cache_get_frontables()->f_hash[f],
        MESSAGE_KEY_RemoveFrontRequest
    );
}

void messaging_fetch_data() {
    main_menu_update_fetch_status(true);
    bool_message(MESSAGE_KEY_FetchDataRequest, true);
}

void messaging_clear_cache() {
    bool_message(MESSAGE_KEY_ClearCacheRequest, true);
}
