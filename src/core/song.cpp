#include "song.h"

std::vector<Song> SongsOf(const std::vector<std::string> &paths)
{
    std::vector<Song> songs;
    for (size_t i = 0; i < paths.size(); i++)
    {
        const Song song = {paths[i], "", ""};
        songs.push_back(song);
    }
    return songs;
}
