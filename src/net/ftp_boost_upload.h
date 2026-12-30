#ifndef FTP_BOOST_UPLOAD_H_
#define FTP_BOOST_UPLOAD_H_

#include "ftp_client.h"
#include "queued_transfer.h"
#include <vector>

// Sends a folder to a server that takes everything in it over one connection
class FtpBoostUpload
{
  public:
    FtpBoostUpload(FtpClient &client, FtpWatcher &watcher);

    // steps are the folder and everything in it. False if something is missing there.
    bool Run(const std::vector<QueuedTransfer> &steps);
    // False if the server didn't want it: nothing was sent then
    bool IsStarted() const
    {
        return m_is_started;
    }
    // Files on the server that are cut off, or zeros because they can't be read here
    const std::vector<std::string> &Damaged() const
    {
        return m_damaged;
    }
    int SentCount() const
    {
        return m_sent_count;
    }
    // Why Run() failed, empty if the client has the reason
    const std::string &Problem() const
    {
        return m_problem;
    }

  private:
    FtpBoostUpload(const FtpBoostUpload &);
    FtpBoostUpload &operator=(const FtpBoostUpload &);

    // Every folder is followed by its own files
    void Arrange(const std::vector<QueuedTransfer> &steps);
    void AddEntry(const QueuedTransfer &step);
    bool SendFiles(Connection &data);
    // Always sends as much as the list says, zeros for what can't be read
    bool SendFile(const QueuedTransfer &step, Connection &data);

    FtpClient &m_client;
    FtpWatcher &m_watcher;
    std::vector<BoostEntry> m_entries;
    std::vector<QueuedTransfer> m_files; // Those in m_entries, in the same order
    std::vector<std::string> m_damaged;
    std::vector<char> m_buffer;
    std::string m_problem;
    int m_sent_count;
    bool m_is_started;
};

#endif // FTP_BOOST_UPLOAD_H_
