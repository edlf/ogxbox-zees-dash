#ifndef ARCHIVE_JOBS_H_
#define ARCHIVE_JOBS_H_

#include "archive_file.h"
#include "byte_stream.h"
#include "file_stream.h"
#include "skipping_task.h"
#include "zip_writer.h"

// Something in an archive
struct ArchiveSelection
{
    std::string archive;            // Its file
    std::string folder;             // Inside it, empty for the top
    std::vector<std::string> names; // In folder. None: everything.
};

// What is in an archive, which can take a moment on a disc
class ArchiveListJob : public FileTask
{
  public:
    explicit ArchiveListJob(const std::string &archive) : m_path(archive)
    {
    }
    void Run();
    const std::vector<ArchiveEntry> &Entries() const
    {
        return m_entries;
    }

  private:
    std::string m_path;
    std::vector<ArchiveEntry> m_entries;
};

// Unpacks files and folders
class UnpackJob : public SkippingTask, private ByteSink
{
  public:
    UnpackJob(const ArchiveSelection &selection, const std::string &target_folder);
    void Run();
    bool IsCopying() const
    {
        return true;
    }

  private:
    bool IsChosen(const ArchiveEntry &entry) const;
    std::string PathBelow(const ArchiveEntry &entry) const;
    bool Choose();
    void ChooseTargets();
    void CountNewNames(const std::vector<std::string> &paths, const std::vector<std::string> &targets);
    bool Measure();
    bool MeasureOne(size_t chosen);
    const std::string &PathInArchive(size_t chosen) const;
    // One of the chosen
    bool UnpackOne(size_t chosen);
    bool MakeFolders(const std::string &folder);
    bool Write(const void *data, size_t size);
    bool Pass(size_t size);

    ArchiveSelection m_selection;
    std::string m_target_folder;
    ArchiveFile m_archive;
    std::vector<size_t> m_chosen;
    std::vector<std::string> m_targets; // One for each of them
    bool m_is_measured;
    FileStream *m_file; // Being written
    std::string m_made_folder; // The last one
};

// Packs files and folders into a new zip. None is left if nothing could be packed.
class ZipJob : public SkippingTask, private RewindableSink
{
  public:
    ZipJob(const std::vector<std::string> &sources, const std::string &zip);
    void Run();
    bool IsCopying() const
    {
        return true;
    }

  private:
    struct Item
    {
        std::string source;
        std::string name; // In the zip
        FileEntry entry;
    };

    bool Collect(const std::string &path, const std::string &name);
    bool CollectOne(const Item &item);
    bool PackAll();
    bool PackItems(ZipWriter &writer);
    // False with the item's error, or none if the zip failed
    bool PackOne(ZipWriter &writer, const Item &item);
    bool PackContents(ZipWriter &writer, FileStream &source, const std::string &path);
    bool Write(const void *data, size_t size);
    bool GoBackTo(unsigned long long offset);

    std::vector<std::string> m_sources;
    std::string m_zip;
    std::vector<Item> m_items;
    bool m_is_empty; // Nothing is in the zip
    FileStream m_file;
};

#endif // ARCHIVE_JOBS_H_
