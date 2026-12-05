#pragma once

#include "../frontables/frontable_system.h"
#include <pebble.h>

void draw_text_vert_centered(
    const char* text,
    GRect bounds,
    GFont font,
    GColor color,
    GTextAlignment alignment,
    GTextOverflowMode overflow_mode,
    GContext* ctx
);

void draw_status_bar(
    GRect bounds,
    const char* text,
    GColor fill_color,
    GColor text_color,
    GContext* ctx
);

void draw_frontable_cell_custom(
    const char* main_text,
    const char* bl_text,
    const char* br_text,
    GRect bounds,
    GFont main_font,
    GFont sub_font,
    GColor text_color,
    GTextAlignment alignment,
    GContext* ctx
);

void draw_frontable_text_full(
    Frontable f,
    GRect bounds,
    bool draw_time,
    GFont main_font,
    GFont sub_font,
    GColor text_color,
    GTextAlignment alignment,
    GContext* ctx
);

void draw_frontable_text_compact(
    Frontable f,
    GRect bounds,
    bool draw_time,
    GFont main_font,
    GFont sub_font,
    GColor text_color,
    GContext* ctx
);

void draw_menu_color_tag(GColor color, GRect layer_bounds, GContext* ctx);

void draw_image_scaled(
    const uint8_t* indices_4bit,
    const uint8_t* palette_argb,
    uint16_t img_width,
    uint16_t img_height,
    GPoint origin,
    uint16_t scale,
    const Layer* layer,
    GContext* ctx
);
