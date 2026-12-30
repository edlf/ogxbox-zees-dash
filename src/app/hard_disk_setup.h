#ifndef HARD_DISK_SETUP_H_
#define HARD_DISK_SETUP_H_

#include "action_result.h"
#include "drive_formatter.h"
#include "drives.h"
#include "file_task.h"
#include <string>

// UnleashX's PrepareHD: formats the whole hard disk and fills it from the
// dashboard's disc, where the folder CDrive has what goes to C, EDrive to E, ...
class HardDiskSetup
{
  public:
    HardDiskSetup(DialogPresenter &dialogs, Drives &drives, DriveFormatter &formatter);
    // Asks before anything is changed
    ActionResult Run();

  private:
    // F or G, which not every disk has
    bool WantsExtraDrive(char letter);
    bool FormatAll(const std::string &letters);
    bool FillAll(const std::string &letters);
    bool FillDrive(char letter);
    bool AddMissingPrograms();
    bool RunJob(FileTask &job, const std::string &title);

    DialogPresenter &m_dialogs;
    Drives &m_drives;
    DriveFormatter &m_formatter;
};

#endif // HARD_DISK_SETUP_H_
