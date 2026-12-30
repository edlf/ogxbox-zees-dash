#include "web_address.h"
#include "http_messages.h"
#include "text_utils.h"

static const size_t ADDRESS_MAX = 200;
static const char ADDRESS_START[] = "http://";

bool AskWebAddress(Keyboard &keyboard, DialogPresenter &dialogs, const char *title, std::string &address)
{
    const KeyboardRequest request = {title, address.empty() ? ADDRESS_START : address, ADDRESS_MAX, false};
    std::string text;
    if (!keyboard.Run(request, text))
    {
        return false;
    }
    text = Trim(text);
    text = (text == ADDRESS_START) ? "" : text;
    HttpUrl url;
    if (!text.empty() && !ParseHttpUrl(text, url))
    {
        dialogs.TellError("That can't be opened. It has to be like http://web.example/file; https:// isn't possible.");
        return false;
    }
    address = text;
    return true;
}
