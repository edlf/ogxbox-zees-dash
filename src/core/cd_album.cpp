#include "cd_album.h"
#include "file_names.h"
#include "path_utils.h"
#include "text_utils.h"

static const char SEPARATOR[] = " - ";
static const size_t SEPARATOR_LENGTH = sizeof(SEPARATOR) - 1;

CdAlbum::CdAlbum(const std::string &text) : m_text(Trim(text))
{
    const size_t separator = m_text.find(SEPARATOR);
    const bool has_artist = separator != std::string::npos;
    m_artist = has_artist ? Trim(m_text.substr(0, separator)) : "";
    m_title = has_artist ? Trim(m_text.substr(separator + SEPARATOR_LENGTH)) : m_text;
}

std::string CdAlbum::FolderName() const
{
    std::string name = m_text.substr(0, FATX_NAME_MAX);
    for (size_t i = 0; i < name.size(); i++)
    {
        const std::string character(1, name[i]);
        const bool is_allowed = name[i] == '.' || (IsValidFatxName(character) && IsValidFatName("a" + character + "a"));
        name[i] = is_allowed ? name[i] : '_';
    }
    // Windows wouldn't open one that ends in a dot
    while (!name.empty() && (name[name.size() - 1] == '.' || name[name.size() - 1] == ' '))
    {
        name.erase(name.size() - 1);
    }
    return name.empty() ? "Audio CD" : name;
}

std::vector<std::string> CdAlbum::TagsOf(const CdTrack &track) const
{
    std::vector<std::string> tags;
    tags.push_back(FormatText("TITLE=Track %d", track.number));
    tags.push_back(FormatText("TRACKNUMBER=%d", track.number));
    if (!m_artist.empty())
    {
        tags.push_back("ARTIST=" + Latin1ToUtf8(m_artist));
    }
    if (!m_title.empty())
    {
        tags.push_back("ALBUM=" + Latin1ToUtf8(m_title));
    }
    return tags;
}

std::string CdTrackFileName(const CdTrack &track)
{
    return FormatText("Track %02d.flac", track.number);
}
