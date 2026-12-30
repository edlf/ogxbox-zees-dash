#ifndef CD_ALBUM_H_
#define CD_ALBUM_H_

// The names an audio CD's songs are saved with. The disc itself has none. No XDK headers.

#include "cd_tracks.h"
#include <string>
#include <vector>

// From "Artist - Album", or only an album
class CdAlbum
{
  public:
    explicit CdAlbum(const std::string &text);

    // For its folder, with what file names can't have replaced
    std::string FolderName() const;
    // For FlacEncoder, in UTF-8
    std::vector<std::string> TagsOf(const CdTrack &track) const;

  private:
    std::string m_text;
    std::string m_artist; // Empty if it isn't known
    std::string m_title;
};

// "Track 01.flac"
std::string CdTrackFileName(const CdTrack &track);

#endif // CD_ALBUM_H_
