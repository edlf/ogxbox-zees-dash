#ifndef FILE_MANAGER_PARTS_H_
#define FILE_MANAGER_PARTS_H_

#include "current_screen.h"
#include "dialog_presenter.h"
#include "drives.h"
#include "keyboard.h"
#include "menu_runner.h"
#include "music_queue.h"

// They must outlive the file manager
struct FileManagerParts
{
    ScreenTools tools;
    MenuRunner &menus;
    Keyboard &keyboard;
    CurrentScreen &screen;
    Drives &drives;
    MusicQueue &music;
};

#endif // FILE_MANAGER_PARTS_H_
