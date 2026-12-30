#ifndef PROGRESS_TASK_H_
#define PROGRESS_TASK_H_

#include <xtl.h>
#include <string>

// Slow work on its own thread, watched and cancelled from the screen
class ProgressTask
{
  public:
    ProgressTask();
    virtual ~ProgressTask();

    // On the worker thread
    virtual void Run() = 0;
    // It makes files from others
    virtual bool IsCopying() const
    {
        return false;
    }

    // From the screen's thread
    int Percent() const
    {
        return (int)m_percent;
    }
    std::string Status() const;
    // How fast it is, for work that copies. Empty if that isn't known.
    std::string Pace() const;
    // For work that must not stop halfway. Before Run().
    void ForbidCancel()
    {
        m_can_cancel = false;
    }
    bool CanCancel() const
    {
        return m_can_cancel;
    }
    void Cancel()
    {
        m_cancelled = m_can_cancel ? 1 : 0;
    }
    bool IsCancelled() const
    {
        return m_cancelled != 0;
    }

    // Someone answers what AskToGoOn() asks. Before Run().
    void SetWatched(bool is_watched)
    {
        m_is_watched = is_watched;
    }
    // It waits for Answer()
    bool IsAsking() const
    {
        return m_is_asking != 0;
    }
    // What went wrong
    std::string Problem() const;
    void Answer(bool goes_on);

  protected:
    bool IsWatched() const
    {
        return m_is_watched;
    }
    // On the worker thread. False if it should stop.
    bool AskToGoOn(const std::string &problem);
    void SetPercent(int percent)
    {
        m_percent = percent;
    }
    void SetStatus(const std::string &status);
    void SetPace(const std::string &pace);

  private:
    ProgressTask(const ProgressTask &);
    ProgressTask &operator=(const ProgressTask &);

    std::string LockedCopy(const std::string &text) const;
    void LockedSet(std::string &text, const std::string &value);

    volatile LONG m_percent;
    volatile LONG m_cancelled;
    volatile LONG m_is_asking;
    bool m_can_cancel;
    bool m_is_watched;
    bool m_goes_on;
    HANDLE m_answered;
    mutable CRITICAL_SECTION m_lock; // Guards the texts
    std::string m_status;
    std::string m_pace;
    std::string m_problem;
};

#endif // PROGRESS_TASK_H_
