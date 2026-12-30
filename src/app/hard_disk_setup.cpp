#include "hard_disk_setup.h"
#include "array_length.h"
#include "file_jobs.h"
#include "files.h"
#include "path_utils.h"
#include "translation.h"

static const char TITLE[] = "Prepare the hard disk";

// The folder on the disc with what goes to a drive, empty if there is none
static std::string image_folder(char letter)
{
    static const char *const endings[] = {"Drive", "Backup"};
    for (int i = 0; i < (int)ArrayLength(endings); i++)
    {
        const std::string folder = std::string("D:\\") + letter + endings[i];
        if (FolderExists(folder))
        {
            return folder;
        }
    }
    return "";
}

// "C, E, X"
static std::string list_drives(const std::string &letters)
{
    std::string list = letters.substr(0, 1);
    for (size_t i = 1; i < letters.size(); i++)
    {
        list += std::string(", ") + letters[i];
    }
    return list;
}

HardDiskSetup::HardDiskSetup(DialogPresenter &dialogs, Drives &drives, DriveFormatter &formatter) : m_dialogs(dialogs), m_drives(drives), m_formatter(formatter)
{
}

ActionResult HardDiskSetup::Run()
{
    static const char WARNING[] = "This deletes everything on the hard disk: the Xbox dashboard, games and all their saves. Then it's filled from this disc.";
    if (!m_drives.RunsFromDvd())
    {
        return ReportProblem(m_dialogs, "This only works when the dashboard is started from a disc.");
    }
    if (!m_dialogs.Ask(TITLE, WARNING, "Continue"))
    {
        return RESULT_DECLINED;
    }
    std::string letters = "CEXYZ";
    letters += WantsExtraDrive('F') ? "F" : "";
    letters += WantsExtraDrive('G') ? "G" : "";
    if (!m_dialogs.Ask(TITLE,
                       Say("Last question: these drives are deleted for good now: %1. Don't turn the console off until it's done.", list_drives(letters)),
                       "Delete"))
    {
        return RESULT_DECLINED;
    }
    if (!FormatAll(letters) || !FillAll(letters) || !AddMissingPrograms())
    {
        return RESULT_FAILED;
    }
    m_dialogs.Tell(TITLE, "The hard disk is ready. Take the disc out before you restart the console.");
    return RESULT_DONE;
}

bool HardDiskSetup::WantsExtraDrive(char letter)
{
    const std::string drive = std::string(1, letter) + ":";
    return m_drives.CanFormat(letter) && m_dialogs.Ask(TITLE, Say("Drive %1 is there too. Format it as well? Cancel leaves it as it is.", drive), "Format");
}

bool HardDiskSetup::FormatAll(const std::string &letters)
{
    for (size_t i = 0; i < letters.size(); i++)
    {
        if (!m_formatter.Format(letters[i], FORMAT_FATX))
        {
            return false;
        }
    }
    return true;
}

bool HardDiskSetup::FillAll(const std::string &letters)
{
    for (size_t i = 0; i < letters.size(); i++)
    {
        if (!FillDrive(letters[i]))
        {
            return false;
        }
    }
    // Games expect them
    MakeFolder("E:\\TDATA");
    MakeFolder("E:\\UDATA");
    return true;
}

bool HardDiskSetup::FillDrive(char letter)
{
    const std::string folder = image_folder(letter);
    std::vector<FileEntry> entries;
    if (folder.empty())
    {
        return true;
    }
    if (!ListFolder(folder, entries))
    {
        m_dialogs.TellError(folder + ": " + DescribeFileError(GetLastError()));
        return false;
    }
    std::vector<std::string> sources;
    for (size_t i = 0; i < entries.size(); i++)
    {
        sources.push_back(JoinPath(folder, entries[i].name));
    }
    const std::string drive = std::string(1, letter) + ":\\";
    FileJob job(FileJob::COPY, sources, drive);
    return RunJob(job, Say("Filling %1", drive));
}

// What the console starts first. This dashboard, if the disc has no others.
bool HardDiskSetup::AddMissingPrograms()
{
    static const char *const programs[] = {"evoxdash.xbe", "xboxdash.xbe"};
    const std::string dashboard = JoinPath(HOME_FOLDER, Drives::HomeProgram());
    for (int i = 0; i < (int)ArrayLength(programs); i++)
    {
        if (FileExists(std::string("C:\\") + programs[i]))
        {
            continue;
        }
        FileJob job(FileJob::COPY, std::vector<std::string>(1, dashboard), "C:\\");
        job.SetTargetNames(std::vector<std::string>(1, programs[i]));
        if (!RunJob(job, Say("Copying %1", programs[i])))
        {
            return false;
        }
    }
    return true;
}

bool HardDiskSetup::RunJob(FileTask &job, const std::string &title)
{
    m_dialogs.RunProgress(job, title);
    const std::string problem = job.IsCancelled() ? Translated("It was cancelled.") : job.Error();
    return ReportProblem(m_dialogs, problem.empty() ? "" : Say("%1 The hard disk isn't ready: do it again.", problem)) == RESULT_DONE;
}
