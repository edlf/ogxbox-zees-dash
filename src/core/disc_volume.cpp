#include "disc_volume.h"
#include "text_utils.h"
#include <string.h>

bool DiscVolume::Open()
{
    m_knows_folder = false;
    return OpenFormat();
}

// An item whose details are damaged still shows
bool DiscVolume::List(const std::string &folder, std::vector<DiscItem> &items)
{
    items.clear();
    if (!KnowFolder(folder))
    {
        return false;
    }
    items = m_items;
    for (size_t i = 0; i < items.size(); i++)
    {
        ReadDetails(items[i]);
    }
    return true;
}

// So they can be parts of a path, and be copied to the hard disk
static void clean_names(std::vector<DiscItem> &items)
{
    std::vector<DiscItem> clean;
    for (size_t i = 0; i < items.size(); i++)
    {
        std::string &name = items[i].name;
        for (size_t j = 0; j < name.size(); j++)
        {
            const bool is_control = (unsigned char)name[j] < ' ';
            name[j] = (is_control || strchr("\\/:*?\"<>|", name[j]) != NULL) ? '_' : name[j];
        }
        if (!name.empty() && name != "." && name != "..")
        {
            clean.push_back(items[i]);
        }
    }
    items.swap(clean);
}

bool DiscVolume::KnowFolder(const std::string &folder)
{
    DiscItem item;
    if (m_knows_folder && EqualsIgnoreCase(folder, m_folder))
    {
        return true;
    }
    if (!Find(folder, item))
    {
        return false;
    }
    m_items.clear();
    m_knows_folder = item.is_folder && ReadFolder(item, m_items);
    clean_names(m_items);
    m_folder = folder;
    return m_knows_folder;
}

bool DiscVolume::Find(const std::string &path, DiscItem &item)
{
    const size_t name_end = path.find_last_not_of('\\');
    if (name_end == std::string::npos)
    {
        item = Root();
        return true;
    }
    const size_t slash = path.rfind('\\', name_end);
    const size_t name_start = (slash == std::string::npos) ? 0 : slash + 1;
    const std::string name = path.substr(name_start, name_end + 1 - name_start);
    if (!KnowFolder(path.substr(0, name_start)))
    {
        return false;
    }
    size_t i = 0;
    while (i < m_items.size() && !EqualsIgnoreCase(m_items[i].name, name))
    {
        i++;
    }
    if (i == m_items.size())
    {
        return false;
    }
    item = m_items[i];
    return ReadDetails(item);
}

std::string DecodeWideDiscName(const unsigned char *bytes, size_t size)
{
    std::string name;
    for (size_t i = 0; i + 1 < size; i += 2)
    {
        name += (char)((bytes[i] == 0) ? bytes[i + 1] : '_');
    }
    return name;
}
