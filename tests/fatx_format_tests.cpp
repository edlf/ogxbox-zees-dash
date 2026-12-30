#include "fatx_format.h"
#include <gtest/gtest.h>
#include <string.h>
#include <vector>

static const uint64_t MEGABYTE = 1024 * 1024;
static const uint64_t GIGABYTE = 1024 * MEGABYTE;

// Keeps the first bytes, and where was written last
class FakeVolume : public FatxTarget
{
  public:
    FakeVolume() : m_data(2 * MEGABYTE, '#'), m_last_offset(0), m_writes_left(1000000)
    {
    }
    bool Write(uint64_t offset, const void *data, size_t size)
    {
        if (m_writes_left-- <= 0)
        {
            return false;
        }
        if (offset + size <= m_data.size())
        {
            memcpy(&m_data[(size_t)offset], data, size);
        }
        m_last_offset = offset;
        return true;
    }
    void SetPercent(int)
    {
    }
    void FailAfter(int writes)
    {
        m_writes_left = writes;
    }
    unsigned int Number(size_t offset) const
    {
        unsigned int value;
        memcpy(&value, &m_data[offset], 4);
        return value;
    }
    std::string Text(size_t offset, size_t size) const
    {
        return m_data.substr(offset, size);
    }
    uint64_t LastOffset() const
    {
        return m_last_offset;
    }

  private:
    std::string m_data;
    uint64_t m_last_offset;
    int m_writes_left;
};

TEST(FatxFormat, SmallPartition)
{
    FakeVolume target;
    const FatxVolume volume = {500 * MEGABYTE, false};
    ASSERT_TRUE(FormatFatx(target, volume, 0x12345678));
    EXPECT_EQ("FATX", target.Text(0, 4));
    EXPECT_EQ(0x12345678u, target.Number(4));
    EXPECT_EQ(32u, target.Number(8));
    EXPECT_EQ(1u, target.Number(12));
    EXPECT_EQ(0xFFFFFFF8u, target.Number(0x1000)); // Two entries of 2 bytes
    EXPECT_EQ(0u, target.Number(0x1004));
    // 32001 entries of 2 bytes, in whole 4 KB
    const size_t root = 0x1000 + 0x10000;
    EXPECT_EQ(0u, target.Number(root - 4));
    EXPECT_EQ(std::string(0x4000, '\xFF') + "#", target.Text(root, 0x4001));
}

TEST(FatxFormat, LargePartitionHasLongEntries)
{
    FakeVolume target;
    const FatxVolume volume = {5 * GIGABYTE, false};
    ASSERT_TRUE(FormatFatx(target, volume, 1));
    EXPECT_EQ(0xFFFFFFF8u, target.Number(0x1000));
    EXPECT_EQ(0xFFFFFFFFu, target.Number(0x1004));
    EXPECT_EQ(0u, target.Number(0x1008));
}

TEST(FatxFormat, MemoryUnitsCountInLargerSectors)
{
    FakeVolume target;
    const FatxVolume volume = {8 * MEGABYTE, true};
    ASSERT_TRUE(FormatFatx(target, volume, 1));
    EXPECT_EQ(4u, target.Number(8));
}

TEST(FatxFormat, ClustersGrowWithTheVolume)
{
    const FatxVolume sizes[] = {{256 * GIGABYTE, false}, {257 * GIGABYTE, false}, {2000 * GIGABYTE, false}};
    EXPECT_EQ(16u * 1024, FatxClusterBytes(sizes[0]));
    EXPECT_EQ(32u * 1024, FatxClusterBytes(sizes[1]));
    EXPECT_EQ(128u * 1024, FatxClusterBytes(sizes[2]));
}

TEST(FatxFormat, InterruptedIsNotFormatted)
{
    FakeVolume target;
    target.FailAfter(2);
    const FatxVolume volume = {500 * MEGABYTE, false};
    EXPECT_FALSE(FormatFatx(target, volume, 1));
    EXPECT_EQ("\xFF\xFF\xFF\xFF", target.Text(0, 4));
}

TEST(FatxFormat, HeaderComesLast)
{
    FakeVolume target;
    const FatxVolume volume = {500 * MEGABYTE, false};
    FormatFatx(target, volume, 1);
    EXPECT_EQ(0u, target.LastOffset());
}

TEST(FatxFormat, TooSmall)
{
    FakeVolume target;
    const FatxVolume volume = {16 * 1024, true};
    EXPECT_FALSE(FormatFatx(target, volume, 1));
}
