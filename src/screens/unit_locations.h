#ifndef UNIT_LOCATIONS_H_
#define UNIT_LOCATIONS_H_

#include "drives.h"
#include "menu_runner.h"
#include "save_library.h"
#include <string>
#include <vector>

// The hard disk and the memory units, and which of them a screen shows
class UnitLocations
{
  public:
    explicit UnitLocations(const Drives &drives);

    // Back to the hard disk
    void Reset();
    // Once a frame. True if a shown memory unit may have been pulled out or
    // swapped, so it has to be read again.
    bool Watch();
    // Since All() was listed: a letter may be another unit's now
    bool HaveChanged() const;
    // To the next one, or the one before. False if there is no other.
    bool Step(int step);

    const SaveLocation &Shown() const
    {
        return m_locations[m_shown];
    }
    int ShownIndex() const
    {
        return m_shown;
    }
    // The hard disk is first
    const std::vector<SaveLocation> &All() const
    {
        return m_locations;
    }

    // Asks for one that isn't shown. The notes, one for each of All(), go after
    // the names; allowed ones can be chosen. An index into All(), or -1.
    int AskOther(MenuRunner &menus, LPCWSTR title, const std::vector<std::string> &notes, const std::vector<int> &allowed) const;

  private:
    void List(char shown);

    const Drives &m_drives;
    int m_version; // Of the listed drives
    std::vector<SaveLocation> m_locations;
    int m_shown;
};

#endif // UNIT_LOCATIONS_H_
