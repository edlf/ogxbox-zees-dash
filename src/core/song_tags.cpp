#include "song_tags.h"
#include "file_names.h"
#include "text_utils.h"
#include <string.h>

static void set_tag(std::string &tag, const std::string &value)
{
    const std::string text = Trim(value.substr(0, value.find('\0')));
    if (!text.empty())
    {
        tag = text;
    }
}

static unsigned int read_number(const unsigned char *bytes, int count, int bits_each)
{
    unsigned int number = 0;
    for (int i = 0; i < count; i++)
    {
        number = number << bits_each | bytes[i];
    }
    return number;
}

// Characters outside Latin-1 become '?'
static std::string from_utf16(const unsigned char *bytes, size_t size, bool high_first)
{
    std::string text;
    for (size_t i = 0; i + 1 < size; i += 2)
    {
        const unsigned int character = bytes[high_first ? i : i + 1] << 8 | bytes[high_first ? i + 1 : i];
        text += (character < 0x100) ? (char)character : '?';
    }
    return text;
}

// ID3v2

static const size_t ID3_HEADER_SIZE = 10;
static const unsigned char ID3_UNSYNCHRONIZED = 0x80; // A zero after every 0xFF
static const unsigned char ID3_EXTENDED_HEADER = 0x40;
static const unsigned char ID3_FRAME_UNSYNCHRONIZED = 0x02;

static std::string synchronize(const std::string &data)
{
    std::string text;
    for (size_t i = 0; i < data.size(); i++)
    {
        const bool is_extra = data[i] == '\0' && i > 0 && data[i - 1] == '\xFF';
        text += is_extra ? std::string() : std::string(1, data[i]);
    }
    return text;
}

// Its first byte says how it's encoded
static std::string read_id3_text(const std::string &frame)
{
    enum
    {
        ENCODING_LATIN1,
        ENCODING_UTF16,
        ENCODING_UTF16_HIGH_FIRST,
        ENCODING_UTF8
    };
    if (frame.empty())
    {
        return "";
    }
    const std::string text = frame.substr(1);
    const unsigned char *bytes = (const unsigned char *)text.c_str();
    const bool has_mark = text.size() >= 2 && (bytes[0] ^ bytes[1]) == (0xFE ^ 0xFF);
    const size_t start = has_mark ? 2 : 0;
    bool exact;
    switch (frame[0])
    {
    case ENCODING_UTF16:
        return from_utf16(bytes + start, text.size() - start, has_mark && bytes[0] == 0xFE);
    case ENCODING_UTF16_HIGH_FIRST:
        return from_utf16(bytes + start, text.size() - start, true);
    case ENCODING_UTF8:
        return Utf8ToLatin1(text, exact);
    default:
        return text;
    }
}

static void set_id3_frame(const std::string &name, const std::string &frame, SongTags &tags)
{
    if (name == "TIT2" || name == "TT2")
    {
        set_tag(tags.title, read_id3_text(frame));
    }
    else if (name == "TPE1" || name == "TP1")
    {
        set_tag(tags.artist, read_id3_text(frame));
    }
    else if (name == "TALB" || name == "TAL")
    {
        set_tag(tags.album, read_id3_text(frame));
    }
}

// Names and sizes got longer with 2.3, and 2.4 has 7 bits in each byte of a size
static void read_id3_frames(const std::string &data, int version, SongTags &tags)
{
    const size_t name_size = (version == 2) ? 3 : 4;
    const size_t header_size = (version == 2) ? 6 : 10;
    size_t at = 0;
    while (at + header_size <= data.size() && data[at] != '\0')
    {
        const unsigned char *header = (const unsigned char *)data.c_str() + at;
        const size_t size = read_number(header + name_size, (int)name_size, version == 4 ? 7 : 8);
        at += header_size;
        if (size > data.size() - at)
        {
            return;
        }
        const std::string frame = data.substr(at, size);
        const bool is_unsynchronized = version == 4 && (header[header_size - 1] & ID3_FRAME_UNSYNCHRONIZED) != 0;
        set_id3_frame(std::string((const char *)header, name_size), is_unsynchronized ? synchronize(frame) : frame, tags);
        at += size;
    }
}

void ReadId3v2(const unsigned char *data, size_t size, SongTags &tags)
{
    if (size < ID3_HEADER_SIZE || memcmp(data, "ID3", 3) != 0)
    {
        return;
    }
    const int version = data[3];
    const unsigned char flags = data[5];
    std::string frames((const char *)data + ID3_HEADER_SIZE, size - ID3_HEADER_SIZE);
    if (version < 4 && (flags & ID3_UNSYNCHRONIZED) != 0)
    {
        frames = synchronize(frames);
    }
    if (version > 2 && (flags & ID3_EXTENDED_HEADER) != 0 && frames.size() >= 4)
    {
        // Only 2.4 counts the size itself
        const unsigned char *start = (const unsigned char *)frames.c_str();
        const size_t extended = (version == 4) ? read_number(start, 4, 7) : read_number(start, 4, 8) + 4;
        frames.erase(0, extended);
    }
    read_id3_frames(frames, version, tags);
}

void ReadId3v1(const unsigned char *data, size_t size, SongTags &tags)
{
    static const size_t TAG_SIZE = 128;
    static const size_t TITLE_OFFSET = 3;
    static const size_t ARTIST_OFFSET = 33;
    static const size_t ALBUM_OFFSET = 63;
    static const size_t TEXT_SIZE = 30;
    if (size < TAG_SIZE || memcmp(data, "TAG", 3) != 0)
    {
        return;
    }
    const std::string text((const char *)data, TAG_SIZE);
    set_tag(tags.title, text.substr(TITLE_OFFSET, TEXT_SIZE));
    set_tag(tags.artist, text.substr(ARTIST_OFFSET, TEXT_SIZE));
    set_tag(tags.album, text.substr(ALBUM_OFFSET, TEXT_SIZE));
}

unsigned int Mp3Bitrate(const unsigned char *frame)
{
    static const unsigned short full_rates[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
    static const unsigned short low_rates[16] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0};
    const bool is_mpeg1 = (frame[1] & 0x18) == 0x18;
    return (is_mpeg1 ? full_rates : low_rates)[frame[2] >> 4];
}

void ReadVorbisComment(const std::string &tag, SongTags &tags)
{
    const size_t separator = tag.find('=');
    if (separator == std::string::npos)
    {
        return;
    }
    // Others can be whole pictures
    const std::string name = ToLower(tag.substr(0, separator));
    std::string *const known = (name == "title") ? &tags.title : (name == "artist") ? &tags.artist : (name == "album") ? &tags.album : NULL;
    if (known != NULL)
    {
        bool exact;
        set_tag(*known, Utf8ToLatin1(tag.substr(separator + 1), exact));
    }
}

// WMA: objects with a GUID and a size, little-endian

static const size_t WMA_GUID_SIZE = 16;
static const size_t WMA_OBJECT_HEADER_SIZE = 24;
static const size_t WMA_FILE_HEADER_SIZE = 30;    // With how many objects there are in it
static const size_t WMA_LARGEST_HEADER = 1 << 20; // Pictures can be in it
static const unsigned char WMA_FILE_GUID[] = {0x30, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11, 0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C};
static const unsigned char WMA_TEXT_GUID[] = {0x33, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11, 0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C};
static const unsigned char WMA_MORE_TEXTS_GUID[] = {0x40, 0xA4, 0xD0, 0xD2, 0x07, 0xE3, 0xD2, 0x11, 0x97, 0xF0, 0x00, 0xA0, 0xC9, 0x5E, 0xA8, 0x50};
static const unsigned char WMA_LENGTH_GUID[] = {0xA1, 0xDC, 0xAB, 0x8C, 0x47, 0xA9, 0xCF, 0x11, 0x8E, 0xE4, 0x00, 0xC0, 0x0C, 0x20, 0x53, 0x65};

template <typename Number> static Number get(const std::string &data, size_t offset)
{
    Number number = 0;
    if (offset + sizeof(number) <= data.size())
    {
        memcpy(&number, data.c_str() + offset, sizeof(number));
    }
    return number;
}

// Title, artist and three others: their sizes, then their texts
static void read_wma_texts(const std::string &object, SongTags &tags)
{
    static const size_t TEXTS_OFFSET = WMA_OBJECT_HEADER_SIZE + 5 * sizeof(unsigned short);
    const size_t title_size = get<unsigned short>(object, WMA_OBJECT_HEADER_SIZE);
    const size_t artist_size = get<unsigned short>(object, WMA_OBJECT_HEADER_SIZE + sizeof(unsigned short));
    if (TEXTS_OFFSET + title_size + artist_size <= object.size())
    {
        const unsigned char *texts = (const unsigned char *)object.c_str() + TEXTS_OFFSET;
        set_tag(tags.title, from_utf16(texts, title_size, false));
        set_tag(tags.artist, from_utf16(texts + title_size, artist_size, false));
    }
}

// Names and values of any kind
static void read_more_wma_texts(const std::string &object, SongTags &tags)
{
    static const unsigned short KIND_TEXT = 0;
    const unsigned char *bytes = (const unsigned char *)object.c_str();
    const int count = get<unsigned short>(object, WMA_OBJECT_HEADER_SIZE);
    size_t at = WMA_OBJECT_HEADER_SIZE + sizeof(unsigned short);
    for (int i = 0; i < count; i++)
    {
        const size_t name_at = at + sizeof(unsigned short);
        const size_t kind_at = name_at + get<unsigned short>(object, at);
        const size_t value_at = kind_at + 2 * sizeof(unsigned short);
        const size_t value_size = get<unsigned short>(object, kind_at + sizeof(unsigned short));
        if (value_at + value_size > object.size())
        {
            return;
        }
        // Both end with a zero
        const std::string name = from_utf16(bytes + name_at, kind_at - name_at, false);
        if (get<unsigned short>(object, kind_at) == KIND_TEXT && strcmp(name.c_str(), "WM/AlbumTitle") == 0)
        {
            set_tag(tags.album, from_utf16(bytes + value_at, value_size, false));
        }
        at = value_at + value_size;
    }
}

// It counts what is read ahead too
static unsigned int read_wma_length(const std::string &object)
{
    static const size_t LENGTH_OFFSET = 64;
    static const size_t READ_AHEAD_OFFSET = 80;
    static const unsigned int UNITS_PER_MS = 10000;
    const unsigned long long length = get<unsigned long long>(object, LENGTH_OFFSET) / UNITS_PER_MS;
    const unsigned long long read_ahead = get<unsigned long long>(object, READ_AHEAD_OFFSET);
    return (length > read_ahead) ? (unsigned int)(length - read_ahead) : 0;
}

WmaHeader ReadWmaHeader(ByteSource &file)
{
    WmaHeader header;
    header.milliseconds = 0;
    std::string data(WMA_FILE_HEADER_SIZE, '\0');
    if (!file.Read(0, &data[0], data.size()) || memcmp(data.c_str(), WMA_FILE_GUID, WMA_GUID_SIZE) != 0)
    {
        return header;
    }
    const unsigned long long size = get<unsigned long long>(data, WMA_GUID_SIZE);
    if (size < WMA_FILE_HEADER_SIZE || size > WMA_LARGEST_HEADER)
    {
        return header;
    }
    data.resize((size_t)size);
    if (!file.Read(0, &data[0], data.size()))
    {
        return header;
    }
    size_t at = WMA_FILE_HEADER_SIZE;
    while (at + WMA_OBJECT_HEADER_SIZE <= data.size())
    {
        const unsigned long long object_size = get<unsigned long long>(data, at + WMA_GUID_SIZE);
        if (object_size < WMA_OBJECT_HEADER_SIZE || object_size > data.size() - at)
        {
            break;
        }
        const std::string object = data.substr(at, (size_t)object_size);
        if (memcmp(object.c_str(), WMA_TEXT_GUID, WMA_GUID_SIZE) == 0)
        {
            read_wma_texts(object, header.tags);
        }
        else if (memcmp(object.c_str(), WMA_MORE_TEXTS_GUID, WMA_GUID_SIZE) == 0)
        {
            read_more_wma_texts(object, header.tags);
        }
        else if (memcmp(object.c_str(), WMA_LENGTH_GUID, WMA_GUID_SIZE) == 0)
        {
            header.milliseconds = read_wma_length(object);
        }
        at += (size_t)object_size;
    }
    return header;
}
