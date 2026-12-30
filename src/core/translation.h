#ifndef TRANSLATION_H_
#define TRANSLATION_H_

// The dashboard's texts in the chosen language. The English text is the key,
// so what a language lacks stays English. No XDK headers.

#include <string>

struct Translation
{
    const char *english;
    const char *translated;
};

// In the order of the English texts' bytes, which strcmp() goes by
struct TranslationTable
{
    const Translation *texts;
    size_t count;
};

// For everything shown from now on. table has to stay.
void UseTranslations(const TranslationTable &table);
void UseEnglish();

// The text itself if there is no translation. The pointer stays valid.
const char *Translated(const char *english);
std::string Translated(const std::string &english);
std::wstring Translated(const wchar_t *english);

// The translated text with %1 to %4 filled in
std::string Say(const char *english, const std::string &first);
std::string Say(const char *english, const std::string &first, const std::string &second);
std::string Say(const char *english, const std::string &first, const std::string &second, const std::string &third);
std::string Say(const char *english, const std::string &first, const std::string &second, const std::string &third, const std::string &fourth);

#endif // TRANSLATION_H_
