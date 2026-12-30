#ifndef FILE_JOBS_H_
#define FILE_JOBS_H_

#include "file_stream.h"
#include "skipping_task.h"
#include <set>
#include <string>
#include <vector>

// Copies, moves or deletes files and whole folders. What is skipped stays where it
// is, also in a move.
class FileJob : public SkippingTask
{
  public:
    enum Kind
    {
        COPY,
        MOVE,
        REMOVE
    };

    // target_folder is where the sources go, empty for REMOVE
    FileJob(Kind kind, const std::vector<std::string> &sources, const std::string &target_folder);
    // Other names than the sources', one for each
    void SetTargetNames(const std::vector<std::string> &names)
    {
        m_target_names = names;
    }

    // For a copy that was interrupted: files that are there with the same size stay
    void SkipCopied()
    {
        m_skips_copied = true;
    }

    void Run();
    bool IsCopying() const
    {
        return m_kind != REMOVE;
    }

  private:
    bool MeasureAll();
    void ChooseTargetNames();
    std::string TargetOf(size_t source) const;
    std::vector<std::string> TargetsOf(const std::vector<FileEntry> &entries, const std::string &folder) const;
    // Counts path and what is in it. False if something can't go to target.
    bool Measure(const std::string &path, const std::string &target);
    bool MeasureOne(const FileEntry &entry, const std::string &path, const std::string &target);
    bool Copy(const std::string &source, const std::string &target);
    bool CopyFolder(const std::string &source, const std::string &target);
    bool CopyOneFile(const std::string &source, const std::string &target);
    bool CopyContents(FileStream &source, FileStream &target);
    // Only names change, so it takes no room
    bool MoveWithinDrive(const std::string &source, const std::string &target);
    bool MergeFolder(const std::string &source, const std::string &target);
    // After a move only what was copied: something else can have arrived meanwhile
    bool Remove(const std::string &path);
    // Unless it holds something that was skipped
    bool RemoveEmptied(const std::string &folder);
    bool RunOne(size_t index);
    bool IsCopied(const FileEntry &original, const std::string &target) const;

    Kind m_kind;
    std::vector<std::string> m_sources;
    std::string m_target_folder;
    std::vector<std::string> m_target_names; // Empty: like the sources'
    bool m_is_measured;
    bool m_skips_copied;
    std::set<std::string> m_moved; // Files that are at their target now, until they're removed here
    std::vector<unsigned char> m_buffer;
};

#endif // FILE_JOBS_H_
