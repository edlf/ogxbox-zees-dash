#include "ata_data.h"
#include <gtest/gtest.h>
#include <string.h>

class AtaData : public testing::Test
{
  protected:
    void SetUp() override
    {
        memset(m_data, 0, sizeof(m_data));
    }
    void PutWord(int word, unsigned int value)
    {
        m_data[2 * word] = (unsigned char)value;
        m_data[2 * word + 1] = (unsigned char)(value >> 8);
    }
    // Swapped in pairs, like drives do
    void PutText(int word, const char *text)
    {
        for (size_t i = 0; i < strlen(text); i++)
        {
            m_data[2 * word + (i ^ 1)] = text[i];
        }
    }
    void PutAttribute(int index, int id, unsigned int value)
    {
        unsigned char *entry = m_data + 2 + index * 12;
        entry[0] = (unsigned char)id;
        memcpy(entry + 5, &value, sizeof(value));
        entry[9] = 0x77; // Something of the maker's
    }
    DriveIdentity Identity() const
    {
        return ReadDriveIdentity(m_data);
    }
    SmartValues Smart() const
    {
        return ReadSmartValues(m_data);
    }

    unsigned char m_data[ATA_DATA_BYTES];
};

TEST_F(AtaData, TextsAreReadInOrderWithoutPadding)
{
    PutText(27, "WDC WD80EB-28CGH2   ");
    PutText(10, "    WD-WMA9N123");
    PutText(23, "24.84G24");
    EXPECT_EQ("WDC WD80EB-28CGH2", Identity().model);
    EXPECT_EQ("WD-WMA9N123", Identity().serial);
    EXPECT_EQ("24.84G24", Identity().firmware);
}

TEST_F(AtaData, SmallDisksCountSectorsWith28Bits)
{
    PutWord(60, 0x8AB0);
    PutWord(61, 0x00EE);
    EXPECT_EQ(0xEE8AB0u, Identity().sectors);
}

TEST_F(AtaData, LargeDisksCountSectorsWith48Bits)
{
    PutWord(60, 0xFFFF);
    PutWord(61, 0x0FFF);
    PutWord(83, 0x4400);
    PutWord(102, 2);
    EXPECT_EQ(0x200000000u, Identity().sectors);
}

TEST_F(AtaData, PhysicalSectorsCanBeLarger)
{
    PutWord(106, 0x6003);
    EXPECT_EQ(4096u, Identity().physical_sector_bytes);
}

TEST_F(AtaData, PhysicalSectorsAreUsually512Bytes)
{
    EXPECT_EQ(512u, Identity().physical_sector_bytes);
}

TEST_F(AtaData, KnowsWhetherADiskIsLocked)
{
    EXPECT_EQ(LOCK_IMPOSSIBLE, Identity().lock);
    PutWord(128, 0x0001);
    EXPECT_EQ(LOCK_OFF, Identity().lock);
    PutWord(128, 0x0003);
    EXPECT_EQ(LOCK_ON, Identity().lock);
}

TEST_F(AtaData, UltraDmaHasTheModeInUseAndTheBest)
{
    PutWord(53, 0x0004);
    PutWord(88, 0x043F);
    EXPECT_EQ(2, Identity().ultra_dma);
    EXPECT_EQ(5, Identity().fastest_ultra_dma);
}

TEST_F(AtaData, UltraDmaIsMinusOneWithoutIt)
{
    PutWord(88, 0x043F);
    EXPECT_EQ(-1, Identity().ultra_dma);
}

TEST_F(AtaData, KnowsTheCable)
{
    EXPECT_EQ(CABLE_NOT_REPORTED, Identity().cable);
    PutWord(93, 0x4000);
    EXPECT_EQ(CABLE_40_WIRES, Identity().cable);
    PutWord(93, 0x6000);
    EXPECT_EQ(CABLE_80_WIRES, Identity().cable);
}

TEST_F(AtaData, SmartHasToBeOn)
{
    PutWord(82, 1);
    EXPECT_FALSE(Identity().has_smart);
    PutWord(85, 1);
    EXPECT_TRUE(Identity().has_smart);
}

TEST_F(AtaData, SmartValuesAreFoundAnywhereInTheTable)
{
    PutAttribute(0, 5, 3);
    PutAttribute(7, 9, 12345);
    PutAttribute(29, 197, 1);
    EXPECT_EQ(3, Smart().replaced_sectors);
    EXPECT_EQ(12345, Smart().hours_on);
    EXPECT_EQ(1, Smart().unreadable_sectors);
}

TEST_F(AtaData, SmartTemperatureLeavesOutTheExtremes)
{
    PutAttribute(0, 194, 0x003C0F22);
    EXPECT_EQ(34, Smart().temperature);
}

TEST_F(AtaData, SmartTemperatureCanBeTheAirflows)
{
    PutAttribute(0, 190, 31);
    EXPECT_EQ(31, Smart().temperature);
}

TEST_F(AtaData, SmartValuesThatArentThereAreMinusOne)
{
    EXPECT_EQ(-1, Smart().temperature);
    EXPECT_EQ(-1, Smart().times_started);
}
