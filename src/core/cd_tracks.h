#ifndef CD_TRACKS_H_
#define CD_TRACKS_H_

// An audio CD's table of contents. No XDK headers.

#include <stddef.h>
#include <vector>

const unsigned int CD_SECTOR_SIZE = 2352; // Of sound
const unsigned int CD_SECTORS_PER_SECOND = 75;

struct CdTrack
{
    int number; // As on the cover
    unsigned int first_sector;
    unsigned int sector_count;
};

// The songs, without data tracks, from what the drive answers to READ TOC
std::vector<CdTrack> ParseCdTracks(const unsigned char *toc, size_t size);
unsigned int CdTrackMilliseconds(const CdTrack &track);
// Of sound
unsigned long long CdTrackBytes(const CdTrack &track);

#endif // CD_TRACKS_H_
