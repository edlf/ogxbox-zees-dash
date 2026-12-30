#include "eeprom_chip.h"
#include "eeprom_image.h"
#include "factory_settings.h"
#include "kernel.h"
#include <string.h>

static const DWORD KERNEL_START = 0x80010000;
static const UCHAR EEPROM_ADDRESS = 0xA8;
static const DWORD WRITE_TIME_MS = 10; // The chip is busy after each word
static const int WRITE_TRIES = 3;

bool ReadEeprom(size_t start, unsigned char *bytes, size_t size)
{
    for (size_t i = 0; i < size; i += 2)
    {
        ULONG word = 0;
        if (HalReadSMBusValue(EEPROM_ADDRESS, (UCHAR)(start + i), TRUE, &word) < 0)
        {
            return false;
        }
        bytes[i] = (unsigned char)word;
        bytes[i + 1] = (unsigned char)(word >> 8);
    }
    return true;
}

bool WriteEeprom(size_t start, const unsigned char *bytes, size_t size)
{
    unsigned char written[EEPROM_SIZE];
    for (int attempt = 0; attempt < WRITE_TRIES; attempt++)
    {
        if (!ReadEeprom(start, written, size))
        {
            continue;
        }
        if (memcmp(written, bytes, size) == 0)
        {
            return true;
        }
        for (size_t i = 0; i < size; i += 2)
        {
            if (memcmp(written + i, bytes + i, 2) != 0)
            {
                HalWriteSMBusValue(EEPROM_ADDRESS, (UCHAR)(start + i), TRUE, bytes[i] | (bytes[i + 1] << 8));
                Sleep(WRITE_TIME_MS);
            }
        }
    }
    return ReadEeprom(start, written, size) && memcmp(written, bytes, size) == 0;
}

unsigned char *FindKernelFactorySection(const unsigned char *section)
{
    static const size_t PAGE = 4096;
    unsigned char *kernel = (unsigned char *)KERNEL_START;
    if (!MmIsAddressValid(kernel))
    {
        return NULL;
    }
    const IMAGE_DOS_HEADER *dos_header = (const IMAGE_DOS_HEADER *)kernel;
    const IMAGE_NT_HEADERS *headers = (const IMAGE_NT_HEADERS *)(kernel + dos_header->e_lfanew);
    const size_t size = headers->OptionalHeader.SizeOfImage;
    for (size_t at = 0; at + FACTORY_SECTION_SIZE <= size; at += 4)
    {
        // Parts that were only needed at the start aren't there any more
        if (!MmIsAddressValid(kernel + at) || !MmIsAddressValid(kernel + at + FACTORY_SECTION_SIZE - 1))
        {
            at = (at / PAGE + 1) * PAGE - 4;
        }
        else if (IsSameConsole(kernel + at, section) && IsFactorySectionValid(kernel + at))
        {
            return kernel + at;
        }
    }
    return NULL;
}
