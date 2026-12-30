#ifndef FILE_TASK_H_
#define FILE_TASK_H_

#include "files.h"
#include "progress_task.h"
#include "room_tally.h"
#include "transfer_pace.h"
#include <vector>

// Slow work that writes files. It adds up what there is to do, then does it.
class FileTask : public ProgressTask
{
  public:
    FileTask();

    // Empty if everything was done (or cancelled)
    const std::string &Error() const
    {
        return m_error;
    }

    // The hard disk can't store some names. With this Run() can change them, but
    // stops before the first file is written if there are any: AcceptNewNames()
    // lets the next Run() go on. Without it they are an error.
    void OfferNewNames()
    {
        m_offers_new_names = true;
    }
    void AcceptNewNames()
    {
        m_accepts_new_names = true;
    }
    int NewNameCount() const
    {
        return m_new_names;
    }
    bool WaitsForAnswer() const
    {
        return m_new_names > 0 && !m_accepts_new_names && m_error.empty() && !IsCancelled();
    }
    // One of them
    const std::string &OldName() const
    {
        return m_old_name;
    }
    const std::string &NewName() const
    {
        return m_new_name;
    }

  protected:
    // In folder; as they are if they aren't to be changed
    std::vector<std::string> NamesFor(const std::string &folder, const std::vector<std::string> &names) const;
    bool ChangesNamesIn(const std::string &folder) const;
    void AddNewName(const std::string &old_name, const std::string &new_name);

    void SetError(const std::string &error)
    {
        m_error = error;
    }
    // With GetLastError()'s code. Always false.
    bool Fail(const std::string &path, DWORD error);

    // About the error. The time it takes doesn't count for the speed.
    bool AskToGoOnAfterError();

    // One file or folder, and what it takes
    void AddWork(unsigned long long bytes);
    void AddDone(unsigned long long bytes);
    // What didn't have to be copied, so it says nothing about the speed
    void AddSkipped(unsigned long long bytes);

    // Where the files go. Before NeedRoom(), which adds up from here.
    void SetTargetFolder(const std::string &folder);
    // For a file at target, less the one it replaces
    void NeedRoom(const std::string &target, unsigned long long bytes);
    // False, with the error, if all of them won't fit
    bool HasRoom();

  private:
    std::string m_error;
    unsigned long long m_total; // Bytes, plus one for every file and folder
    unsigned long long m_done;
    TransferPace m_pace;
    std::string m_folder;
    RoomTally m_room;
    bool m_offers_new_names;
    bool m_accepts_new_names;
    int m_new_names;
    std::string m_old_name;
    std::string m_new_name;
};

#endif // FILE_TASK_H_
