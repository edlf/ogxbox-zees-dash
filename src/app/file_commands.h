#ifndef FILE_COMMANDS_H_
#define FILE_COMMANDS_H_

#include "action_result.h"
#include "dash_config.h"
#include "drive_formatter.h"
#include "drives.h"
#include "file_jobs.h"

struct FileCommandParts
{
    DialogPresenter &dialogs;
    Drives &drives;
    DriveFormatter &formatter;
};

// The menu's items that do something with files or a drive: Copy, Zip, Format...
// What is there already is replaced without asking, like in UnleashX.
class FileCommands
{
  public:
    explicit FileCommands(const FileCommandParts &parts);

    ActionResult Run(const MenuEntry &item, bool in_batch);
    // A file or a whole folder
    ActionResult Delete(const std::string &path);
    // Relative paths are in the dashboard's folder, like UnleashX's
    std::string ResolvePath(const std::string &argument) const;

  private:
    ActionResult RunOnOne(const MenuEntry &item, bool in_batch);
    ActionResult RunOnTwo(const MenuEntry &item);
    // What fails can be skipped
    ActionResult RunJob(SkippingTask &job, const std::string &title);
    ActionResult CopyOrMove(FileJob::Kind kind, const std::string &source, const std::string &target);
    ActionResult Rename(const std::string &source, const std::string &target);
    ActionResult Zip(const std::string &source, const std::string &zip);
    ActionResult Unpack(const std::string &archive, const std::string &folder);
    ActionResult Format(const std::string &drive);

    DialogPresenter &m_dialogs;
    Drives &m_drives;
    DriveFormatter &m_formatter;
};

#endif // FILE_COMMANDS_H_
