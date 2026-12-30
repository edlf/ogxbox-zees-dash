#include "address_menu.h"
#include "console_network.h"
#include "ip_address.h"
#include "network.h"
#include "setting_labels.h"
#include "translation.h"

enum AddressItem
{
    ADDRESS_AUTOMATIC_ADDRESS,
    ADDRESS_IP,
    ADDRESS_MASK,
    ADDRESS_GATEWAY,
    ADDRESS_AUTOMATIC_DNS,
    ADDRESS_FIRST_DNS,
    ADDRESS_SECOND_DNS,
    ADDRESS_MAC
};

AddressMenu::AddressMenu(const MenuParts &parts) : m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard)
{
}

// Settings that can't work are changed further, or dropped
bool AddressMenu::Run(NetSettings &settings)
{
    NetSettings edited = settings;
    int item = 0;
    std::string problem;
    do
    {
        while (item >= 0)
        {
            item = RunOnce(edited, item);
        }
        problem = FindNetProblem(edited);
        if (!problem.empty() && m_dialogs.Ask("Network", Say("%1 Drop the changes?", problem), "Drop"))
        {
            return item != MENU_RESULT_CLOSE;
        }
        item = problem.empty() ? item : 0;
    } while (!problem.empty());
    settings = edited;
    return item != MENU_RESULT_CLOSE;
}

int AddressMenu::RunOnce(NetSettings &settings, int item)
{
    const NetSettings in_use = NetSettingsInUse(settings);
    SettingLabels labels;
    labels.Add(settings.automatic_address ? Translated("IP settings: automatic") : Translated("IP settings: by hand"));
    labels.Add(DescribeIpAddress("IP address", in_use.address), !settings.automatic_address);
    labels.Add(DescribeIpAddress("Subnet mask", in_use.mask), !settings.automatic_address);
    labels.Add(DescribeIpAddress("Gateway", in_use.gateway), !settings.automatic_address);
    labels.Add(settings.automatic_dns ? Translated("DNS servers: automatic") : Translated("DNS servers: by hand"));
    labels.Add(DescribeIpAddress("First DNS server", in_use.first_dns), !settings.automatic_dns);
    labels.Add(DescribeIpAddress("Second DNS server", in_use.second_dns), !settings.automatic_dns);
    labels.Add(Say("MAC address: %1", Network::MacAddress()), false);
    const int chosen = labels.Run(m_menus, L"Address", item, MENU_FOOTER_SUBMENU);

    switch (chosen)
    {
    case ADDRESS_AUTOMATIC_ADDRESS:
        // By hand starts with what the router gave
        settings.automatic_address = !settings.automatic_address;
        settings.address = in_use.address;
        settings.mask = in_use.mask;
        settings.gateway = in_use.gateway;
        break;
    case ADDRESS_IP:
        AskIpAddress(m_keyboard, m_dialogs, "IP address", settings.address);
        break;
    case ADDRESS_MASK:
        AskIpAddress(m_keyboard, m_dialogs, "Subnet mask", settings.mask);
        break;
    case ADDRESS_GATEWAY:
        AskIpAddress(m_keyboard, m_dialogs, "Gateway", settings.gateway);
        break;
    case ADDRESS_AUTOMATIC_DNS:
        settings.automatic_dns = !settings.automatic_dns;
        settings.first_dns = in_use.first_dns;
        settings.second_dns = in_use.second_dns;
        break;
    case ADDRESS_FIRST_DNS:
        AskIpAddress(m_keyboard, m_dialogs, "First DNS server", settings.first_dns);
        break;
    case ADDRESS_SECOND_DNS:
        AskIpAddress(m_keyboard, m_dialogs, "Second DNS server", settings.second_dns);
        break;
    default:
        break;
    }
    return chosen;
}
