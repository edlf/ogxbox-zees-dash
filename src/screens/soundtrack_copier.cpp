#include "soundtrack_copier.h"
#include "file_jobs.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "soundtrack_files.h"
#include "text_utils.h"
#include "translation.h"

SoundtrackCopier::SoundtrackCopier(DialogPresenter &dialogs, MenuRunner &menus, Keyboard &keyboard) : m_dialogs(dialogs), m_menus(menus), m_keyboard(keyboard)
{
}

bool SoundtrackCopier::AddNew(SoundtrackDb &db, unsigned int &id)
{
    const KeyboardRequest request = {"Name of the soundtrack", FreeSoundtrackName(db.List()), SOUNDTRACK_NAME_MAX, false};
    std::string name;
    if (!m_keyboard.Run(request, name) || Trim(name).empty())
    {
        return false;
    }
    if (!db.AddSoundtrack(Trim(name), id))
    {
        m_dialogs.TellError("There is no room for another soundtrack.");
        return false;
    }
    return true;
}

bool SoundtrackCopier::ChooseTarget(SoundtrackDb &db, const Soundtrack &source, unsigned int &id)
{
    const std::vector<Soundtrack> soundtracks = db.List();
    std::vector<unsigned int> ids;
    SettingLabels labels;
    labels.Add("New soundtrack...");
    for (size_t i = 0; i < soundtracks.size(); i++)
    {
        if (soundtracks[i].id != source.id)
        {
            labels.Add(soundtracks[i].name);
            ids.push_back(soundtracks[i].id);
        }
    }
    const int choice = labels.Run(m_menus, L"Copy to", 0, MENU_FOOTER_SUBMENU);
    if (choice <= 0)
    {
        return choice == 0 && AddNew(db, id);
    }
    id = ids[choice - 1];
    return true;
}

// All of them, or none
bool SoundtrackCopier::CopyFiles(const std::vector<std::string> &sources, const std::vector<std::string> &targets)
{
    const std::string folder = ParentPath(targets[0]);
    if (!FolderExists(folder) && !MakeFolder(folder))
    {
        m_dialogs.TellError(DescribeFileError(GetLastError()));
        return false;
    }
    std::vector<std::string> names;
    for (size_t i = 0; i < targets.size(); i++)
    {
        names.push_back(FileNameOf(targets[i]));
    }
    FileJob job(FileJob::COPY, sources, folder);
    job.SetTargetNames(names);
    m_dialogs.RunProgress(job, "Copying songs");
    if (job.Error().empty() && !job.IsCancelled())
    {
        return true;
    }
    if (!job.Error().empty())
    {
        m_dialogs.TellError(job.Error());
    }
    RemoveCopies(targets);
    return false;
}

// The folder stays if there is something else in it
void SoundtrackCopier::RemoveCopies(const std::vector<std::string> &copies)
{
    for (size_t i = 0; i < copies.size(); i++)
    {
        RemoveFile(copies[i]);
    }
    RemoveEmptyFolder(ParentPath(copies[0]));
}

bool SoundtrackCopier::Run(SoundtrackDb &db, const Soundtrack &source, const std::vector<SoundtrackSong> &songs)
{
    SoundtrackDb changed = db;
    unsigned int target = 0;
    if (!ChooseTarget(changed, source, target))
    {
        return false;
    }
    std::vector<std::string> sources;
    std::vector<std::string> targets;
    for (size_t i = 0; i < songs.size(); i++)
    {
        unsigned int id = 0;
        if (!changed.AddSong(target, songs[i], id))
        {
            m_dialogs.TellError("There is no room for that many songs in the soundtrack.");
            return false;
        }
        sources.push_back(SoundtrackSongPath(source.id, songs[i].id));
        targets.push_back(SoundtrackSongPath(target, id));
    }
    if (!CopyFiles(sources, targets))
    {
        return false;
    }
    if (!SaveSoundtracks(changed))
    {
        const DWORD error = GetLastError();
        RemoveCopies(targets);
        m_dialogs.TellError(Say("The list of soundtracks can't be saved. %1", DescribeFileError(error)));
        return false;
    }
    db = changed;
    return true;
}
