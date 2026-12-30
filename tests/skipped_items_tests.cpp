#include "skipped_items.h"
#include <gtest/gtest.h>

TEST(SkippedItems, StartEmpty)
{
    const SkippedItems skipped;
    EXPECT_TRUE(skipped.IsEmpty());
}

TEST(SkippedItems, KnowWhichTheyAre)
{
    SkippedItems skipped;
    skipped.Add("E:\\Games\\a.bin", "");
    EXPECT_TRUE(skipped.Has("E:\\Games\\a.bin"));
    EXPECT_FALSE(skipped.Has("E:\\Games\\b.bin"));
}

TEST(SkippedItems, AreFoundInTheFoldersAround)
{
    SkippedItems skipped;
    skipped.Add("E:\\Games\\Halo\\a.bin", "");
    EXPECT_TRUE(skipped.HasInside("E:\\Games\\Halo"));
    EXPECT_TRUE(skipped.HasInside("E:\\Games"));
    EXPECT_TRUE(skipped.HasInside("E:\\"));
}

TEST(SkippedItems, ArentInFoldersWithASimilarName)
{
    SkippedItems skipped;
    skipped.Add("E:\\Games 2\\a.bin", "");
    skipped.Add("E:\\Games.bak", "");
    EXPECT_FALSE(skipped.HasInside("E:\\Games"));
}

TEST(SkippedItems, ArentInsideThemselves)
{
    SkippedItems skipped;
    skipped.Add("E:\\Games", "");
    EXPECT_FALSE(skipped.HasInside("E:\\Games"));
}

TEST(SkippedItems, AreDescribedWithTheirProblem)
{
    SkippedItems skipped;
    skipped.Add("E:\\a", "E:\\a: It's gone.");
    EXPECT_EQ("1 item was skipped:\nE:\\a: It's gone.", skipped.Describe());
}

TEST(SkippedItems, AreCountedAfterTheFirstThree)
{
    SkippedItems skipped;
    skipped.Add("E:\\a", "A");
    skipped.Add("E:\\b", "B");
    skipped.Add("E:\\c", "C");
    skipped.Add("E:\\d", "D");
    skipped.Add("E:\\e", "E");
    EXPECT_EQ("5 items were skipped:\nA\nB\nC\nand 2 more", skipped.Describe());
}

TEST(SkippedItems, SameProblemInARowIsShownOnce)
{
    SkippedItems skipped;
    skipped.Add("dir\\1", "E:\\dir: It already exists.");
    skipped.Add("dir\\2", "E:\\dir: It already exists.");
    EXPECT_EQ("2 items were skipped:\nE:\\dir: It already exists.\nand 1 more", skipped.Describe());
}
