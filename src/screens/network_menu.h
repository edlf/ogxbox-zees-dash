#ifndef NETWORK_MENU_H_
#define NETWORK_MENU_H_

#include "address_menu.h"
#include "ftp_menu.h"

// The console's address and the FTP server, changed in copies
class NetworkMenu
{
  public:
    explicit NetworkMenu(const MenuParts &parts);

    // False once every menu closes (START)
    bool Run(NetSettings &network, FtpSettings &ftp);

  private:
    MenuRunner &m_menus;
    AddressMenu m_address;
    FtpMenu m_ftp;
};

#endif // NETWORK_MENU_H_
