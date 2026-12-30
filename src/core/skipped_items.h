#ifndef SKIPPED_ITEMS_H_
#define SKIPPED_ITEMS_H_

// No XDK headers.

#include <set>
#include <string>
#include <vector>

// Files and folders that a job left out because something was wrong with them
class SkippedItems
{
  public:
    void Add(const std::string &path, const std::string &problem);
    bool IsEmpty() const;
    bool Has(const std::string &path) const;
    // Anywhere in it
    bool HasInside(const std::string &folder) const;
    // How many, and the first problems
    std::string Describe() const;

  private:
    std::set<std::string> m_paths;
    std::vector<std::string> m_first_problems;
};

#endif // SKIPPED_ITEMS_H_
