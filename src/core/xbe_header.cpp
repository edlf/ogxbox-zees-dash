#include "xbe_header.h"
#include "translation.h"
#include <string.h>

static const size_t XBE_BASE_ADDRESS = 0x104;
static const size_t XBE_CERTIFICATE_ADDRESS = 0x118;
static const size_t XBE_SECTION_COUNT = 0x11C;
static const size_t XBE_SECTION_TABLE_ADDRESS = 0x120;
static const size_t XBE_HEADER_MIN_SIZE = 0x178;

static const size_t CERTIFICATE_TITLE_ID = 0x08;
static const size_t CERTIFICATE_TITLE = 0x0C;
static const size_t CERTIFICATE_TITLE_LENGTH = 40;
static const size_t CERTIFICATE_REGION = 0xA0;
static const size_t CERTIFICATE_RATINGS = 0xA4;
static const size_t CERTIFICATE_SIZE = 0xB0;

static const size_t SECTION_HEADER_SIZE = 56;
static const size_t SECTION_FILE_OFFSET = 0x0C;
static const size_t SECTION_FILE_SIZE = 0x10;
static const size_t SECTION_NAME_ADDRESS = 0x14;

static const char TITLE_IMAGE_SECTION[] = "$$XTIMAGE";

class XbeBytes
{
  public:
    XbeBytes(const unsigned char *data, size_t size) : m_data(data), m_size(size)
    {
    }

    bool Holds(size_t offset, size_t length) const
    {
        return offset <= m_size && length <= m_size - offset;
    }
    // 0 outside the data
    unsigned int Dword(size_t offset) const
    {
        if (!Holds(offset, 4))
        {
            return 0;
        }
        return m_data[offset] | (m_data[offset + 1] << 8) | (m_data[offset + 2] << 16) | ((unsigned int)m_data[offset + 3] << 24);
    }
    // A virtual address in the headers as a file offset; past the end if it's outside
    size_t Offset(unsigned int address) const
    {
        const unsigned int base = Dword(XBE_BASE_ADDRESS);
        return (address >= base) ? address - base : m_size + 1;
    }
    bool HasText(size_t offset, const char *text) const
    {
        const size_t length = strlen(text) + 1;
        return Holds(offset, length) && memcmp(m_data + offset, text, length) == 0;
    }

  private:
    const unsigned char *m_data;
    size_t m_size;
};

static std::string read_title(const XbeBytes &bytes, size_t offset)
{
    std::string title;
    for (size_t i = 0; i < CERTIFICATE_TITLE_LENGTH; i++)
    {
        const unsigned int c = bytes.Dword(offset + i * 2) & 0xFFFF;
        if (c == 0)
        {
            break;
        }
        title += (c < 256) ? (char)c : '?';
    }
    return title;
}

static void find_title_image(const XbeBytes &bytes, XbeInfo &info)
{
    const unsigned int count = bytes.Dword(XBE_SECTION_COUNT);
    const size_t table = bytes.Offset(bytes.Dword(XBE_SECTION_TABLE_ADDRESS));
    for (unsigned int i = 0; i < count; i++)
    {
        const size_t section = table + i * SECTION_HEADER_SIZE;
        if (!bytes.Holds(section, SECTION_HEADER_SIZE))
        {
            return;
        }
        if (bytes.HasText(bytes.Offset(bytes.Dword(section + SECTION_NAME_ADDRESS)), TITLE_IMAGE_SECTION))
        {
            info.image_offset = bytes.Dword(section + SECTION_FILE_OFFSET);
            info.image_size = bytes.Dword(section + SECTION_FILE_SIZE);
            return;
        }
    }
}

bool FindXbeCertificate(const unsigned char *data, size_t size, size_t &certificate)
{
    if (size < XBE_HEADER_MIN_SIZE || memcmp(data, "XBEH", 4) != 0)
    {
        return false;
    }
    const XbeBytes bytes(data, size);
    certificate = bytes.Offset(bytes.Dword(XBE_CERTIFICATE_ADDRESS));
    return bytes.Holds(certificate, CERTIFICATE_SIZE);
}

bool ParseXbeHeader(const unsigned char *data, size_t size, XbeInfo &info)
{
    size_t certificate;
    if (!FindXbeCertificate(data, size, certificate))
    {
        return false;
    }
    const XbeBytes bytes(data, size);
    info.title = read_title(bytes, certificate + CERTIFICATE_TITLE);
    info.title_id = bytes.Dword(certificate + CERTIFICATE_TITLE_ID);
    info.region = bytes.Dword(certificate + CERTIFICATE_REGION);
    info.ratings = bytes.Dword(certificate + CERTIFICATE_RATINGS);
    info.image_offset = 0;
    info.image_size = 0;
    find_title_image(bytes, info);
    return true;
}

std::string DescribeXbeRegion(unsigned int region)
{
    static const char *const names[] = {"USA", "Japan", "Europe"};
    static const unsigned int all = 7;
    if ((region & all) == all)
    {
        return Translated("All regions");
    }
    std::string text;
    for (int i = 0; i < 3; i++)
    {
        if (region & (1u << i))
        {
            text += std::string(text.empty() ? "" : " ") + Translated(names[i]);
        }
    }
    return text.empty() ? Translated("No region") : text;
}
