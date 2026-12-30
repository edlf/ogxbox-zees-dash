#include "network_menu.h"
#include "setting_labels.h"

enum NetworkItem
{
    NETWORK_ADDRESS,
    NETWORK_FTP
};

NetworkMenu::NetworkMenu(const MenuParts &parts) : m_menus(parts.menus), m_address(parts), m_ftp(parts)
{
}

bool NetworkMenu::Run(NetSettings &network, FtpSettings &ftp)
{
    bool open = true;
    int item = 0;
    while (item >= 0 && open)
    {
        SettingLabels labels;
        labels.Add("Address...");
        labels.Add("FTP server...");
        item = labels.Run(m_menus, L"Network", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case NETWORK_ADDRESS:
            open = m_address.Run(network);
            break;
        case NETWORK_FTP:
            open = m_ftp.Run(ftp);
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE && open;
}
