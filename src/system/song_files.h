#ifndef SONG_FILES_H_
#define SONG_FILES_H_

#include "sound_source.h"
#include <string>

// For FilePane::ShowOnly()
extern const char SONG_EXTENSIONS[];
bool IsSong(const std::string &path);

// To play one, on any drive. The caller deletes it.
SoundSource *OpenSong(const std::string &path);

#endif // SONG_FILES_H_
