#include "skipping_task.h"

bool SkippingTask::SkipFailed(const std::string &path)
{
    if (!m_offers_to_skip || !IsWatched() || IsCancelled())
    {
        return false;
    }
    const std::string problem = Error();
    if (m_skipped.IsEmpty() && !AskToGoOnAfterError())
    {
        Cancel();
        SetError("");
        return false;
    }
    m_skipped.Add(path, problem);
    SetError("");
    return !IsCancelled();
}
