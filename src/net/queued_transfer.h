#ifndef QUEUED_TRANSFER_H_
#define QUEUED_TRANSFER_H_

#include <string>

// A file, or a folder with everything in it
struct QueuedTransfer
{
    bool is_upload;
    bool is_folder;
    std::string source; // Whole paths, one of them the server's
    std::string target;
    unsigned long long size;
    bool is_link; // On the server
};

#endif // QUEUED_TRANSFER_H_
