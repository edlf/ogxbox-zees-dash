#ifndef XBOX_NETWORK_H_
#define XBOX_NETWORK_H_

#include <winsock2.h>

// Nothing but this PC can reach the dashboard's servers: their passwords are
// everybody's defaults, and Windows would ask to open the firewall
#undef INADDR_ANY
#define INADDR_ANY htonl(INADDR_LOOPBACK)

struct XNetStartupParams
{
    BYTE cfgSizeOfStruct;
    BYTE cfgFlags;
    BYTE cfgPrivatePoolSizeInPages;
    BYTE cfgEnetReceiveQueueLength;
    BYTE cfgIpFragMaxSimultaneous;
    BYTE cfgIpFragMaxPacketDiv256;
    BYTE cfgSockMaxSockets;
    BYTE cfgSockDefaultRecvBufsizeInK;
    BYTE cfgSockDefaultSendBufsizeInK;
};

#define XNET_STARTUP_BYPASS_SECURITY 0x01

struct XNADDR
{
    IN_ADDR ina;
    BYTE abEnet[6];
};

#define XNET_GET_XNADDR_PENDING 0x0000
#define XNET_GET_XNADDR_STATIC 0x0004

#define XNET_ETHERNET_LINK_ACTIVE 0x01
#define XNET_ETHERNET_LINK_100MBPS 0x02
#define XNET_ETHERNET_LINK_FULL_DUPLEX 0x08

struct XNDNS
{
    volatile INT iStatus; // WSAEINPROGRESS until it's known
    UINT cina;
    IN_ADDR aina[8];
};

INT XNetStartup(const XNetStartupParams *parameters);
DWORD XNetGetTitleXnAddr(XNADDR *address);
DWORD XNetGetEthernetLinkStatus();
INT XNetInAddrToString(IN_ADDR address, char *text, INT size);
INT XNetRandom(BYTE *bytes, UINT size);
INT XNetDnsLookup(const char *host, HANDLE event, XNDNS **lookup);
INT XNetDnsRelease(XNDNS *lookup);

#endif // XBOX_NETWORK_H_
