#ifndef FTP_TASKS_H_
#define FTP_TASKS_H_

#include "file_task.h"
#include "ftp_client.h"
#include <string>
#include <vector>

// Something an FTP client does while the screen waits
class FtpTask : public FileTask, public FtpWatcher
{
  public:
    explicit FtpTask(FtpClient &client) : m_client(client)
    {
    }
    void Run();

    // FtpWatcher
    bool IsStopped() const
    {
        return IsCancelled();
    }
    void OnMoved(DWORD bytes);

  protected:
    // False with the client's problem, if it isn't cancelled
    virtual bool RunOnClient() = 0;

    FtpClient &m_client;
};

struct RemoteFolder
{
    std::string path;
    std::vector<FileEntry> entries;
};

class FtpConnect : public FtpTask
{
  public:
    FtpConnect(FtpClient &client, const RemoteServer &server) : FtpTask(client), m_server(server)
    {
    }
    // The first one, once it's connected
    const RemoteFolder &Folder() const
    {
        return m_folder;
    }

  protected:
    bool RunOnClient();

  private:
    RemoteServer m_server;
    RemoteFolder m_folder;
};

class FtpReadFolder : public FtpTask
{
  public:
    FtpReadFolder(FtpClient &client, const std::string &path) : FtpTask(client)
    {
        m_folder.path = path;
    }
    const RemoteFolder &Folder() const
    {
        return m_folder;
    }

  protected:
    bool RunOnClient();

  private:
    RemoteFolder m_folder;
};

// One after the other, until the server doesn't take one
class FtpCommands : public FtpTask
{
  public:
    FtpCommands(FtpClient &client, const std::vector<std::string> &commands) : FtpTask(client), m_commands(commands)
    {
    }

  protected:
    bool RunOnClient();

  private:
    std::vector<std::string> m_commands;
};

// Files, and folders with everything in them
class FtpDelete : public FtpTask
{
  public:
    FtpDelete(FtpClient &client, const RemoteFolder &chosen) : FtpTask(client), m_chosen(chosen)
    {
    }

  protected:
    bool RunOnClient();

  private:
    bool DeleteAll(const RemoteFolder &folder);

    RemoteFolder m_chosen;
};

// Files that broke off. One that is gone already is fine.
class FtpCleanUp : public FtpTask
{
  public:
    FtpCleanUp(FtpClient &client, const std::vector<std::string> &paths) : FtpTask(client), m_paths(paths)
    {
    }

  protected:
    bool RunOnClient();

  private:
    std::vector<std::string> m_paths;
};

#endif // FTP_TASKS_H_
