#ifndef SOUNDTRACK_COPIER_H_
#define SOUNDTRACK_COPIER_H_

#include "dialog_presenter.h"
#include "keyboard.h"
#include "menu_runner.h"
#include "soundtrack_db.h"
#include <vector>

// Copies songs to another soundtrack, or a new one
class SoundtrackCopier
{
  public:
    SoundtrackCopier(DialogPresenter &dialogs, MenuRunner &menus, Keyboard &keyboard);

    // Asks where to. db is the one on the disk, which changes with it. True if
    // the songs were copied.
    bool Run(SoundtrackDb &db, const Soundtrack &source, const std::vector<SoundtrackSong> &songs);

  private:
    // The target's id, after adding it to db if it's new
    bool ChooseTarget(SoundtrackDb &db, const Soundtrack &source, unsigned int &id);
    bool AddNew(SoundtrackDb &db, unsigned int &id);
    bool CopyFiles(const std::vector<std::string> &sources, const std::vector<std::string> &targets);
    void RemoveCopies(const std::vector<std::string> &copies);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
};

#endif // SOUNDTRACK_COPIER_H_
