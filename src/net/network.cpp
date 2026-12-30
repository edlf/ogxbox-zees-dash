#include "network.h"
#include "text_utils.h"
#include "translation.h"
#include <xtl.h>
#include <string.h>

Network::Network() : m_started(false)
{
}

void Network::Start()
{
    XNetStartupParams parameters;
    memset(&parameters, 0, sizeof(parameters));
    parameters.cfgSizeOfStruct = sizeof(parameters);
    // PCs aren't Xbox Live hosts, FTP clients need this
    parameters.cfgFlags = XNET_STARTUP_BYPASS_SECURITY;
    parameters.cfgPrivatePoolSizeInPages = 64;
    // Packets that don't fit are lost and stall an upload for a second or more.
    // This is what four of them can have on the way with the buffer below.
    parameters.cfgEnetReceiveQueueLength = 96;
    parameters.cfgIpFragMaxSimultaneous = 16;
    parameters.cfgIpFragMaxPacketDiv256 = 32;
    parameters.cfgSockMaxSockets = 64;
    parameters.cfgSockDefaultRecvBufsizeInK = 32;
    parameters.cfgSockDefaultSendBufsizeInK = 64;

    WSADATA data;
    m_started = XNetStartup(&parameters) == 0 && WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

void Network::Update()
{
    if (!m_started)
    {
        return;
    }
    XNADDR address;
    const DWORD status = XNetGetTitleXnAddr(&address);
    if (status == XNET_GET_XNADDR_PENDING || address.ina.s_addr == 0)
    {
        m_address.erase();
        return;
    }
    char text[32] = "";
    XNetInAddrToString(address.ina, text, sizeof(text));
    m_address = text;
}

bool Network::IsCableConnected()
{
    return (XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) != 0;
}

std::string Network::DescribeCable()
{
    const DWORD link = XNetGetEthernetLinkStatus();
    if ((link & XNET_ETHERNET_LINK_ACTIVE) == 0)
    {
        return Translated("no cable");
    }
    const std::string speed = (link & XNET_ETHERNET_LINK_100MBPS) ? Translated("100 Mbit/s") : Translated("10 Mbit/s");
    return speed + ((link & XNET_ETHERNET_LINK_FULL_DUPLEX) ? Translated(", full duplex") : Translated(", half duplex"));
}

std::string Network::MacAddress()
{
    XNADDR address;
    memset(&address, 0, sizeof(address));
    XNetGetTitleXnAddr(&address);
    const BYTE *mac = address.abEnet;
    return FormatText("%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
