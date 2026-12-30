#include "path_utils.h"
#include <gtest/gtest.h>

TEST(Paths, Normalizes)
{
    EXPECT_EQ("E:\\Games\\Halo", NormalizePath("E:/Games//Halo\\"));
    EXPECT_EQ("E:\\", NormalizePath("E:"));
    EXPECT_EQ("E:\\", NormalizePath("E:\\"));
}

TEST(Paths, JoinsAndSplits)
{
    EXPECT_EQ("E:\\a", JoinPath("E:\\", "a"));
    EXPECT_EQ("E:\\a\\b", JoinPath("E:\\a", "b"));
    EXPECT_EQ("E:\\a", ParentPath("E:\\a\\b"));
    EXPECT_EQ("E:\\", ParentPath("E:\\a"));
    EXPECT_EQ("", ParentPath("E:\\"));
    EXPECT_EQ("b.TXT", FileNameOf("E:\\a\\b.TXT"));
    EXPECT_EQ("txt", ExtensionOf("E:\\a\\b.TXT"));
    EXPECT_EQ("", ExtensionOf("E:\\a.b\\c"));
}

TEST(Paths, InsideMeansAWholeFolderName)
{
    EXPECT_TRUE(IsSameOrInside("E:\\Games\\Halo", "e:\\games"));
    EXPECT_TRUE(IsSameOrInside("E:\\Games", "E:\\Games"));
    EXPECT_TRUE(IsSameOrInside("E:\\Games", "E:\\"));
    EXPECT_FALSE(IsSameOrInside("E:\\Games2", "E:\\Games"));
    EXPECT_FALSE(IsSameOrInside("E:\\", "E:\\Games"));
}

TEST(Paths, FatxNames)
{
    EXPECT_TRUE(IsValidFatxName("Halo 2 (USA).xbe"));
    EXPECT_TRUE(IsValidFatxName(std::string(42, 'a')));
    EXPECT_FALSE(IsValidFatxName(std::string(43, 'a')));
    EXPECT_FALSE(IsValidFatxName("a:b"));
    EXPECT_FALSE(IsValidFatxName(".."));
    EXPECT_FALSE(IsValidFatxName(""));
}

TEST(Paths, FtpPathsNeverLeaveTheRoot)
{
    EXPECT_EQ("/E/Games", ResolveFtpPath("/E", "Games"));
    EXPECT_EQ("/F", ResolveFtpPath("/E/Games", "/F/"));
    EXPECT_EQ("/", ResolveFtpPath("/E", "../../../.."));
    EXPECT_EQ("/E/b", ResolveFtpPath("/E/a", ".././/b"));
}

TEST(Paths, FtpPathsBecomeXboxPaths)
{
    EXPECT_EQ("E:\\Games", FtpToXboxPath("/E/Games"));
    EXPECT_EQ("E:\\", FtpToXboxPath("/E"));
    EXPECT_EQ("", FtpToXboxPath("/"));
    EXPECT_EQ("", FtpToXboxPath("/Harddisk0/a"));
}

TEST(Paths, UsbDrivesHaveNames)
{
    EXPECT_EQ("usb0", DriveName('P'));
    EXPECT_EQ("usb7", DriveName('w'));
    EXPECT_EQ("E", DriveName('e'));
    EXPECT_EQ("usb1:\\Games", ShownPath("Q:\\Games"));
    EXPECT_EQ("E:\\Games", ShownPath("E:\\Games"));
    EXPECT_EQ("Q:\\Games", NormalizePath("USB1:/Games/"));
    EXPECT_EQ("P:\\", NormalizePath("usb0:"));
    EXPECT_EQ("usb8:\\a", NormalizePath("usb8:\\a"));
    EXPECT_EQ("usb0\\a", NormalizePath("usb0\\a"));
    EXPECT_TRUE(IsUsbPath("W:\\"));
    EXPECT_FALSE(IsUsbPath("X:\\"));
}

TEST(Paths, TheSecondDisksDrivesHaveNames)
{
    EXPECT_EQ("hdd1-C", DriveName('1'));
    EXPECT_EQ("hdd1-Z", DriveName('7'));
    EXPECT_EQ("0", DriveName('0'));
    EXPECT_EQ("hdd1-F:\\Games", ShownPath("3:\\Games"));
    EXPECT_EQ("3:\\Games", NormalizePath("HDD1-f:/Games/"));
    EXPECT_EQ("2:\\", NormalizePath("hdd1-E:"));
    EXPECT_EQ("hdd1-D:\\a", NormalizePath("hdd1-D:\\a"));
    EXPECT_EQ("hdd1-E\\a", NormalizePath("hdd1-E\\a"));
    EXPECT_TRUE(IsAbsolutePath("7:\\a"));
    EXPECT_FALSE(IsAbsolutePath("8:\\a"));
    EXPECT_TRUE(IsDriveRoot("1:\\"));
    EXPECT_EQ("3:\\", ParentPath("3:\\Games"));
    EXPECT_FALSE(IsUsbPath("1:\\"));
}

TEST(Paths, FtpKnowsTheSecondDisksDrivesByNameOnly)
{
    EXPECT_EQ("2:\\", FtpToXboxPath("/hdd1-E"));
    EXPECT_EQ("3:\\Games\\a", FtpToXboxPath("/HDD1-F/Games/a"));
    EXPECT_EQ("3:\\a", FtpToXboxPath("/hdd1-F:/a"));
    EXPECT_EQ("", FtpToXboxPath("/hdd1-D/a"));
    EXPECT_EQ("", FtpToXboxPath("/hdd1-"));
    EXPECT_EQ("", FtpToXboxPath("/hdd0-E"));
    EXPECT_EQ("", FtpToXboxPath("/2/a"));
}

TEST(Paths, FtpKnowsUsbDrivesByNameOnly)
{
    EXPECT_EQ("P:\\", FtpToXboxPath("/usb0"));
    EXPECT_EQ("W:\\a\\b", FtpToXboxPath("/USB7/a/b"));
    EXPECT_EQ("P:\\a", FtpToXboxPath("/usb0:/a"));
    EXPECT_EQ("", FtpToXboxPath("/usb8/a"));
    EXPECT_EQ("", FtpToXboxPath("/usb01"));
    EXPECT_EQ("", FtpToXboxPath("/usb"));
    EXPECT_EQ("", FtpToXboxPath("/P/a"));
    EXPECT_EQ("", FtpToXboxPath("/p"));
}

TEST(Paths, DrivesAreWholeOnes)
{
    EXPECT_EQ('F', ParseDrive(" F "));
    EXPECT_EQ('F', ParseDrive("f:/"));
    EXPECT_EQ('P', ParseDrive("usb0"));
    EXPECT_EQ('2', ParseDrive("hdd1-E:\\"));
}

TEST(Paths, FoldersAndNamesArentDrives)
{
    EXPECT_EQ(0, ParseDrive("F:\\Games"));
    EXPECT_EQ(0, ParseDrive("Games"));
    EXPECT_EQ(0, ParseDrive("F/"));
    EXPECT_EQ(0, ParseDrive(""));
}

TEST(Paths, AreWrittenWithSlashesAndDriveNames)
{
    EXPECT_EQ("usb0:/Games/Halo", ConfigPath("P:\\Games\\Halo"));
}
