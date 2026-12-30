#ifndef UDF_VOLUME_H_
#define UDF_VOLUME_H_

// UDF 1.02 to 2.60, on pressed discs, discs written once and rewritable ones. No
// XDK headers.

#include "disc_volume.h"
#include "udf_files.h"

class UdfVolume : public DiscVolume
{
  public:
    // reader must outlive it
    explicit UdfVolume(SectorReader &reader);

    bool FindRuns(const DiscItem &file, std::vector<DiscRun> &runs);

  protected:
    bool OpenFormat();
    DiscItem Root() const
    {
        return m_root;
    }
    bool ReadFolder(const DiscItem &folder, std::vector<DiscItem> &items);
    bool ReadDetails(DiscItem &item);

  private:
    typedef std::vector<unsigned char> Descriptor;

    bool HasUdfMark();
    bool ReadVolume();
    bool ReadAnchor(unsigned int sector);
    bool ReadDescriptors(const unsigned char *extent);
    void KeepDescriptor(const unsigned char *data);
    bool ReadPartitions();
    bool ReadPartitionMap(const unsigned char *map);
    bool ReadSparingTable(const unsigned char *map, UdfPartition &partition);
    bool ReadVirtualTable(UdfPartition &partition);
    bool ReadVirtualBlocks(const UdfFile &table, std::vector<unsigned int> &blocks);
    bool ReadMetadata(const unsigned char *map, UdfPartition &partition);
    unsigned int PartitionBelow(const UdfPartition &partition);
    bool ReadRoot();

    SectorReader &m_reader;
    UdfFiles m_files;
    DiscItem m_root;
    Descriptor m_logical_volume;                     // Empty until it's found
    std::map<unsigned int, Descriptor> m_partitions; // By their number
};

#endif // UDF_VOLUME_H_
