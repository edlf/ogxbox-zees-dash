#ifndef HOME_SCREEN_H_
#define HOME_SCREEN_H_

#include "dash_config.h"
#include "drives.h"
#include "entry_preview.h"
#include "image.h"
#include "layout.h"
#include "list_view.h"
#include "screen.h"
#include "ui.h"
#include "xbe_header.h"
#include <string>
#include <vector>

// The menu on the left, the selected item's picture and details on the right
class HomeScreen : public Screen
{
  public:
    explicit HomeScreen(Renderer &ui);
    void Configure(const Layout *layout);

    // Back to the root, with this menu
    void ShowMenu(const MenuEntry &menu);
    // Shows entries (sorted, with the games found) as list's
    void Open(const MenuEntry &list, const std::vector<MenuEntry> &entries);
    // The open list, as it was given to Open()
    const MenuEntry &OpenList() const
    {
        return m_levels.back().list_entry;
    }
    // The open lists, from the root's 0
    int LevelCount() const
    {
        return (int)m_levels.size();
    }
    const MenuEntry &ListAt(int level) const
    {
        return m_levels[level].list_entry;
    }
    // New contents for one of them, staying about where it was
    void Refill(int level, const MenuEntry &list, const std::vector<MenuEntry> &entries);
    // The entry with this place in the config, if the open list has it
    void Select(const std::vector<int> &place);
    // Changes places with the one above (-1) or below (1), unless that isn't in
    // the config. Returns how far it moved.
    int MoveSelected(int step);
    // False at the root
    bool Back();
    bool HasSelection() const;
    const MenuEntry &Selected() const;
    void HandleDirections(int digital_buttons);

    // NULL for the usual one
    void SetHint(LPCWSTR hint);
    // Whether X is for the recent list
    void SetHasRecent(bool has_recent);
    void SetStatus(const std::string &status)
    {
        m_status = status;
    }
    void SetDrives(const std::vector<DriveSpace> &drives)
    {
        m_drives = drives;
    }

    // The selected entry's video. It stops while something else is open.
    EntryPreview &Preview()
    {
        return m_preview;
    }

    // The selected entry's picture and video are loaded again
    void ForgetDetails();
    // Slides, and loads the picture and the video once the selection rests
    void Update();
    void Draw();

  private:
    struct Level
    {
        MenuEntry list_entry;
        std::vector<MenuEntry> entries;
        ListView list;
    };

    void LoadDetails();
    bool LoadPicture(const MenuEntry &entry);
    void DrawMenu();
    void DrawDetails();
    // Returns where the text under it starts
    int DrawPictureOrVideo();
    void DrawDrives(int top);

    Renderer &m_ui;
    const Layout *m_layout;
    std::vector<Level> m_levels;
    LPCWSTR m_usual_hint;
    LPCWSTR m_hint;
    std::string m_status;
    std::vector<DriveSpace> m_drives;

    DWORD m_selection_tick; // When the selection last changed
    bool m_details_loaded;
    Image m_picture;
    bool m_has_xbe;
    XbeInfo m_xbe;
    EntryPreview m_preview;
};

#endif // HOME_SCREEN_H_
