#include "draw_tools.h"
#include "../data/config.h"
#include "../data/frontable_cache.h"
#include "../prefs.h"
#include <string.h>

#define TEXT_VOFFSET -2

void draw_text_vert_centered(
    const char* text,
    GRect bounds,
    GFont font,
    GColor color,
    GTextAlignment alignment,
    GTextOverflowMode overflow_mode,
    GContext* ctx
) {
    GSize text_size = graphics_text_layout_get_content_size(
        text,
        font,
        bounds,
        overflow_mode,
        alignment
    );
    GRect text_draw_box = bounds;
    text_draw_box.size.h = text_size.h;
    grect_align(&text_draw_box, &bounds, GAlignCenter, false);

    text_draw_box.origin.y += TEXT_VOFFSET;

    graphics_context_set_text_color(ctx, color);
    graphics_draw_text(
        ctx,
        text,
        font,
        text_draw_box,
        overflow_mode,
        alignment,
        NULL
    );
}

void draw_status_bar(
    GRect bounds,
    const char* text,
    GColor fill_color,
    GColor text_color,
    GContext* ctx
) {
    graphics_context_set_fill_color(ctx, fill_color);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);

    graphics_context_set_text_color(ctx, text_color);
    GSize text_size = graphics_text_layout_get_content_size(
        text,
        fonts_get_system_font(PLURBLE_FONT_KEY_STATUS_BAR),
        bounds,
        GTextOverflowModeTrailingEllipsis,
        GTextAlignmentCenter
    );

    GRect text_rect = {GPointZero, text_size};
    grect_align(&text_rect, &bounds, GAlignCenter, false);
    text_rect.origin.y += PLURBLE_STATUS_BAR_OFFSET;

    graphics_draw_text(
        ctx,
        text,
        fonts_get_system_font(PLURBLE_FONT_KEY_STATUS_BAR),
        text_rect,
        GTextOverflowModeTrailingEllipsis,
        GTextAlignmentCenter,
        NULL
    );
}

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
) {
    GRect text_draw_box = bounds;
    int16_t middle_line = bounds.origin.y + (bounds.size.h / 2);

    bool draw_br = br_text != NULL && br_text[0] != '\0';
    bool draw_bl = bl_text != NULL && bl_text[0] != '\0';

    // ~~~ TEXT MEASURING ~~~

    GSize big_text_size = graphics_text_layout_get_content_size(
        main_text,
        main_font,
        bounds,
        GTextOverflowModeTrailingEllipsis,
        alignment
    );
    GSize br_size = GSizeZero;
    if (draw_br) {
        br_size = graphics_text_layout_get_content_size(
            br_text,
            sub_font,
            bounds,
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentLeft
        );
    }
    GSize bl_size = GSizeZero;
    if (draw_bl) {
        bl_size = graphics_text_layout_get_content_size(
            bl_text,
            sub_font,
            bounds,
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentLeft
        );
    }

    int16_t max_subtitle_height = (bl_size.h > br_size.h) ? bl_size.h : br_size.h;
    if ((big_text_size.h + PLURBLE_TEXT_SEPARATION_VERT + max_subtitle_height) * 2 / 3 > bounds.size.h) {
        draw_bl = false;
        draw_br = false;
    }

    // move subtitle to two lines if the sum of the widths exceed max width
    //   and also . hide br if those two lines exceed max height
    bool two_lines = draw_br && draw_bl &&
                     (bl_size.w + br_size.w + PLURBLE_TEXT_SEPARATION_HORIZ) > bounds.size.w;
    int16_t two_line_offset = 0;
    if (two_lines) {
        if (max_subtitle_height + br_size.h > bounds.size.h) {
            draw_br = false;
        } else {
            two_line_offset = br_size.h;
        }
    }

    // ~~~ main big text drawing ~~~

    text_draw_box.size.h = big_text_size.h;
    if (!draw_br && !draw_bl) {
        // unsure why but text seems more centered by offsetting
        //   by 2/3's the height rather than half . whatever .
        //   i don't question it <3 you can do whatever PebbleOS <3
        text_draw_box.origin.y = middle_line - (big_text_size.h * 2 / 3);
    } else {
        text_draw_box.origin.y = middle_line - big_text_size.h - (PLURBLE_TEXT_SEPARATION_VERT / 2);
        text_draw_box.origin.y += TEXT_VOFFSET;
    }
    graphics_draw_text(
        ctx,
        main_text,
        main_font,
        text_draw_box,
        GTextOverflowModeTrailingEllipsis,
        alignment,
        NULL
    );

    // ~~~ subtitle drawing ~~~

    text_draw_box.origin.y = middle_line + ((PLURBLE_TEXT_SEPARATION_VERT + 1) / 2);
    text_draw_box.origin.y += TEXT_VOFFSET;

    GRect subtitle_encompassing_bounds = {
        text_draw_box.origin,
        {bounds.size.w, max_subtitle_height + two_line_offset}
    };

    text_draw_box.size.h = max_subtitle_height;

    // center-align and shrink encompassing bounds when aligning for center
    if (alignment == GTextAlignmentCenter && draw_bl && draw_br) {
        int16_t width = br_size.w + bl_size.w + PLURBLE_TEXT_SEPARATION_HORIZ;
        subtitle_encompassing_bounds.size.w = width;
        subtitle_encompassing_bounds.origin.x = bounds.origin.x + (bounds.size.w / 2);
        subtitle_encompassing_bounds.origin.x -= (width / 2);
    }

    // bottom right text drawing
    if (draw_br) {
        GTextAlignment br_alignment =
            (alignment == GTextAlignmentCenter)
                ? GTextAlignmentLeft
                : GTextAlignmentRight;

        if (two_lines) {
            if (alignment == GTextAlignmentCenter) {
                br_alignment = GTextAlignmentCenter;
            } else {
                br_alignment = GTextAlignmentLeft;
            }
        }

        // adjust size if we're also making room for BL, then align to right edge
        if (draw_bl && !two_lines) { text_draw_box.size.w = br_size.w; }
        grect_align(&text_draw_box, &subtitle_encompassing_bounds, GAlignBottomRight, false);

        graphics_draw_text(
            ctx,
            br_text,
            sub_font,
            text_draw_box,
            GTextOverflowModeTrailingEllipsis,
            br_alignment,
            NULL
        );
    }

    // bottom left text drawing
    if (draw_bl) {
        GTextAlignment bl_alignment =
            (!draw_br)
                ? alignment
            : (alignment == GTextAlignmentCenter)
                ? GTextAlignmentRight
                : GTextAlignmentLeft;

        // adjust size if we're also making room for BR, then align to left edge
        if (draw_br && !two_lines) { text_draw_box.size.w = bl_size.w; }
        grect_align(&text_draw_box, &subtitle_encompassing_bounds, GAlignTopLeft, false);

        graphics_draw_text(
            ctx,
            bl_text,
            sub_font,
            text_draw_box,
            GTextOverflowModeTrailingEllipsis,
            bl_alignment,
            NULL
        );
    }
}

void draw_frontable_text_full(
    Frontable f,
    GRect bounds,
    bool draw_time,
    GFont main_font,
    GFont sub_font,
    GColor text_color,
    GTextAlignment alignment,
    GContext* ctx
) {
    const FrontableSystem* fs = cache_get_frontables();
    const char* name = frontable_get_name(fs, f);
    const char* pronouns = frontable_get_pronouns(fs, f);
    if (frontable_get_is_custom(fs, f)) {
        pronouns = settings_get()->custom_front_text;
    }

    uint32_t time_started_fronting = fs->f_time_started_fronting[f];
    static char time_str[16] = {'\0'};
    strncpy(time_str, "...", sizeof(time_str));
    time_t time_now = 0;
    time_ms(&time_now, NULL);

    uint32_t diff = time_now - time_started_fronting;
    uint32_t hours = diff / 60 / 60;
    uint32_t minutes = (diff - (hours * 60 * 60)) / 60;
    uint32_t seconds = (diff - (minutes * 60) - (hours * 60 * 60));
    if (time_started_fronting != 0) {
        snprintf(
            time_str,
            sizeof(time_str),
            "%lu:%02lu:%02lu",
            hours,
            minutes,
            seconds
        );
    }

    draw_frontable_cell_custom(
        name,
        pronouns,
        draw_time ? time_str : NULL,
        bounds,
        main_font,
        sub_font,
        text_color,
        alignment,
        ctx
    );
}

void draw_frontable_text_compact(
    Frontable f,
    GRect bounds,
    bool draw_time,
    GFont main_font,
    GFont sub_font,
    GColor text_color,
    GContext* ctx
) {
    const FrontableSystem* fs = cache_get_frontables();

    draw_frontable_cell_custom(
        frontable_get_name(fs, f),
        NULL,
        NULL,
        bounds,
        main_font,
        sub_font,
        text_color,
        GTextAlignmentLeft,
        ctx
    );

    if (draw_time) {
        uint32_t time_started_fronting = fs->f_time_started_fronting[f];
        static char time_str[16] = {'\0'};
        strncpy(time_str, "...", sizeof(time_str));
        time_t time_now = 0;
        time_ms(&time_now, NULL);

        uint32_t diff = time_now - time_started_fronting;
        uint32_t hours = diff / 60 / 60;
        uint32_t minutes = (diff - (hours * 60 * 60)) / 60;
        if (time_started_fronting != 0) {
            snprintf(
                time_str,
                sizeof(time_str),
                "%lu:%02lu",
                hours,
                minutes
            );
        }

        GSize text_size = graphics_text_layout_get_content_size(
            time_str,
            sub_font,
            bounds,
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentLeft
        );

        GRect draw_box = {GPointZero, text_size};
        grect_align(&draw_box, &bounds, GAlignRight, false);
        draw_box.origin.y += TEXT_VOFFSET;

        graphics_draw_text(
            ctx,
            time_str,
            sub_font,
            draw_box,
            GTextOverflowModeTrailingEllipsis,
            GTextAlignmentRight,
            NULL
        );
    }
}

void draw_menu_color_tag(GColor color, GRect layer_bounds, GContext* ctx) {
    graphics_context_set_fill_color(ctx, color);
    GRect tag_rect = layer_bounds;
    tag_rect.size.w = PLURBLE_COLOR_TAG_WIDTH;
    graphics_fill_rect(ctx, tag_rect, 0, GCornerNone);
}

// https://developer.repebble.com/guides/graphics-and-animations/framebuffer-graphics/#getting-and-setting-pixels
static void bmp_set_pixel(GBitmapDataRowInfo row_info, GPoint point, uint8_t argb) {
#if defined(PBL_COLOR)

    memset(&row_info.data[point.x], argb, sizeof(argb));

#elif defined(PBL_BW)

    static const uint8_t GREY_DITHER_MASK[] = {
        0, 1,
        1, 0
    };

    static const uint8_t MAX_LUMINANCE = 0b11 * 3;
    // TODO: make these dynamic and calculated on the phone
    static const uint8_t WHITE_CUTOFF = MAX_LUMINANCE - 3;
    static const uint8_t BLACK_CUTOFF = 1;
    // channels added, scaled by alpha (max is 9, min is 0)
    uint8_t luminance = (((argb >> 0) & 0b11) +
                         ((argb >> 2) & 0b11) +
                         ((argb >> 4) & 0b11)) *
                        ((argb >> 6) & 0b11) / 0b11;

    bool is_white = luminance >= WHITE_CUTOFF;
    bool is_black = luminance <= BLACK_CUTOFF;
    bool is_grey = !is_white && !is_black;
    uint8_t grey_value = (GREY_DITHER_MASK[(point.y % 2) * 2 + (point.x % 2)]) * is_grey;
    uint8_t value = is_white + (!is_white * grey_value);

    // no need to reinvent the wheel lol
    uint8_t byte = point.x / 8;
    uint8_t bit = point.x % 8;
    row_info.data[byte] ^= (-value ^ row_info.data[byte]) & (1 << bit);
#endif
}

// avoid conditionals if we can <3
#define MIN(a, b) (((a) * (a < b)) + ((b) * (a >= b)))
#define MAX(a, b) (((a) * (a > b)) + ((b) * (a <= b)))

void draw_image_scaled(
    const uint8_t* indices_4bit,
    const uint8_t* palette_argb,
    uint16_t img_width,
    uint16_t img_height,
    GPoint origin,
    uint16_t scale,
    const Layer* layer,
    GContext* ctx
) {
    GBitmap* fb = graphics_capture_frame_buffer(ctx);
    GRect layer_bounds = layer_get_bounds(layer);

    //! NOTE: min_x,min_x,max... etc, all refer to screen-space coords
    //!   and those screenspace coords are later translated
    //!   into a data arr index in the inner loop level

    // prevent iteration from exceeding framebuffer bounds
    uint16_t bounds_max_y = layer_bounds.origin.y + layer_bounds.size.h;
    uint16_t bounds_max_x = layer_bounds.origin.x + layer_bounds.size.w;
    uint16_t min_y = MAX(origin.y, 0);
    uint16_t max_y = MIN(origin.y + (img_height * scale), bounds_max_y) - 1;

    for (uint16_t y = min_y; y <= max_y; y++) {
        GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, y + layer_bounds.origin.y);

        // iterate across all visible columns, clamped to be within our img bounds
        uint16_t min_x = MAX(info.min_x, origin.x);
        uint16_t max_x = MIN(MIN(info.max_x, origin.x + (img_width * scale)), bounds_max_x) - 1;

        for (uint16_t x = min_x; x <= max_x; x++) {
            uint16_t index_i = (((y - origin.y) / scale) * img_width + ((x - origin.x) / scale));
            uint16_t palette_i = indices_4bit[index_i / 2] >> ((index_i % 2) * 4) & 0b1111;
            uint8_t argb = palette_argb[palette_i];
            bmp_set_pixel(info, GPoint(x, y), argb);
        }
    }

    graphics_release_frame_buffer(ctx, fb);
}
