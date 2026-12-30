#include "drive_formatter.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

static const LPCWSTR g_KindLabels[] = {L"FATX: an Xbox memory unit", L"FAT32: for PCs too", L"exFAT: for PCs, large files too"};
static const char *const g_KindNames[] = {"FATX", "FAT32", "exFAT"};
static const int KIND_COUNT = 3;

DriveFormatter::DriveFormatter(const FileManagerParts &parts, DriveReaders &readers)
    : m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_drives(parts.drives), m_readers(readers)
{
}

std::string DriveFormatter::WhyNot(char letter) const
{
    const std::string drive = DriveName(letter) + ":";
    const std::string letters = m_drives.MountedLetters() + m_drives.UnformattedLetters();
    if (letters.find(letter) == std::string::npos)
    {
        return Say("%1 isn't used. F and G are turned on and off in Settings, Console.", drive);
    }
    if (m_drives.CanFormat(letter))
    {
        return "";
    }
    const bool is_home = m_drives.DisplayPath(HOME_FOLDER)[0] == letter;
    return Say("%1 can't be formatted: %2",
               drive,
               is_home           ? Translated("the dashboard runs from it.")
               : (letter == 'D') ? Translated("it's the DVD drive.")
                                 : Translated("the console starts from it."));
}

bool DriveFormatter::ChooseKind(char letter, FormatKind &kind)
{
    const bool is_partition = !m_drives.External().IsExternal(letter);
    if (is_partition)
    {
        kind = FORMAT_FATX;
        return true;
    }
    static const bool enabled[KIND_COUNT] = {true, true, true};
    const ExternalDrive *drive = m_drives.External().Find(letter);
    const bool is_usb = (drive != NULL) && !drive->is_memory_unit;
    const MenuRequest menu = {L"Format as", g_KindLabels, enabled, KIND_COUNT, is_usb ? FORMAT_FAT32 : FORMAT_FATX, MENU_FOOTER_SUBMENU, NULL};
    const int choice = m_menus.Run(menu);
    if (choice < 0)
    {
        return false;
    }
    kind = (FormatKind)choice;
    return true;
}

bool DriveFormatter::Confirm(char letter, FormatKind kind)
{
    const std::string drive = DriveName(letter) + ":";
    const std::string name = m_drives.Describe(letter);
    const unsigned long long total = m_drives.Space(letter).total;
    const std::string size = (total > 0) ? "  " + FormatSize(total) : "";
    const std::string saves = (letter == 'E') ? std::string("\n") + Translated("That includes every game's saves, and the soundtracks.") : "";
    return m_dialogs.Ask(Say("Format %1", drive),
                         drive + "  " + name + size + "\n" + Say("Everything on it is deleted for good. It's formatted as %1.", g_KindNames[kind]) + saves,
                         "Format");
}

bool DriveFormatter::Ask(char letter, FormatKind &kind)
{
    const int version = m_drives.External().Version();
    if (!ChooseKind(letter, kind) || !Confirm(letter, kind))
    {
        return false;
    }
    const bool is_same = version == m_drives.External().Version();
    if (!is_same)
    {
        m_dialogs.TellError(DRIVES_CHANGED_PROBLEM);
    }
    return is_same;
}

void DriveFormatter::Run(char letter)
{
    FormatKind kind;
    if (Ask(letter, kind) && Format(letter, kind))
    {
        m_dialogs.Tell(Say("Format %1:", DriveName(letter)), "It's formatted, and empty.");
    }
}

bool DriveFormatter::Format(char letter, FormatKind kind)
{
    const std::string drive = DriveName(letter) + ":";
    ReleasedDrive released;
    m_readers.StopReadingDrives();
    if (!m_drives.Release(letter, released))
    {
        m_dialogs.TellError(Say("%1 isn't there any more.", drive));
        return false;
    }
    FormatJob job(released, kind);
    m_dialogs.RunProgress(job, Say("Formatting %1", drive));
    m_drives.Remount(released);
    if (!job.Error().empty())
    {
        m_dialogs.TellError(job.Error());
    }
    return job.Error().empty();
}
