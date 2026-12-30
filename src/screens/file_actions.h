#ifndef FILE_ACTIONS_H_
#define FILE_ACTIONS_H_

#include "file_jobs.h"
#include "file_manager_parts.h"
#include "file_pane.h"
#include <string>
#include <vector>

struct ReplaceQuestion;

// What the file manager's menu does to files, with its questions and errors. The
// panes have to be read again after.
class FileActions
{
  public:
    explicit FileActions(const FileManagerParts &parts);

    // These return false if they were cancelled, at a question or halfway.

    // What is chosen in pane goes to folder. Out of an archive it's unpacked.
    bool Copy(const FilePane &pane, const std::string &folder);
    // Continues a copy that was interrupted
    bool CopyMissing(const FilePane &pane, const std::string &folder);
    bool Move(const FilePane &pane, const std::string &folder);
    // All of the selected archive
    bool Unpack(const FilePane &pane, const std::string &folder);
    bool Zip(const FilePane &pane, const std::string &folder);
    bool Delete(const FilePane &pane);

    void Rename(const FilePane &pane);
    void CreateFolder(const FilePane &pane);
    // Of all that is marked, with what is in folders
    void ShowProperties(const FilePane &pane);
    // The new file's path, empty if there is none
    std::string CreateTextFile(const FilePane &pane);

    void ChangeXbeTitle(const std::string &path);

    // False if it can't be read
    bool ReadArchive(const std::string &path, std::vector<ArchiveEntry> &entries);

  private:
    // Empty if it was cancelled
    std::string DescribeSize(const std::vector<std::string> &paths);
    // These are false if it was cancelled. Errors are told.
    bool TellResult(const FileTask &task);
    // What fails can be skipped
    bool RunJob(SkippingTask &job, const std::string &title);
    // False if it failed, which is told
    bool RunTask(FileTask &task, const std::string &title);
    // Asks again until folder can hold the name. False if it was cancelled.
    bool AskName(const std::string &title, const std::string &folder, std::string &name);
    bool ConfirmReplacing(const std::vector<std::string> &sources, const std::string &folder, const ReplaceQuestion &question);
    void TellFileError(const std::string &name);

    DialogPresenter &m_dialogs;
    Keyboard &m_keyboard;
};

#endif // FILE_ACTIONS_H_
