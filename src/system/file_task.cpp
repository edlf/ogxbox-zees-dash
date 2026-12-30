#include "file_task.h"
#include "fatx_names.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

FileTask::FileTask() : m_total(0), m_done(0), m_offers_new_names(false), m_accepts_new_names(false), m_new_names(0)
{
}

bool FileTask::Fail(const std::string &path, DWORD error)
{
    m_error = ShownPath(path) + ": " + DescribeFileError(error);
    return false;
}

bool FileTask::AskToGoOnAfterError()
{
    const bool goes_on = AskToGoOn(m_error);
    m_pace = TransferPace();
    return goes_on;
}

bool FileTask::ChangesNamesIn(const std::string &folder) const
{
    return m_offers_new_names && !IsUsbPath(folder);
}

std::vector<std::string> FileTask::NamesFor(const std::string &folder, const std::vector<std::string> &names) const
{
    return ChangesNamesIn(folder) ? MakeFatxNames(names) : names;
}

void FileTask::AddNewName(const std::string &old_name, const std::string &new_name)
{
    if (old_name == new_name)
    {
        return;
    }
    if (m_new_names == 0)
    {
        m_old_name = old_name;
        m_new_name = new_name;
    }
    m_new_names++;
}

void FileTask::AddWork(unsigned long long bytes)
{
    m_total += 1 + bytes;
}

void FileTask::AddDone(unsigned long long bytes)
{
    AddSkipped(bytes);
    if (m_pace.Add(bytes, GetTickCount()))
    {
        SetPace(DescribePace(m_pace.Speed(), (m_done < m_total) ? m_total - m_done : 0));
    }
}

void FileTask::AddSkipped(unsigned long long bytes)
{
    m_done += bytes;
    const int percent = (m_total == 0) ? 0 : (int)(m_done * 100 / m_total);
    SetPercent(percent > 100 ? 100 : percent);
}

void FileTask::SetTargetFolder(const std::string &folder)
{
    m_folder = folder;
    m_room = RoomTally(ReadDriveRoom(folder));
}

void FileTask::NeedRoom(const std::string &target, unsigned long long bytes)
{
    FileEntry old;
    m_room.Add(bytes);
    if (FindItem(target, old) && !old.is_folder)
    {
        m_room.AddReplaced(old.size);
    }
}

bool FileTask::HasRoom()
{
    if (m_room.Fits())
    {
        return true;
    }
    const std::string drive = DriveName(m_folder[0]) + ":";
    m_error = Say("There isn't enough room on %1. It takes %2, and %3 is free.", drive, FormatSize(m_room.Needed()), FormatSize(m_room.Free()));
    return false;
}
