#include "layout.h"
#include <xtl.h>

// 720p uses 1.5x the 480 values, rounded where needed so things line up, on a
// wider screen: panels side by side get the extra room, dialogs stay centered.

const Layout g_Layout480 = {
    640, // width
    480, // height

    30,  // margin_left
    610, // margin_right
    20,  // title_y
    44,  // panel_top
    404, // panel_bottom
    412, // status_y
    434, // hint_y
    8,   // panel_gap

    // Home
    388, // home_menu_right
    128, // home_image_size

    // File manager
    20, // file_row_height
    92, // file_size_width

    // Dialogs
    50,  // dialog_left
    590, // dialog_right
    20,  // dialog_text_inset
    4,   // dialog_title_offset
    50,  // dialog_title_height (32px title + room for the line under it)
    22,  // dialog_line_height
    150, // dialog_button_width
    4,   // dialog_button_padding (18 + 2x4 = 26)
    30,  // dialog_button_gap
    14,  // dialog_padding

    // Menus
    90,  // menu_left
    550, // menu_right
    110, // menu_top
    8,   // menu_title_offset
    37,  // menu_first_item_offset
    3,   // menu_item_padding (18 + 2x3 = 24 bar)
    2,   // menu_item_gap
    20,  // menu_text_inset
    8,   // menu_selection_inset
    30,  // menu_footer_height
    6,   // menu_footer_text_offset

    // System information
    30,  // info_left
    610, // info_right
    170, // info_value_offset

    // Keyboard
    44, // key_width
    4,  // key_gap
};

const Layout g_Layout720 = {
    1280, // width
    720,  // height

    60,   // margin_left
    1220, // margin_right
    30,   // title_y
    66,   // panel_top
    606,  // panel_bottom
    618,  // status_y
    651,  // hint_y
    12,   // panel_gap

    // Home
    776,  // home_menu_right
    256,  // home_image_size

    // File manager
    30,   // file_row_height
    138,  // file_size_width

    // Dialogs
    235,  // dialog_left
    1045, // dialog_right
    30,   // dialog_text_inset
    6,    // dialog_title_offset
    75,   // dialog_title_height (48px title + room for the line under it)
    33,   // dialog_line_height
    225,  // dialog_button_width
    6,    // dialog_button_padding (27 + 2x6 = 39)
    45,   // dialog_button_gap
    21,   // dialog_padding

    // Menus
    295,  // menu_left
    985,  // menu_right
    165,  // menu_top
    12,   // menu_title_offset
    56,   // menu_first_item_offset
    4,    // menu_item_padding (27 + 2x4 = 35 bar)
    3,    // menu_item_gap
    30,   // menu_text_inset
    12,   // menu_selection_inset
    45,   // menu_footer_height
    9,    // menu_footer_text_offset

    // System information
    205,  // info_left
    1075, // info_right
    255,  // info_value_offset

    // Keyboard
    66,   // key_width
    6,    // key_gap
};

// extra is how much higher a line of text is
static Layout make_large(const Layout &normal, int extra)
{
    Layout large = normal;
    large.panel_top += extra;
    large.panel_bottom -= 2 * extra;
    large.status_y -= 2 * extra;
    large.hint_y -= extra;
    large.file_row_height += extra;
    large.file_size_width += 5 * extra;
    large.dialog_line_height += extra;
    large.dialog_button_width += 5 * extra;
    large.menu_left -= 8 * extra;
    large.menu_right += 8 * extra;
    large.menu_top -= 4 * extra;
    large.menu_first_item_offset += extra;
    large.menu_footer_height += extra;
    large.info_value_offset += 9 * extra;
    return large;
}

const Layout g_LargeLayout480 = make_large(g_Layout480, 5);
const Layout g_LargeLayout720 = make_large(g_Layout720, 7);

float PixelWidth(const Layout &layout)
{
    const bool is_stretched = layout.width == g_Layout480.width && (XGetVideoFlags() & XC_VIDEO_FLAGS_WIDESCREEN) != 0;
    return is_stretched ? 4.0f / 3.0f : 1.0f;
}
