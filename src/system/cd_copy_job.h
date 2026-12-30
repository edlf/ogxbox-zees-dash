#ifndef CD_COPY_JOB_H_
#define CD_COPY_JOB_H_

#include "cd_album.h"
#include "file_task.h"

// Copies an audio CD's tracks to FLAC files. Those that were finished stay if
// it fails or is cancelled.
class CdCopyJob : public FileTask
{
  public:
    // folder is made if it isn't there
    CdCopyJob(const std::vector<CdTrack> &tracks, const CdAlbum &album, const std::string &folder);
    void Run();
    bool IsCopying() const
    {
        return true;
    }
    int CopiedCount() const
    {
        return m_copied;
    }

  private:
    bool MakeFolders();
    bool Copy(const CdTrack &track);
    bool WriteTrack(const CdTrack &track, const std::string &path);

    const std::vector<CdTrack> m_tracks;
    const CdAlbum m_album;
    const std::string m_folder;
    std::vector<std::string> m_new_folders; // The innermost first
    int m_copied;
};

#endif // CD_COPY_JOB_H_
