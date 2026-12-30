#include "archive.h"
#include "rar_archive.h"
#include "text_utils.h"
#include "xip_archive.h"
#include "zip_archive.h"
#include "translation.h"
#include <set>
#include <string.h>

template <typename T> static Archive *open_or_explain(T *archive, std::string &error)
{
    if (archive->Open())
    {
        return archive;
    }
    error = archive->Error();
    delete archive;
    return NULL;
}

Archive *OpenArchive(ArchiveParts &parts, size_t memory_max, std::string &error)
{
    char start[4] = "";
    ByteSource *source = parts.Part(0);
    if (source == NULL || source->Size() < sizeof(start) || !source->Read(0, start, sizeof(start)))
    {
        error = Translated("It's empty or can't be read.");
        return NULL;
    }
    if (memcmp(start, "Rar!", sizeof(start)) == 0)
    {
        return open_or_explain(new RarArchive(parts, memory_max), error);
    }
    if (memcmp(start, "XIP0", sizeof(start)) == 0)
    {
        return open_or_explain(new XipArchive(*source), error);
    }
    return open_or_explain(new ZipArchive(*source), error);
}

std::string CleanArchivePath(const std::string &path)
{
    std::string clean;
    size_t start = 0;
    while (start < path.size())
    {
        size_t end = path.find_first_of("/\\", start);
        end = (end == std::string::npos) ? path.size() : end;
        std::string part = path.substr(start, end - start);
        start = end + 1;
        if (part.empty() || part == "." || part == "..")
        {
            continue;
        }
        for (size_t i = 0; i < part.size(); i++)
        {
            part[i] = (part[i] == ':') ? '_' : part[i];
        }
        clean += (clean.empty() ? "" : "\\") + part;
    }
    return clean;
}

// Of the proleptic Gregorian calendar, 0 for 1 January 1970
static long long days_since_1970(int year, int month, int day)
{
    // Years that start in March have the leap day at their end
    const int shifted_year = (month <= 2) ? year - 1 : year;
    const int shifted_month = (month + 9) % 12;
    const long long leap_days = shifted_year / 4 - shifted_year / 100 + shifted_year / 400;
    return 365LL * shifted_year + leap_days + (153 * shifted_month + 2) / 5 + day - 1 - 719468;
}

ArchiveTime FromDosTime(unsigned int packed)
{
    const int year = 1980 + (int)(packed >> 25);
    const int month = (int)((packed >> 21) & 15);
    const int day = (int)((packed >> 16) & 31);
    ArchiveTime time = {0, true};
    if (month >= 1 && month <= 12 && day >= 1)
    {
        const unsigned int seconds = ((packed >> 11) & 31) * 3600 + ((packed >> 5) & 63) * 60 + (packed & 31) * 2;
        time.seconds = (unsigned long long)days_since_1970(year, month, day) * 86400 + seconds;
    }
    return time;
}

unsigned int ToDosTime(int year, int month, int day, int hour, int minute, int second)
{
    if (year < 1980 || year > 2107)
    {
        return (1 << 21) | (1 << 16);
    }
    return ((unsigned int)(year - 1980) << 25) | (month << 21) | (day << 16) | (hour << 11) | (minute << 5) | (second / 2);
}

std::vector<ArchiveEntry> ListArchiveFolder(const std::vector<ArchiveEntry> &entries, const std::string &folder)
{
    const std::string prefix = folder.empty() ? "" : folder + "\\";
    std::vector<ArchiveEntry> items;
    std::set<std::string> known; // In lower case
    for (size_t i = 0; i < entries.size(); i++)
    {
        const ArchiveEntry &entry = entries[i];
        if (entry.path.size() <= prefix.size() || !EqualsIgnoreCase(entry.path.substr(0, prefix.size()), prefix))
        {
            continue;
        }
        ArchiveEntry item = entry;
        const size_t end = entry.path.find('\\', prefix.size());
        item.path = entry.path.substr(prefix.size(), (end == std::string::npos) ? end : end - prefix.size());
        if (end != std::string::npos)
        {
            item.is_folder = true;
        }
        item.size = item.is_folder ? 0 : item.size;

        if (known.insert(ToLower(item.path)).second)
        {
            items.push_back(item);
        }
    }
    return items;
}
