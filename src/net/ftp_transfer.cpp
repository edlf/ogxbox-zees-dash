#include "ftp_transfer.h"
#include "fatx_names.h"
#include "ftp_boost_upload.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

FtpTransfer::FtpTransfer(FtpClient &client, const std::vector<QueuedTransfer> &queue)
    : FtpTask(client), m_queue(queue), m_file_count(0), m_moved(0), m_moving_ms(0), m_start_tick(0), m_start_moved(0)
{
}

bool FtpTransfer::RunOnClient()
{
    std::vector<Steps> all_steps(m_queue.size());
    std::vector<bool> is_measured(m_queue.size());
    SetStatus(Translated("Counting files"));
    for (size_t i = 0; i < m_queue.size() && !IsCancelled(); i++)
    {
        is_measured[i] = Measure(m_queue[i], all_steps[i]);
    }
    if (!IsCancelled() && !HasRoomForAll(all_steps))
    {
        m_unfinished = m_queue;
        return true;
    }
    for (size_t i = 0; i < m_queue.size(); i++)
    {
        if (IsCancelled() || !is_measured[i] || !RunItem(all_steps[i]))
        {
            m_unfinished.push_back(m_queue[i]);
        }
    }
    SetError(m_problem);
    return true;
}

bool FtpTransfer::HasRoomForAll(const std::vector<Steps> &all_steps)
{
    std::string drives;
    for (size_t i = 0; i < m_queue.size(); i++)
    {
        const char drive = m_queue[i].target[0];
        if (!m_queue[i].is_upload && drives.find(drive) == std::string::npos)
        {
            drives += drive;
        }
    }
    bool has_room = true;
    for (size_t i = 0; i < drives.size() && has_room; i++)
    {
        has_room = HasRoomOn(drives[i], all_steps);
    }
    return has_room;
}

bool FtpTransfer::HasRoomOn(char drive, const std::vector<Steps> &all_steps)
{
    SetTargetFolder(std::string(1, drive) + ":\\");
    for (size_t i = 0; i < all_steps.size(); i++)
    {
        for (size_t j = 0; j < all_steps[i].size(); j++)
        {
            const QueuedTransfer &step = all_steps[i][j];
            if (!step.is_upload && !step.is_folder && step.target[0] == drive)
            {
                NeedRoom(step.target, step.size);
            }
        }
    }
    return HasRoom();
}

bool FtpTransfer::FailHere(const std::string &path)
{
    if (m_problem.empty() && !IsCancelled())
    {
        m_problem = path + ": " + (Error().empty() ? m_client.Problem() : Error());
    }
    SetError("");
    return false;
}

bool FtpTransfer::ListItems(const QueuedTransfer &folder, std::vector<FileEntry> &entries)
{
    if (!folder.is_upload)
    {
        return m_client.ListFolder(folder.source, entries);
    }
    if (!::ListFolder(folder.source, entries))
    {
        SetError(DescribeFileError(GetLastError()));
        return false;
    }
    return true;
}

std::vector<std::string> FtpTransfer::TargetNames(const std::vector<FileEntry> &entries, const QueuedTransfer &folder)
{
    std::vector<std::string> names;
    for (size_t i = 0; i < entries.size(); i++)
    {
        names.push_back(entries[i].name);
    }
    // USB drives hold names the hard disk can't
    const bool are_kept = folder.is_upload || IsUsbPath(folder.target);
    return are_kept ? names : MakeFatxNames(names);
}

bool FtpTransfer::Measure(const QueuedTransfer &item, Steps &steps)
{
    std::vector<FileEntry> entries;
    AddWork(item.size);
    steps.push_back(item);
    if (item.is_folder && !ListItems(item, entries))
    {
        // A link that can't be opened may be to a file
        steps.back().is_folder = !item.is_link;
        return item.is_link || FailHere(ShownPath(item.source));
    }
    const std::vector<std::string> names = TargetNames(entries, item);
    bool is_measured = true;
    for (size_t i = 0; i < entries.size() && is_measured && !IsCancelled(); i++)
    {
        QueuedTransfer inside = item;
        // A link's folder can have the link in it, without an end
        inside.is_folder = entries[i].is_folder && !entries[i].is_link;
        inside.is_link = false;
        inside.size = entries[i].size;
        inside.source = item.is_upload ? JoinPath(item.source, entries[i].name) : JoinFtpPath(item.source, entries[i].name);
        inside.target = item.is_upload ? JoinFtpPath(item.target, names[i]) : JoinPath(item.target, names[i]);
        is_measured = Measure(inside, steps);
    }
    return is_measured;
}

bool FtpTransfer::RunItem(const Steps &steps)
{
    bool is_done = false;
    if (steps[0].is_folder && steps[0].is_upload && m_client.CanBoost() && Boost(steps, is_done))
    {
        return is_done;
    }
    return RunSteps(steps);
}

bool FtpTransfer::Boost(const Steps &steps, bool &is_done)
{
    FtpBoostUpload boost(m_client, *this);
    StartTiming(FileNameOf(steps[0].source));
    is_done = boost.Run(steps);
    m_moving_ms += GetTickCount() - m_start_tick;
    m_file_count += boost.SentCount();
    m_damaged.insert(m_damaged.end(), boost.Damaged().begin(), boost.Damaged().end());
    if (boost.IsStarted() && !is_done)
    {
        SetError(boost.Problem());
        FailHere(ShownPath(steps[0].source));
    }
    AddDone(boost.IsStarted() ? steps.size() : 0);
    return boost.IsStarted();
}

bool FtpTransfer::RunSteps(const Steps &steps)
{
    bool all_done = true;
    for (size_t i = 0; i < steps.size() && !IsCancelled(); i++)
    {
        const bool is_done = RunStep(steps[i]) || FailHere(ShownPath(steps[i].source));
        // The files in a folder that can't be made fail as well
        if (!is_done && steps[i].is_folder)
        {
            return false;
        }
        all_done = all_done && is_done;
        AddDone(1);
    }
    return all_done && !IsCancelled();
}

bool FtpTransfer::RunStep(const QueuedTransfer &step)
{
    if (step.is_folder)
    {
        return step.is_upload ? MakeRemoteFolder(step.target) : MakeLocalFolder(step.target);
    }
    StartTiming(step.is_upload ? FileNameOf(step.source) : FtpFileName(step.source));
    const bool is_done = step.is_upload ? Upload(step) : Download(step);
    m_moving_ms += GetTickCount() - m_start_tick;
    m_file_count += is_done ? 1 : 0;
    return is_done;
}

bool FtpTransfer::MakeRemoteFolder(const std::string &path)
{
    // It may exist, which servers don't tell in the same way
    return m_client.Execute("MKD " + path) || m_client.Execute("CWD " + path);
}

bool FtpTransfer::MakeLocalFolder(const std::string &path)
{
    if (FolderExists(path) || MakeFolder(path))
    {
        return true;
    }
    SetError(DescribeFileError(GetLastError()));
    return false;
}

bool FtpTransfer::Download(const QueuedTransfer &step)
{
    SetError(WhyNotStorable(step.target, step.size));
    return Error().empty() && m_client.Download(step.source, step.target);
}

bool FtpTransfer::Upload(const QueuedTransfer &step)
{
    FileStream file;
    if (!file.Open(step.source, FileStream::READ))
    {
        SetError(DescribeFileError(GetLastError()));
        return false;
    }
    const bool is_sent = m_client.Upload(file, step.target);
    // Without that the server may still have the old file
    const bool has_begun = m_moved > m_start_moved;
    if (!is_sent && has_begun)
    {
        m_damaged.push_back(step.target);
    }
    return is_sent;
}

void FtpTransfer::OnMoved(DWORD bytes)
{
    FtpTask::OnMoved(bytes);
    m_moved += bytes;
}

static std::string describe_speed(unsigned long long bytes, DWORD milliseconds)
{
    return FormatSize(milliseconds == 0 ? bytes : bytes * 1000 / milliseconds) + "/s";
}

void FtpTransfer::StartTiming(const std::string &name)
{
    SetStatus(name);
    m_start_tick = GetTickCount();
    m_start_moved = m_moved;
}

std::string FtpTransfer::Summary() const
{
    const std::string files = (m_file_count == 1) ? Translated("1 file") : FormatText(Translated("%u files"), m_file_count);
    return files + ", " + Say("%1 in %2 (%3)", FormatSize(m_moved), FormatDuration(m_moving_ms), describe_speed(m_moved, m_moving_ms));
}
