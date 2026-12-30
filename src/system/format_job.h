#ifndef FORMAT_JOB_H_
#define FORMAT_JOB_H_

#include "external_drives.h"
#include "fatx_format.h"
#include "file_task.h"
#include "raw_device.h"

enum FormatKind
{
    FORMAT_FATX, // The Xbox's own
    FORMAT_FAT32,
    FORMAT_EXFAT
};

// Makes a drive empty that nothing uses, see Drives::Release(). Cancelled or
// failed, it's left without a file system.
class FormatJob : public FileTask, private FatxTarget
{
  public:
    FormatJob(const ReleasedDrive &drive, FormatKind kind);
    void Run();

  private:
    bool FormatAsFatx();
    bool FormatAsFat();
    bool Write(uint64_t offset, const void *data, size_t size);
    void SetPercent(int percent);

    ReleasedDrive m_drive;
    FormatKind m_kind;
    RawDevice m_device;
};

#endif // FORMAT_JOB_H_
