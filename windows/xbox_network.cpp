#include "console_settings.h"
#include "net_settings.h"
#include <xtl.h>
#include <stdlib.h>
#include <string>
#include <ws2tcpip.h>

static const char NETWORK[] = "Network";

INT XNetStartup(const XNetStartupParams *)
{
    return 0;
}

DWORD XNetGetTitleXnAddr(XNADDR *address)
{
    memset(address, 0, sizeof(*address));
    address->ina.s_addr = htonl(INADDR_LOOPBACK);
    return XNET_GET_XNADDR_STATIC;
}

DWORD XNetGetEthernetLinkStatus()
{
    return XNET_ETHERNET_LINK_ACTIVE | XNET_ETHERNET_LINK_100MBPS | XNET_ETHERNET_LINK_FULL_DUPLEX;
}

INT XNetInAddrToString(IN_ADDR address, char *text, INT size)
{
    return (inet_ntop(AF_INET, &address, text, size) != NULL) ? 0 : WSAEFAULT;
}

INT XNetRandom(BYTE *bytes, UINT size)
{
    for (UINT i = 0; i < size; i++)
    {
        unsigned int random = 0;
        rand_s(&random);
        bytes[i] = (BYTE)random;
    }
    return 0;
}

// Kept, but the PC's own settings are used
extern "C" int __stdcall XNetLoadConfigParams(void *block)
{
    return LoadConsoleSetting(NETWORK, block, NET_BLOCK_SIZE) ? 0 : ERROR_FILE_NOT_FOUND;
}

extern "C" int __stdcall XNetSaveConfigParams(const void *block)
{
    return SaveConsoleSetting(NETWORK, block, NET_BLOCK_SIZE) ? 0 : ERROR_WRITE_FAULT;
}

extern "C" int __stdcall XNetConfig(const void *, DWORD)
{
    return 0;
}

// Its caller and its thread are done with it in any order; the last one deletes it
struct NameLookup : public XNDNS
{
    std::string host;
    volatile LONG user_count;
};

static void let_go(NameLookup *lookup)
{
    if (InterlockedDecrement(&lookup->user_count) == 0)
    {
        delete lookup;
    }
}

static DWORD WINAPI look_up(LPVOID parameter)
{
    NameLookup *const lookup = static_cast<NameLookup *>(parameter);
    addrinfo wanted = {0};
    wanted.ai_family = AF_INET;
    addrinfo *found = NULL;
    const int status = getaddrinfo(lookup->host.c_str(), NULL, &wanted, &found);
    for (const addrinfo *one = found; one != NULL && lookup->cina < ARRAYSIZE(lookup->aina); one = one->ai_next)
    {
        lookup->aina[lookup->cina++] = ((const sockaddr_in *)one->ai_addr)->sin_addr;
    }
    if (found != NULL)
    {
        freeaddrinfo(found);
    }
    lookup->iStatus = status;
    let_go(lookup);
    return 0;
}

INT XNetDnsLookup(const char *host, HANDLE, XNDNS **lookup)
{
    NameLookup *const started = new NameLookup;
    started->iStatus = WSAEINPROGRESS;
    started->cina = 0;
    started->host = host;
    started->user_count = 2;
    HANDLE thread = CreateThread(NULL, 0, look_up, started, 0, NULL);
    if (thread == NULL)
    {
        delete started;
        return WSAENOBUFS;
    }
    CloseHandle(thread);
    *lookup = started;
    return 0;
}

INT XNetDnsRelease(XNDNS *lookup)
{
    let_go(static_cast<NameLookup *>(lookup));
    return 0;
}
