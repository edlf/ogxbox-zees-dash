#ifndef UDF_FILES_H_
#define UDF_FILES_H_

// Where a UDF disc has its files' contents. The numbers on the disc are blocks of
// a partition, which isn't always in one piece. No XDK headers.

#include "disc_volume.h"
#include <map>
#include <string>
#include <vector>

struct UdfAddress
{
    unsigned int partition; // Its place among the disc's
    unsigned int block;
};

enum UdfPartitionKind
{
    UDF_PLAIN,
    UDF_SPARABLE, // Rewritable discs: worn out packets were replaced
    UDF_VIRTUAL,  // Discs written once: a table tells where changed blocks went
    UDF_METADATA  // The blocks are a file's
};

struct UdfPartition
{
    UdfPartitionKind kind;
    unsigned int number;       // Several can be about the same part of the disc
    unsigned int first_sector; // Plain and sparable
    unsigned int packet_blocks;
    std::map<unsigned int, unsigned int> replaced_packets; // First block -> sector
    std::vector<unsigned int> virtual_blocks;              // Blocks of the plain partition
    std::vector<DiscRun> metadata;
};

enum UdfFileType
{
    UDF_TYPE_UNKNOWN = 0, // Old virtual tables too
    UDF_TYPE_FOLDER = 4,
    UDF_TYPE_VIRTUAL_TABLE = 248
};

// How a file's contents are described
enum UdfAllocation
{
    UDF_SHORT_ADDRESSES = 0,
    UDF_LONG_ADDRESSES = 1,
    UDF_EMBEDDED = 3 // They are in the description's place
};

struct UdfFile
{
    int type;
    unsigned long long size;
    DiscTime modified;
    int allocation;
    unsigned int partition;
    unsigned int sector;     // Of its description
    unsigned int extents_at; // In that sector
    std::vector<unsigned char> extents;
};

enum UdfTag
{
    UDF_TAG_ANCHOR = 2,
    UDF_TAG_POINTER = 3,
    UDF_TAG_PARTITION = 5,
    UDF_TAG_LOGICAL_VOLUME = 6,
    UDF_TAG_TERMINATOR = 8,
    UDF_TAG_FILE_SET = 256,
    UDF_TAG_NAME = 257,
    UDF_TAG_EXTENTS = 258,
    UDF_TAG_FILE = 261,
    UDF_TAG_EXTENDED_FILE = 266
};

// 0 if there is none
unsigned int ReadUdfTag(const unsigned char *descriptor);
// A 16-byte address: length, block, partition
UdfAddress ReadUdfAddress(const unsigned char *bytes);

class UdfFiles
{
  public:
    // reader must outlive it
    explicit UdfFiles(SectorReader &reader) : m_reader(reader)
    {
    }
    std::vector<UdfPartition> &Partitions()
    {
        return m_partitions;
    }
    bool ReadBlock(const UdfAddress &address, unsigned char *data);
    bool ReadFile(const UdfAddress &address, UdfFile &file);
    bool FindRuns(const UdfFile &file, std::vector<DiscRun> &runs);
    // Folders and tables; false if it's too long for one
    bool ReadContents(const UdfFile &file, std::vector<unsigned char> &contents);

  private:
    bool FindSectors(const UdfAddress &address, unsigned int &sector, unsigned int &count) const;
    bool AddExtent(UdfAddress address, unsigned int size, std::vector<DiscRun> &runs) const;
    bool AddExtents(const UdfFile &file, std::vector<DiscRun> &runs);
    bool ReadMoreExtents(const UdfAddress &address, std::vector<unsigned char> &extents);

    SectorReader &m_reader;
    std::vector<UdfPartition> m_partitions;
};

#endif // UDF_FILES_H_
