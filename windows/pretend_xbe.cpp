#include "pretend_xbe.h"
#include <windows.h>

static const DWORD BASE_ADDRESS = 0x00010000;
static const DWORD ALL_REGIONS = 7;
static const DWORD TITLE_ID = 0x58424448; // The real one's

#pragma pack(push, 1)
struct PretendXbe
{
    char magic[4];
    BYTE signature[0x100];
    DWORD base_address;
    DWORD unused1[4];
    DWORD certificate_address;
    DWORD unused2[0x17];

    struct Certificate
    {
        DWORD size;
        DWORD time;
        DWORD title_id;
        WCHAR title[40];
        BYTE unused[0x44];
        DWORD regions;
        DWORD ratings;
        DWORD disc;
        DWORD version;
    } certificate;
};
#pragma pack(pop)

void WritePretendXbe(const std::string &pc_path)
{
    HANDLE file = CreateFileA(pc_path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        return;
    }
    PretendXbe xbe = {{'X', 'B', 'E', 'H'}};
    xbe.base_address = BASE_ADDRESS;
    xbe.certificate_address = BASE_ADDRESS + offsetof(PretendXbe, certificate);
    xbe.certificate.size = sizeof(xbe.certificate);
    xbe.certificate.title_id = TITLE_ID;
    wcscpy_s(xbe.certificate.title, L"Zee's Dash");
    xbe.certificate.regions = ALL_REGIONS;
    DWORD written = 0;
    WriteFile(file, &xbe, sizeof(xbe), &written, NULL);
    CloseHandle(file);
}
