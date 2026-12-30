#ifndef SOUNDTRACK_FILES_H_
#define SOUNDTRACK_FILES_H_

// The console's soundtracks on the hard disk

#include "song.h"
#include "soundtrack_db.h"

std::string SoundtrackFolder(unsigned int soundtrack);
std::string SoundtrackSongPath(unsigned int soundtrack, unsigned int song);
// Without a list yet db is empty. False if there is one that can't be read or is damaged.
bool LoadSoundtracks(SoundtrackDb &db);
// False if it can't be written, with GetLastError()'s code
bool SaveSoundtracks(const SoundtrackDb &db);
// Of all soundtracks, one after the other
std::vector<Song> ListSoundtrackSongs();

#endif // SOUNDTRACK_FILES_H_
