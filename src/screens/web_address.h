#ifndef WEB_ADDRESS_H_
#define WEB_ADDRESS_H_

#include "dialog_presenter.h"
#include "keyboard.h"
#include <string>

// Asks for an address that can be opened, or none. False if address stays.
bool AskWebAddress(Keyboard &keyboard, DialogPresenter &dialogs, const char *title, std::string &address);

#endif // WEB_ADDRESS_H_
