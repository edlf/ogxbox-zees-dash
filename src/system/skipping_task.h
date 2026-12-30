#ifndef SKIPPING_TASK_H_
#define SKIPPING_TASK_H_

#include "file_task.h"
#include "skipped_items.h"

// Work on many files. The first error stops it, unless it offers to skip what fails.
class SkippingTask : public FileTask
{
  public:
    SkippingTask() : m_offers_to_skip(false)
    {
    }

    // Asks at the first error
    void OfferToSkip()
    {
        m_offers_to_skip = true;
    }
    const SkippedItems &Skipped() const
    {
        return m_skipped;
    }

  protected:
    // After path failed. False if the work stops.
    bool SkipFailed(const std::string &path);

  private:
    bool m_offers_to_skip;
    SkippedItems m_skipped;
};

#endif // SKIPPING_TASK_H_
