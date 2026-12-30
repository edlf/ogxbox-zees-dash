#include "theme_menu.h"
#include "text_utils.h"

static const int MENU_ITEM_MAX = 32;

class ThemePreview : public MenuPreview
{
  public:
    explicit ThemePreview(Renderer &ui) : m_ui(ui)
    {
    }
    void Preview(int item)
    {
        m_ui.SetTheme(item);
    }

  private:
    Renderer &m_ui;
};

void ChooseTheme(MenuRunner &menus, Renderer &ui, DashPreferences &preferences)
{
    LPCWSTR labels[MENU_ITEM_MAX];
    bool enabled[MENU_ITEM_MAX];
    const int count = (Renderer::GetThemeCount() < MENU_ITEM_MAX) ? Renderer::GetThemeCount() : MENU_ITEM_MAX;
    for (int i = 0; i < count; i++)
    {
        labels[i] = Renderer::GetThemeAt(i).name;
        enabled[i] = true;
    }
    ThemePreview preview(ui);
    const MenuRequest menu = {L"Theme", labels, enabled, count, ui.GetThemeIndex(), MENU_FOOTER_SUBMENU, &preview};
    const int chosen = menus.Run(menu);
    if (chosen >= 0)
    {
        ui.SetTheme(chosen);
        preferences.theme = FormatText("%ls", Renderer::GetThemeAt(chosen).name);
    }
}
