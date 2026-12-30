#include "partition_table.h"
#include <gtest/gtest.h>
#include <string.h>

class PartitionTableSector : public testing::Test
{
  protected:
    void SetUp() override
    {
        memset(m_sector, 0, sizeof(m_sector));
        memcpy(m_sector, "****PARTINFO****", 16);
        Put(0x10, 1, 1);
    }
    void Put(int offset, uint32_t value, int bytes)
    {
        for (int i = 0; i < bytes; i++)
        {
            m_sector[offset + i] = (unsigned char)(value >> (8 * i));
        }
    }
    // Partition 6, F
    void PutExtraPartition()
    {
        const int entry = 0x30 + 5 * 0x20;
        memcpy(m_sector + entry, "XBOX EXTRA F    ", 16);
        Put(entry + 16, 0x80000000, 4);
        Put(entry + 20, 0x00EE8AB0, 4);
        Put(entry + 24, 0x00001000, 4);
        Put(entry + 30, 0x0001, 2);
    }

    unsigned char m_sector[SECTOR_BYTES];
};

TEST_F(PartitionTableSector, ReadsAPartition)
{
    PutExtraPartition();
    const TablePartition f = ReadPartitionTable(m_sector).partitions[5];
    EXPECT_TRUE(f.is_used);
    EXPECT_EQ("XBOX EXTRA F", f.name);
    EXPECT_EQ(0xEE8AB0u, f.start);
    EXPECT_EQ(0x100001000u, f.sectors);
}

TEST_F(PartitionTableSector, IgnoresTheHighBitsOfOldTables)
{
    PutExtraPartition();
    Put(0x10, 0, 1);
    EXPECT_EQ(0x1000u, ReadPartitionTable(m_sector).partitions[5].sectors);
}

TEST_F(PartitionTableSector, UnusedOnesAreEmpty)
{
    PutExtraPartition();
    EXPECT_FALSE(ReadPartitionTable(m_sector).partitions[6].is_used);
}

TEST_F(PartitionTableSector, WithoutTheMagicThereIsNoTable)
{
    PutExtraPartition();
    m_sector[0] = 'x';
    const PartitionTable table = ReadPartitionTable(m_sector);
    EXPECT_FALSE(table.is_there);
    EXPECT_FALSE(table.partitions[5].is_used);
}

TEST(FatxHeader, HasTheClusterSize)
{
    unsigned char sector[SECTOR_BYTES] = {'F', 'A', 'T', 'X', 1, 2, 3, 4, 128};
    EXPECT_EQ(64u * 1024, ReadFatxClusterBytes(sector));
}

TEST(FatxHeader, RefusesAnythingElse)
{
    unsigned char odd[SECTOR_BYTES] = {'F', 'A', 'T', 'X', 1, 2, 3, 4, 100};
    unsigned char other[SECTOR_BYTES] = {'N', 'T', 'F', 'S', 1, 2, 3, 4, 128};
    EXPECT_EQ(0u, ReadFatxClusterBytes(odd));
    EXPECT_EQ(0u, ReadFatxClusterBytes(other));
}
