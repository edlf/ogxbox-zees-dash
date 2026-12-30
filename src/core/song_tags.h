#ifndef SONG_TAGS_H_
#define SONG_TAGS_H_

// What a song's file says about it. No XDK headers.

#include "byte_stream.h"
#include <string>

struct SongTags
{
    std::string title; // Latin-1, empty if there is none
    std::string artist;
    std::string album;
};

// Only what they have is changed in tags

// A whole tag of an .mp3 file, from "ID3" on
void ReadId3v2(const unsigned char *data, size_t size, SongTags &tags);
// The older one at the end, from "TAG" on
void ReadId3v1(const unsigned char *data, size_t size, SongTags &tags);
// "TITLE=...", UTF-8, of .flac, .ogg and .opus files
void ReadVorbisComment(const std::string &tag, SongTags &tags);

// Kilobits per second of an .mp3 file, from one frame's first 4 bytes. 0 if it doesn't say.
unsigned int Mp3Bitrate(const unsigned char *frame);

struct WmaHeader
{
    SongTags tags;
    unsigned int milliseconds; // 0 if it isn't known
};
WmaHeader ReadWmaHeader(ByteSource &file);

#endif // SONG_TAGS_H_
