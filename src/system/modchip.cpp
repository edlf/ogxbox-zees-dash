#include "modchip.h"
#include "chip_port.h"
#include "files.h"

static const unsigned short XENIUM_BANK_PORT = 0xEF;
static const unsigned char XENIUM_OS_BANK = 1;
static const char X2_IGR_OFF_FILE[] = "E:\\x2_IGR_disabled";

void ChooseXeniumOs()
{
    WriteChipPort(XENIUM_BANK_PORT, XENIUM_OS_BANK);
}

bool IsX2IgrOn()
{
    return !FileExists(X2_IGR_OFF_FILE);
}

bool SetX2Igr(bool on)
{
    return on ? RemoveFile(X2_IGR_OFF_FILE) : WriteTextFile(X2_IGR_OFF_FILE, " ");
}
