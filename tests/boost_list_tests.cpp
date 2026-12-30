#include "boost_list.h"
#include <gtest/gtest.h>

TEST(BoostList, HasFolders)
{
    BoostEntry entry;
    ASSERT_TRUE(ParseBoostLine("D,/E/Games/Halo, the game", entry));
    EXPECT_TRUE(entry.is_folder);
    EXPECT_EQ("/E/Games/Halo, the game", entry.name);
}

TEST(BoostList, HasFilesWithTheirSizes)
{
    BoostEntry entry;
    ASSERT_TRUE(ParseBoostLine("F,a, b.txt,5000000000", entry));
    EXPECT_FALSE(entry.is_folder);
    EXPECT_EQ("a, b.txt", entry.name);
    EXPECT_EQ(5000000000ULL, entry.size);
}

TEST(BoostList, HasNothingElse)
{
    BoostEntry entry;
    EXPECT_FALSE(ParseBoostLine("F,a.txt", entry));
    EXPECT_FALSE(ParseBoostLine("F,a.txt,big", entry));
    EXPECT_FALSE(ParseBoostLine("D,", entry));
    EXPECT_FALSE(ParseBoostLine("X,a.txt,1", entry));
    EXPECT_FALSE(ParseBoostLine("", entry));
}

static BoostEntry sample_entry(bool is_folder, const std::string &name)
{
    const BoostEntry entry = {is_folder, name, 5000000000ULL};
    return entry;
}

TEST(BoostList, IsWrittenAsItIsRead)
{
    EXPECT_EQ("D,/E/Games/Halo", FormatBoostLine(sample_entry(true, "/E/Games/Halo")));
    EXPECT_EQ("F,a, b.txt,5000000000", FormatBoostLine(sample_entry(false, "a, b.txt")));
}

TEST(BoostList, IsAnsweredWithAPort)
{
    EXPECT_EQ(4001, ParseBoostPort("- 12 4001"));
    EXPECT_EQ(0, ParseBoostPort("- 12"));
    EXPECT_EQ(0, ParseBoostPort("No port is free."));
}

TEST(BoostList, TakesFtpAndXboxPaths)
{
    EXPECT_EQ("/E/Games/Halo", ResolveBoostFolder("/F", "/E/Games/Halo"));
    EXPECT_EQ("/E:/Games/Halo", ResolveBoostFolder("/F", "E:\\Games\\Halo"));
    EXPECT_EQ("/F/Halo", ResolveBoostFolder("/F", "Halo"));
}
