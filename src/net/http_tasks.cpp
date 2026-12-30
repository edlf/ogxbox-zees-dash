#include "http_tasks.h"
#include "files.h"
#include "path_utils.h"
#include "translation.h"

void HttpDownload::Run()
{
    SetStatus(FileNameOf(m_path));
    if (!m_file.Open(m_path, FileStream::WRITE_NEW))
    {
        Fail(m_path, GetLastError());
        return;
    }
    HttpClient client;
    const bool is_fetched = client.Fetch(m_address, *this, *this);
    SetError(is_fetched ? "" : client.Problem());
    const bool is_saved = m_file.Close();
    if (!m_disk_problem.empty() || !is_saved)
    {
        SetError(m_disk_problem.empty() ? DescribeFileError(GetLastError()) : m_disk_problem);
    }
    if (!is_fetched || !is_saved)
    {
        RemoveFile(m_path);
    }
}

void HttpDownload::OnSize(unsigned long long size)
{
    AddWork(size);
}

bool HttpDownload::OnData(const char *data, int size)
{
    if (!m_file.Write(data, size))
    {
        m_disk_problem = DescribeFileError(GetLastError());
        return false;
    }
    AddDone(size);
    return true;
}
