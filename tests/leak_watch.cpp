#include <crtdbg.h>
#include <gtest/gtest.h>

// Compares the memory in use before and after each test. Only debug builds know it.
class LeakWatch : public testing::EmptyTestEventListener
{
  public:
    void OnTestStart(const testing::TestInfo &) override
    {
        _CrtMemCheckpoint(&m_before);
    }

    void OnTestEnd(const testing::TestInfo &test) override
    {
        _CrtMemState after = {};
        _CrtMemState kept = {};
        _CrtMemCheckpoint(&after);
        const bool has_changed = _CrtMemDifference(&kept, &m_before, &after) != 0;
        // What failed keeps its message
        if (has_changed && kept.lSizes[_NORMAL_BLOCK] > 0 && !test.result()->Failed())
        {
            ADD_FAILURE() << "It left " << kept.lSizes[_NORMAL_BLOCK] << " bytes of memory behind, in " << kept.lCounts[_NORMAL_BLOCK] << " blocks.";
        }
    }

  private:
    _CrtMemState m_before = {};
};

class LeakWatchInstaller
{
  public:
    LeakWatchInstaller()
    {
        testing::UnitTest::GetInstance()->listeners().Append(new LeakWatch);
    }
};

static const LeakWatchInstaller g_installer;
