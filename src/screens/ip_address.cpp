#include "ip_address.h"
#include "translation.h"

static const size_t ADDRESS_LENGTH_MAX = 15;

std::string DescribeIpAddress(const char *name, IpAddress address)
{
    return Say("%1: %2", Translated(name), address == 0 ? Translated("none") : FormatIpAddress(address));
}

bool AskIpAddress(Keyboard &keyboard, DialogPresenter &dialogs, const char *title, IpAddress &address)
{
    const KeyboardRequest request = {title, FormatIpAddress(address), ADDRESS_LENGTH_MAX, false};
    std::string text;
    if (!keyboard.Run(request, text))
    {
        return false;
    }
    IpAddress typed = 0;
    if (!text.empty() && !ParseIpAddress(text, typed))
    {
        dialogs.TellError("An address is four numbers from 0 to 255, like 192.168.0.50.");
        return false;
    }
    address = typed;
    return true;
}
