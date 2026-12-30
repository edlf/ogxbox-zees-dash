#include "config_store.h"
#include "drives.h"
#include "files.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

static const char CONFIG_FILE[] = "Config.json";
static const char BAD_CONFIG_FILE[] = "Config.bad";
static const size_t CONFIG_MAX_SIZE = 1024 * 1024;

ConfigStore::ConfigStore() : m_file_is_bad(false)
{
}

// The power can go while the settings are saved, just before the new file gets
// its name. False if there is no such file, or it isn't whole.
static bool finish_saving(const std::string &path)
{
    const std::string unsaved = UnsavedTextFile(path);
    std::string text;
    ParseError error;
    DashConfig config;
    return FileExists(unsaved) && ReadTextFile(unsaved, CONFIG_MAX_SIZE, text) && config.Parse(text, error) && RenameItem(unsaved, path);
}

// In the text editor, or over FTP
bool ConfigStore::IsFileEdited(const std::string &path) const
{
    std::string text;
    return FileExists(path) && ReadTextFile(path, CONFIG_MAX_SIZE, text) && text != m_file_text;
}

bool ConfigStore::Load(std::string &problem)
{
    const std::string path = JoinPath(HOME_FOLDER, CONFIG_FILE);
    if (!FileExists(path) && !finish_saving(path))
    {
        // From a disc it can't be written, and isn't needed
        m_file_text = m_config.Format();
        WriteTextFile(path, m_file_text);
        return true;
    }
    std::string text;
    ParseError error;
    m_file_is_bad = true;
    if (!ReadTextFile(path, CONFIG_MAX_SIZE, text))
    {
        problem = Translated("Config.json can't be read. The default settings are used.");
        return false;
    }
    m_file_text = text;
    if (!m_config.Parse(text, error))
    {
        problem = Say("Config.json, line %1: %2. The default settings are used.", FormatText("%d", error.line), Translated(error.message));
        return false;
    }
    m_file_is_bad = false;
    return true;
}

bool ConfigStore::Save(std::string &problem)
{
    const std::string path = JoinPath(HOME_FOLDER, CONFIG_FILE);
    if (IsFileEdited(path))
    {
        problem = Translated("Config.json was edited meanwhile, so this isn't saved: it lasts until the dashboard closes. Restart the dashboard to use the "
                             "edited file.");
        return false;
    }
    if (m_file_is_bad)
    {
        const std::string kept = JoinPath(HOME_FOLDER, BAD_CONFIG_FILE);
        DeleteFile(kept.c_str());
        if (!MoveFile(path.c_str(), kept.c_str()))
        {
            problem = Say("The settings aren't saved: the broken Config.json can't be kept as Config.bad. %1", DescribeFileError(GetLastError()));
            return false;
        }
        m_file_is_bad = false;
    }
    const std::string text = m_config.Format();
    if (!WriteTextFile(path, text))
    {
        problem = Say("The settings aren't saved, they last until the dashboard closes. %1", DescribeFileError(GetLastError()));
        return false;
    }
    m_file_text = text;
    return true;
}
