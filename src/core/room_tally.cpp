#include "room_tally.h"

static const DriveRoom UNKNOWN_ROOM = {0, 0, 0, false};

RoomTally::RoomTally() : m_room(UNKNOWN_ROOM), m_added(0), m_replaced(0)
{
}

RoomTally::RoomTally(const DriveRoom &room) : m_room(room), m_added(0), m_replaced(0)
{
}

void RoomTally::Add(unsigned long long file_size)
{
    m_added += OnDisk(file_size);
}

void RoomTally::AddReplaced(unsigned long long old_size)
{
    m_replaced += OnDisk(old_size);
}

bool RoomTally::Fits() const
{
    return !m_room.is_free_known || m_added <= m_room.free + m_replaced;
}

unsigned long long RoomTally::Needed() const
{
    return (m_added > m_replaced) ? m_added - m_replaced : 0;
}

unsigned long long RoomTally::OnDisk(unsigned long long bytes) const
{
    const unsigned long long cluster = (m_room.cluster_bytes > 0) ? m_room.cluster_bytes : 1;
    return (bytes + cluster - 1) / cluster * cluster;
}
