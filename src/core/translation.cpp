#include "translation.h"
#include "text_utils.h"
#include <algorithm>
#include <string.h>

static const TranslationTable *volatile g_table = NULL;

static bool comes_before(const Translation &translation, const char *english)
{
    return strcmp(translation.english, english) < 0;
}

void UseTranslations(const TranslationTable &table)
{
    g_table = &table;
}

void UseEnglish()
{
    g_table = NULL;
}

const char *Translated(const char *english)
{
    const TranslationTable *const table = g_table;
    if (table == NULL)
    {
        return english;
    }
    const Translation *const end = table->texts + table->count;
    const Translation *const found = std::lower_bound(table->texts, end, english, comes_before);
    return (found != end && strcmp(found->english, english) == 0) ? found->translated : english;
}

std::string Translated(const std::string &english)
{
    return Translated(english.c_str());
}

std::wstring Translated(const wchar_t *english)
{
    // Every character is Latin-1
    const std::string narrow(english, english + wcslen(english));
    return Widen(Translated(narrow));
}

static std::string fill(const char *english, const std::string *const *texts, int count)
{
    const std::string pattern = Translated(english);
    std::string filled;
    for (size_t i = 0; i < pattern.size(); i++)
    {
        const int place = (pattern[i] == '%' && i + 1 < pattern.size()) ? pattern[i + 1] - '1' : -1;
        if (place >= 0 && place < count)
        {
            filled += *texts[place];
            i++;
        }
        else
        {
            filled += pattern[i];
        }
    }
    return filled;
}

std::string Say(const char *english, const std::string &first)
{
    const std::string *const texts[] = {&first};
    return fill(english, texts, 1);
}

std::string Say(const char *english, const std::string &first, const std::string &second)
{
    const std::string *const texts[] = {&first, &second};
    return fill(english, texts, 2);
}

std::string Say(const char *english, const std::string &first, const std::string &second, const std::string &third)
{
    const std::string *const texts[] = {&first, &second, &third};
    return fill(english, texts, 3);
}

std::string Say(const char *english, const std::string &first, const std::string &second, const std::string &third, const std::string &fourth)
{
    const std::string *const texts[] = {&first, &second, &third, &fourth};
    return fill(english, texts, 4);
}
