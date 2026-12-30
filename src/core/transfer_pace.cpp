#include "transfer_pace.h"
#include "text_utils.h"
#include "translation.h"

static const uint32_t SAMPLE_MS = 500;
static const size_t SAMPLES_MAX = 11; // Five seconds
static const uint32_t KNOWN_AFTER_MS = 1000;
static const unsigned long long MS_PER_SECOND = 1000;
static const unsigned long long SHOWN_SECONDS_MAX = 100 * 60 * 60 - 1;

TransferPace::TransferPace() : m_moved(0)
{
}

// The first bytes took a time nobody measured: they only start the clock
bool TransferPace::Add(unsigned long long bytes, uint32_t now)
{
    m_moved += bytes;
    if (!m_samples.empty() && now - m_samples.back().time < SAMPLE_MS)
    {
        return false;
    }
    const Sample sample = {now, m_moved};
    m_samples.push_back(sample);
    if (m_samples.size() > SAMPLES_MAX)
    {
        m_samples.pop_front();
    }
    return true;
}

unsigned long long TransferPace::Speed() const
{
    if (m_samples.empty())
    {
        return 0;
    }
    const uint32_t passed = m_samples.back().time - m_samples.front().time;
    const unsigned long long moved = m_samples.back().moved - m_samples.front().moved;
    return (passed < KNOWN_AFTER_MS) ? 0 : moved * MS_PER_SECOND / passed;
}

std::string DescribePace(unsigned long long speed, unsigned long long bytes_left)
{
    if (speed == 0)
    {
        return "";
    }
    const unsigned long long seconds = (bytes_left + speed - 1) / speed;
    const unsigned long long shown = (seconds < SHOWN_SECONDS_MAX) ? seconds : SHOWN_SECONDS_MAX;
    return Say("%1/s   %2 left", FormatSize(speed), FormatDuration((unsigned int)(shown * MS_PER_SECOND)));
}
