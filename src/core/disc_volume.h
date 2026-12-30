#ifndef DISC_VOLUME_H_
#define DISC_VOLUME_H_

// The files of a disc written with a PC, whatever its format. No XDK headers.

#include <string>
#include <vector>

const unsigned int DISC_SECTOR_SIZE = 2048;

class SectorReader
{
  public:
    virtual ~SectorReader()
    {
    }
    virtual bool ReadSector(unsigned int sector, unsigned char *data) = 0;
    // Of the whole disc, 0 if it isn't known
    virtual unsigned int SectorCount() = 0;
};

// As written, minutes_east of Greenwich
struct DiscTime
{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int minutes_east;
};

struct DiscItem
{
    std::string name;
    bool is_folder;
    unsigned long long size;
    DiscTime modified;
    // Where the volume finds it
    unsigned int block;
    unsigned int partition; // Always 0 with ISO 9660
};

// Part of a file, in one piece on the disc
struct DiscRun
{
    unsigned int first_sector;
    unsigned int first_byte; // In that sector
    unsigned long long size;
    bool is_empty; // Not on the disc: only zeros
};

class DiscVolume
{
  public:
    DiscVolume() : m_knows_folder(false)
    {
    }
    virtual ~DiscVolume()
    {
    }
    // For each new disc. False if it has another format.
    bool Open();
    // Where a file's contents are, in order
    virtual bool FindRuns(const DiscItem &file, std::vector<DiscRun> &runs) = 0;
    // Paths start with a backslash, "\" is the disc. False if it can't be read or
    // isn't there.
    bool List(const std::string &folder, std::vector<DiscItem> &items);
    bool Find(const std::string &path, DiscItem &item);

  protected:
    virtual bool OpenFormat() = 0;
    virtual DiscItem Root() const = 0;
    // The names, whether they are folders and where they are
    virtual bool ReadFolder(const DiscItem &folder, std::vector<DiscItem> &items) = 0;
    // The size and time
    virtual bool ReadDetails(DiscItem &item) = 0;

  private:
    bool KnowFolder(const std::string &folder);

    // The folder that was read last, since its files are asked for one by one
    bool m_knows_folder;
    std::string m_folder;
    std::vector<DiscItem> m_items; // Without details
};

// Big-endian Unicode. Characters outside Latin-1 become '_', so the name can be
// copied to the hard disk.
std::string DecodeWideDiscName(const unsigned char *bytes, size_t size);

#endif // DISC_VOLUME_H_
