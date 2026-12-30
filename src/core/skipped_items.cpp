#include "skipped_items.h"
#include "text_utils.h"
#include "translation.h"

static const size_t SHOWN_PROBLEMS = 3;

void SkippedItems::Add(const std::string &path, const std::string &problem)
{
    m_paths.insert(path);
    const bool is_repeated = !m_first_problems.empty() && m_first_problems.back() == problem;
    if (!is_repeated && m_first_problems.size() < SHOWN_PROBLEMS)
    {
        m_first_problems.push_back(problem);
    }
}

bool SkippedItems::IsEmpty() const
{
    return m_paths.empty();
}

bool SkippedItems::Has(const std::string &path) const
{
    return m_paths.count(path) != 0;
}

bool SkippedItems::HasInside(const std::string &folder) const
{
    const bool is_drive = !folder.empty() && folder[folder.size() - 1] == '\\';
    const std::string start = is_drive ? folder : folder + "\\";
    const std::set<std::string>::const_iterator first = m_paths.lower_bound(start);
    return first != m_paths.end() && first->compare(0, start.size(), start) == 0;
}

std::string SkippedItems::Describe() const
{
    const int count = (int)m_paths.size();
    std::string text = (count == 1) ? Translated("1 item was skipped:") : FormatText(Translated("%d items were skipped:"), count);
    for (size_t i = 0; i < m_first_problems.size(); i++)
    {
        text += "\n" + m_first_problems[i];
    }
    const int unnamed = count - (int)m_first_problems.size();
    return (unnamed > 0) ? text + "\n" + FormatText(Translated("and %d more"), unnamed) : text;
}
