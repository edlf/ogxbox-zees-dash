#ifndef SONG_H_
#define SONG_H_

// No XDK headers

#include <string>
#include <vector>

// To play. name and album are for songs whose file doesn't say them, or empty.
struct Song
{
    std::string path;
    std::string name;
    std::string album;
};

// Without names
std::vector<Song> SongsOf(const std::vector<std::string> &paths);

#endif // SONG_H_
