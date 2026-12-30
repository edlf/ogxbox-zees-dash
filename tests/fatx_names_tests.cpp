#include "fatx_names.h"
#include "path_utils.h"
#include <gtest/gtest.h>

TEST(FatxNames, StayWhenTheyAreValid)
{
    EXPECT_EQ("My game (USA).iso", MakeFatxName("My game (USA).iso"));
}

TEST(FatxNames, LoseTheirAccents)
{
    EXPECT_EQ("Pokemon a.txt", MakeFatxName("Pok\xE9mon \xE0.txt"));
}

TEST(FatxNames, LoseTheirAccentsInUtf8)
{
    EXPECT_EQ("Pokemon.txt", MakeFatxName("Pok\xC3\xA9mon.txt"));
}

TEST(FatxNames, HaveNoCharactersTheXboxDoesntKnow)
{
    EXPECT_EQ("a_b_ c.txt", MakeFatxName("a+b, c.txt"));
}

TEST(FatxNames, KeepTheExtensionWhenTheyGetShorter)
{
    const std::string name = MakeFatxName(std::string(60, 'a') + ".flac");
    EXPECT_TRUE(IsValidFatxName(name));
    EXPECT_EQ(".flac", name.substr(name.size() - 5));
}

TEST(FatxNames, StayDifferentWhenTheyGetShorter)
{
    EXPECT_NE(MakeFatxName(std::string(60, 'a') + "1"), MakeFatxName(std::string(60, 'a') + "2"));
}

TEST(FatxNames, AreTheSameEveryTime)
{
    EXPECT_EQ(MakeFatxName(std::string(60, 'a')), MakeFatxName(std::string(60, 'a')));
}

TEST(FatxNames, AreTheSameInUtf8AndLatin1WhenTheyGetShorter)
{
    const std::string end = ", a long name that goes on and on and on.iso";
    EXPECT_EQ("Cafe_ a long name that goes on an~5434.iso", MakeFatxName("Caf\xC3\xA9" + end));
    EXPECT_EQ("Cafe_ a long name that goes on an~5434.iso", MakeFatxName("Caf\xE9" + end));
}

TEST(FatxPath, HasEveryPartFixed)
{
    EXPECT_EQ("E:\\a_b\\c_d.txt", MakeFatxPath("E:\\a+b\\c+d.txt"));
}

TEST(FatxPath, MayBeADrive)
{
    EXPECT_EQ("E:\\", MakeFatxPath("E:\\"));
}

static std::vector<std::string> fix_two(const std::string &first, const std::string &second)
{
    std::vector<std::string> names;
    names.push_back(first);
    names.push_back(second);
    return MakeFatxNames(names);
}

TEST(FatxNamesOfAFolder, StayWhenTheyAreValid)
{
    const std::vector<std::string> fixed = fix_two("a.txt", "b.txt");
    EXPECT_EQ("a.txt", fixed[0]);
    EXPECT_EQ("b.txt", fixed[1]);
}

TEST(FatxNamesOfAFolder, StayDifferentWhenOnlyTheirCaseIs)
{
    const std::vector<std::string> fixed = fix_two("readme.txt", "README.txt");
    EXPECT_EQ("README.txt", fixed[1]);
    EXPECT_STRCASENE(fixed[0].c_str(), fixed[1].c_str());
    EXPECT_TRUE(IsValidFatxName(fixed[0]));
}

TEST(FatxNamesOfAFolder, DontReplaceAValidOne)
{
    const std::vector<std::string> fixed = fix_two("Caf\xE9.txt", "cafe.txt");
    EXPECT_EQ("cafe.txt", fixed[1]);
    EXPECT_NE("Cafe.txt", fixed[0]);
    EXPECT_TRUE(IsValidFatxName(fixed[0]));
    EXPECT_EQ(".txt", fixed[0].substr(fixed[0].size() - 4));
}

TEST(FatxNamesOfAFolder, StayDifferentWhenBothChange)
{
    const std::vector<std::string> fixed = fix_two("a+b.txt", "a,b.txt");
    EXPECT_NE(fixed[0], fixed[1]);
}

TEST(FatxNamesOfAFolder, DontDependOnTheOrder)
{
    const std::vector<std::string> fixed = fix_two("a+b.txt", "a,b.txt");
    const std::vector<std::string> turned = fix_two("a,b.txt", "a+b.txt");
    EXPECT_EQ(fixed[0], turned[1]);
    EXPECT_EQ(fixed[1], turned[0]);
}

TEST(FatxPaths, AFolderInTwoCasesStaysOne)
{
    std::vector<std::string> paths;
    paths.push_back("Data\\one.txt");
    paths.push_back("data\\two.txt");
    EXPECT_EQ(paths, MakeFatxPaths(paths));
}

TEST(FatxPaths, FilesFollowTheirFolder)
{
    std::vector<std::string> paths;
    paths.push_back("caf\xE9\\one.txt");
    paths.push_back("caf\xE9\\\xE9.txt");
    paths.push_back("cafe\\two.txt");
    paths.push_back("caf\xE9");
    const std::vector<std::string> fixed = MakeFatxPaths(paths);
    EXPECT_NE("cafe", fixed[3]);
    EXPECT_EQ(fixed[3] + "\\one.txt", fixed[0]);
    EXPECT_EQ(fixed[3] + "\\e.txt", fixed[1]);
    EXPECT_EQ("cafe\\two.txt", fixed[2]);
}
