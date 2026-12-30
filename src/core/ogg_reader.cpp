#include "ogg_reader.h"
#include "song_tags.h"
#include <string.h>

static const size_t HEADER_SIZE = 27; // Then the size of each segment
static const size_t FLAGS_OFFSET = 5;
static const size_t END_OFFSET = 6;
static const size_t STREAM_OFFSET = 14;
static const size_t NUMBER_OFFSET = 18;
static const size_t SEGMENT_COUNT_OFFSET = 26;
static const unsigned char FLAG_CONTINUED = 1;
static const unsigned char FLAG_LAST = 4;
static const size_t FULL_SEGMENT = 255; // The packet goes on after it
static const size_t LARGEST_PAGE = HEADER_SIZE + 255 + 255 * 255;
static const size_t LARGEST_PACKET = 4 * 1024 * 1024;
static const unsigned long long NO_POSITION = ~0ull; // No packet ends on the page

// Little-endian, 0 after the end
template <typename Number> static Number read_number(const std::string &data, size_t offset)
{
    Number number = 0;
    if (offset + sizeof(number) <= data.size())
    {
        memcpy(&number, data.c_str() + offset, sizeof(number));
    }
    return number;
}

static bool is_header(const std::string &data, size_t offset)
{
    return data.compare(offset, 5, std::string("OggS\0", 5)) == 0;
}

OggReader::OggReader(ByteSource &file)
    : m_file(file), m_next_page(0), m_stream(0), m_page_number(0), m_has_stream(false), m_starts_in_packet(false), m_is_last_page(false), m_segment(0),
      m_position(0)
{
}

bool OggReader::ReadHeader(unsigned long long offset)
{
    m_header.assign(HEADER_SIZE, '\0');
    if (!m_file.Read(offset, &m_header[0], HEADER_SIZE) || !is_header(m_header, 0))
    {
        return false;
    }
    const size_t segments = (unsigned char)m_header[SEGMENT_COUNT_OFFSET];
    m_header.resize(HEADER_SIZE + segments);
    return segments == 0 || m_file.Read(offset + HEADER_SIZE, &m_header[HEADER_SIZE], segments);
}

// After damage, or something put in front
bool OggReader::FindHeader()
{
    std::string part;
    while (m_next_page + HEADER_SIZE < m_file.Size())
    {
        const unsigned long long left = m_file.Size() - m_next_page;
        part.assign((left < LARGEST_PAGE) ? (size_t)left : LARGEST_PAGE, '\0');
        if (!m_file.Read(m_next_page, &part[0], part.size()))
        {
            return false;
        }
        size_t found = part.find("OggS");
        while (found != std::string::npos)
        {
            if (ReadHeader(m_next_page + found))
            {
                m_next_page += found;
                return true;
            }
            found = part.find("OggS", found + 1);
        }
        m_next_page += part.size() - HEADER_SIZE + 1;
    }
    return false;
}

bool OggReader::NextPage()
{
    while (!m_is_last_page && (ReadHeader(m_next_page) || FindHeader()))
    {
        size_t size = 0;
        for (size_t i = HEADER_SIZE; i < m_header.size(); i++)
        {
            size += (unsigned char)m_header[i];
        }
        const unsigned long long start = m_next_page + m_header.size();
        const unsigned int stream = read_number<unsigned int>(m_header, STREAM_OFFSET);
        m_page.assign(size, '\0');
        if (size > 0 && !m_file.Read(start, &m_page[0], size))
        {
            return false;
        }
        m_next_page = start + size;
        if (!m_has_stream || stream == m_stream)
        {
            m_has_stream = true;
            m_stream = stream;
            m_page_number = read_number<unsigned int>(m_header, NUMBER_OFFSET);
            m_starts_in_packet = ((unsigned char)m_header[FLAGS_OFFSET] & FLAG_CONTINUED) != 0;
            m_is_last_page = ((unsigned char)m_header[FLAGS_OFFSET] & FLAG_LAST) != 0;
            m_segment = HEADER_SIZE;
            m_position = 0;
            return true;
        }
    }
    return false;
}

void OggReader::TakePart(std::string &packet, size_t size)
{
    if (packet.size() < LARGEST_PACKET)
    {
        packet.append(m_page, m_position, size);
    }
    m_position += size;
}

// The page starts with one whose start was lost
void OggReader::SkipPacketEnd()
{
    size_t size = m_starts_in_packet ? FULL_SEGMENT : 0;
    while (size == FULL_SEGMENT && m_segment < m_header.size())
    {
        size = (unsigned char)m_header[m_segment++];
        m_position += size;
    }
}

bool OggReader::NextPacket(std::string &packet)
{
    size_t size = FULL_SEGMENT;
    bool in_packet = false;
    packet.erase();
    while (size == FULL_SEGMENT)
    {
        while (m_segment >= m_header.size())
        {
            const unsigned int expected = m_page_number + 1;
            if (!NextPage())
            {
                ForgetPage();
                return false;
            }
            if (!in_packet || !m_starts_in_packet || m_page_number != expected)
            {
                packet.erase();
                in_packet = false;
                SkipPacketEnd();
            }
        }
        size = (unsigned char)m_header[m_segment++];
        TakePart(packet, size);
        in_packet = true;
    }
    return true;
}

unsigned long long OggReader::EndPosition() const
{
    // Two pages, so a whole one is in it
    const unsigned long long file_size = m_file.Size();
    std::string end((file_size < 2 * LARGEST_PAGE) ? (size_t)file_size : 2 * LARGEST_PAGE, '\0');
    if (end.empty() || !m_file.Read(file_size - end.size(), &end[0], end.size()))
    {
        return 0;
    }
    size_t found = end.rfind("OggS");
    while (found != std::string::npos)
    {
        const unsigned long long position = read_number<unsigned long long>(end, found + END_OFFSET);
        const bool is_whole = found + HEADER_SIZE <= end.size();
        if (is_whole && is_header(end, found) && read_number<unsigned int>(end, found + STREAM_OFFSET) == m_stream && position != NO_POSITION)
        {
            return position;
        }
        found = (found == 0) ? std::string::npos : end.rfind("OggS", found - 1);
    }
    return 0;
}

void OggReader::GoTo(unsigned long long page)
{
    m_next_page = page;
    m_is_last_page = false;
    // As if a page was lost
    m_page_number = 0;
    ForgetPage();
}

// One that is cut off, too: what is known of it doesn't fit the bytes there are
void OggReader::ForgetPage()
{
    m_header.erase();
    m_page.erase();
    m_segment = 0;
    m_position = 0;
}

bool OggReader::NextPosition(unsigned long long &position)
{
    position = NO_POSITION;
    while (position == NO_POSITION && NextPage())
    {
        position = read_number<unsigned long long>(m_header, END_OFFSET);
    }
    return position != NO_POSITION;
}

// Halves the file until it's close, then goes page by page
OggPlace OggReader::FindPlace(unsigned long long position)
{
    unsigned long long page_position = 0;
    unsigned long long start = 0;
    unsigned long long end = m_file.Size();
    while (end - start > LARGEST_PAGE)
    {
        const unsigned long long middle = start + (end - start) / 2;
        GoTo(middle);
        const bool is_before = NextPosition(page_position) && page_position <= position;
        start = is_before ? middle : start;
        end = is_before ? end : middle;
    }
    OggPlace place = {0, 0, 0};
    GoTo(start);
    while (NextPosition(page_position) && page_position <= position)
    {
        place.page = m_next_page - m_page.size() - m_header.size();
        place.next_page = m_next_page;
        place.position = page_position;
    }
    return place;
}

// Headers

static const char OPUS_HEADER[] = "OpusHead";
static const char OPUS_TAGS[] = "OpusTags";
static const char VORBIS_HEADER[] = "\x01vorbis";
static const char VORBIS_TAGS[] = "\x03vorbis";

static bool starts_with(const std::string &packet, const char *start)
{
    return packet.compare(0, strlen(start), start) == 0;
}

OpusHeader ReadOpusHeader(const std::string &packet)
{
    static const size_t OPUS_HEADER_SIZE = 19;
    static const size_t CHANNELS_OFFSET = 9;
    static const size_t SKIPPED_OFFSET = 10;
    static const size_t GAIN_OFFSET = 16;
    OpusHeader header = {0, 0, 0};
    if (packet.size() >= OPUS_HEADER_SIZE && starts_with(packet, OPUS_HEADER))
    {
        header.channels = (unsigned char)packet[CHANNELS_OFFSET];
        header.skipped_samples = read_number<unsigned short>(packet, SKIPPED_OFFSET);
        header.gain = read_number<short>(packet, GAIN_OFFSET);
    }
    return header;
}

bool IsVorbisHeader(const std::string &packet)
{
    return starts_with(packet, VORBIS_HEADER);
}

// Texts with their sizes in front: what wrote the file, then each tag
void ReadOggTags(const std::string &packet, SongTags &tags)
{
    if (!starts_with(packet, OPUS_TAGS) && !starts_with(packet, VORBIS_TAGS))
    {
        return;
    }
    static const size_t SIZE_SIZE = sizeof(unsigned int);
    const size_t start = starts_with(packet, OPUS_TAGS) ? strlen(OPUS_TAGS) : strlen(VORBIS_TAGS);
    const size_t writer_size = read_number<unsigned int>(packet, start);
    if (writer_size > packet.size())
    {
        return;
    }
    size_t at = start + SIZE_SIZE + writer_size;
    const unsigned int count = read_number<unsigned int>(packet, at);
    at += SIZE_SIZE;
    for (unsigned int i = 0; i < count && at + SIZE_SIZE <= packet.size(); i++)
    {
        const size_t size = read_number<unsigned int>(packet, at);
        at += SIZE_SIZE;
        if (size > packet.size() - at)
        {
            return;
        }
        ReadVorbisComment(packet.substr(at, size), tags);
        at += size;
    }
}
