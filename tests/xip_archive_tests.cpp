#include "xip_archive.h"
#include <gtest/gtest.h>
#include <string.h>

static const size_t XIP_DATA_OFFSET = 128;

class XipSource : public ByteSource
{
  public:
    explicit XipSource(const std::string &data) : m_data(data)
    {
    }
    unsigned long long Size() const
    {
        return m_data.size();
    }
    bool Read(unsigned long long offset, void *data, size_t size)
    {
        if (offset + size > m_data.size())
        {
            return false;
        }
        memcpy(data, m_data.data() + (size_t)offset, size);
        return true;
    }

  private:
    std::string m_data;
};

class XipSink : public ByteSink
{
  public:
    bool Write(const void *data, size_t size)
    {
        text.append(static_cast<const char *>(data), size);
        return true;
    }
    std::string text;
};

static std::string number(unsigned int value, int size)
{
    std::string bytes;
    for (int i = 0; i < size; i++)
    {
        bytes += (char)(value >> (8 * i));
    }
    return bytes;
}

static std::string file_record(unsigned int offset, unsigned int size, unsigned int type)
{
    return number(offset, 4) + number(size, 4) + number(type, 4) + number(1000000000, 4);
}

// a.xap, a model, and b.xbx, whose names are in another order
static std::string sample_xip()
{
    std::string xip = "XIP0" + number(XIP_DATA_OFFSET, 4) + number(3, 2) + number(3, 2) + number(11, 4);
    xip += file_record(0, 5, 0) + file_record(0x01000000, 99, 4) + file_record(5, 6, 2);
    xip += number(2, 2) + number(0, 2) + number(0, 2) + number(6, 2) + number(1, 2) + number(12, 2);
    xip += std::string("b.xbx\0a.xap\0m.xm", 17);
    xip.resize(XIP_DATA_OFFSET);
    return xip + "HelloWorld!";
}

TEST(XipArchive, ListsItsFilesWithoutModels)
{
    XipSource source(sample_xip());
    XipArchive xip(source);
    ASSERT_TRUE(xip.Open());
    ASSERT_EQ(2u, xip.Entries().size());
    EXPECT_EQ("b.xbx", xip.Entries()[0].path);
    EXPECT_EQ(6u, xip.Entries()[0].size);
    EXPECT_EQ(1000000000u, xip.Entries()[0].modified.seconds);
    EXPECT_EQ("a.xap", xip.Entries()[1].path);
}

TEST(XipArchive, ExtractsAFile)
{
    XipSource source(sample_xip());
    XipArchive xip(source);
    XipSink sink;
    ASSERT_TRUE(xip.Open());
    EXPECT_TRUE(xip.Extract(0, sink));
    EXPECT_EQ("World!", sink.text);
}

TEST(XipArchive, TellsWhenTheEndIsMissing)
{
    const std::string whole = sample_xip();
    XipSource source(whole.substr(0, whole.size() - 1));
    XipArchive xip(source);
    XipSink sink;
    ASSERT_TRUE(xip.Open());
    EXPECT_FALSE(xip.Extract(0, sink));
    EXPECT_FALSE(xip.Error().empty());
}

TEST(XipArchive, IsNotAnythingElse)
{
    XipSource other("XBEH" + sample_xip());
    XipSource cut(sample_xip().substr(0, 60));
    EXPECT_FALSE(XipArchive(other).Open());
    EXPECT_FALSE(XipArchive(cut).Open());
}
