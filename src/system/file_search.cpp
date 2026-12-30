#include "file_search.h"
#include "files.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

static const size_t MAX_FILES = 10000;

void FileSearch::Run()
{
    Search(m_folder);
}

void FileSearch::Search(const std::string &folder)
{
    std::vector<FileEntry> entries;
    if (IsCancelled() || m_paths.size() >= MAX_FILES || !ListFolder(folder, entries))
    {
        return;
    }
    SetStatus(FormatText(Translated("%d found"), (int)m_paths.size()));
    for (size_t i = 0; i < entries.size() && m_paths.size() < MAX_FILES; i++)
    {
        const std::string path = JoinPath(folder, entries[i].name);
        if (entries[i].is_folder)
        {
            Search(path);
        }
        else if (m_filter(path))
        {
            m_paths.push_back(path);
        }
    }
}
