#ifndef DRIVE_FORMATTER_H_
#define DRIVE_FORMATTER_H_

#include "dialog_presenter.h"
#include "drives.h"
#include "file_manager_parts.h"
#include "format_job.h"

// What reads the drives while other things go on: the music, the FTP server
class DriveReaders
{
  public:
    virtual ~DriveReaders()
    {
    }
    // Before a drive changes, so nothing of theirs is open on it
    virtual void StopReadingDrives() = 0;
};

// Asks what a drive is formatted as, and if it's meant, and does it
class DriveFormatter
{
  public:
    DriveFormatter(const FileManagerParts &parts, DriveReaders &readers);
    // Why it can't be formatted, empty if it can
    std::string WhyNot(char letter) const;
    // Ask() and Format() a drive that can be, and tell how it went
    void Run(char letter);

    // What to format it as. False if the user doesn't want it.
    bool Ask(char letter, FormatKind &kind);
    // False if it failed, which is told
    bool Format(char letter, FormatKind kind);

  private:
    // False if it was cancelled
    bool ChooseKind(char letter, FormatKind &kind);
    bool Confirm(char letter, FormatKind kind);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Drives &m_drives;
    DriveReaders &m_readers;
};

#endif // DRIVE_FORMATTER_H_
