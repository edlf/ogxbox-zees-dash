#ifndef FTP_TRANSFER_H_
#define FTP_TRANSFER_H_

#include "ftp_tasks.h"
#include "queued_transfer.h"

// Moves what is in the queue between the server and the drives. What is there
// already is replaced, folders are merged. One that fails doesn't stop the others.
// Nothing starts if the downloads don't fit.
class FtpTransfer : public FtpTask
{
  public:
    FtpTransfer(FtpClient &client, const std::vector<QueuedTransfer> &queue);

    bool IsCopying() const
    {
        return true;
    }
    // Those that weren't finished, for the queue
    const std::vector<QueuedTransfer> &Unfinished() const
    {
        return m_unfinished;
    }
    // Files on the server that look whole but aren't
    const std::vector<std::string> &Damaged() const
    {
        return m_damaged;
    }
    // "3 files, 12 MB in 0:10 (1.2 MB/s)"
    std::string Summary() const;
    void OnMoved(DWORD bytes);

  protected:
    bool RunOnClient();

  private:
    typedef std::vector<QueuedTransfer> Steps; // A file, or a folder and what is in it

    // False, with the error, if the downloads to one of the drives don't fit
    bool HasRoomForAll(const std::vector<Steps> &all_steps);
    bool HasRoomOn(char drive, const std::vector<Steps> &all_steps);
    // Adds a folder or file and what is in it
    bool Measure(const QueuedTransfer &item, Steps &steps);
    bool ListItems(const QueuedTransfer &folder, std::vector<FileEntry> &entries);
    // The entries' of a folder, on the other side
    static std::vector<std::string> TargetNames(const std::vector<FileEntry> &entries, const QueuedTransfer &folder);
    // steps are one of the queue and what is in it
    bool RunItem(const Steps &steps);
    // False if the server doesn't take it that way
    bool Boost(const Steps &steps, bool &is_done);
    bool RunSteps(const Steps &steps);
    bool RunStep(const QueuedTransfer &step);
    bool MakeRemoteFolder(const std::string &path);
    bool MakeLocalFolder(const std::string &path);
    bool Download(const QueuedTransfer &step);
    bool Upload(const QueuedTransfer &step);
    // Always false
    bool FailHere(const std::string &path);
    void StartTiming(const std::string &name);

    std::vector<QueuedTransfer> m_queue;
    std::vector<QueuedTransfer> m_unfinished;
    std::vector<std::string> m_damaged;
    std::string m_problem; // The first
    int m_file_count;
    unsigned long long m_moved;
    DWORD m_moving_ms;
    DWORD m_start_tick; // Of the one that is moved now
    unsigned long long m_start_moved;
};

#endif // FTP_TRANSFER_H_
