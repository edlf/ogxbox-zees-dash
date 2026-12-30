#ifndef LAYOUT_H_
#define LAYOUT_H_

// In screen pixels, one per video mode (layout.cpp)
struct Layout
{
    int width;
    int height;

    // Every full screen: a title line, panels, a status line and a hint
    int margin_left;
    int margin_right;
    int title_y;
    int panel_top;
    int panel_bottom;
    int status_y;
    int hint_y;
    int panel_gap; // Between two panels side by side

    // Home: the menu's panel, then the selected item's
    int home_menu_right;
    int home_image_size;

    // File manager rows
    int file_row_height;
    int file_size_width;

    // Dialog boxes, centered vertically
    int dialog_left;
    int dialog_right;
    int dialog_text_inset;
    int dialog_title_offset; // Title text from the top of the box
    int dialog_title_height;
    int dialog_line_height;
    int dialog_button_width;
    int dialog_button_padding; // Above and below the label: button height = text + 2x this
    int dialog_button_gap;
    int dialog_padding;

    // Menus
    int menu_left;
    int menu_right;
    int menu_top;
    int menu_title_offset;      // Title text from the top of the box
    int menu_first_item_offset; // First item slot from the top of the box
    int menu_item_padding;      // Above and below the text: bar height = text + 2x this
    int menu_item_gap;          // Space between two selection bars
    int menu_text_inset;        // Item text from the left of the box
    int menu_selection_inset;   // Selection bar from the sides of the box
    int menu_footer_height;
    int menu_footer_text_offset;

    // System information and the keyboard: a wider menu panel. Information rows spaced like menu items
    int info_left;
    int info_right;
    int info_value_offset; // Values from the panel's left edge (labels use menu_text_inset)

    // On-screen keyboard
    int key_width;
    int key_gap;
};

extern const Layout g_Layout480; // 640x480: 480i and 480p
extern const Layout g_Layout720; // 1280x720: 720p
// For text that is about 1.2 times as large
extern const Layout g_LargeLayout480;
extern const Layout g_LargeLayout720;

// How wide a pixel is for its height: 640 pixels fill a 16:9 TV too
float PixelWidth(const Layout &layout);

#endif // LAYOUT_H_
