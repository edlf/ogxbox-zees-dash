#include "setting_dialogs.h"
#include "text_utils.h"

void AskRequiredText(const MenuParts &parts, const KeyboardRequest &request, std::string &value)
{
    std::string text;
    if (!parts.keyboard.Run(request, text))
    {
        return;
    }
    if (Trim(text).empty())
    {
        parts.tools.dialogs.TellError("It can't be empty.");
        return;
    }
    value = Trim(text);
}

void TellUnsaved(DialogPresenter &dialogs, bool is_saved)
{
    if (!is_saved)
    {
        dialogs.TellError("The setting can't be saved.");
    }
}
