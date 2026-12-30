#ifndef STOP_CHECK_H_
#define STOP_CHECK_H_

// Whether slow work was cancelled
class StopCheck
{
  public:
    virtual ~StopCheck()
    {
    }
    virtual bool IsStopped() const = 0;
};

#endif // STOP_CHECK_H_
