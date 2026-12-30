#include "fatx_names.h"
#include "file_names.h"
#include "path_utils.h"
#include "text_utils.h"
#include <map>
#include <set>
#include <stdint.h>

static const size_t LONGEST_EXTENSION = 6; // With the dot
static const char REPLACEMENT = '_';

// Latin-1's letters from 0xC0 on without their accents, '_' for what has none
static const char WITHOUT_ACCENTS[] = "AAAAAAACEEEEIIIIDNOOOOO_OUUUUYTsaaaaaaaceeeeiiiidnooooo_ouuuuyty";

static char fatx_character(char c)
{
    const unsigned char code = (unsigned char)c;
    if (code >= 0xC0)
    {
        return WITHOUT_ACCENTS[code - 0xC0];
    }
    return (c == '.' || IsValidFatxName(std::string(1, c))) ? c : REPLACEMENT;
}

// So two long names that start the same don't become one. A name has the same in
// UTF-8 and in Latin-1.
static unsigned int checksum_of(const std::string &name)
{
    const std::string utf8 = IsUtf8(name) ? name : Latin1ToUtf8(name);
    uint32_t sum = 2166136261u;
    for (size_t i = 0; i < utf8.size(); i++)
    {
        sum = (sum ^ (unsigned char)utf8[i]) * 16777619u;
    }
    return (sum ^ (sum >> 16)) & 0xFFFF;
}

// The mark goes before the extension
static std::string with_mark(const std::string &name, unsigned int mark)
{
    const size_t dot = name.rfind('.');
    const bool has_extension = dot != std::string::npos && name.size() - dot <= LONGEST_EXTENSION;
    const std::string end = FormatText("~%04X", mark) + (has_extension ? name.substr(dot) : "");
    const std::string start = has_extension ? name.substr(0, dot) : name;
    return start.substr(0, FATX_NAME_MAX - end.size()) + end;
}

std::string MakeFatxName(const std::string &name)
{
    if (name.empty() || IsValidFatxName(name))
    {
        return name;
    }
    bool is_utf8 = false;
    const std::string decoded = Utf8ToLatin1(name, is_utf8);
    std::string fixed = is_utf8 ? decoded : name;
    for (size_t i = 0; i < fixed.size(); i++)
    {
        fixed[i] = fatx_character(fixed[i]);
    }
    return (fixed.size() > FATX_NAME_MAX) ? with_mark(fixed, checksum_of(name)) : fixed;
}

std::string MakeFatxPath(const std::string &path)
{
    std::string fixed;
    size_t start = 0;
    while (start < path.size())
    {
        const size_t end = path.find('\\', start);
        const std::string part = path.substr(start, end == std::string::npos ? end : end - start);
        // "E:" stays
        fixed += (start == 0) ? part : MakeFatxName(part);
        fixed += (end == std::string::npos) ? "" : "\\";
        start = (end == std::string::npos) ? path.size() : end + 1;
    }
    return fixed;
}

// stays: those that keep their name, whatever the others are called
static std::vector<std::string> make_names(const std::vector<std::string> &names, const std::vector<bool> &stays)
{
    std::vector<std::string> fixed;
    std::map<std::string, int> uses;
    for (size_t i = 0; i < names.size(); i++)
    {
        fixed.push_back(MakeFatxName(names[i]));
        uses[ToLower(fixed[i])]++;
    }
    for (size_t i = 0; i < names.size(); i++)
    {
        const std::string plain = fixed[i];
        if (stays[i] || uses[ToLower(plain)] == 1)
        {
            continue;
        }
        unsigned int mark = checksum_of(names[i]);
        do
        {
            fixed[i] = with_mark(plain, mark);
            mark = (mark + 1) & 0xFFFF;
        } while (uses.count(ToLower(fixed[i])) != 0);
        uses[ToLower(fixed[i])] = 1;
    }
    return fixed;
}

static std::vector<bool> are_valid(const std::vector<std::string> &names)
{
    std::vector<bool> valid;
    for (size_t i = 0; i < names.size(); i++)
    {
        valid.push_back(MakeFatxName(names[i]) == names[i]);
    }
    return valid;
}

std::vector<std::string> MakeFatxNames(const std::vector<std::string> &names)
{
    // Of those that only differ in case one stays, always the same
    std::vector<bool> stays = are_valid(names);
    std::map<std::string, std::string> staying;
    for (size_t i = 0; i < names.size(); i++)
    {
        std::string &first = staying[ToLower(names[i])];
        first = (stays[i] && (first.empty() || names[i] < first)) ? names[i] : first;
    }
    for (size_t i = 0; i < names.size(); i++)
    {
        stays[i] = stays[i] && staying[ToLower(names[i])] == names[i];
    }
    return make_names(names, stays);
}

typedef std::map<std::string, std::string> PathTable;

// Each folder's names, by its path
static std::map<std::string, std::set<std::string>> sort_by_folder(const std::vector<std::string> &paths)
{
    std::map<std::string, std::set<std::string>> folders;
    for (size_t i = 0; i < paths.size(); i++)
    {
        std::string path = paths[i];
        size_t slash;
        do
        {
            slash = path.rfind('\\');
            const size_t name_start = (slash == std::string::npos) ? 0 : slash + 1;
            folders[path.substr(0, name_start)].insert(path.substr(name_start));
            path = path.substr(0, name_start == 0 ? 0 : slash);
        } while (slash != std::string::npos);
    }
    return folders;
}

std::vector<std::string> MakeFatxPaths(const std::vector<std::string> &paths)
{
    // A folder comes before what is in it
    const std::map<std::string, std::set<std::string>> folders = sort_by_folder(paths);
    PathTable fixed;
    fixed[""] = "";
    for (std::map<std::string, std::set<std::string>>::const_iterator folder = folders.begin(); folder != folders.end(); ++folder)
    {
        const std::vector<std::string> names(folder->second.begin(), folder->second.end());
        // A folder's name can be in several cases
        const std::vector<std::string> fixed_names = make_names(names, are_valid(names));
        for (size_t i = 0; i < names.size(); i++)
        {
            const std::string path = fixed[folder->first] + fixed_names[i];
            fixed[folder->first + names[i]] = path;
            fixed[folder->first + names[i] + "\\"] = path + "\\";
        }
    }
    std::vector<std::string> result;
    for (size_t i = 0; i < paths.size(); i++)
    {
        result.push_back(fixed[paths[i]]);
    }
    return result;
}
