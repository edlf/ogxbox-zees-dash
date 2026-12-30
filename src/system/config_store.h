#ifndef CONFIG_STORE_H_
#define CONFIG_STORE_H_

#include "dash_config.h"
#include <string>

// Config.json in the dashboard's folder
class ConfigStore
{
  public:
    ConfigStore();

    // Without a file, one is made with the defaults. False with why in problem if
    // it can't be used; the defaults are used then too.
    bool Load(std::string &problem);
    // False with why in problem. A file Load() couldn't use is kept as
    // Config.bad, and one that was edited since then stays as it is.
    bool Save(std::string &problem);

    DashConfig &Config()
    {
        return m_config;
    }

  private:
    bool IsFileEdited(const std::string &path) const;

    DashConfig m_config;
    std::string m_file_text; // As it was read or written last
    bool m_file_is_bad;
};

#endif // CONFIG_STORE_H_
