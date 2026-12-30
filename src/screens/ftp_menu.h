#ifndef FTP_MENU_H_
#define FTP_MENU_H_

#include "dash_config.h"
#include "menu_parts.h"

// The FTP server's settings, changed in a copy
class FtpMenu
{
  public:
    explicit FtpMenu(const MenuParts &parts) : m_parts(parts)
    {
    }
    // False once every menu closes (START)
    bool Run(FtpSettings &ftp);

  private:
    void SwitchDiscoverable(FtpSettings &ftp);
    void EditPort(FtpSettings &ftp);

    const MenuParts m_parts;
};

#endif // FTP_MENU_H_
