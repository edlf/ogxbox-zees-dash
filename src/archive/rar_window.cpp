#include "rar_window.h"
#include "miniz.h"
#include <string.h>

// Often enough for a progress bar
static const uint32_t FLUSH_STEP = 256 * 1024;
static const size_t FILTERS_MAX = 8192; // Waiting for their blocks

RarWindow::RarWindow()
    : m_data(NULL), m_size(0), m_position(0), m_filled(0), m_unpacked(0), m_written(0), m_flush_at(0), m_sink(NULL), m_file_left(0), m_file_offset(0),
      m_surplus(0), m_crc(0), m_damaged(false), m_stopped(false)
{
}

bool RarWindow::Allocate(uint32_t size)
{
    m_size = size + 2 * ROOM;
    m_position = 0;
    m_filled = 0;
    m_unpacked = 0;
    m_written = 0;
    const bool allocated = m_memory.Allocate(m_size);
    m_data = m_memory.Data();
    return allocated;
}

void RarWindow::BeginFile(ByteSink &sink, uint64_t file_size)
{
    m_sink = &sink;
    m_file_left = file_size;
    m_file_offset = 0;
    m_surplus = 0;
    m_crc = 0;
    m_damaged = false;
    m_stopped = false;
    m_filters.clear();
    m_written = m_unpacked;
    m_flush_at = m_unpacked;
}

bool RarWindow::EndFile()
{
    if (!Flush())
    {
        return false;
    }
    m_damaged = !m_filters.empty() || m_file_left != 0;
    return !m_damaged;
}

void RarWindow::Copy(uint32_t length, uint32_t distance)
{
    if (m_filled < m_size)
    {
        m_filled = (m_unpacked < m_size) ? m_unpacked : m_size;
    }
    if (distance == 0 || distance > m_filled || distance > m_size - ROOM)
    {
        m_damaged = true;
        return;
    }
    uint32_t source = (m_position >= distance) ? m_position - distance : m_position + m_size - distance;
    const uint32_t end = ((source > m_position) ? source : m_position) + length;
    m_unpacked += length;
    if (end < m_size)
    {
        // Byte by byte: they may overlap
        const unsigned char *from = m_data + source;
        unsigned char *to = m_data + m_position;
        m_position += length;
        while (length-- > 0)
        {
            *to++ = *from++;
        }
        return;
    }
    while (length-- > 0)
    {
        m_data[m_position] = m_data[source];
        m_position = (m_position + 1 == m_size) ? 0 : m_position + 1;
        source = (source + 1 == m_size) ? 0 : source + 1;
    }
}

void RarWindow::AddFilter(const RarFilter &filter)
{
    const bool in_order = m_filters.empty() || (int32_t)(filter.start - m_filters.back().start) >= 0;
    if (!in_order || filter.length == 0 || filter.length > m_size || filter.start - m_unpacked > m_size || m_filters.size() >= FILTERS_MAX)
    {
        m_damaged = m_damaged || filter.length != 0;
        return;
    }
    m_filters.push_back(filter);
}

bool RarWindow::Flush()
{
    if (m_damaged || m_stopped || !WriteFiltered())
    {
        return false;
    }
    if (m_filters.empty() && !WriteUntil(m_unpacked))
    {
        return false;
    }
    const uint32_t waiting = m_unpacked - m_written;
    if (waiting + ROOM >= m_size)
    {
        m_damaged = true;
        return false;
    }
    const uint32_t room = m_size - ROOM - waiting;
    m_flush_at = m_unpacked + ((room < FLUSH_STEP) ? room : FLUSH_STEP);
    return true;
}

// Up to the first filter whose block isn't complete yet
bool RarWindow::WriteFiltered()
{
    size_t done = 0;
    while (done < m_filters.size())
    {
        const RarFilter &filter = m_filters[done];
        // Inside the block of the one before: its data can be gone already
        if ((int32_t)(m_written - filter.start) > 0)
        {
            m_damaged = true;
            return false;
        }
        const bool started = (int32_t)(m_unpacked - filter.start) > 0;
        if (!WriteUntil(started ? filter.start : m_unpacked))
        {
            return false;
        }
        if (!started || m_unpacked - filter.start < filter.length)
        {
            break;
        }
        m_block.resize(filter.length);
        const size_t start = PositionOf(filter.start);
        const size_t until_end = m_size - start;
        const size_t first = (until_end < filter.length) ? until_end : filter.length;
        memcpy(&m_block[0], m_data + start, first);
        memcpy(&m_block[0] + first, m_data, filter.length - first);

        // Several filters can be for the same block
        const uint32_t block_start = filter.start;
        const uint32_t block_length = filter.length;
        while (done < m_filters.size() && m_filters[done].start == block_start && m_filters[done].length == block_length)
        {
            UndoRarFilter(m_filters[done], m_file_offset, m_block);
            done++;
        }
        if (!WriteOut(&m_block[0], block_length))
        {
            return false;
        }
        m_written += block_length;
    }
    m_filters.erase(m_filters.begin(), m_filters.begin() + done);
    return true;
}

bool RarWindow::WriteUntil(uint32_t end)
{
    while ((int32_t)(end - m_written) > 0)
    {
        const size_t start = PositionOf(m_written);
        const size_t until_end = m_size - start;
        const size_t left = end - m_written;
        const size_t chunk = (left < until_end) ? left : until_end;
        if (!WriteOut(m_data + start, chunk))
        {
            return false;
        }
        m_written += (uint32_t)chunk;
    }
    return true;
}

bool RarWindow::WriteOut(const unsigned char *data, size_t size)
{
    const size_t wanted = (m_file_left < size) ? (size_t)m_file_left : size;
    m_crc = (uint32_t)mz_crc32(m_crc, data, wanted);
    m_file_left -= wanted;
    m_file_offset += (uint32_t)size;
    m_surplus += size - wanted;
    m_damaged = m_damaged || m_surplus > ROOM;
    m_stopped = wanted > 0 && !m_sink->Write(data, wanted);
    return !m_stopped && !m_damaged;
}

size_t RarWindow::PositionOf(uint32_t unpacked) const
{
    const uint32_t back = m_unpacked - unpacked;
    return (m_position >= back) ? m_position - back : m_position + m_size - back;
}
