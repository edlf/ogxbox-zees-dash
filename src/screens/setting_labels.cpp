#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

void SettingLabels::Add(const std::string &label, bool enabled)
{
    m_texts.push_back(Widen(label));
    m_enabled.push_back(enabled);
}

void SettingLabels::AddSwitch(const char *name, bool on, bool enabled)
{
    Add(Say("%1: %2", Translated(name), on ? Translated("on") : Translated("off")), enabled);
}

int SettingLabels::Run(MenuRunner &menus, LPCWSTR title, int initial, LPCWSTR footer) const
{
    const size_t count = m_texts.size();
    std::vector<LPCWSTR> labels(count);
    bool *const enabled = new bool[count]; // A vector of them has no array
    for (size_t i = 0; i < count; i++)
    {
        labels[i] = m_texts[i].c_str();
        enabled[i] = m_enabled[i];
    }
    const MenuRequest menu = {title, &labels[0], enabled, (int)count, initial, footer, NULL};
    const int chosen = menus.Run(menu);
    delete[] enabled;
    return chosen;
}

int NextChoice(const int *choices, size_t count, int value)
{
    for (size_t i = 0; i < count; i++)
    {
        if (choices[i] > value)
        {
            return choices[i];
        }
    }
    return choices[0];
}

std::string DescribeWait(int seconds)
{
    return (seconds == 0) ? Translated("off") : (seconds % 60 == 0) ? FormatText(Translated("%d min"), seconds / 60) : FormatText("%d s", seconds);
}
