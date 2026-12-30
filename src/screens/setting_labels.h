#ifndef SETTING_LABELS_H_
#define SETTING_LABELS_H_

#include "menu_runner.h"
#include <string>
#include <vector>

// A menu whose items show their setting's value
class SettingLabels
{
  public:
    // Disabled ones can't be selected
    void Add(const std::string &label, bool enabled = true);
    void AddSwitch(const char *name, bool on, bool enabled = true);
    // Like MenuRunner::Run()
    int Run(MenuRunner &menus, LPCWSTR title, int initial, LPCWSTR footer) const;

  private:
    std::vector<std::wstring> m_texts;
    std::vector<bool> m_enabled;
};

// The choice after value, the first after the last
int NextChoice(const int *choices, size_t count, int value);
// "off", "5 min"
std::string DescribeWait(int seconds);

#endif // SETTING_LABELS_H_
