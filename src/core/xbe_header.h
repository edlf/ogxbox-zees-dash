#ifndef XBE_HEADER_H_
#define XBE_HEADER_H_

// What the menu needs from an .xbe, read from the start of the file. No XDK
// headers.

#include <stddef.h>
#include <string>

struct XbeInfo
{
    std::string title; // Characters outside Latin-1 become '?'
    unsigned int title_id;
    unsigned int region;
    unsigned int ratings; // The games it's allowed for
    // The $$XTIMAGE section in the file, size 0 if there is none
    unsigned int image_offset;
    unsigned int image_size;
};

// Enough of the file for the certificate and the section table of nearly every xbe
const size_t XBE_HEADER_READ_SIZE = 16 * 1024;

// False if it isn't an xbe or the certificate is outside data
bool ParseXbeHeader(const unsigned char *data, size_t size, XbeInfo &info);

// Where the certificate starts, all of it within data
bool FindXbeCertificate(const unsigned char *data, size_t size, size_t &certificate);

// "USA Japan", "All regions"
std::string DescribeXbeRegion(unsigned int region);

#endif // XBE_HEADER_H_
