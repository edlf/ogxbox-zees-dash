#ifndef CONSOLE_NETWORK_H_
#define CONSOLE_NETWORK_H_

// The console's own network settings, on the hard disk

#include "net_settings.h"

NetSettings LoadNetSettings();
// settings with what the router gave for the automatic ones
NetSettings NetSettingsInUse(const NetSettings &settings);
// For games too. False if they can't be written.
bool SaveNetSettings(const NetSettings &settings);
// Starts to use the saved ones; the network must be running
void ApplySavedNetSettings();

#endif // CONSOLE_NETWORK_H_
