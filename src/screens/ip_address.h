#ifndef IP_ADDRESS_H_
#define IP_ADDRESS_H_

#include "dialog_presenter.h"
#include "keyboard.h"
#include "net_settings.h"
#include <string>

// "Gateway: 192.168.0.1", or none for 0
std::string DescribeIpAddress(const char *name, IpAddress address);
// Nothing typed is no address. False if address stays.
bool AskIpAddress(Keyboard &keyboard, DialogPresenter &dialogs, const char *title, IpAddress &address);

#endif // IP_ADDRESS_H_
