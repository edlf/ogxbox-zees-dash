#ifndef DRIVE_ROOM_H_
#define DRIVE_ROOM_H_

// No XDK headers

struct DriveRoom
{
    unsigned long long total;
    unsigned long long free;
    unsigned int cluster_bytes; // What a file's size is rounded up to
    bool is_free_known;         // A USB drive can take long to count
};

#endif // DRIVE_ROOM_H_
