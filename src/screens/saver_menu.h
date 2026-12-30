#ifndef SAVER_MENU_H_
#define SAVER_MENU_H_

#include "file_picker.h"
#include "keyboard.h"
#include "menu_runner.h"
#include "screen_saver.h"

struct SaverMenuParts
{
    MenuRunner &menus;
    Keyboard &keyboard;
    FilePicker &files;
    ScreenSaver &saver;
};

// The screen saver's settings
class SaverMenu
{
  public:
    explicit SaverMenu(const SaverMenuParts &parts);
    // False once every menu closes (START)
    bool Run(SaverSettings &settings);

  private:
    // Choosing something to show also shows it
    void ChooseText(SaverSettings &settings);
    void ChooseVideo(SaverSettings &settings);
    void ChoosePictures(SaverSettings &settings);

    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    FilePicker &m_files;
    ScreenSaver &m_saver;
};

#endif // SAVER_MENU_H_
