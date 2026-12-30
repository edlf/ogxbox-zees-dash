#ifndef DISCS_MENU_H_
#define DISCS_MENU_H_

#include "dash_config.h"
#include "file_picker.h"
#include "menu_runner.h"

// What happens with each kind of disc
class DiscsMenu
{
  public:
    DiscsMenu(MenuRunner &menus, FilePicker &files) : m_menus(menus), m_files(files)
    {
    }
    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);

  private:
    void ChooseProgram(DiscKind kind, std::string &program);

    MenuRunner &m_menus;
    FilePicker &m_files;
};

// "Video DVDs"
const char *DescribeDiscs(DiscKind kind);

#endif // DISCS_MENU_H_
