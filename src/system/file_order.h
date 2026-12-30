#ifndef FILE_ORDER_H_
#define FILE_ORDER_H_

#include "files.h"

enum FileSortKey
{
    SORT_BY_NAME,
    SORT_BY_SIZE, // The largest first
    SORT_BY_TYPE,
    SORT_BY_DATE, // The newest first
    SORT_KEY_COUNT
};

struct FileOrder
{
    FileSortKey key;
    bool is_reversed;
};

// Folders stay before files, and what is equal goes by name
void SortFiles(std::vector<FileEntry> &entries, const FileOrder &order);

#endif // FILE_ORDER_H_
