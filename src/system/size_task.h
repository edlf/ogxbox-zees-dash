#ifndef SIZE_TASK_H_
#define SIZE_TASK_H_

#include "files.h"
#include "progress_task.h"
#include <string>
#include <vector>

// Adds up files and everything in folders
class SizeTask : public ProgressTask
{
  public:
    explicit SizeTask(const std::vector<std::string> &paths)
        : m_paths(paths), m_bytes(0), m_disk_bytes(0), m_cluster_bytes(1), m_files(0), m_folders(0), m_all_read(true)
    {
    }
    void Run();

    unsigned long long Bytes() const
    {
        return m_bytes;
    }
    // In the drive's clusters
    unsigned long long DiskBytes() const
    {
        return m_disk_bytes;
    }
    unsigned int FileCount() const
    {
        return m_files;
    }
    // With the paths themselves
    unsigned int FolderCount() const
    {
        return m_folders;
    }
    // Otherwise there is more
    bool HasReadAll() const
    {
        return m_all_read;
    }

  protected:
    virtual bool IsStopping() const
    {
        return IsCancelled();
    }

  private:
    void Add(const FileEntry &entry, const std::string &path);

    std::vector<std::string> m_paths;
    unsigned long long m_bytes;
    unsigned long long m_disk_bytes;
    unsigned long long m_cluster_bytes;
    unsigned int m_files;
    unsigned int m_folders;
    bool m_all_read;
};

#endif // SIZE_TASK_H_
