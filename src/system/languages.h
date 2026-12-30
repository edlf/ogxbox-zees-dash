#ifndef LANGUAGES_H_
#define LANGUAGES_H_

#include <string>
#include <vector>

// The ones the dashboard has, in English: "English", "French"
std::vector<std::string> DashboardLanguages();

// XC_LANGUAGE_ENGLISH and so on, in English. Empty for others.
std::string LanguageNameOf(unsigned int language);

// Empty if the console has none set
std::string ConsoleLanguageName();

// AUTOMATIC_LANGUAGE is the console's. English for one the dashboard doesn't have.
void UseLanguage(const std::string &language);

#endif // LANGUAGES_H_
