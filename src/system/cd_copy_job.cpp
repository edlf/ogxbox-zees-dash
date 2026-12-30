#include "cd_copy_job.h"
#include "file_sink.h"
#include "flac_encoder.h"
#include "path_utils.h"
#include "sound_source.h"
#include "text_utils.h"
#include "translation.h"

static const DWORD PART_SECTORS = 16;

CdCopyJob::CdCopyJob(const std::vector<CdTrack> &tracks, const CdAlbum &album, const std::string &folder)
    : m_tracks(tracks), m_album(album), m_folder(folder), m_copied(0)
{
    for (size_t i = 0; i < tracks.size(); i++)
    {
        AddWork(CdTrackBytes(tracks[i]));
    }
}

void CdCopyJob::Run()
{
    bool ok = MakeFolders();
    for (size_t i = 0; i < m_tracks.size() && ok; i++)
    {
        SetStatus(FormatText(Translated("Track %d, %d of %d"), m_tracks[i].number, (int)i + 1, (int)m_tracks.size()));
        ok = Copy(m_tracks[i]);
        m_copied += ok ? 1 : 0;
    }
    for (size_t i = 0; i < m_new_folders.size() && m_copied == 0; i++)
    {
        RemoveEmptyFolder(m_new_folders[i]);
    }
}

bool CdCopyJob::MakeFolders()
{
    for (std::string folder = m_folder; !IsDriveRoot(folder) && !folder.empty() && !FolderExists(folder); folder = ParentPath(folder))
    {
        m_new_folders.push_back(folder);
    }
    for (size_t i = m_new_folders.size(); i > 0; i--)
    {
        if (!MakeFolder(m_new_folders[i - 1]))
        {
            return Fail(m_new_folders[i - 1], GetLastError());
        }
    }
    return true;
}

bool CdCopyJob::Copy(const CdTrack &track)
{
    const std::string path = JoinPath(m_folder, CdTrackFileName(track));
    if (WriteTrack(track, path))
    {
        return true;
    }
    RemoveFile(path);
    return false;
}

// False if it was cancelled too
bool CdCopyJob::WriteTrack(const CdTrack &track, const std::string &path)
{
    FileStream file;
    FileSink sink(file);
    FlacEncoder encoder(sink, m_album.TagsOf(track));
    CdTrackSource sound(track);
    std::vector<BYTE> part(PART_SECTORS * CD_SECTOR_SIZE);
    const std::string empty_header = encoder.Header();
    DWORD read = (DWORD)part.size();
    if (!file.Open(path, FileStream::WRITE_NEW) || !file.Write(empty_header.c_str(), (DWORD)empty_header.size()))
    {
        return Fail(path, GetLastError());
    }
    bool can_read = sound.Open();
    while (can_read && read > 0 && !IsCancelled())
    {
        can_read = sound.Read(&part[0], (DWORD)part.size(), read);
        if (can_read && !encoder.Write((const int16_t *)&part[0], read / sound.Format().nBlockAlign))
        {
            return Fail(path, GetLastError());
        }
        AddDone(read);
    }
    if (!can_read)
    {
        SetError(FormatText(Translated("Track %d can't be read. The disc may be scratched or dirty."), track.number));
        return false;
    }
    if (IsCancelled())
    {
        return false;
    }
    if (!encoder.Finish() || !file.Seek(0) || !file.Write(encoder.Header().c_str(), (DWORD)empty_header.size()) || !file.Close())
    {
        return Fail(path, GetLastError());
    }
    AddDone(1);
    return true;
}
