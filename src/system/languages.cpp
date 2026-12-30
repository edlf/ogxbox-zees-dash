#include "languages.h"
#include "array_length.h"
#include "dash_config.h"
#include "text_utils.h"
#include "translations.h"
#include <xtl.h>

static const char ENGLISH[] = "English";

struct TranslatedLanguage
{
    const char *name;
    const TranslationTable &texts;
};

static const TranslatedLanguage g_Translated[] = {{"French", FRENCH}, {"German", GERMAN}, {"Spanish", SPANISH}};

std::vector<std::string> DashboardLanguages()
{
    std::vector<std::string> languages(1, ENGLISH);
    for (size_t i = 0; i < ArrayLength(g_Translated); i++)
    {
        languages.push_back(g_Translated[i].name);
    }
    return languages;
}

std::string LanguageNameOf(unsigned int language)
{
    static const char *const names[] = {"", ENGLISH, "Japanese", "German", "French", "Spanish", "Italian", "Korean", "Chinese", "Portuguese"};
    return (language <= XC_LANGUAGE_PORTUGUESE) ? names[language] : "";
}

std::string ConsoleLanguageName()
{
    return LanguageNameOf(XGetLanguage());
}

void UseLanguage(const std::string &language)
{
    const std::string wanted = (language == AUTOMATIC_LANGUAGE) ? ConsoleLanguageName() : language;
    UseEnglish();
    for (size_t i = 0; i < ArrayLength(g_Translated); i++)
    {
        if (EqualsIgnoreCase(wanted, g_Translated[i].name))
        {
            UseTranslations(g_Translated[i].texts);
        }
    }
}
