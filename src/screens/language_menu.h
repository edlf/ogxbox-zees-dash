#ifndef LANGUAGE_MENU_H_
#define LANGUAGE_MENU_H_

#include "menu_runner.h"
#include <string>

// What the settings menu shows for it
std::string DescribeLanguage(const std::string &language);

// Lists the languages; the chosen one is used at once
void ChooseLanguage(MenuRunner &menus, std::string &language);

#endif // LANGUAGE_MENU_H_
