#ifndef SETTING_DIALOGS_H_
#define SETTING_DIALOGS_H_

#include "menu_parts.h"
#include <string>

// Asks for a text that can't be empty. value stays if none was typed.
void AskRequiredText(const MenuParts &parts, const KeyboardRequest &request, std::string &value);
// For settings the console keeps itself. Nothing if it is saved.
void TellUnsaved(DialogPresenter &dialogs, bool is_saved);

#endif // SETTING_DIALOGS_H_
