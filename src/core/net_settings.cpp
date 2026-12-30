#include "net_settings.h"
#include "text_utils.h"
#include "translation.h"

// Two versions of the settings are in the block. Games from before Xbox Live only
// read the old one.
enum BlockField
{
    OLD_ADDRESS = 0x14,
    OLD_MASK = 0x18,
    OLD_GATEWAY = 0x1C,
    OLD_FIRST_DNS = 0x20,
    OLD_SECOND_DNS = 0x24,
    NEW_FLAGS = 0x40,
    NEW_ADDRESS = 0x48,
    NEW_MASK = 0x4C,
    NEW_GATEWAY = 0x50,
    NEW_FIRST_DNS = 0x54,
    NEW_SECOND_DNS = 0x58,
    LEASE_ADDRESS = 0x160,
    LEASE_MASK = 0x164,
    LEASE_GATEWAY = 0x16C,
    LEASE_FIRST_DNS = 0x17C,
    LEASE_SECOND_DNS = 0x180
};

static const unsigned char FLAG_FIXED_ADDRESS = 4;
static const unsigned char FLAG_FIXED_DNS = 8;
static const IpAddress NO_ADDRESS = 0xFFFFFFFF;

static IpAddress read_address(const unsigned char *block, BlockField field)
{
    const unsigned char *bytes = block + field;
    const IpAddress address = ((IpAddress)bytes[0] << 24) | ((IpAddress)bytes[1] << 16) | ((IpAddress)bytes[2] << 8) | bytes[3];
    return (address == NO_ADDRESS) ? 0 : address;
}

static void write_address(unsigned char *block, BlockField field, IpAddress address)
{
    for (int i = 0; i < 4; i++)
    {
        block[field + i] = (unsigned char)(address >> (24 - 8 * i));
    }
}

bool operator==(const NetSettings &a, const NetSettings &b)
{
    return a.automatic_address == b.automatic_address && a.address == b.address && a.mask == b.mask && a.gateway == b.gateway &&
           a.automatic_dns == b.automatic_dns && a.first_dns == b.first_dns && a.second_dns == b.second_dns;
}

NetSettings ReadNetSettings(const unsigned char *block)
{
    NetSettings settings;
    settings.automatic_address = (block[NEW_FLAGS] & FLAG_FIXED_ADDRESS) == 0;
    settings.address = read_address(block, NEW_ADDRESS);
    settings.mask = read_address(block, NEW_MASK);
    settings.gateway = read_address(block, NEW_GATEWAY);
    settings.automatic_dns = (block[NEW_FLAGS] & FLAG_FIXED_DNS) == 0;
    settings.first_dns = read_address(block, NEW_FIRST_DNS);
    settings.second_dns = read_address(block, NEW_SECOND_DNS);
    return settings;
}

void WriteNetSettings(const NetSettings &settings, unsigned char *block)
{
    block[NEW_FLAGS] &= (unsigned char)~(FLAG_FIXED_ADDRESS | FLAG_FIXED_DNS);
    block[NEW_FLAGS] |= settings.automatic_address ? 0 : FLAG_FIXED_ADDRESS;
    block[NEW_FLAGS] |= settings.automatic_dns ? 0 : FLAG_FIXED_DNS;
    write_address(block, NEW_ADDRESS, settings.address);
    write_address(block, NEW_MASK, settings.mask);
    write_address(block, NEW_GATEWAY, settings.gateway);
    write_address(block, NEW_FIRST_DNS, settings.first_dns);
    write_address(block, NEW_SECOND_DNS, settings.second_dns);

    // An address here means a fixed one: there is no flag for it
    write_address(block, OLD_ADDRESS, settings.automatic_address ? 0 : settings.address);
    write_address(block, OLD_MASK, settings.automatic_address ? 0 : settings.mask);
    write_address(block, OLD_GATEWAY, settings.automatic_address ? 0 : settings.gateway);
    write_address(block, OLD_FIRST_DNS, settings.automatic_dns ? 0 : settings.first_dns);
    write_address(block, OLD_SECOND_DNS, settings.automatic_dns ? 0 : settings.second_dns);
}

NetSettings FillFromLease(const NetSettings &settings, const unsigned char *block)
{
    NetSettings filled = settings;
    if (settings.automatic_address)
    {
        filled.address = read_address(block, LEASE_ADDRESS);
        filled.mask = read_address(block, LEASE_MASK);
        filled.gateway = read_address(block, LEASE_GATEWAY);
    }
    if (settings.automatic_dns)
    {
        filled.first_dns = read_address(block, LEASE_FIRST_DNS);
        filled.second_dns = read_address(block, LEASE_SECOND_DNS);
    }
    return filled;
}

std::string FormatIpAddress(IpAddress address)
{
    return (address == 0) ? "" : FormatText("%u.%u.%u.%u", address >> 24, (address >> 16) & 0xFF, (address >> 8) & 0xFF, address & 0xFF);
}

bool ParseIpAddress(const std::string &text, IpAddress &address)
{
    std::string rest = Trim(text) + ".";
    IpAddress parsed = 0;
    for (int i = 0; i < 4; i++)
    {
        const size_t dot = rest.find('.');
        const int part = (dot == std::string::npos) ? -1 : ParseInt(rest.substr(0, dot), -1, 0, 255);
        if (part < 0)
        {
            return false;
        }
        parsed = (parsed << 8) | (IpAddress)part;
        rest = rest.substr(dot + 1);
    }
    if (!rest.empty())
    {
        return false;
    }
    address = parsed;
    return true;
}

// A device's: not this network, not a loop back, not a group of devices
static bool is_device_address(IpAddress address)
{
    const unsigned int first = address >> 24;
    return first != 0 && first != 127 && first < 224;
}

// Ones, then zeros
static bool is_mask(IpAddress mask)
{
    const IpAddress zeros = ~mask;
    return mask != 0 && zeros != 0 && (zeros & (zeros + 1)) == 0;
}

std::string FindNetProblem(const NetSettings &settings)
{
    if (!settings.automatic_address)
    {
        const IpAddress device_part = settings.address & ~settings.mask;
        if (!is_mask(settings.mask))
        {
            return Translated("The subnet mask isn't valid. It's usually 255.255.255.0.");
        }
        if (!is_device_address(settings.address) || device_part == 0 || device_part == ~settings.mask)
        {
            return Translated("The IP address isn't one a console can have.");
        }
        if (settings.gateway != 0 && (settings.gateway & settings.mask) != (settings.address & settings.mask))
        {
            return Translated("The gateway isn't in the same network as the IP address.");
        }
        if (settings.gateway == settings.address)
        {
            return Translated("The gateway is the router's address, not the console's.");
        }
    }
    if (!settings.automatic_dns && !is_device_address(settings.first_dns))
    {
        return Translated("The first DNS server isn't valid.");
    }
    if (!settings.automatic_dns && settings.second_dns != 0 && !is_device_address(settings.second_dns))
    {
        return Translated("The second DNS server isn't valid.");
    }
    return "";
}
