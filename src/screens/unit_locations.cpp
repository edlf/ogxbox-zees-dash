#include "unit_locations.h"
#include "text_utils.h"
#include "translation.h"

static const char HARD_DISK_LETTER = 'E';

UnitLocations::UnitLocations(const Drives &drives) : m_drives(drives), m_version(0), m_shown(0)
{
    Reset();
}

void UnitLocations::Reset()
{
    List(HARD_DISK_LETTER);
}

void UnitLocations::List(char shown)
{
    const SaveLocation hard_disk = {HARD_DISK_LETTER, Translated("Hard disk")};
    const std::vector<ExternalDrive> drives = m_drives.External().Mounted();
    m_version = m_drives.External().Version();
    m_locations.assign(1, hard_disk);
    m_shown = 0;
    for (size_t i = 0; i < drives.size(); i++)
    {
        if (drives[i].is_memory_unit)
        {
            const SaveLocation unit = {drives[i].letter, drives[i].name};
            m_shown = (unit.letter == shown) ? (int)m_locations.size() : m_shown;
            m_locations.push_back(unit);
        }
    }
}

bool UnitLocations::HaveChanged() const
{
    return m_version != m_drives.External().Version();
}

bool UnitLocations::Watch()
{
    if (!HaveChanged())
    {
        return false;
    }
    const char shown = Shown().letter;
    List(shown);
    return shown != HARD_DISK_LETTER;
}

bool UnitLocations::Step(int step)
{
    const int count = (int)m_locations.size();
    if (count < 2)
    {
        return false;
    }
    m_shown = (m_shown + step + count) % count;
    return true;
}

int UnitLocations::AskOther(MenuRunner &menus, LPCWSTR title, const std::vector<std::string> &notes, const std::vector<int> &allowed) const
{
    int targets[EXTERNAL_SLOTS + 1];
    bool enabled[EXTERNAL_SLOTS + 1];
    std::vector<std::wstring> texts;
    std::vector<LPCWSTR> labels;
    int initial = -1;
    for (size_t i = 0; i < m_locations.size(); i++)
    {
        if ((int)i != m_shown)
        {
            const int item = (int)texts.size();
            targets[item] = (int)i;
            enabled[item] = allowed[i] != 0;
            initial = (initial < 0 && enabled[item]) ? item : initial;
            texts.push_back(Widen(m_locations[i].name + notes[i]));
        }
    }
    if (initial < 0)
    {
        return -1;
    }
    for (size_t i = 0; i < texts.size(); i++)
    {
        labels.push_back(texts[i].c_str());
    }
    const MenuRequest menu = {title, &labels[0], enabled, (int)labels.size(), initial, MENU_FOOTER_TOP_LEVEL, NULL};
    const int choice = menus.Run(menu);
    return (choice < 0) ? -1 : targets[choice];
}
