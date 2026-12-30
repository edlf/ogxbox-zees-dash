#ifndef NET_SETTINGS_H_
#define NET_SETTINGS_H_

// The console's own network settings, as they are kept in front of the hard
// disk's partitions. Games and the Xbox dashboard use them too. No XDK headers.

#include <stddef.h>
#include <string>

// 192.168.0.1 is 0xC0A80001, 0 is none
typedef unsigned int IpAddress;

struct NetSettings
{
    bool automatic_address; // From the router (DHCP)
    IpAddress address;
    IpAddress mask;
    IpAddress gateway;
    bool automatic_dns;
    IpAddress first_dns;
    IpAddress second_dns; // Can be left out
};

bool operator==(const NetSettings &a, const NetSettings &b);

// The block the settings are in, with much the dashboard leaves alone
const size_t NET_BLOCK_SIZE = 0x1EC;

NetSettings ReadNetSettings(const unsigned char *block);
void WriteNetSettings(const NetSettings &settings, unsigned char *block);
// What the router gave last, for settings that are automatic; 0 if nothing
NetSettings FillFromLease(const NetSettings &settings, const unsigned char *block);

// Empty for 0
std::string FormatIpAddress(IpAddress address);
bool ParseIpAddress(const std::string &text, IpAddress &address);
// Why settings can't work. Empty if they can.
std::string FindNetProblem(const NetSettings &settings);

#endif // NET_SETTINGS_H_
