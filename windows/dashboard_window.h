#ifndef DASHBOARD_WINDOW_H_
#define DASHBOARD_WINDOW_H_

#include <xtl.h>
#include <string>

// With room for a picture that large; its size can be changed, the picture is
// stretched then
HWND OpenDashboardWindow(int width, int height);
// Once a frame. Closing the window ends the program.
void HandleWindowMessages();
bool IsWindowInFront();
// The next key that went down or up, false if there is none
bool TakeWindowKey(XINPUT_DEBUG_KEYSTROKE &key);
void TellInWindow(const std::string &message);

#endif // DASHBOARD_WINDOW_H_
