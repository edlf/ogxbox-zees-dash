#include "game_media.h"
#include "array_length.h"
#include "files.h"
#include "http_tasks.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

struct MediaKind
{
    const char *progress;
    const char *result;    // %1: how it went
    const char *extension; // On the server
    const char *name;      // In the game's folder, without its extension
};

static const MediaKind g_Kinds[] = {
    {"Downloading the picture", "The picture: %1", ".png", "icon"},
    {"Downloading the video", "The video: %1", ".xmv", "preview"},
};

static const char NEW_EXTENSION[] = ".new"; // While it's downloading

static std::string address_of(const GameMediaRequest &request, const MediaKind &kind)
{
    const std::string &server = request.server;
    const std::string separator = (server[server.size() - 1] == '/') ? "" : "/";
    return server + separator + FormatText("%08X", request.title_id) + kind.extension;
}

// Why not, empty if it's there now
static std::string install(const std::string &path, const MediaKind &kind)
{
    const std::string target = path + kind.extension;
    const std::string backup = path + ".bak";
    if (FileExists(target))
    {
        RemoveFile(backup);
        RenameItem(target, backup);
    }
    return RenameItem(path + NEW_EXTENSION, target) ? "" : DescribeFileError(GetLastError());
}

// False if it was cancelled
static bool download(DialogPresenter &dialogs, const GameMediaRequest &request, const MediaKind &kind, std::string &problem)
{
    const std::string path = JoinPath(request.game_folder, kind.name);
    HttpDownload file(address_of(request, kind), path + NEW_EXTENSION);
    dialogs.RunProgress(file, kind.progress);
    problem = file.Error();
    if (problem.empty() && !file.IsCancelled())
    {
        problem = install(path, kind);
    }
    return !file.IsCancelled();
}

void DownloadGameMedia(DialogPresenter &dialogs, const GameMediaRequest &request)
{
    std::string report;
    for (int i = 0; i < (int)ArrayLength(g_Kinds); i++)
    {
        std::string problem;
        if (!download(dialogs, request, g_Kinds[i], problem))
        {
            return;
        }
        report += (report.empty() ? "" : "\n") + Say(g_Kinds[i].result, problem.empty() ? Translated("downloaded.") : problem);
    }
    dialogs.Tell("Picture and video", report);
}
