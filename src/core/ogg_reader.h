#ifndef OGG_READER_H_
#define OGG_READER_H_

// The first stream of an .ogg, .oga or .opus file. No XDK headers.

#include "byte_stream.h"
#include <string>

struct SongTags;

// Where some samples are in the file
struct OggPlace
{
    unsigned long long page;      // The last one that ends before them
    unsigned long long next_page;
    unsigned long long position;  // The samples up to the page's end
};

class OggReader
{
  public:
    // file has to stay
    explicit OggReader(ByteSource &file);

    // False at the end. Very large ones, with pictures in them, are cut.
    bool NextPacket(std::string &packet);
    // To seek: the place just before that many samples. After the first packet. The
    // next packet is another one then.
    OggPlace FindPlace(unsigned long long position);
    // The next packet is the first that starts on the page, or after it
    void GoTo(unsigned long long page);
    // The samples up to the end, 0 if it isn't known. After the first packet.
    unsigned long long EndPosition() const;

  private:
    // The stream's next page, past damage. False if there is none.
    bool NextPage();
    void ForgetPage();
    // The header at an offset, if there is one
    bool ReadHeader(unsigned long long offset);
    bool FindHeader();
    // The next page where a packet ends, and how many samples there are up to its end
    bool NextPosition(unsigned long long &position);
    void SkipPacketEnd();
    void TakePart(std::string &packet, size_t size);

    ByteSource &m_file;
    unsigned long long m_next_page;
    std::string m_header;
    std::string m_page;
    unsigned int m_stream;
    unsigned int m_page_number;
    bool m_has_stream;
    bool m_starts_in_packet;
    bool m_is_last_page;
    size_t m_segment;  // The next one of m_page
    size_t m_position; // In m_page
};

// The first packet of an .opus file
struct OpusHeader
{
    unsigned int channels; // 0 if it isn't one
    unsigned int skipped_samples; // At the start, not to be heard
    int gain; // In 1/256 dB
};
OpusHeader ReadOpusHeader(const std::string &packet);
bool IsVorbisHeader(const std::string &packet);

// The second packet, of .opus and Vorbis files. Only what it has is changed in tags.
void ReadOggTags(const std::string &packet, SongTags &tags);

#endif // OGG_READER_H_
