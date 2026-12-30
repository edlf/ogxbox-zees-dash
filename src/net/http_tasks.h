#ifndef HTTP_TASKS_H_
#define HTTP_TASKS_H_

#include "file_stream.h"
#include "file_task.h"
#include "http_client.h"
#include <string>

// From a web server into a file, which is only there if all of it arrived
class HttpDownload : public FileTask, private StopCheck, private HttpReceiver
{
  public:
    HttpDownload(const std::string &address, const std::string &path) : m_address(address), m_path(path)
    {
    }
    void Run();
    bool IsCopying() const
    {
        return true;
    }

  private:
    // StopCheck
    bool IsStopped() const
    {
        return IsCancelled();
    }
    // HttpReceiver
    void OnSize(unsigned long long size);
    bool OnData(const char *data, int size);

    std::string m_address;
    std::string m_path;
    FileStream m_file;
    std::string m_disk_problem;
};

#endif // HTTP_TASKS_H_
