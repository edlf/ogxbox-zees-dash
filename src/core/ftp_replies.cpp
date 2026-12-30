#include "ftp_replies.h"
#include "text_utils.h"

static const int CODE_LENGTH = 3;
static const int CENTURY = 100;
static const int LAST_YEAR_OF_2000S = 79; // "79" is 2079, "80" is 1980

static int read_code(const std::string &line)
{
    return ParseInt(line.substr(0, CODE_LENGTH), 0, 100, 599);
}

bool FtpReplyReader::Add(const std::string &line)
{
    if (m_complete)
    {
        *this = FtpReplyReader();
    }
    const int code = read_code(line);
    const bool goes_on = line.size() > CODE_LENGTH && line[CODE_LENGTH] == '-';
    const bool is_first = m_reply.code == 0;
    if (is_first)
    {
        m_reply.code = code;
        m_complete = !goes_on;
    }
    else
    {
        m_complete = code == m_reply.code && !goes_on;
    }
    const bool has_code = is_first || code == m_reply.code;
    m_reply.text += (is_first ? "" : "\n") + Trim(has_code && line.size() > CODE_LENGTH ? line.substr(CODE_LENGTH + 1) : has_code ? "" : line);
    return m_complete;
}

static bool is_digit(char character)
{
    return character >= '0' && character <= '9';
}

bool ParsePassiveReply(const std::string &text, FtpAddress &address)
{
    const size_t end = text.find_last_of("0123456789");
    if (end == std::string::npos)
    {
        return false;
    }
    size_t start = end;
    while (start > 0 && (is_digit(text[start - 1]) || text[start - 1] == ','))
    {
        start--;
    }
    return ParseFtpAddress(text.substr(start, end + 1 - start), address);
}

std::string ParseFolderReply(const std::string &text)
{
    std::string folder;
    size_t i = text.find('"');
    while (i != std::string::npos && ++i < text.size())
    {
        if (text[i] == '"' && (i + 1 == text.size() || text[++i] != '"'))
        {
            return folder;
        }
        folder += text[i];
    }
    return "";
}

struct ListWord
{
    std::string text;
    size_t end; // In the line
};

static std::vector<ListWord> split_words(const std::string &line)
{
    std::vector<ListWord> words;
    size_t start = line.find_first_not_of(' ');
    while (start != std::string::npos)
    {
        ListWord word;
        word.end = line.find(' ', start);
        word.end = (word.end == std::string::npos) ? line.size() : word.end;
        word.text = line.substr(start, word.end - start);
        words.push_back(word);
        start = line.find_first_not_of(' ', word.end);
    }
    return words;
}

static int parse_month(const std::string &text)
{
    static const char *const months[] = {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
    const std::string name = ToLower(text);
    int month = 0;
    for (int i = 0; i < 12; i++)
    {
        month = (name == months[i]) ? i + 1 : month;
    }
    return month;
}

// "13:05", or "01:05PM"
static bool parse_time(const std::string &text, FtpListEntry &entry)
{
    const size_t colon = text.find(':');
    if (colon == std::string::npos)
    {
        return false;
    }
    entry.hour = ParseInt(text.substr(0, colon), -1, 0, 23);
    entry.minute = ParseInt(text.substr(colon + 1, 2), -1, 0, 59);
    const size_t minute_end = colon + 3;
    const std::string half = (minute_end < text.size()) ? ToLower(text.substr(minute_end)) : "";
    if (half == "pm" && entry.hour < 12)
    {
        entry.hour += 12;
    }
    else if (half == "am" && entry.hour == 12)
    {
        entry.hour = 0;
    }
    return entry.hour >= 0 && entry.minute >= 0;
}

// "Dec 28 13:05" or "Dec 28 2025", from words[month] on
static bool parse_unix_date(const std::vector<ListWord> &words, size_t month, const FtpListDate &today, FtpListEntry &entry)
{
    entry.month = parse_month(words[month].text);
    entry.day = ParseInt(words[month + 1].text, 0, 1, 31);
    if (entry.month == 0 || entry.day == 0)
    {
        return false;
    }
    if (parse_time(words[month + 2].text, entry))
    {
        entry.year = (entry.month > today.month) ? today.year - 1 : today.year;
        return true;
    }
    entry.hour = 0;
    entry.minute = 0;
    entry.year = ParseInt(words[month + 2].text, 0, 1970, 9999);
    return entry.year != 0;
}

// "drwxr-xr-x 2 user group 4096 Dec 28 13:05 Name", some without the group
static bool parse_unix_line(const std::string &line, const FtpListDate &today, FtpListEntry &entry)
{
    static const size_t FIRST_MONTH = 3;
    static const size_t WORDS_AFTER_MONTH = 3; // Day, time and name
    const std::vector<ListWord> words = split_words(line);
    for (size_t month = FIRST_MONTH; month + WORDS_AFTER_MONTH < words.size(); month++)
    {
        if (ParseFtpOffset(words[month - 1].text, entry.size) && parse_unix_date(words, month, today, entry))
        {
            // A link may be to a folder, and opening it tells
            entry.is_link = line[0] == 'l';
            entry.is_folder = line[0] == 'd' || entry.is_link;
            entry.name = line.substr(words[month + 2].end + 1);
            const size_t arrow = entry.is_link ? entry.name.find(" -> ") : std::string::npos;
            entry.name = entry.name.substr(0, arrow);
            return true;
        }
    }
    return false;
}

// "12-28-26", or "12-28-2026"
static bool parse_dos_date(const std::string &text, FtpListEntry &entry)
{
    if (text.size() < 8 || text[2] != '-' || text[5] != '-')
    {
        return false;
    }
    entry.month = ParseInt(text.substr(0, 2), 0, 1, 12);
    entry.day = ParseInt(text.substr(3, 2), 0, 1, 31);
    entry.year = ParseInt(text.substr(6), -1, 0, 9999);
    if (entry.year >= 0 && entry.year < CENTURY)
    {
        entry.year += (entry.year <= LAST_YEAR_OF_2000S) ? 2000 : 1900;
    }
    return entry.month != 0 && entry.day != 0 && entry.year > 0;
}

// "12-28-26  01:05PM       <DIR>          Name"
static bool parse_dos_line(const std::string &line, FtpListEntry &entry)
{
    static const size_t WORD_COUNT = 4;
    const std::vector<ListWord> words = split_words(line);
    if (words.size() < WORD_COUNT || !parse_dos_date(words[0].text, entry) || !parse_time(words[1].text, entry))
    {
        return false;
    }
    entry.is_folder = words[2].text == "<DIR>";
    entry.name = line.substr(line.find_first_not_of(' ', words[2].end));
    return entry.is_folder || ParseFtpOffset(words[2].text, entry.size);
}

bool ParseFtpListLine(const std::string &line, const FtpListDate &today, FtpListEntry &entry)
{
    entry = FtpListEntry();
    const bool is_unix = !line.empty() && std::string("-dl").find(line[0]) != std::string::npos;
    const bool is_entry = is_unix ? parse_unix_line(line, today, entry) : parse_dos_line(line, entry);
    entry.size = entry.is_folder ? 0 : entry.size;
    return is_entry && !entry.name.empty() && entry.name != "." && entry.name != "..";
}

std::string JoinFtpPath(const std::string &folder, const std::string &name)
{
    return EndsWithIgnoreCase(folder, "/") ? folder + name : folder + "/" + name;
}

std::string ParentFtpPath(const std::string &path)
{
    const size_t slash = path.find_last_of('/');
    return (slash == std::string::npos || slash == 0) ? "/" : path.substr(0, slash);
}

std::string FtpFileName(const std::string &path)
{
    return path.substr(path.find_last_of('/') + 1);
}
