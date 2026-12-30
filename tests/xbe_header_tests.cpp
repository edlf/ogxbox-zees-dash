#include "xbe_edit.h"
#include "xbe_header.h"
#include <gtest/gtest.h>
#include <string.h>
#include <vector>

static const unsigned int BASE = 0x10000;

static void put_dword(std::vector<unsigned char> &data, size_t offset, unsigned int value)
{
    for (int i = 0; i < 4; i++)
    {
        data[offset + i] = (unsigned char)(value >> (8 * i));
    }
}

// A header with a certificate and one section, the title image
static std::vector<unsigned char> make_xbe(const char *title)
{
    std::vector<unsigned char> data(0x400);
    memcpy(&data[0], "XBEH", 4);
    put_dword(data, 0x104, BASE);
    put_dword(data, 0x118, BASE + 0x180);
    put_dword(data, 0x11C, 1);
    put_dword(data, 0x120, BASE + 0x300);
    put_dword(data, 0x180 + 0x08, 0x4D530004);
    for (size_t i = 0; title[i] != '\0'; i++)
    {
        data[0x180 + 0x0C + i * 2] = title[i];
    }
    put_dword(data, 0x180 + 0xA0, 7);
    put_dword(data, 0x300 + 0x0C, 0x5000);
    put_dword(data, 0x300 + 0x10, 0x2800);
    put_dword(data, 0x300 + 0x14, BASE + 0x340);
    memcpy(&data[0x340], "$$XTIMAGE", 10);
    return data;
}

TEST(XbeHeader, ReadsTheCertificateAndTheImage)
{
    const std::vector<unsigned char> data = make_xbe("Halo");
    XbeInfo info;
    ASSERT_TRUE(ParseXbeHeader(&data[0], data.size(), info));
    EXPECT_EQ("Halo", info.title);
    EXPECT_EQ(0x4D530004u, info.title_id);
    EXPECT_EQ(7u, info.region);
    EXPECT_EQ(0x5000u, info.image_offset);
    EXPECT_EQ(0x2800u, info.image_size);
}

TEST(XbeHeader, RefusesOtherFiles)
{
    std::vector<unsigned char> data = make_xbe("Halo");
    XbeInfo info;
    EXPECT_FALSE(ParseXbeHeader(&data[0], 0x100, info));
    data[0] = 'M';
    EXPECT_FALSE(ParseXbeHeader(&data[0], data.size(), info));
}

TEST(XbeHeader, BadAddressesStayInTheData)
{
    static const size_t addresses[] = {0x104, 0x118, 0x11C, 0x120, 0x300 + 0x14};
    static const unsigned int values[] = {0, 0xFFFFFFFF, BASE + 0x3FF, BASE - 1, 0x7FFFFFFF};
    for (size_t i = 0; i < sizeof(addresses) / sizeof(addresses[0]); i++)
    {
        for (size_t v = 0; v < sizeof(values) / sizeof(values[0]); v++)
        {
            std::vector<unsigned char> data = make_xbe("Halo");
            put_dword(data, addresses[i], values[v]);
            XbeInfo info;
            ParseXbeHeader(&data[0], data.size(), info);
        }
    }
}

TEST(XbeHeader, NamesRegions)
{
    EXPECT_EQ("All regions", DescribeXbeRegion(0x80000007));
    EXPECT_EQ("USA Europe", DescribeXbeRegion(5));
    EXPECT_EQ("No region", DescribeXbeRegion(0));
}

TEST(XbeEdit, ChangesTheTitle)
{
    std::vector<unsigned char> data = make_xbe("A very long title to replace");
    ASSERT_TRUE(SetXbeTitle(&data[0], data.size(), "Halo"));
    XbeInfo info;
    ASSERT_TRUE(ParseXbeHeader(&data[0], data.size(), info));
    EXPECT_EQ("Halo", info.title);
}

TEST(XbeEdit, LongTitlesStayInTheirPlace)
{
    std::vector<unsigned char> data = make_xbe("Halo");
    SetXbeTitle(&data[0], data.size(), std::string(100, 'x'));
    XbeInfo info;
    ParseXbeHeader(&data[0], data.size(), info);
    EXPECT_EQ(std::string(XBE_TITLE_MAX, 'x'), info.title);
    EXPECT_EQ(7u, info.region);
}
