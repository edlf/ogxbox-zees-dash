#ifndef TRANSFER_PACE_H_
#define TRANSFER_PACE_H_

// No XDK headers.

#include <deque>
#include <stdint.h>
#include <string>

// How fast bytes are copied, over the last few seconds. Times are in
// milliseconds, from any clock.
class TransferPace
{
  public:
    TransferPace();

    // True about twice a second, when the speed changes
    bool Add(unsigned long long bytes, uint32_t now);
    // Bytes a second, 0 while it isn't known yet
    unsigned long long Speed() const;

  private:
    struct Sample
    {
        uint32_t time;
        unsigned long long moved;
    };

    std::deque<Sample> m_samples;
    unsigned long long m_moved;
};

// "12.0 MB/s   1:05 left", or nothing without a speed
std::string DescribePace(unsigned long long speed, unsigned long long bytes_left);

#endif // TRANSFER_PACE_H_
