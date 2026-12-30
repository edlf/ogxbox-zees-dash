#ifndef ISO_VOLUME_H_
#define ISO_VOLUME_H_

// ISO 9660, with Joliet's long names. No XDK headers.

#include "disc_volume.h"

class IsoVolume : public DiscVolume
{
  public:
    // reader must outlive it
    explicit IsoVolume(SectorReader &reader);

    bool FindRuns(const DiscItem &file, std::vector<DiscRun> &runs);

  protected:
    bool OpenFormat();
    DiscItem Root() const
    {
        return m_root;
    }
    bool ReadFolder(const DiscItem &folder, std::vector<DiscItem> &items);
    // The folder has them
    bool ReadDetails(DiscItem &item);

  private:
    DiscItem ParseItem(const unsigned char *record) const;

    SectorReader &m_reader;
    DiscItem m_root;
    bool m_long_names;
};

#endif // ISO_VOLUME_H_
