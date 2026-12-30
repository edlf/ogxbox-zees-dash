#include "ftp_game_list.h"
#include "file_sink.h"
#include "ftp_session.h"
#include "packed_bitmap.h"
#include "path_utils.h"
#include "size_task.h"
#include "text_utils.h"
#include "xbe_file.h"

static const char OUTPUT_DRIVES[] = "ZXY";
static const unsigned long long OUTPUT_ROOM = 1000000;
static const char PICTURES_NAME[] = "titleimage.zip";
static const char TREE_NAME[] = "content.txt";
static const char GAME_FILE[] = "default.xbe";

// It ends with the server
class ServerSizeTask : public SizeTask
{
  public:
    ServerSizeTask(const std::string &folder, const FtpServer &server) : SizeTask(std::vector<std::string>(1, folder)), m_server(server)
    {
    }

  protected:
    bool IsStopping() const
    {
        return m_server.IsStopped();
    }

  private:
    ServerSizeTask &operator=(const ServerSizeTask &);

    const FtpServer &m_server;
};

std::string FtpGameList::OutputPath(const char *name) const
{
    for (const char *drive = OUTPUT_DRIVES; *drive != 0; drive++)
    {
        if (m_server.DriveMap().IsMounted(*drive) && m_server.DriveMap().Space(*drive).free >= OUTPUT_ROOM)
        {
            return std::string(1, *drive) + ":\\" + name;
        }
    }
    return "";
}

bool FtpGameList::SendGame(const std::string &folder)
{
    XbeInfo info;
    if (!ReadXbeInfo(JoinPath(folder, GAME_FILE), info))
    {
        return false;
    }
    ServerSizeTask size(folder, m_server);
    size.Run();
    m_session.Reply("150 " + JoinPath(folder, GAME_FILE) + "\t" + info.title +
                    FormatText("\t%I64u\t%I64u\t%08x\t%u\t%u\t%08x\t%u",
                               size.Bytes(),
                               size.DiskBytes(),
                               info.title_id,
                               size.FolderCount(),
                               size.FileCount(),
                               info.region,
                               info.ratings));
    return true;
}

bool FtpGameList::AddPicture(ZipWriter &zip, const std::string &folder) const
{
    const std::string path = JoinPath(folder, GAME_FILE);
    XbeInfo info;
    const std::vector<unsigned char> bitmap = MakeBitmapOfPacked(ReadXbeTitleImage(path));
    if (bitmap.empty() || !ReadXbeInfo(path, info))
    {
        return true;
    }
    return zip.BeginFile(FormatText("%08x.bmp", info.title_id), 0) && zip.WriteFile(&bitmap[0], bitmap.size()) && zip.EndFile();
}

void FtpGameList::SendGames(const std::string &folder)
{
    std::vector<FileEntry> entries;
    std::vector<std::string> games;
    ListFolder(folder, entries);
    for (size_t i = 0; i < entries.size() && !m_server.IsStopped(); i++)
    {
        const std::string game = JoinPath(folder, entries[i].name);
        if (entries[i].is_folder && SendGame(game))
        {
            games.push_back(game);
        }
    }
    if (games.empty())
    {
        m_session.Reply("550 There are no games in that folder.");
        return;
    }
    WritePictures(games);
    m_session.Reply("200 OK");
}

// Without the file TellPictures() says that there are none
void FtpGameList::WritePictures(const std::vector<std::string> &games) const
{
    const std::string path = OutputPath(PICTURES_NAME);
    FileStream file;
    if (path.empty() || !file.Open(path, FileStream::WRITE_NEW))
    {
        return;
    }
    FileSink sink(file);
    ZipWriter zip(sink);
    bool is_written = true;
    for (size_t i = 0; i < games.size() && is_written; i++)
    {
        is_written = !m_server.IsStopped() && AddPicture(zip, games[i]);
    }
    is_written = is_written && zip.Finish();
    if (!file.Close() || !is_written)
    {
        RemoveFile(path);
    }
}

void FtpGameList::TellPictures()
{
    const std::string path = OutputPath(PICTURES_NAME);
    m_session.Reply(!path.empty() && FileExists(path) ? "200 OK" : "550 There are no pictures. SITE TITLES makes them.");
}

void FtpGameList::AddTree(const std::string &folder, std::string &text) const
{
    std::vector<FileEntry> entries;
    ListFolder(folder, entries);
    text += "D," + folder + "\r\n";
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (!entries[i].is_folder)
        {
            text += "F," + entries[i].name + FormatText(",%I64u,%u,%u\r\n", entries[i].size, FILE_ATTRIBUTE_NORMAL, entries[i].modified.dwLowDateTime);
        }
    }
    for (size_t i = 0; i < entries.size() && !m_server.IsStopped(); i++)
    {
        if (entries[i].is_folder)
        {
            AddTree(JoinPath(folder, entries[i].name), text);
        }
    }
}

void FtpGameList::WriteTree(const std::string &folder)
{
    const std::string path = OutputPath(TREE_NAME);
    if (!FolderExists(folder) || path.empty())
    {
        m_session.Reply(path.empty() ? "550 No drive has room for the list." : "550 There is no such folder.");
        return;
    }
    std::string text;
    AddTree(folder, text);
    FileStream file;
    const bool written = file.Open(path, FileStream::WRITE_NEW) && file.Write(text.data(), (DWORD)text.size()) && file.Close();
    m_session.Reply(written ? "200 content made and put to " + path + "." : "550 " + DescribeFileError(GetLastError()));
}
