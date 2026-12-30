#ifndef FILE_SEARCH_H_
#define FILE_SEARCH_H_

#include "progress_task.h"
#include <string>
#include <vector>

typedef bool (*FileFilter)(const std::string &path);

// The files of a kind in a folder and the ones in it, each folder's by name
class FileSearch : public ProgressTask
{
  public:
    FileSearch(const std::string &folder, FileFilter filter) : m_folder(folder), m_filter(filter)
    {
    }
    // Before it runs
    void SetFolder(const std::string &folder)
    {
        m_folder = folder;
    }
    void Run();
    // Not more than fit in memory easily
    const std::vector<std::string> &Paths() const
    {
        return m_paths;
    }

  private:
    void Search(const std::string &folder);

    std::string m_folder;
    const FileFilter m_filter;
    std::vector<std::string> m_paths;
};

#endif // FILE_SEARCH_H_
