#include "xbe_edit.h"
#include "xbe_header.h"

static const size_t CERTIFICATE_TITLE = 0x0C;

bool SetXbeTitle(unsigned char *data, size_t size, const std::string &title)
{
    size_t certificate;
    if (!FindXbeCertificate(data, size, certificate))
    {
        return false;
    }
    for (size_t i = 0; i < XBE_TITLE_MAX; i++)
    {
        unsigned char *character = data + certificate + CERTIFICATE_TITLE + i * 2;
        character[0] = (i < title.size()) ? (unsigned char)title[i] : 0;
        character[1] = 0;
    }
    return true;
}
