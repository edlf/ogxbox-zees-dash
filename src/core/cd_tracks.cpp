#include "cd_tracks.h"

static const size_t TOC_HEADER_SIZE = 4;
static const size_t TOC_ENTRY_SIZE = 8;
static const unsigned char TOC_DATA_TRACK = 4;
static const unsigned char TOC_END_OF_DISC = 0xAA;
static const unsigned int SECTORS_BEFORE_FIRST = 150; // Times start 2 seconds before sector 0
// Between the last song and a data track after it: the end of one session and
// the start of the next
static const unsigned int SESSION_GAP = 11400;

struct TocEntry
{
    bool is_data;
    int number;
    unsigned int sector;
};

// Minutes, seconds and frames after an empty byte
static unsigned int sector_at(const unsigned char *time)
{
    const unsigned int sector = (time[1] * 60 + time[2]) * CD_SECTORS_PER_SECOND + time[3];
    return (sector < SECTORS_BEFORE_FIRST) ? 0 : sector - SECTORS_BEFORE_FIRST;
}

static TocEntry read_entry(const unsigned char *bytes)
{
    const TocEntry entry = {(bytes[1] & TOC_DATA_TRACK) != 0, bytes[2], sector_at(bytes + 4)};
    return entry;
}

std::vector<CdTrack> ParseCdTracks(const unsigned char *toc, size_t size)
{
    std::vector<CdTrack> tracks;
    const size_t used = (size < 2) ? 0 : (size_t)(toc[0] << 8 | toc[1]) + 2;
    const size_t end = (used < size) ? used : size;
    for (size_t at = TOC_HEADER_SIZE; at + 2 * TOC_ENTRY_SIZE <= end; at += TOC_ENTRY_SIZE)
    {
        const TocEntry entry = read_entry(toc + at);
        const TocEntry next = read_entry(toc + at + TOC_ENTRY_SIZE);
        if (entry.number == TOC_END_OF_DISC)
        {
            break;
        }
        const unsigned int length = (next.sector > entry.sector) ? next.sector - entry.sector : 0;
        const unsigned int gap = (next.is_data && next.number != TOC_END_OF_DISC && length > SESSION_GAP) ? SESSION_GAP : 0;
        if (!entry.is_data && length > 0)
        {
            const CdTrack track = {entry.number, entry.sector, length - gap};
            tracks.push_back(track);
        }
    }
    return tracks;
}

unsigned int CdTrackMilliseconds(const CdTrack &track)
{
    return (unsigned int)((unsigned long long)track.sector_count * 1000 / CD_SECTORS_PER_SECOND);
}

unsigned long long CdTrackBytes(const CdTrack &track)
{
    return (unsigned long long)track.sector_count * CD_SECTOR_SIZE;
}
