#include "video_reader.h"
#include <string.h>

static const DWORD SECTOR_SIZE = 2048; // A disc's. Reading in the background needs whole ones

VideoReader::VideoReader() : m_file(INVALID_HANDLE_VALUE), m_next(0), m_loading(0), m_is_reading(false)
{
    memset(&m_reading, 0, sizeof(m_reading));
    memset(m_buffers, 0, sizeof(m_buffers));
    memset(m_sizes, 0, sizeof(m_sizes));
}

VideoReader::~VideoReader()
{
    if (m_is_reading)
    {
        DWORD read = 0;
        GetOverlappedResult(m_file, &m_reading, &read, TRUE);
    }
    if (m_file != INVALID_HANDLE_VALUE)
    {
        CloseHandle(m_file);
    }
    for (int i = 0; i < BUFFER_COUNT; i++)
    {
        if (m_buffers[i] != NULL)
        {
            XPhysicalFree(m_buffers[i]);
        }
    }
}

// The sound hardware reads them directly
bool VideoReader::MakeBuffers(size_t size)
{
    bool made = true;
    for (int i = 0; i < BUFFER_COUNT && made; i++)
    {
        m_buffers[i] = (BYTE *)XPhysicalAlloc(size, MAXULONG_PTR, 0, PAGE_READWRITE);
        made = m_buffers[i] != NULL;
    }
    return made;
}

XMVDecoder *VideoReader::Open(const std::string &path, const VideoIndex &index, const VideoStart &start)
{
    m_packets = index.Packets();
    m_next = start.next_packet;
    m_file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING, NULL);
    const size_t first_size = start.first_packet.size();
    if (m_file == INVALID_HANDLE_VALUE || !MakeBuffers(max(index.LargestPacket(), first_size)))
    {
        return NULL;
    }
    m_sizes[0] = first_size;
    memcpy(m_buffers[0], start.first_packet.data(), m_sizes[0]);
    XMVDecoder *decoder = NULL;
    const HRESULT made = XMVDecoder_CreateDecoderForPackets(XMVFLAG_SYNC_ON_NEXT_VBLANK, m_buffers[0], (DWORD)this, GetNext, ReleasePrevious, &decoder);
    return SUCCEEDED(made) ? decoder : NULL;
}

HRESULT VideoReader::LoadNext()
{
    const VideoPacket &packet = m_packets[m_next++];
    if (packet.offset % SECTOR_SIZE != 0 || packet.size % SECTOR_SIZE != 0)
    {
        return E_FAIL;
    }
    memset(&m_reading, 0, sizeof(m_reading));
    m_reading.Offset = (DWORD)packet.offset;
    m_reading.OffsetHigh = (DWORD)(packet.offset >> 32);
    m_sizes[m_loading] = packet.size;
    m_is_reading = ReadFile(m_file, m_buffers[m_loading], packet.size, NULL, &m_reading) || GetLastError() == ERROR_IO_PENDING;
    return m_is_reading ? S_OK : E_FAIL;
}

HRESULT CALLBACK VideoReader::GetNext(DWORD reader, void **packet, DWORD *size)
{
    VideoReader &self = *(VideoReader *)reader;
    *packet = NULL;
    *size = 0;
    if (self.m_is_reading)
    {
        DWORD read = 0;
        if (!GetOverlappedResult(self.m_file, &self.m_reading, &read, FALSE))
        {
            return (GetLastError() == ERROR_IO_INCOMPLETE) ? S_OK : E_FAIL;
        }
        self.m_is_reading = false;
    }
    *packet = self.m_buffers[self.m_loading];
    *size = self.m_sizes[self.m_loading];
    self.m_loading = (self.m_loading + 1) % BUFFER_COUNT;
    return S_OK;
}

// size is 0 after the last one
HRESULT CALLBACK VideoReader::ReleasePrevious(DWORD reader, LONGLONG, DWORD size)
{
    VideoReader &self = *(VideoReader *)reader;
    return (size == 0 || self.m_next >= self.m_packets.size()) ? S_OK : self.LoadNext();
}
