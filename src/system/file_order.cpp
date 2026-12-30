#include "file_order.h"
#include "path_utils.h"
#include "text_utils.h"
#include <algorithm>

class FileBefore
{
  public:
    explicit FileBefore(const FileOrder &order) : m_order(order)
    {
    }

    bool operator()(const FileEntry &a, const FileEntry &b) const
    {
        if (a.is_folder != b.is_folder)
        {
            return a.is_folder;
        }
        int comparison = CompareKeys(a, b);
        if (comparison == 0)
        {
            comparison = CompareNames(a, b);
        }
        return m_order.is_reversed ? comparison > 0 : comparison < 0;
    }

  private:
    static int CompareNames(const FileEntry &a, const FileEntry &b)
    {
        return ToLower(a.name).compare(ToLower(b.name));
    }

    int CompareKeys(const FileEntry &a, const FileEntry &b) const
    {
        switch (m_order.key)
        {
        case SORT_BY_SIZE:
            return (a.is_folder || a.size == b.size) ? 0 : (a.size > b.size) ? -1 : 1;
        case SORT_BY_TYPE:
            return a.is_folder ? 0 : ExtensionOf(a.name).compare(ExtensionOf(b.name));
        case SORT_BY_DATE:
            return CompareFileTime(&b.modified, &a.modified);
        default:
            return 0;
        }
    }

    FileOrder m_order;
};

void SortFiles(std::vector<FileEntry> &entries, const FileOrder &order)
{
    std::sort(entries.begin(), entries.end(), FileBefore(order));
}
