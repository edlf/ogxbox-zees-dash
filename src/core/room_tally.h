#ifndef ROOM_TALLY_H_
#define ROOM_TALLY_H_

#include "drive_room.h"

// Adds up what files take on a drive, to know if they fit before any is written.
// No XDK headers.
class RoomTally
{
  public:
    RoomTally();
    explicit RoomTally(const DriveRoom &room);

    void Add(unsigned long long file_size);
    // The old file goes before the new one is written
    void AddReplaced(unsigned long long old_size);

    // True too if it isn't known how much is free
    bool Fits() const;
    // Less what is replaced
    unsigned long long Needed() const;
    unsigned long long Free() const
    {
        return m_room.free;
    }

  private:
    unsigned long long OnDisk(unsigned long long bytes) const;

    DriveRoom m_room;
    unsigned long long m_added;
    unsigned long long m_replaced;
};

#endif // ROOM_TALLY_H_
